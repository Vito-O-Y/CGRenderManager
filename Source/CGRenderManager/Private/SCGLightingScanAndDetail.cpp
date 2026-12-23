#include "SCGMainWindow.h"

#include "SCGUIIncludes.h"

#include "CGUIState.h"

#include "Framework/Application/SlateApplication.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GeometryCacheComponent.h"
#include "GroomComponent.h"
#include "Engine/StaticMeshActor.h"
#include "MovieSceneSection.h"
#include "MovieSceneBindingReferences.h"
#include "Bindings/MovieSceneSpawnableBinding.h"
#include "Tracks/MovieSceneSpawnTrack.h"

#define LOCTEXT_NAMESPACE "SCGMainWindow"

void SCGMainWindow::ScanSublevelsAndFolders(UWorld* SceneWorld, FCGSmallQueue& Queue, ECGQueueTemplate Template, bool bAutoCreateNameRules)
{
	const bool bAOV = IsAOVTemplate(Template);
	const bool bID = IsIDTemplate(Template);
	TArray<FCGSublevelState> NewSublevels;
	for (ULevelStreaming* StreamingLevel : SceneWorld->GetStreamingLevels())
	{
		if (!StreamingLevel)
		{
			continue;
		}

		FCGSublevelState State;
		const FString PackagePath = StreamingLevel->GetWorldAssetPackageName();
		FString SublevelName = PackagePath;
		if (SublevelName.IsEmpty())
		{
			SublevelName = StreamingLevel->GetName();
		}
		else
		{
			SublevelName = FPackageName::GetShortName(SublevelName);
		}
		State.SublevelName = SublevelName;
		State.SublevelPath = PackagePath;
		State.bEnabled = true;
		NewSublevels.Add(State);
	}

	// 同步：按本次扫描重建，保留已存在项的开关状态，移除已不存在的子关卡。
	// 路径与名字都以本次扫描为准：旧数据里可能没有 SublevelPath，重扫一次即可补上。
	TArray<FCGSublevelState>& TargetSublevels = bAOV ? Queue.AOVSublevels : (bID ? Queue.IDSublevels : Queue.Sublevels);
	TArray<FCGSublevelState> RebuiltSublevels;
	for (const FCGSublevelState& Scanned : NewSublevels)
	{
		FCGSublevelState Merged = Scanned;
		if (const FCGSublevelState* Existing = TargetSublevels.FindByPredicate([&Scanned](const FCGSublevelState& S)
		{
			return S.SublevelName == Scanned.SublevelName;
		}))
		{
			Merged.bEnabled = Existing->bEnabled;
		}
		RebuiltSublevels.Add(Merged);
	}
	TargetSublevels = RebuiltSublevels;

	if (bAOV)
	{
		EnsureAOVLightFolders(Queue.AOVLightFolders);
		return;
	}
	if (bID)
	{
		EnsureIDLightFolders(Queue.IDLightFolders);
		return;
	}

	// 灯光层：记录 子文件夹名 → 所属 _Light 大文件夹名，以及该层里的 Actor 数。
	// 同一子文件夹名出现在多个大文件夹下时取先扫到的那个（现有的按段名匹配逻辑本来也无法区分）。
	TMap<FString, FString> LayerParents;
	TMap<FString, int32> LayerActorCounts;
	for (TActorIterator<AActor> It(SceneWorld); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor)
		{
			continue;
		}

		const FString FolderPath = Actor->GetFolderPath().ToString();
		if (!IsLightFolderPath(FolderPath))
		{
			continue;
		}

		TArray<TPair<FString, FString>> Layers;
		GetLightFolderLayers(FolderPath, Layers);
		for (const TPair<FString, FString>& Layer : Layers)
		{
			if (!LayerParents.Contains(Layer.Value))
			{
				LayerParents.Add(Layer.Value, Layer.Key);
			}
			++LayerActorCounts.FindOrAdd(Layer.Value);
		}
	}

	// 按名字归类：名字包含规则文字的灯（ActorLabel 或对象名，不区分大小写）也算进规则指定的灯光层。
	// 放在第二遍：让全部 _Light 子文件夹层先登记好，规则按已有的层名（大小写不敏感）归并；
	// 目标层没有任何文件夹成员时（灯全被挂到角色上、已经不在 _Light 文件夹里），用规则把这一层建出来。
	// 自动归类：用户点「扫描关卡/定序器」时，给每个扫到的普通灯光层补一条「层名 → 归入同名层」规则。
	// 只按“文件夹扫描到的层”补（不含规则自己建出来的层）；已有同名同去向的规则就跳过；
	// 改 / 删规则触发的重扫（bAutoCreateNameRules=false）不补，避免删掉的规则被立刻加回来。
	int32 AutoCreatedRuleCount = 0;
	if (bAutoCreateNameRules)
	{
		TArray<FString> ScannedFolderLayers;
		LayerParents.GetKeys(ScannedFolderLayers);
		ScannedFolderLayers.Sort();
		for (const FString& LayerName : ScannedFolderLayers)
		{
			if (LayerName.IsEmpty() || IsReservedLightLayerName(LayerName, Queue.EmissiveChannels))
			{
				continue;
			}
			const bool bRuleExists = Queue.LightNameRules.ContainsByPredicate([&LayerName](const FCGLightNameRule& Rule)
			{
				return Rule.NamePrefix.TrimStartAndEnd().Equals(LayerName, ESearchCase::IgnoreCase)
					&& Rule.LayerName.TrimStartAndEnd().Equals(LayerName, ESearchCase::IgnoreCase);
			});
			if (bRuleExists)
			{
				continue;
			}
			FCGLightNameRule& NewRule = Queue.LightNameRules.AddDefaulted_GetRef();
			NewRule.NamePrefix = LayerName;
			NewRule.LayerName = LayerName;
			++AutoCreatedRuleCount;
		}
		if (AutoCreatedRuleCount > 0)
		{
			UE_LOG(LogCGRenderManager, Display,
				TEXT("[CGRenderManager] 名字归类（灯光层）：扫描到 %d 个灯光层，自动创建 %d 条规则（层名包含 → 归入同名层）。"),
				ScannedFolderLayers.Num(), AutoCreatedRuleCount);
		}
	}

	int32 RuleLayerCount = 0;
	if (Queue.LightNameRules.Num() > 0)
	{
		for (TActorIterator<AActor> It(SceneWorld); It; ++It)
		{
			AActor* Actor = *It;
			if (!Actor || !IsLightActorForNameRule(Actor))
			{
				continue;
			}

			TArray<TPair<FString, FString>> ActorLayers;
			const FString FolderPath = Actor->GetFolderPath().ToString();
			if (IsLightFolderPath(FolderPath))
			{
				GetLightFolderLayers(FolderPath, ActorLayers);
			}

			// 已经被文件夹归进这些层的，不重复计数。
			TArray<FString> CountedLayers;
			for (const TPair<FString, FString>& Layer : ActorLayers)
			{
				CountedLayers.Add(Layer.Value);
			}

			for (const FCGLightNameRule& Rule : Queue.LightNameRules)
			{
				if (!LightNameMatchesRule(Actor, Rule.NamePrefix))
				{
					continue;
				}

				const FString WantedLayer = Rule.LayerName.TrimStartAndEnd();
				if (WantedLayer.IsEmpty() || IsReservedLightLayerName(WantedLayer, Queue.EmissiveChannels))
				{
					// 固定层（Color / EmissiveAll / 自发光通道）不能当普通灯光层的归类目标。
					continue;
				}

				// 归并到已有层名的大小写写法；没有就新建这一层。
				FString TargetLayer;
				bool bLayerExists = false;
				for (const TPair<FString, FString>& Known : LayerParents)
				{
					if (Known.Key.Equals(WantedLayer, ESearchCase::IgnoreCase))
					{
						TargetLayer = Known.Key;
						bLayerExists = true;
						break;
					}
				}
				if (!bLayerExists)
				{
					TargetLayer = WantedLayer;
					LayerParents.Add(TargetLayer, ActorLayers.Num() > 0 ? ActorLayers[0].Key : FString());
					++RuleLayerCount;
				}

				const bool bAlreadyCounted = CountedLayers.ContainsByPredicate([&TargetLayer](const FString& Name)
				{
					return Name.Equals(TargetLayer, ESearchCase::IgnoreCase);
				});
				if (!bAlreadyCounted)
				{
					++LayerActorCounts.FindOrAdd(TargetLayer);
					CountedLayers.Add(TargetLayer);
				}
			}
		}
	}

	// 同步：普通文件夹按本次扫描重建（保留已勾选、刷新大文件夹名），移除已不存在的文件夹；
	// 固定层（Color / EmissiveAll / 自发光通道）的状态从旧数据保留。
	// 按名称排序，保证多次扫描后列表顺序稳定（TMap 的迭代顺序不固定）。
	TArray<FString> SortedNames;
	LayerParents.GetKeys(SortedNames);
	SortedNames.Sort();

	TArray<FCGLightFolderState> RebuiltFolders;
	for (const FString& Folder : SortedNames)
	{
		const FCGLightFolderState* Existing = Queue.LightFolders.FindByPredicate([&Folder](const FCGLightFolderState& F)
		{
			return F.FolderName == Folder && F.Kind == ECGLightLayerKind::Normal;
		});

		FCGLightFolderState State = Existing ? *Existing : FCGLightFolderState();
		State.FolderName = Folder;
		State.Kind = ECGLightLayerKind::Normal;
		// 大文件夹每次扫描都刷新，兼容旧的 LightingData.json（该字段缺失时为空）。
		State.ParentFolder = LayerParents.FindRef(Folder);
		// 记录 Actor 数：为 0 的空子文件夹不显示，也不参与渲染。
		State.ActorCount = LayerActorCounts.FindRef(Folder);
		if (!Existing)
		{
			State.bEnabled = false;
		}
		RebuiltFolders.Add(State);
	}
	for (const FCGLightFolderState& Folder : Queue.LightFolders)
	{
		if (Folder.Kind != ECGLightLayerKind::Normal)
		{
			RebuiltFolders.Add(Folder);
		}
	}
	Queue.LightFolders = RebuiltFolders;
	EnsureSpecialLightFolders(Queue.LightFolders, Queue.EmissiveChannels);

	TSet<FString> BigFolders;
	for (const TPair<FString, FString>& Pair : LayerParents)
	{
		if (!Pair.Value.IsEmpty())
		{
			BigFolders.Add(Pair.Value);
		}
	}
	UE_LOG(LogCGRenderManager, Display,
		TEXT("[CGRenderManager] 灯光子文件夹：大文件夹 %d 个，子文件夹 %d 个（含按名字归类新建 %d 个；无 Actor 的子文件夹不显示）。"),
		BigFolders.Num(), LayerActorCounts.Num(), RuleLayerCount);
}

