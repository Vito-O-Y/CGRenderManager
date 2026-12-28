#include "Scanning/CGLightingScanner.h"

#include "CGLog.h"
#include "CGLightingUtils.h"
#include "CGTemplateUtils.h"

#include "Animation/SkeletalMeshActor.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LevelStreaming.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GeometryCacheActor.h"
#include "GeometryCacheComponent.h"
#include "GroomActor.h"
#include "GroomComponent.h"
#include "LevelSequence.h"
#include "Misc/EngineVersionComparison.h"
#include "Misc/PackageName.h"
#include "MovieScene.h"
#include "MovieSceneBinding.h"
#include "MovieScenePossessable.h"
#include "MovieSceneSpawnable.h"
#include "MovieSceneTrack.h"
#include "MovieSceneSection.h"
#include "MovieSceneSequence.h"
#include "Sections/MovieSceneSubSection.h"
#include "Tracks/MovieSceneSpawnTrack.h"
#include "MovieSceneBindingReferences.h"
#include "Bindings/MovieSceneSpawnableBinding.h"
#include "UniversalObjectLocatorResolveParams.h"

void FCGLightingScanner::ScanSublevelsAndFolders(UWorld* SceneWorld, FCGSmallQueue& Queue, ECGQueueTemplate Template, bool bAutoCreateNameRules)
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

FCGLightingScanner::FScanResult FCGLightingScanner::ScanActors(ULevelSequence* Sequence, UWorld* ContextWorld)
{
	FScanResult Context;
	Context.Sequence = Sequence;
	Context.ContextWorld = ContextWorld;

	CollectBoundActors(Context);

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
	return Context;
}

void FCGLightingScanner::CollectBoundActors(FScanResult& Context)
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

void FCGLightingScanner::SyncActorStates(FCGSmallQueue& Queue, ECGQueueTemplate Template, const TArray<FCGActorState>& ScannedActors)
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