namespace
{
	/** 摄像机类：CineCameraActor / CameraActor / 相机组件都不进「角色可见性」。 */
	bool IsCameraClass(const UClass* Class)
	{
		return Class != nullptr
			&& (Class->IsChildOf(ACameraActor::StaticClass()) || Class->IsChildOf(UCameraComponent::StaticClass()));
	}

	/** 角色类：Sequencer 里被转为「可生成」的角色，按演员类型判定。 */
	bool IsCharacterClass(const UClass* Class)
	{
		if (Class == nullptr)
		{
			return false;
		}

		if (Class->IsChildOf(ASkeletalMeshActor::StaticClass())
			|| Class->IsChildOf(AGeometryCacheActor::StaticClass())
			|| Class->IsChildOf(AGroomActor::StaticClass())
			// 静态网格演员也当作角色：AOV 用的 Plane / 替代物件常是 StaticMeshActor，
			// 这类可生成物件同样需要进「角色可见性」列表。
			|| Class->IsChildOf(AStaticMeshActor::StaticClass()))
		{
			return true;
		}

		// 工程里自定义的毛发演员/蓝图，按类名兜底。
		return Class->GetName().Contains(TEXT("Groom"), ESearchCase::IgnoreCase);
	}

	/** 组件兜底：Blueprint 派生的角色不一定直接继承上面三类演员。 */
	bool HasCharacterComponents(const AActor* Actor)
	{
		if (!Actor)
		{
			return false;
		}

		TInlineComponentArray<UPrimitiveComponent*> Components;
		const_cast<AActor*>(Actor)->GetComponents(Components);
		for (const UPrimitiveComponent* Component : Components)
		{
			if (Component && (Component->IsA<USkeletalMeshComponent>() || Component->IsA<UGroomComponent>() || Component->IsA<UGeometryCacheComponent>()))
			{
				return true;
			}
		}
		return false;
	}

	/**
	 * 该轨道是否已「停用并禁用评估」：
	 * 轨道级停用（整条轨道）或所有段所在行都被停用时，这条轨道不参与求值。
	 * 注：UE 5.6 起 IsEvalDisabled/IsRowEvalDisabled 增加了 bInCheckLocal 参数，5.5 及更早没有。
	 */
	bool IsTrackDeactivated(const UMovieSceneTrack* Track)
	{
		if (!Track)
		{
			return true;
		}

#if !UE_VERSION_OLDER_THAN(5, 6, 0)
		if (Track->IsEvalDisabled(/*bInCheckLocal=*/true))
#else
		if (Track->IsEvalDisabled())
#endif
		{
			return true;
		}

		for (const UMovieSceneSection* Section : Track->GetAllSections())
		{
			if (!Section)
			{
				continue;
			}
#if !UE_VERSION_OLDER_THAN(5, 6, 0)
			const bool bRowEvalDisabled = Track->IsRowEvalDisabled(Section->GetRowIndex(), /*bInCheckLocal=*/true);
#else
			const bool bRowEvalDisabled = Track->IsRowEvalDisabled(Section->GetRowIndex());
#endif
			if (!bRowEvalDisabled)
			{
				return false;
			}
		}
		return true;
	}

	/**
	 * 绑定是否整体处于「停用并禁用评估」状态：至少有一条实际求值的轨道，且每条都被停用。
	 * Spawn 轨道不算：它只控制生成时机，停用它不影响角色本身是否参与求值。
	 * 与 Sequencer 里 Deactivate 列的行为一致（停在绑定行会同时停用它的所有轨道）。
	 */
	bool IsBindingDeactivated(const FMovieSceneBinding& Binding)
	{
		bool bHasTrack = false;
		for (const UMovieSceneTrack* Track : Binding.GetTracks())
		{
			if (!Track || Track->IsA<UMovieSceneSpawnTrack>())
			{
				continue;
			}
			bHasTrack = true;
			if (!IsTrackDeactivated(Track))
			{
				return false;
			}
		}
		return bHasTrack;
	}

	/**
	 * 绑定显示名回退链：演员 Label > 模板演员 Label > possessable 名 > spawnable 名 > 绑点名。
	 * 生成类绑定在调用处直接取 Possessable 名（不经过这里）；这里用于普通 possessable
	 * 与没有 Possessable 的旧式 Spawnable。
	 * 不能用 Binding.GetName() 优先：多个绑定可以共用同一个绑点名
	 * （例如 Shadow 与 gspv_lingfeiyu1 的 BindingName 都是 "gspv_lingfeiyu1"），
	 * 按绑点名去重会把两个角色合并成一条。
	 */
	FString ResolveBindingDisplayName(const AActor* BoundActor, const AActor* TemplateActor, const FMovieScenePossessable* Possessable, const FMovieSceneSpawnable* Spawnable, const FString& BindingName)
	{
		if (BoundActor)
		{
			const FString Label = BoundActor->GetActorLabel();
			if (!Label.IsEmpty())
			{
				return Label;
			}
		}
		if (TemplateActor)
		{
			const FString Label = TemplateActor->GetActorLabel();
			if (!Label.IsEmpty())
			{
				return Label;
			}
		}
		if (Possessable && !Possessable->GetName().IsEmpty())
		{
			return Possessable->GetName();
		}
		if (Spawnable && !Spawnable->GetName().IsEmpty())
		{
			return Spawnable->GetName();
		}
		return BindingName;
	}

	/**
	 * 是否「生成类绑定」：旧式 Spawnable，或绑定了 UMovieSceneSpawnableBindingBase 派生的自定义绑定
	 * （如 UE5.6 的 MovieSceneSpawnableActorBinding：「转为可生成」后 FindSpawnable 返回空，靠自定义绑定生成演员）。
	 */
	bool IsSpawnBinding(UMovieSceneSequence* Sequence, const FGuid& BindingGuid, const FMovieSceneSpawnable* Spawnable)
	{
		if (Spawnable)
		{
			return true;
		}
		if (const FMovieSceneBindingReferences* BindingReferences = Sequence ? Sequence->GetBindingReferences() : nullptr)
		{
			for (const FMovieSceneBindingReference& Reference : BindingReferences->GetReferences(BindingGuid))
			{
				if (Reference.CustomBinding && Reference.CustomBinding->IsA<UMovieSceneSpawnableBindingBase>())
				{
					return true;
				}
			}
		}
		return false;
	}
}

void SCGMainWindow::ScanActors(ULevelSequence* Sequence, UWorld* ContextWorld, FCGSmallQueue& Queue, ECGQueueTemplate Template)
{
	FCGActorScanContext Context;
	Context.Sequence = Sequence;
	Context.ContextWorld = ContextWorld ? ContextWorld : (GEditor ? GEditor->GetEditorWorldContext().World() : nullptr);

	CollectBoundActors(Context);
	SyncActorStates(Queue, Template, Context.Actors);

	FString Detail;
	if (Context.SkippedCameras > 0 || Context.SkippedDeactivated > 0 || Context.UnresolvedBindingNames.Num() > 0)
	{
		Detail = FString::Printf(TEXT("（跳过摄像机 %d 个"), Context.SkippedCameras);
		if (Context.SkippedDeactivated > 0)
		{
			Detail += FString::Printf(TEXT("；停用并禁用评估 %d 个"), Context.SkippedDeactivated);
		}
		if (Context.UnresolvedBindingNames.Num() > 0)
		{
			Detail += FString::Printf(TEXT("；角色但取不到名字 %d 个：%s"),
				Context.UnresolvedBindingNames.Num(),
				*FString::Join(Context.UnresolvedBindingNames, TEXT(", ")));
		}
		Detail += TEXT("）");
	}

	UE_LOG(LogCGRenderManager, Display,
		TEXT("[CGRenderManager] 定序器扫描：绑定 %d 个，角色 %d 个%s"),
		Context.BindingCount, Context.Actors.Num(), *Detail);
}

void SCGMainWindow::CollectBoundActors(FCGActorScanContext& Context)
{
	if (!Context.Sequence)
	{
		return;
	}

	TSet<const UMovieSceneSequence*> VisitedSequences;

	// 主序列 + 子序列一起扫：镜头常嵌套在子序列里。
	TFunction<void(UMovieSceneSequence*, int32)> CollectFromSequence;
	CollectFromSequence = [&Context, &VisitedSequences, &CollectFromSequence](UMovieSceneSequence* Sequence, int32 Depth)
	{
		if (!Sequence || Depth > 8 || VisitedSequences.Contains(Sequence))
		{
			return;
		}
		VisitedSequences.Add(Sequence);

		UMovieScene* MovieScene = Sequence->GetMovieScene();
		if (!MovieScene)
		{
			return;
		}

		const UE::UniversalObjectLocator::FResolveParams ResolveParams(Context.ContextWorld);

		for (const FMovieSceneBinding& Binding : MovieScene->GetBindings())
		{
			const FGuid BindingGuid = Binding.GetObjectGuid();
			FMovieScenePossessable* Possessable = MovieScene->FindPossessable(BindingGuid);
			FMovieSceneSpawnable* Spawnable = MovieScene->FindSpawnable(BindingGuid);
			const bool bSpawnBinding = IsSpawnBinding(Sequence, BindingGuid, Spawnable);
			++Context.BindingCount;

			// 1) 绑定当前指向的演员（locator 能解析时最准）。
			AActor* BoundActor = nullptr;
			{
				TArray<UObject*, TInlineAllocator<1>> BoundObjects;
				Sequence->LocateBoundObjects(BindingGuid, ResolveParams, nullptr, BoundObjects);

				for (UObject* BoundObject : BoundObjects)
				{
					AActor* Candidate = Cast<AActor>(BoundObject);
					if (!Candidate)
					{
						if (UActorComponent* Component = Cast<UActorComponent>(BoundObject))
						{
							Candidate = Component->GetOwner();
						}
					}

					if (Candidate && !Candidate->IsA<ACameraActor>())
					{
						BoundActor = Candidate;
						break;
					}
				}
			}

			// 2) 「转为可生成」的绑定：模板演员就是角色原型，类型和 Label 都在它上面。
			AActor* TemplateActor = Spawnable ? Cast<AActor>(Spawnable->GetObjectTemplate()) : nullptr;

			// 3) 类信息：possessable 记录的类型最可靠，其次模板演员。
			const UClass* Class = Possessable ? Possessable->GetPossessedObjectClass() : nullptr;
			if (!Class && TemplateActor)
			{
				Class = TemplateActor->GetClass();
			}
			if (!Class && BoundActor)
			{
				Class = BoundActor->GetClass();
			}

			// 4) 摄像机直接跳过：不进列表，也不计入未识别项。
			if (IsCameraClass(Class) || (BoundActor && BoundActor->IsA<ACameraActor>()))
			{
				++Context.SkippedCameras;
				continue;
			}

			// 5) 角色判定：类型（SkeletalMeshActor / GeometryCacheActor / GroomActor）+ 组件兜底。
			const bool bIsCharacter = IsCharacterClass(Class)
				|| IsCharacterClass(BoundActor ? BoundActor->GetClass() : nullptr)
				|| IsCharacterClass(TemplateActor ? TemplateActor->GetClass() : nullptr)
				|| HasCharacterComponents(BoundActor)
				|| HasCharacterComponents(TemplateActor);

			if (!bIsCharacter)
			{
				continue;
			}

			// 5.5) 停用并禁用评估的绑定直接跳过：它不参与求值，也不该进角色可见性列表。
			if (IsBindingDeactivated(Binding))
			{
				++Context.SkippedDeactivated;
				continue;
			}

			// 6) 按真实身份取名字（而不是绑点名），并按其去重。
			//    生成类绑定：运行时演员 Label / 对象名都来自 Possessable 名，显示名直接取 Possessable 名
			//    （模板演员 Label 可能与 Possessable 名不同）。旧式 Spawnable 没有 Possessable 时走原回退链。
			//    普通 possessable（绑定关卡里已放置的演员）：仍取 BoundActor 的 Label，保留实际演员身份。
			const FString DisplayName = (bSpawnBinding && Possessable && !Possessable->GetName().IsEmpty())
				? Possessable->GetName()
				: ResolveBindingDisplayName(BoundActor, TemplateActor, Possessable, Spawnable, Binding.GetName());

			if (DisplayName.IsEmpty())
			{
				Context.UnresolvedBindingNames.AddUnique(FString::Printf(TEXT("%s[%s]"),
					*Binding.GetName(),
					Class ? *Class->GetName() : TEXT("?")));
				continue;
			}

			const bool bAlreadyAdded = Context.Actors.ContainsByPredicate([&DisplayName](const FCGActorState& Existing)
			{
				return Existing.ActorName == DisplayName;
			});

			if (bAlreadyAdded)
			{
				continue;
			}

			FCGActorState State;
			State.ActorName = DisplayName;
			State.Visibility = ECGActorVisibility::Visible;
			Context.Actors.Add(State);
		}

		for (UMovieSceneSection* Section : MovieScene->GetAllSections())
		{
			if (UMovieSceneSubSection* SubSection = Cast<UMovieSceneSubSection>(Section))
			{
				CollectFromSequence(SubSection->GetSequence(), Depth + 1);
			}
		}
	};

	CollectFromSequence(Context.Sequence, 0);
}

void SCGMainWindow::SyncActorStates(FCGSmallQueue& Queue, ECGQueueTemplate Template, const TArray<FCGActorState>& ScannedActors)
{
	const bool bAOV = IsAOVTemplate(Template);
	const bool bID = IsIDTemplate(Template);

	// 同步：按本次扫描重建，保留已存在项的可见性，移除已删除的角色。
	TArray<FCGActorState>& TargetActors = bAOV ? Queue.AOVActors : (bID ? Queue.IDActors : Queue.Actors);
	TArray<FCGActorState> RebuiltActors;
	for (const FCGActorState& Scanned : ScannedActors)
	{
		const FCGActorState* Existing = TargetActors.FindByPredicate([&Scanned](const FCGActorState& A)
		{
			return A.ActorName == Scanned.ActorName;
		});
		RebuiltActors.Add(Existing ? *Existing : Scanned);
	}

	// 角色名按 A-Z 排序（大小写不敏感）：扫描顺序取决于绑定顺序，排序后列表稳定、便于查找。
	RebuiltActors.Sort([](const FCGActorState& A, const FCGActorState& B)
	{
		return A.ActorName.Compare(B.ActorName, ESearchCase::IgnoreCase) < 0;
	});

	TargetActors = RebuiltActors;
}

FReply SCGMainWindow::OnScanLightingClicked()
{
	// 用户点「扫描关卡/定序器」：扫到的灯光层自动补进名字归类规则。
	return ScanLightingQueue(true);
}

FReply SCGMainWindow::ScanLightingQueue(bool bAutoCreateNameRules)
{
	FCGSmallQueue* Queue = GetSelectedQueue();
	if (!Queue)
	{
		return FReply::Handled();
	}

	const ECGQueueTemplate Template = Queue->Template;

	// 未指定关卡（地图）与定序器时，不扫描任何数据。
	if (Queue->Level.IsNull() && Queue->Sequence.IsNull())
	{
		return FReply::Handled();
	}

	// 关卡（地图）：只负责子关卡与 _Light 文件夹。
	UWorld* SceneWorld = Queue->Level.IsNull() ? nullptr : Queue->Level.LoadSynchronous();

	// 定序器：只负责绑定 Actor。
	ULevelSequence* Sequence = Queue->Sequence.IsNull() ? nullptr : Queue->Sequence.LoadSynchronous();

	if (!SceneWorld && !Sequence)
	{
		return FReply::Handled();
	}

	bool bChanged = false;
	if (SceneWorld)
	{
		ScanSublevelsAndFolders(SceneWorld, *Queue, Template, bAutoCreateNameRules);
		bChanged = true;
	}
	if (Sequence)
	{
		ScanActors(Sequence, SceneWorld, *Queue, Template);
		bChanged = true;
	}

	if (bChanged)
	{
		// 扫描回执：只放界面内存（不是 UPROPERTY，不写盘），在「正在编辑」上下文条右侧显示本次扫到的数量；
		// 换模板时段会清掉旧回执，再次扫描会重新写入。
		const FCGLightingDetailView View = ResolveLightingDetailView(*Queue);
		int32 LightLayerCount = 0;
		if (View.Folders)
		{
			for (const FCGLightFolderState& Folder : *View.Folders)
			{
				if (Folder.ActorCount != 0)
				{
					++LightLayerCount;
				}
			}
		}
		Queue->bScanReceiptValid = true;
		Queue->ScanReceiptSublevels = View.Sublevels ? View.Sublevels->Num() : 0;
		Queue->ScanReceiptLightLayers = LightLayerCount;
		Queue->ScanReceiptActors = View.Actors ? View.Actors->Num() : 0;
		SaveLighting();
		RebuildLightingDetail();
	}

	return FReply::Handled();
}


FCGSmallQueue* SCGMainWindow::GetSelectedQueue()
{
	if (!Shots.IsValidIndex(LightingShotIndex) || !Shots[LightingShotIndex].IsValid())
	{
		return nullptr;
	}

	TArray<FCGSmallQueue>* Queues = LightingQueues.Find(Shots[LightingShotIndex]->ShotNumber);
	if (!Queues || !Queues->IsValidIndex(LightingQueueIndex))
	{
		return nullptr;
	}

	return &(*Queues)[LightingQueueIndex];
}

void SCGMainWindow::ApplyQueueNamePreset(const FString& ShotNumber, int32 QueueIndex, const FString& Name)
{
	TArray<FCGSmallQueue>* Queues = LightingQueues.Find(ShotNumber);
	if (!Queues || !Queues->IsValidIndex(QueueIndex))
	{
		return;
	}

	(*Queues)[QueueIndex].QueueName = Name;
	SaveLighting();
	RebuildLightingQueueList();
}

void SCGMainWindow::SyncSceneEmissiveFromQueue()
{
	if (!SceneEmissiveObject || !SceneEmissiveDetailsView.IsValid())
	{
		return;
	}

	FCGSmallQueue* Queue = GetSelectedQueue();
	if (!Queue)
	{
		SceneEmissiveDetailsView->SetVisibility(EVisibility::Collapsed);
		return;
	}

	SceneEmissiveDetailsView->SetVisibility(EVisibility::Visible);
	SceneEmissiveObject->Level = Queue->Level;
	SceneEmissiveObject->Sequence = Queue->Sequence;
	SceneEmissiveObject->MaterialCollection = Queue->MaterialCollection;
	SceneEmissiveObject->bHideLightLayerEmissive = Queue->bHideLightLayerEmissive;
	SceneEmissiveObject->bAccumulatorIncludesAlpha = Queue->bAccumulatorIncludesAlpha;
	SceneEmissiveObject->AOVIdType = Queue->AOVIdType;
	SceneEmissiveObject->IDIdType = Queue->IDIdType;
	// AOV / ID 模板：面板把「其他设置」换成「其他设置 （Aov）」/「其他设置 （ID）」。
	SceneEmissiveObject->bAOVMode = IsAOVTemplate(Queue->Template);
	SceneEmissiveObject->bIDMode = IsIDTemplate(Queue->Template);
	SceneEmissiveDetailsView->ForceRefresh();
}

namespace
{
	/** 两套灯光文件夹开关是否完全一致（层顺序、勾选、参数名、Color 子文件夹勾选）。 */
	bool AreLightFolderStatesEquivalent(const TArray<FCGLightFolderState>& A, const TArray<FCGLightFolderState>& B)
	{
		if (A.Num() != B.Num())
		{
			return false;
		}
		for (int32 Index = 0; Index < A.Num(); ++Index)
		{
			const FCGLightFolderState& FolderA = A[Index];
			const FCGLightFolderState& FolderB = B[Index];
			if (FolderA.FolderName != FolderB.FolderName
				|| FolderA.bEnabled != FolderB.bEnabled
				|| FolderA.ActorCount != FolderB.ActorCount
				|| FolderA.Kind != FolderB.Kind
				|| FolderA.ParentFolder != FolderB.ParentFolder
				|| FolderA.ParameterName != FolderB.ParameterName
				|| FolderA.Children.Num() != FolderB.Children.Num())
			{
				return false;
			}
			for (int32 ChildIndex = 0; ChildIndex < FolderA.Children.Num(); ++ChildIndex)
			{
				const FCGLightSubfolderState& ChildA = FolderA.Children[ChildIndex];
				const FCGLightSubfolderState& ChildB = FolderB.Children[ChildIndex];
				if (ChildA.FolderName != ChildB.FolderName || ChildA.bEnabled != ChildB.bEnabled || ChildA.ActorCount != ChildB.ActorCount)
				{
					return false;
				}
			}
		}
		return true;
	}
}

/** 重扫当前小队列的自发光通道，并按通道表补齐通道固定层。返回是否有变化（通道表或层列表）。 */
bool SCGMainWindow::RefreshEmissiveChannels(FCGSmallQueue& Queue)
{
	// AOV / ID 渲染不判定自发光，不扫描材质参数集，也不建立通道层。
	if (IsSeparateDataTemplate(Queue.Template))
	{
		return false;
	}

	const TArray<FString> ScannedChannels = ScanEmissiveChannels(Queue.MaterialCollection);
	bool bChanged = (ScannedChannels != Queue.EmissiveChannels);
	if (bChanged)
	{
		Queue.EmissiveChannels = ScannedChannels;
		const UMaterialParameterCollection* CollectionAsset = Queue.MaterialCollection.LoadSynchronous();
		UE_LOG(LogCGRenderManager, Display,
			TEXT("[CGRenderManager] 自发光通道：材质参数集 %s 扫到 %d 个（%s）。"),
			*GetNameSafe(CollectionAsset), ScannedChannels.Num(), *FString::Join(ScannedChannels, TEXT(", ")));
	}

	TArray<FCGLightFolderState> Before = Queue.LightFolders;
	EnsureSpecialLightFolders(Queue.LightFolders, Queue.EmissiveChannels);
	if (!AreLightFolderStatesEquivalent(Before, Queue.LightFolders))
	{
		bChanged = true;
	}
	return bChanged;
}

void SCGMainWindow::OnSceneEmissiveChanged(const FPropertyChangedEvent&)
{
	FCGSmallQueue* Queue = GetSelectedQueue();
	if (Queue && SceneEmissiveObject)
	{
		const TSoftObjectPtr<UMaterialParameterCollection> PreviousCollection = Queue->MaterialCollection;
		Queue->Level = SceneEmissiveObject->Level;
		Queue->Sequence = SceneEmissiveObject->Sequence;
		Queue->MaterialCollection = SceneEmissiveObject->MaterialCollection;
		Queue->bHideLightLayerEmissive = SceneEmissiveObject->bHideLightLayerEmissive;
		Queue->bAccumulatorIncludesAlpha = SceneEmissiveObject->bAccumulatorIncludesAlpha;
		if (SceneEmissiveObject->bAOVMode)
		{
			Queue->AOVIdType = SceneEmissiveObject->AOVIdType;
		}
		if (SceneEmissiveObject->bIDMode)
		{
			Queue->IDIdType = SceneEmissiveObject->IDIdType;
		}
		const bool bCollectionChanged = (Queue->MaterialCollection != PreviousCollection);
		if (bCollectionChanged)
		{
			// 换了材质参数集：按新参数集重扫自发光通道。下一步由延迟回调重建面板（不能在本回调里重建详情视图）。
			RefreshEmissiveChannels(*Queue);
		}
		SaveLighting();
		if (bCollectionChanged)
		{
			const TWeakPtr<SWidget> WeakSelf = SharedThis(this);
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakSelf](float)
			{
				if (const TSharedPtr<SWidget> StrongThis = WeakSelf.Pin())
				{
					StaticCastSharedPtr<SCGMainWindow>(StrongThis)->RebuildLightingDetail();
				}
				return false;
			}));
		}
	}
}

SCGMainWindow::FCGLightingDetailView SCGMainWindow::ResolveLightingDetailView(FCGSmallQueue& Queue)
{
	FCGLightingDetailView View;
	View.bAOV = IsAOVTemplate(Queue.Template);
	View.bID = IsIDTemplate(Queue.Template);
	View.Actors = View.bAOV ? &Queue.AOVActors : (View.bID ? &Queue.IDActors : &Queue.Actors);
	View.Sublevels = View.bAOV ? &Queue.AOVSublevels : (View.bID ? &Queue.IDSublevels : &Queue.Sublevels);
	View.Folders = View.bAOV ? &Queue.AOVLightFolders : (View.bID ? &Queue.IDLightFolders : &Queue.LightFolders);

	// 固定层在构建界面前补齐，保证 Color / EmissiveAll / 自发光通道层始终存在。
	if (View.bAOV)
	{
		EnsureAOVLightFolders(*View.Folders);
	}
	else if (View.bID)
	{
		EnsureIDLightFolders(*View.Folders);
	}
	else
	{
		EnsureSpecialLightFolders(*View.Folders, Queue.EmissiveChannels);
	}

	return View;
}

TSharedRef<SWidget> SCGMainWindow::MakeLightingArea(const FText& Title, TSharedRef<SWidget> Body, const FString& StateKey)
{
	return SNew(SExpandableArea)
		.InitiallyCollapsed(!CGUIState::IsLightingAreaExpanded(StateKey))
		.OnAreaExpansionChanged_Lambda([StateKey](bool bExpanded) { CGUIState::SetLightingAreaExpanded(StateKey, bExpanded); })
		.AreaTitle(Title)
		.AreaTitleFont(MakeCJKFont(11, FName(TEXT("Bold"))))
		.HeaderPadding(FMargin(8.0f, 4.0f))
		.Padding(FMargin(4.0f))
		.BorderImage(FCGUIStyle::Get().GetBrush("CG.GroupBorder"))
		.BodyContent()
		[ Body ];
}

TSharedRef<SWidget> SCGMainWindow::MakeLightingExpandable(TSharedRef<SWidget> HeaderContent, TSharedRef<SWidget> Body, const FString& StateKey, bool bDefaultExpanded)
{
	// Dark Studio 风格的折叠分区：深色圆角卡片 + 自绘标题行（可带计数徽标 / 行内按钮），
	// 只借用引擎的展开箭头与折叠动画，展开状态仍按分区 key 保存在 CGUIState。
	return SNew(SExpandableArea)
		.Style(&FAppStyle::Get().GetWidgetStyle<FExpandableAreaStyle>(FName(TEXT("ExpandableArea"))))
		.InitiallyCollapsed(!CGUIState::IsLightingAreaExpanded(StateKey, bDefaultExpanded))
		.OnAreaExpansionChanged_Lambda([StateKey](bool bExpanded) { CGUIState::SetLightingAreaExpanded(StateKey, bExpanded); })
		.AreaTitleFont(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
		.HeaderPadding(FMargin(8.0f, 5.0f))
		.Padding(FMargin(8.0f, 2.0f, 8.0f, 8.0f))
		.BorderImage(FCGUIStyle::Get().GetBrush("CG.SubCard"))
		.HeaderContent()
		[ HeaderContent ]
		.BodyContent()
		[ Body ];
}

namespace
{
	/** 详情区各分区的标题：与页面卡片的 SectionHeader 同一字体与主文字色。 */
	TSharedRef<STextBlock> MakeLightingSectionTitle(const FText& Title)
	{
		return SNew(STextBlock)
			.Text(Title)
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
			.ColorAndOpacity(FCGUIStyle::ColorTextPrimary());
	}

	/** 计数 / 标签胶囊（动态文本）。 */
	TSharedRef<SWidget> MakeLightingCountBadge(TAttribute<FText> Text)
	{
		return SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Pill.Neutral"))
			.Padding(FMargin(8.0f, 1.0f))
			[
				SNew(STextBlock)
				.Text(MoveTemp(Text))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
				.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
			];
	}

	/** 无底框的小号文字按钮（「清除」「删除」这类行内次要操作）：hover 时才出现淡淡的底色。 */
	TSharedRef<SWidget> MakeLightingQuietButton(const FText& Label, const FText& Tip, const FLinearColor& TextColor, FOnClicked OnClicked)
	{
		return SNew(SButton)
			.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Quiet"))))
			.ContentPadding(FMargin(8.0f, 4.0f))
			.ToolTipText(Tip)
			.OnClicked(OnClicked)
			[
				SNew(STextBlock)
				.Text(Label)
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
				.ColorAndOpacity(TextColor)
			];
	}

	/** 圆形「?」提示徽标：把原来占正文行的说明收进悬停提示，鼠标悬停时显示原说明文字。 */
	TSharedRef<SWidget> MakeLightingHelpIcon(const FText& Tip)
	{
		return SNew(SBox)
			.WidthOverride(18.0f)
			.HeightOverride(18.0f)
			.ToolTipText(Tip)
			[
				SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.HelpBadge"))
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				.Padding(FMargin(0.0f))
				[
					SNew(STextBlock)
					.Text(LOCTEXT("LightingHelpBadge", "?"))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
					.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
				]
			];
	}

	/** 行首字段标签：固定 92px 宽，让「搜索 / 批量」后面的控件左边缘对齐。 */
	TSharedRef<SWidget> MakeLightingFieldLabel(const FText& Label)
	{
		return SNew(SBox)
			.WidthOverride(92.0f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(Label)
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
				.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
			];
	}

	/** 嵌套子卡（名字归类）的折叠区：比一级分区小一档（更小内边距、Body 字号标题、内嵌深色底）。 */
	TSharedRef<SWidget> MakeLightingNestedExpandable(TSharedRef<SWidget> HeaderContent, TSharedRef<SWidget> Body, const FString& StateKey, bool bDefaultExpanded)
	{
		return SNew(SExpandableArea)
			.Style(&FAppStyle::Get().GetWidgetStyle<FExpandableAreaStyle>(FName(TEXT("ExpandableArea"))))
			.InitiallyCollapsed(!CGUIState::IsLightingAreaExpanded(StateKey, bDefaultExpanded))
			.OnAreaExpansionChanged_Lambda([StateKey](bool bExpanded) { CGUIState::SetLightingAreaExpanded(StateKey, bExpanded); })
			.AreaTitleFont(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.HeaderPadding(FMargin(5.0f, 2.0f))
			.Padding(FMargin(6.0f, 0.0f, 6.0f, 4.0f))
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.SubCard.Inset"))
			.HeaderContent()
			[ HeaderContent ]
			.BodyContent()
			[ Body ];
	}

	/** 角色可见性数据行使用的四态列宽：可见 / 仅阴影 / 完全隐藏 / 坚持。 */
	const float ActorStateColumnWidths[4] = { 58.0f, 68.0f, 78.0f, 54.0f };
}

TSharedRef<SWidget> SCGMainWindow::MakeLightingToggleRow(const FString& Label, bool* Value)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2.0f, 2.0f)
		[
			SNew(SCheckBox)
			.Style(&FCGUIStyle::Get().GetWidgetStyle<FCheckBoxStyle>(FName(TEXT("CG.CheckBox"))))
			.IsChecked_Lambda([Value]() { return *Value ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this, Value](ECheckBoxState State) { *Value = (State == ECheckBoxState::Checked); SaveLighting(); })
			.Padding(FMargin(2.0f, 2.0f, 6.0f, 2.0f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
				.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
			]
		];
}

namespace
{
	/** 角色名是否命中搜索词（大小写不敏感的子串匹配；空搜索词视为全部命中）。 */
	bool ActorMatchesSearch(const FCGActorState& Actor, const FString& SearchText)
	{
		return SearchText.IsEmpty() || Actor.ActorName.Contains(SearchText, ESearchCase::IgnoreCase);
	}

	/** 各可见性状态选中时使用的实色按钮样式（与单个角色的四态按钮、批量按钮保持一致）。 */
	FName GetActorStateButtonStyleName(ECGActorVisibility Visibility)
	{
		switch (Visibility)
		{
		case ECGActorVisibility::Visible:
			return FName(TEXT("CG.Button.State.Visible"));
		case ECGActorVisibility::ShadowOnly:
			return FName(TEXT("CG.Button.State.ShadowOnly"));
		case ECGActorVisibility::Hidden:
			return FName(TEXT("CG.Button.State.Hidden"));
		case ECGActorVisibility::Holdout:
			return FName(TEXT("CG.Button.State.Holdout"));
		default:
			return FName(TEXT("CG.Button.Secondary"));
		}
	}

	/** 这批角色是否全部处于同一状态；为空或状态混合时返回 false。 */
	bool ComputeSharedActorState(const TArray<FCGActorState>& Actors, const TArray<int32>& Indices, ECGActorVisibility& OutState)
	{
		if (Indices.Num() == 0 || !Actors.IsValidIndex(Indices[0]))
		{
			return false;
		}

		OutState = Actors[Indices[0]].Visibility;
		for (const int32 Index : Indices)
		{
			if (!Actors.IsValidIndex(Index) || Actors[Index].Visibility != OutState)
			{
				return false;
			}
		}
		return true;
	}
}

TSharedRef<SWidget> SCGMainWindow::MakeLightingActorArea(const FCGLightingDetailView& View)
{
	LightingActorRowsActors = View.Actors;
	// 兼容旧数据：显示前按名称 A-Z 排序，避免升级后旧列表还是扫描顺序。
	if (LightingActorRowsActors)
	{
		LightingActorRowsActors->Sort([](const FCGActorState& A, const FCGActorState& B)
		{
			return A.ActorName.Compare(B.ActorName, ESearchCase::IgnoreCase) < 0;
		});
	}

	TSharedRef<SVerticalBox> ActorAreaBody = SNew(SVerticalBox);

	// 搜索框：放在分区标题下面、批量按钮上面，只过滤本面板的角色列表。
	ActorAreaBody->AddSlot().AutoHeight().Padding(2.0f, 4.0f, 2.0f, 6.0f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2.0f, 0.0f, 0.0f, 0.0f)
		[ MakeLightingFieldLabel(LOCTEXT("ActorSearchLabel", "搜索")) ]
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
		[
			SAssignNew(LightingActorSearchBox, SEditableTextBox)
			.Style(&FCGUIStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(FName(TEXT("CG.Input.Text"))))
			.Text(FText::FromString(LightingActorSearch))
			.HintText(LOCTEXT("ActorSearchHint", "按角色名筛选，留空显示全部"))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.OnTextChanged_Lambda([this](const FText& NewText)
			{
				LightingActorSearch = NewText.ToString();
				RebuildLightingActorRows();
			})
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.0f, 0.0f, 0.0f, 0.0f)
		[
			SNew(SButton)
			.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Secondary"))))
			.ContentPadding(FMargin(10.0f, 4.0f))
			.Visibility_Lambda([this]() { return LightingActorSearch.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
			.ToolTipText(LOCTEXT("ActorSearchClearTip", "清空搜索框内容，恢复显示全部角色。"))
			.OnClicked_Lambda([this]()
			{
				LightingActorSearch.Reset();
				if (LightingActorSearchBox.IsValid())
				{
					LightingActorSearchBox->SetText(FText::GetEmpty());
				}
				RebuildLightingActorRows();
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(LOCTEXT("ActorSearchClear", "清除"))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
				.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
			]
		]
	];

	// 批量按钮 + 角色行：放独立容器，搜索或状态变化时只重建这里。
	ActorAreaBody->AddSlot().AutoHeight()
	[
		SAssignNew(LightingActorRowsBox, SVerticalBox)
	];

	RebuildLightingActorRows();

	const FText ActorAreaTitle = View.bAOV
		? LOCTEXT("ActorAreaAOV", "角色可见性（AOV）")
		: (View.bID ? LOCTEXT("ActorAreaID", "角色可见性（ID）") : LOCTEXT("ActorArea", "角色可见性"));
	const FString ActorAreaKey = View.bAOV ? TEXT("Lighting.ActorAOV") : (View.bID ? TEXT("Lighting.ActorID") : TEXT("Lighting.Actor"));

	// 标题行：分区名 + 「显示 N / 共 M」计数徽标（随搜索实时变化）。
	TArray<FCGActorState>* ActorsPtr = View.Actors;
	TSharedRef<SWidget> ActorAreaHeader = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[ MakeLightingSectionTitle(ActorAreaTitle) ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
		[
			MakeLightingCountBadge(TAttribute<FText>::Create(TAttribute<FText>::FGetter::CreateLambda([this, ActorsPtr]()
			{
				int32 VisibleCount = 0;
				if (ActorsPtr)
				{
					for (const FCGActorState& Actor : *ActorsPtr)
					{
						if (ActorMatchesSearch(Actor, LightingActorSearch))
						{
							++VisibleCount;
						}
					}
				}
				return FText::FromString(FString::Printf(TEXT("显示 %d / 共 %d"), VisibleCount, ActorsPtr ? ActorsPtr->Num() : 0));
			})))
		];
	// 角色列表通常最长：默认折叠（已经手动展开过的，仍按 CGUIState 记忆的展开状态显示）。
	return MakeLightingExpandable(ActorAreaHeader, ActorAreaBody, ActorAreaKey, false);
}

void SCGMainWindow::RebuildLightingActorRows()
{
	if (!LightingActorRowsBox.IsValid() || !LightingActorRowsActors)
	{
		return;
	}

	TArray<FCGActorState>& Actors = *LightingActorRowsActors;
	TArray<int32> VisibleIndices;
	for (int32 Index = 0; Index < Actors.Num(); ++Index)
	{
		if (ActorMatchesSearch(Actors[Index], LightingActorSearch))
		{
			VisibleIndices.Add(Index);
		}
	}

	// 批量按钮：可见角色是否都处于同一状态；是则对应按钮高亮。
	ECGActorVisibility SharedState = ECGActorVisibility::Visible;
	const bool bAllSameState = ComputeSharedActorState(Actors, VisibleIndices, SharedState);

	LightingActorRowsBox->ClearChildren();

	// 四个状态按钮共用同一套构造：高亮与点击逻辑只写一次。
	auto MakeBulkButton = [this, &VisibleIndices, bAllSameState, SharedState](const FText& Label, const FText& Tip, ECGActorVisibility State)
	{
		const bool bActive = bAllSameState && SharedState == State;
		return SNew(SButton)
			.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(bActive ? GetActorStateButtonStyleName(State) : FName(TEXT("CG.Button.Secondary"))))
			.ContentPadding(FMargin(10.0f, 4.0f))
			.ToolTipText(Tip)
			.OnClicked_Lambda([this, VisibleIndices, State]()
			{
				ApplyBulkActorVisibility(VisibleIndices, State);
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(Label)
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
				.ColorAndOpacity(bActive ? FCGUIStyle::ColorTextPrimary() : FCGUIStyle::ColorTextSecondary())
			];
	};

	LightingActorRowsBox->AddSlot().AutoHeight().Padding(2.0f, 2.0f, 2.0f, 4.0f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[ MakeLightingFieldLabel(LOCTEXT("ActorBulkLabel", "批量")) ]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
		[ MakeBulkButton(LOCTEXT("AllVisible", "全部可见"), LOCTEXT("AllVisibleTip", "把当前列表（含搜索结果）里的角色全部设为可见；若已全部为可见则按钮高亮。"), ECGActorVisibility::Visible) ]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
		[ MakeBulkButton(LOCTEXT("AllShadow", "全部仅阴影"), LOCTEXT("AllShadowTip", "把当前列表（含搜索结果）里的角色全部设为仅阴影；若已全部为仅阴影则按钮高亮。"), ECGActorVisibility::ShadowOnly) ]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
		[ MakeBulkButton(LOCTEXT("AllHidden", "全部隐藏"), LOCTEXT("AllHiddenTip", "把当前列表（含搜索结果）里的角色全部设为完全隐藏；若已全部为完全隐藏则按钮高亮。"), ECGActorVisibility::Hidden) ]
		+ SHorizontalBox::Slot().AutoWidth()
		[ MakeBulkButton(LOCTEXT("AllHoldout", "全部坚持"), LOCTEXT("AllHoldoutTip", "把当前列表（含搜索结果）里的角色全部设为坚持（Holdout）；若已全部为坚持则按钮高亮。"), ECGActorVisibility::Holdout) ]
	];

	// 搜索无匹配：不留一片空白，直接说明搜了什么，并给一个「清除搜索」入口。
	if (VisibleIndices.Num() == 0 && !LightingActorSearch.IsEmpty())
	{
		const FString SearchText = LightingActorSearch;
		LightingActorRowsBox->AddSlot().AutoHeight().Padding(2.0f, 2.0f)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.ActorRow"))
			.Padding(FMargin(10.0f, 5.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("没有匹配「%s」的角色"), *SearchText)))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
					.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SButton)
					.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Quiet"))))
					.ContentPadding(FMargin(8.0f, 2.0f))
					.ToolTipText(LOCTEXT("ActorSearchNoMatchClearTip", "清空搜索框内容，恢复显示全部角色。"))
					.OnClicked_Lambda([this]()
					{
						LightingActorSearch.Reset();
						if (LightingActorSearchBox.IsValid())
						{
							LightingActorSearchBox->SetText(FText::GetEmpty());
						}
						RebuildLightingActorRows();
						return FReply::Handled();
					})
					[
						SNew(STextBlock)
						.Text(LOCTEXT("ActorSearchClearLink", "清除搜索"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
						.ColorAndOpacity(FCGUIStyle::ColorLink())
					]
				]
			]
		];
	}

	for (const int32 Index : VisibleIndices)
	{
		const FCGActorState& Actor = Actors[Index];
		LightingActorRowsBox->AddSlot().AutoHeight().Padding(2.0f, 2.5f)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.ActorRow"))
			.Padding(FMargin(10.0f, 4.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Actor.ActorName))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
					.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ SNew(SBox).WidthOverride(ActorStateColumnWidths[0]) [ MakeActorStateButton(Index, ECGActorVisibility::Visible, LOCTEXT("VisVisible", "可见"), LOCTEXT("VisVisibleTip", "对应组件细节面板 Rendering → 可见（Visible）：角色本体与阴影正常参与渲染。")) ] ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ SNew(SBox).WidthOverride(ActorStateColumnWidths[1]) [ MakeActorStateButton(Index, ECGActorVisibility::ShadowOnly, LOCTEXT("VisShadow", "仅阴影"), LOCTEXT("VisShadowTip", "对应组件细节面板 Rendering → 仅阴影（ShadowOnly）：角色本体不可见，只保留阴影。")) ] ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ SNew(SBox).WidthOverride(ActorStateColumnWidths[2]) [ MakeActorStateButton(Index, ECGActorVisibility::Hidden, LOCTEXT("VisHidden", "完全隐藏"), LOCTEXT("VisHiddenTip", "对应组件细节面板 Rendering → 完全隐藏（Hidden）：角色完全不参与渲染。")) ] ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ SNew(SBox).WidthOverride(ActorStateColumnWidths[3]) [ MakeActorStateButton(Index, ECGActorVisibility::Holdout, LOCTEXT("VisHoldout", "坚持"), LOCTEXT("VisHoldoutTip", "对应组件细节面板 Rendering → 坚持（Holdout）：本体透明，保留阴影、反射、间接光。")) ] ]
				+ SHorizontalBox::Slot().AutoWidth()
				[ SNew(SSpacer).Size(FVector2D(4.0f, 1.0f)) ]
			]
		];
	}
}

void SCGMainWindow::ApplyBulkActorVisibility(const TArray<int32>& Indices, ECGActorVisibility State)
{
	if (!LightingActorRowsActors)
	{
		return;
	}

	for (const int32 Index : Indices)
	{
		if (LightingActorRowsActors->IsValidIndex(Index))
		{
			(*LightingActorRowsActors)[Index].Visibility = State;
		}
	}

	SaveLighting();
	RebuildLightingActorRows();
}

TSharedRef<SWidget> SCGMainWindow::MakeActorStateButton(int32 ActorIndex, ECGActorVisibility State, const FText& Label, const FText& Tip)
{
	// 选中态与未选中态用两套样式：选中是实色状态色，未选中是无底框的安静按钮（只有灰字，像文字列）。
	// SButton 的 ButtonStyle 是创建期参数（不能绑定成动态属性），而每次切换状态后 RebuildLightingActorRows
	// 都会整体重建这一组按钮，所以这里按当前状态算出静态样式即可随点击更新。
	const bool bActive = LightingActorRowsActors
		&& LightingActorRowsActors->IsValidIndex(ActorIndex)
		&& (*LightingActorRowsActors)[ActorIndex].Visibility == State;
	const FName StyleName = bActive ? GetActorStateButtonStyleName(State) : FName(TEXT("CG.Button.Quiet"));
	const FLinearColor TextColor = bActive ? FCGUIStyle::ColorTextPrimary() : FCGUIStyle::ColorTextSecondary();
	return SNew(SButton)
		.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(StyleName))
		.ContentPadding(FMargin(2.0f, 3.0f))
		.ToolTipText(Tip)
		.OnClicked_Lambda([this, ActorIndex, State]()
		{
			ApplyBulkActorVisibility({ ActorIndex }, State);
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text(Label)
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
			.ColorAndOpacity(TextColor)
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeLightingFolderArea(const FCGLightingDetailView& View, FCGSmallQueue& Queue)
{
	TArray<FCGLightFolderState>* FoldersPtr = View.Folders;
	TSharedRef<SVerticalBox> FolderBody = SNew(SVerticalBox);
	// 原来的说明文字（普通模板 4 行 / AOV、ID 各 1 行）收进标题旁的「?」悬停提示，正文不再占用行。
	const FText FolderHintText = View.bAOV
		? LOCTEXT("FolderHintAOV", "AOV 模板单独配置，不扫描 _Light 子文件夹；每勾选一个层就渲染一个独立 Job。")
		: (View.bID
			? LOCTEXT("FolderHintID", "ID 模板单独配置，不扫描 _Light 子文件夹；每勾选一个层就渲染一个独立 Job。")
			: LOCTEXT("FolderHint", "1、只检测 _Light 结尾的大文件夹（大文件夹下必须拥有子文件夹）。\n2、子文件夹不限命名；子文件夹下没有 Actor 时不显示，也不参与渲染。\n3、Color层（启用后默认渲染 _Light 下全部子文件夹）\n4、EmissiveAll层（启用后保留全部自发光通道，渲染时去掉 _Light 下全部子文件夹）"));

	for (int32 Index = 0; Index < FoldersPtr->Num(); ++Index)
	{
		FCGLightFolderState& Folder = (*FoldersPtr)[Index];
		// 扫描时没有 Actor 的空子文件夹不显示（-1 为旧数据，按有 Actor 处理，兼容）。
		if (Folder.ActorCount == 0)
		{
			continue;
		}
		FolderBody->AddSlot().AutoHeight()
		[ MakeLightingToggleRow(Folder.FolderName, &Folder.bEnabled) ];

		// Color 层：可展开选择参与渲染的灯光子文件夹（AOV / ID 不显示）。
		if (!View.bAOV && !View.bID && Folder.Kind == ECGLightLayerKind::ColorAll && Folder.Children.Num() > 0)
		{
			const bool bChildrenExpanded = CGUIState::IsLightingAreaExpanded(TEXT("Lighting.ColorChildren"), false);
			TSharedRef<SVerticalBox> ChildBody = SNew(SVerticalBox);
			for (int32 ChildIndex = 0; ChildIndex < Folder.Children.Num(); ++ChildIndex)
			{
				FCGLightSubfolderState& Child = Folder.Children[ChildIndex];
				// 空子文件夹不显示，也无法勾选。
				if (Child.ActorCount == 0)
				{
					continue;
				}
				ChildBody->AddSlot().AutoHeight().Padding(2.0f, 0.0f)
				[ MakeLightingToggleRow(Child.FolderName, &Child.bEnabled) ];
			}

			// 子列表左缩进：与父级勾选行错开，视觉上归属 Color 层；自身是更低一层的深色小卡。
			FolderBody->AddSlot().AutoHeight().Padding(20.0f, 2.0f, 0.0f, 0.0f)
			[
				SNew(SExpandableArea)
				.Style(&FAppStyle::Get().GetWidgetStyle<FExpandableAreaStyle>(FName(TEXT("ExpandableArea"))))
				.InitiallyCollapsed(!bChildrenExpanded)
				.OnAreaExpansionChanged_Lambda([](bool bExpanded) { CGUIState::SetLightingAreaExpanded(TEXT("Lighting.ColorChildren"), bExpanded); })
				.AreaTitle(LOCTEXT("ColorChildrenTitle", "选择灯光子文件夹"))
				.AreaTitleFont(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
				.HeaderPadding(FMargin(6.0f, 3.0f))
				.Padding(FMargin(6.0f, 2.0f, 6.0f, 4.0f))
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.SubCard"))
				.BodyContent()
				[ ChildBody ]
			];
		}
	}

	// 名字归类属于文件夹层开关的子区：同一个卡片内、独立外框、独立折叠（Lighting.NameRules），
	// 折叠外层文件夹块时随之隐藏；AOV / ID 模板没有名字归类。
	// 左缩进 26px（比 Color 的「选择灯光子文件夹」缩进还多 6px），让它明确是文件夹层下方的嵌套子卡，而不是与上层平行的分区。
	if (!View.bAOV && !View.bID)
	{
		FolderBody->AddSlot().AutoHeight().Padding(26.0f, 8.0f, 0.0f, 0.0f)
		[
			MakeLightingNameRuleArea(Queue)
		];
	}

	const FText FolderAreaTitle = View.bAOV
		? LOCTEXT("FolderAreaAOV", "文件夹开关（AOV）")
		: (View.bID ? LOCTEXT("FolderAreaID", "文件夹开关（ID）") : LOCTEXT("FolderArea", "文件夹开关（灯光层）"));
	const FString FolderAreaKey = View.bAOV ? TEXT("Lighting.FolderAOV") : (View.bID ? TEXT("Lighting.FolderID") : TEXT("Lighting.Folder"));

	// 标题行：分区名 + 「已开 N / M」计数徽标（只统计会显示出来的层，与列表一致）。
	TSharedRef<SWidget> FolderAreaHeader = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[ MakeLightingSectionTitle(FolderAreaTitle) ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
		[
			MakeLightingCountBadge(TAttribute<FText>::Create(TAttribute<FText>::FGetter::CreateLambda([FoldersPtr]()
			{
				int32 EnabledCount = 0;
				int32 VisibleCount = 0;
				if (FoldersPtr)
				{
					for (const FCGLightFolderState& Folder : *FoldersPtr)
					{
						if (Folder.ActorCount != 0)
						{
							++VisibleCount;
							EnabledCount += Folder.bEnabled ? 1 : 0;
						}
					}
				}
				return FText::FromString(FString::Printf(TEXT("已开 %d / %d"), EnabledCount, VisibleCount));
			})))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
		[ MakeLightingHelpIcon(FolderHintText) ];
	return MakeLightingExpandable(FolderAreaHeader, FolderBody, FolderAreaKey);
}

TSharedRef<SWidget> SCGMainWindow::MakeLightingNameRuleArea(FCGSmallQueue& Queue)
{
	const int32 RuleCount = Queue.LightNameRules.Num();

	// 目标灯光层候选：现有的普通灯光层（有 Actor 的）。
	TSharedPtr<TArray<TSharedPtr<FString>>> LayerOptions = MakeShared<TArray<TSharedPtr<FString>>>();
	for (const FCGLightFolderState& Folder : Queue.LightFolders)
	{
		if (Folder.Kind == ECGLightLayerKind::Normal && Folder.ActorCount != 0)
		{
			LayerOptions->Add(MakeShared<FString>(Folder.FolderName));
		}
	}

	TSharedRef<SVerticalBox> RuleBody = SNew(SVerticalBox);

	if (RuleCount == 0)
	{
		RuleBody->AddSlot().AutoHeight().Padding(2.0f, 3.0f, 2.0f, 1.0f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("LightNameRuleEmpty", "还没有归类规则。"))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
			.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
		];
	}

	for (int32 RuleIndex = 0; RuleIndex < RuleCount; ++RuleIndex)
	{
		// 每条规则一行：名字包含 [输入框] 归入 [下拉] 删除（红字，靠右）。
		// 规则行只占可用宽度的一半：外层 SHorizontalBox 左半放规则行、右半留空，整行长度即缩减一半。
		RuleBody->AddSlot().AutoHeight().Padding(2.0f, RuleIndex == 0 ? 4.0f : 6.0f, 2.0f, 0.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.5f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("LightNameRulePrefixLabel", "名字包含"))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
					.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
				[
					SNew(SEditableTextBox)
					.Style(&FCGUIStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(FName(TEXT("CG.Input.Text"))))
					.Text(FText::FromString(Queue.LightNameRules[RuleIndex].NamePrefix))
					.HintText(LOCTEXT("LightNameRulePrefixHint", "名字包含"))
					.ToolTipText(LOCTEXT("LightNameRulePrefixTip", "灯的 ActorLabel 或对象名含有这段文字（不区分大小写）就命中，不需要在开头。"))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
					.OnTextCommitted_Lambda([this, RuleIndex](const FText& Text, ETextCommit::Type)
					{
						FCGSmallQueue* Selected = GetSelectedQueue();
						if (Selected && Selected->LightNameRules.IsValidIndex(RuleIndex))
						{
							const FString Keyword = Text.ToString().TrimStartAndEnd();
							if (Selected->LightNameRules[RuleIndex].NamePrefix != Keyword)
							{
								Selected->LightNameRules[RuleIndex].NamePrefix = Keyword;
								RefreshAfterLightNameRuleChanged();
							}
						}
					})
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.0f, 0.0f, 0.0f, 0.0f)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("LightNameRuleLayerLabel", "归入"))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
					.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
				[
					SNew(SBox)
					.WidthOverride(120.0f)
					[
						SNew(SComboBox<TSharedPtr<FString>>)
						.ComboBoxStyle(&FCGUIStyle::Get().GetWidgetStyle<FComboBoxStyle>(FName(TEXT("CG.Combo"))))
						.ContentPadding(FMargin(10.0f, 5.0f))
						.OptionsSource(LayerOptions.Get())
						.OnGenerateWidget_Lambda([](TSharedPtr<FString> Item)
						{
							return SNew(STextBlock)
								.Text(FText::FromString(Item.IsValid() ? *Item : FString()))
								.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"));
						})
						.OnSelectionChanged_Lambda([this, RuleIndex, LayerOptions](TSharedPtr<FString> Item, ESelectInfo::Type)
						{
							if (!Item.IsValid())
							{
								return;
							}
							FCGSmallQueue* Selected = GetSelectedQueue();
							if (Selected && Selected->LightNameRules.IsValidIndex(RuleIndex) && Selected->LightNameRules[RuleIndex].LayerName != *Item)
							{
								Selected->LightNameRules[RuleIndex].LayerName = *Item;
								RefreshAfterLightNameRuleChanged();
							}
						})
						[
							SNew(STextBlock)
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
							.Text_Lambda([this, RuleIndex]()
							{
								const FCGSmallQueue* Selected = GetSelectedQueue();
								if (Selected && Selected->LightNameRules.IsValidIndex(RuleIndex) && !Selected->LightNameRules[RuleIndex].LayerName.IsEmpty())
								{
									return FText::FromString(Selected->LightNameRules[RuleIndex].LayerName);
								}
								return LOCTEXT("LightNameRulePickLayer", "选择灯光层");
							})
						]
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2.0f, 0.0f, 0.0f, 0.0f)
				[
					MakeLightingQuietButton(
						LOCTEXT("LightNameRuleRemove", "删除"),
						LOCTEXT("LightNameRuleRemoveTip", "删除这条归类规则并立即重扫灯光层。"),
						FCGUIStyle::ColorDanger(),
						FOnClicked::CreateLambda([this, RuleIndex]()
						{
							FCGSmallQueue* Selected = GetSelectedQueue();
							if (Selected && Selected->LightNameRules.IsValidIndex(RuleIndex))
							{
								Selected->LightNameRules.RemoveAt(RuleIndex);
								RefreshAfterLightNameRuleChanged();
							}
							return FReply::Handled();
						}))
				]
			]
			+ SHorizontalBox::Slot().FillWidth(0.5f)
			[
				SNew(SSpacer)
			]
		];
	}

	// 标题行：分区名 + 「N 条」计数徽标 + 「?」提示徽标（原来两行说明收进悬停）+ 右侧「+ 添加规则」按钮。
	TSharedRef<SWidget> NameRuleHeader = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			// 子卡标题比一级分区（CG.Font.Section，14 粗体）小一档，避免看起来和「文件夹开关」平级。
			SNew(STextBlock)
			.Text(LOCTEXT("LightNameRuleAreaTitle", "名字归类（灯光层）"))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
			.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
		[
			MakeLightingCountBadge(FText::FromString(FString::Printf(TEXT("%d 条"), RuleCount)))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
		[
			MakeLightingHelpIcon(LOCTEXT("LightNameRuleHint", "1、名字中含有“规则”的灯光（点光/聚光/面光/平行光/天光）算进灯光层\n2、同一个灯可以被归入多个灯光层"))
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SButton)
			.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Secondary"))))
			.ContentPadding(FMargin(5.0f, 0.0f))
			.ToolTipText(LOCTEXT("LightNameRuleAddTip", "新增一条规则：名字包含规则文字的灯 → 目标灯光层。目标层从现有灯光层里选。"))
			.OnClicked_Lambda([this]()
			{
				FCGSmallQueue* Selected = GetSelectedQueue();
				if (Selected)
				{
					FCGLightNameRule& NewRule = Selected->LightNameRules.AddDefaulted_GetRef();
					// 默认指向第一个普通灯光层，省一步选择。
					for (const FCGLightFolderState& Folder : Selected->LightFolders)
					{
						if (Folder.Kind == ECGLightLayerKind::Normal && Folder.ActorCount != 0)
						{
							NewRule.LayerName = Folder.FolderName;
							break;
						}
					}
					SaveLighting();
					RebuildLightingDetail();
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(LOCTEXT("LightNameRuleAdd", "+ 添加规则"))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Tiny"))
				.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
			]
		];
	return MakeLightingNestedExpandable(NameRuleHeader, RuleBody, TEXT("Lighting.NameRules"), true);
}
void SCGMainWindow::RefreshAfterLightNameRuleChanged()
{
	FCGSmallQueue* Queue = GetSelectedQueue();
	if (!Queue)
	{
		return;
	}
	SaveLighting();
	if (!Queue->Level.IsNull())
	{
		// 立即重扫：按新规则把灯光层建出来 / 更新计数（ScanLightingQueue 内部会保存并重建详情面板）。
		// 这里不自动补规则：刚删掉的规则不能被重扫立刻加回来；只有用户再点「扫描关卡/定序器」时才补。
		ScanLightingQueue(false);
	}
	else
	{
		RebuildLightingDetail();
	}
}

TSharedRef<SWidget> SCGMainWindow::MakeLightingSublevelArea(const FCGLightingDetailView& View)
{
	TArray<FCGSublevelState>* SublevelsPtr = View.Sublevels;
	TSharedRef<SVerticalBox> SublevelBody = SNew(SVerticalBox);
	// 关卡多时用自动换行的多列排布（内边距给列间留 26px），不再一行一个子关卡。
	TSharedRef<SWrapBox> SublevelWrap = SNew(SWrapBox)
		.UseAllottedSize(true)
		.InnerSlotPadding(FVector2D(26.0f, 1.0f));
	if (SublevelsPtr)
	{
		for (int32 Index = 0; Index < SublevelsPtr->Num(); ++Index)
		{
			SublevelWrap->AddSlot()
			[
				MakeLightingToggleRow((*SublevelsPtr)[Index].SublevelName, &(*SublevelsPtr)[Index].bEnabled)
			];
		}
	}
	SublevelBody->AddSlot().AutoHeight().Padding(2.0f, 0.0f, 2.0f, 0.0f)
	[
		SublevelWrap
	];

	const FText SublevelAreaTitle = View.bAOV
		? LOCTEXT("SublevelAreaAOV", "关卡开关（AOV）")
		: (View.bID ? LOCTEXT("SublevelAreaID", "关卡开关（ID）") : LOCTEXT("SublevelArea", "关卡开关"));
	const FString SublevelAreaKey = View.bAOV ? TEXT("Lighting.SublevelAOV") : (View.bID ? TEXT("Lighting.SublevelID") : TEXT("Lighting.Sublevel"));

	// 标题行：分区名 + 「已开 N / M」计数徽标。
	TSharedRef<SWidget> SublevelAreaHeader = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[ MakeLightingSectionTitle(SublevelAreaTitle) ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
		[
			MakeLightingCountBadge(TAttribute<FText>::Create(TAttribute<FText>::FGetter::CreateLambda([SublevelsPtr]()
			{
				int32 EnabledCount = 0;
				if (SublevelsPtr)
				{
					for (const FCGSublevelState& Sublevel : *SublevelsPtr)
					{
						EnabledCount += Sublevel.bEnabled ? 1 : 0;
					}
				}
				return FText::FromString(FString::Printf(TEXT("已开 %d / %d"), EnabledCount, SublevelsPtr ? SublevelsPtr->Num() : 0));
			})))
		];
	return MakeLightingExpandable(SublevelAreaHeader, SublevelBody, SublevelAreaKey);
}

void SCGMainWindow::RebuildLightingDetail()
{
	if (!LightingDetailRoot.IsValid())
	{
		return;
	}

	LightingDetailRoot->ClearChildren();
	SyncSceneEmissiveFromQueue();

	FCGSmallQueue* Queue = GetSelectedQueue();
	if (!Queue)
	{
		LightingDetailRoot->AddSlot().AutoHeight().Padding(4.0f, 6.0f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("NoQueueDetail", "请在中间的小队列列表点一行，选中要编辑的小队列。"))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
		];
		return;
	}

	// 每次重建都按当前材质参数集刷新自发光通道（换 MPC / MPC 参数变动后自动同步），通道层随数据一起补齐。
	if (RefreshEmissiveChannels(*Queue))
	{
		SaveLighting();
	}

	const FCGLightingDetailView View = ResolveLightingDetailView(*Queue);

	// 三段整宽纵向：关卡开关 → 文件夹开关（灯光层，含名字归类子区） → 角色可见性（默认折叠）。
	LightingDetailRoot->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
	[
		MakeLightingSublevelArea(View)
	];

	LightingDetailRoot->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
	[
		MakeLightingFolderArea(View, *Queue)
	];

	LightingDetailRoot->AddSlot().AutoHeight()
	[
		MakeLightingActorArea(View)
	];
}


#undef LOCTEXT_NAMESPACE
