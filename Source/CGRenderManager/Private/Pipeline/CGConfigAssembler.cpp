#include "Pipeline/CGConfigAssembler.h"
#include "CGLog.h"
#include "CGFrameUtils.h"
#include "CGLightingUtils.h"
#include "CGTemplateUtils.h"
#include "CGMRQConfigUtils.h"
#include "CGRenderIsolationSettings.h"
#include "MoviePipelinePrimaryConfig.h"
#include "MoviePipelineOutputSetting.h"
#include "MoviePipelineDeferredPasses.h"
#include "Misc/Paths.h"

FString FCGConfigAssembler::ResolveBaseOutputDir(const FCGRenderSettings& Settings)
{
 FString Base = Settings.Output.OutputRoot;
 if (Base.IsEmpty()) Base = FPaths::Combine(FPaths::ProjectDir(), TEXT("Render"));
 else if (FPaths::IsRelative(Base)) Base = FPaths::Combine(FPaths::ProjectDir(), Base);
 return Base;
}

UMoviePipelinePrimaryConfig* FCGConfigAssembler::MakeJobTemplateConfig(const FCGRenderSettings& Settings, ECGQueueTemplate Template)
{
	const int32 TemplateIndex = static_cast<int32>(Template);
	if (!Settings.Templates.IsValidIndex(TemplateIndex))
	{
		return nullptr;
	}

	const FString& ConfigPath = Settings.Templates[TemplateIndex].SourceConfigPath;
	if (ConfigPath.IsEmpty())
	{
		return nullptr;
	}

	return Cast<UMoviePipelinePrimaryConfig>(FSoftObjectPath(ConfigPath).TryLoad());
}

void FCGConfigAssembler::ApplyObjectIdTypeSetting(UMoviePipelinePrimaryConfig* Config, ECGAOVIdType IdType)
{
	if (!Config)
	{
		return;
	}

	const FString ObjectIdClassPath = TEXT("/Script/MoviePipelineMaskRenderPass.MoviePipelineObjectIdRenderPass");
	if (UClass* ObjectIdClass = FindObject<UClass>(nullptr, *ObjectIdClassPath))
	{
		if (UMoviePipelineSetting* ObjectIdPass = Config->FindOrAddSettingByClass(ObjectIdClass))
		{
			SetEnumPropertyByName(ObjectIdPass, TEXT("IdType"), AOVIdTypeToString(IdType));
		}
	}
}

void FCGConfigAssembler::ApplyIsolationSettings(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder)
{
	if (!Config)
	{
		return;
	}

	const bool bAOVQueue = IsAOVTemplate(SmallQueue.Template);
	const bool bIDQueue = IsIDTemplate(SmallQueue.Template);
	const bool bSeparateData = bAOVQueue || bIDQueue;

	// 子关卡可见性。
	if (UCGSublevelVisibilitySetting* SublevelSetting = Cast<UCGSublevelVisibilitySetting>(Config->FindOrAddSettingByClass(UCGSublevelVisibilitySetting::StaticClass())))
	{
		SublevelSetting->LevelVisibility.Reset();
		// AOV / ID 与 Lumen/路径追踪各自独立：只读自己模板的数据，不回退。
		// 回退会让独立面板里没扫到的开关静默套用别的模板配置，与「独立数据」的约定矛盾。
		const TArray<FCGSublevelState>& States = bAOVQueue ? SmallQueue.AOVSublevels : (bIDQueue ? SmallQueue.IDSublevels : SmallQueue.Sublevels);
		for (const FCGSublevelState& State : States)
		{
			// 优先用完整包路径作为键：渲染世界里没有这条流送时，子关卡设置可以按它兜底加载。
			const FString Key = State.SublevelPath.IsEmpty() ? State.SublevelName : State.SublevelPath;
			SublevelSetting->LevelVisibility.Add(Key, State.bEnabled);
		}
	}

	// 文件夹隔离：AOV / ID 不做灯光隔离；Color 用子文件夹勾选；EmissiveAll 与自发光通道层去掉全部灯光。
	UCGFolderIsolationSetting* FolderSetting = bSeparateData
		? nullptr
		: Cast<UCGFolderIsolationSetting>(Config->FindOrAddSettingByClass(UCGFolderIsolationSetting::StaticClass()));
	if (FolderSetting != nullptr)
	{
		FolderSetting->CandidateFolders.Reset();
		FolderSetting->TargetFolders.Reset();
		FolderSetting->LightNameRules.Reset();
		for (const FCGLightNameRule& Rule : SmallQueue.LightNameRules)
		{
			const FString Keyword = Rule.NamePrefix.TrimStartAndEnd();
			const FString WantedLayer = Rule.LayerName.TrimStartAndEnd();
			if (Keyword.IsEmpty() || WantedLayer.IsEmpty() || IsReservedLightLayerName(WantedLayer, SmallQueue.EmissiveChannels))
			{
				continue;
			}
			// 层名归并到已有普通层名的大小写写法（与扫描建层的归并规则一致）。
			FString LayerName = WantedLayer;
			for (const FCGLightFolderState& Folder : SmallQueue.LightFolders)
			{
				if (Folder.Kind == ECGLightLayerKind::Normal && Folder.ActorCount != 0 && Folder.FolderName.Equals(WantedLayer, ESearchCase::IgnoreCase))
				{
					LayerName = Folder.FolderName;
					break;
				}
			}
			FCGLightNameRule CleanRule;
			CleanRule.NamePrefix = Keyword;
			CleanRule.LayerName = LayerName;
			FolderSetting->LightNameRules.Add(CleanRule);
		}
		for (const FCGLightFolderState& Folder : SmallQueue.LightFolders)
		{
			// 空子文件夹（扫描到 0 个 Actor）不参与隔离。
			if (Folder.ActorCount != 0)
			{
				FolderSetting->CandidateFolders.Add(Folder.FolderName);
			}
		}

		if (LightFolder.Kind == ECGLightLayerKind::ColorAll)
		{
			FolderSetting->Mode = ECGFolderIsolationMode::Normal;
			for (const FCGLightSubfolderState& Child : LightFolder.Children)
			{
				if (Child.bEnabled && Child.ActorCount != 0)
				{
					FolderSetting->TargetFolders.Add(Child.FolderName);
				}
			}
		}
		else if (LightFolder.Kind == ECGLightLayerKind::EmissiveNone || LightFolder.Kind == ECGLightLayerKind::EmissiveChannel)
		{
			FolderSetting->Mode = ECGFolderIsolationMode::EmissiveNone;
		}
		else if (LightFolder.ActorCount != 0)
		{
			FolderSetting->Mode = ECGFolderIsolationMode::Normal;
			FolderSetting->TargetFolders.Add(LightFolder.FolderName);
		}
		else
		{
			// 空层：没有可渲染的 Actor，不做隔离（保留默认行为）。
			FolderSetting->Mode = ECGFolderIsolationMode::Normal;
		}
	}

	// 角色可见性。
	if (UCGCharacterVisibilitySetting* CharSetting = Cast<UCGCharacterVisibilitySetting>(Config->FindOrAddSettingByClass(UCGCharacterVisibilitySetting::StaticClass())))
	{
		CharSetting->ActorModes.Reset();
		const TArray<FCGActorState>& ActorStates = bAOVQueue ? SmallQueue.AOVActors : (bIDQueue ? SmallQueue.IDActors : SmallQueue.Actors);
		for (const FCGActorState& ActorState : ActorStates)
		{
			int32 Mode = 0;
			switch (ActorState.Visibility)
			{
			case ECGActorVisibility::ShadowOnly: Mode = 1; break;
			case ECGActorVisibility::Hidden:     Mode = 2; break;
			case ECGActorVisibility::Holdout:    Mode = 3; break;
			default:                             Mode = 0; break;
			}
			CharSetting->ActorModes.Add(ActorState.ActorName, Mode);
		}
	}

	// 诊断日志：把本次 Job 实际写入的隔离数据打出来，便于在其它机器上确认设置是否真的生效。
	const TCHAR* TemplateLabel = bAOVQueue ? TEXT("AOV") : (bIDQueue ? TEXT("ID") : TEXT("普通"));
	const int32 SublevelCount = (bAOVQueue ? SmallQueue.AOVSublevels : (bIDQueue ? SmallQueue.IDSublevels : SmallQueue.Sublevels)).Num();
	const int32 CharCount = (bAOVQueue ? SmallQueue.AOVActors : (bIDQueue ? SmallQueue.IDActors : SmallQueue.Actors)).Num();
	if (FolderSetting != nullptr)
	{
		UE_LOG(LogCGRenderManager, Log,
			TEXT("[CGRenderManager] 隔离配置：%s / %s，模式 %d，目标 [%s]，名字归类规则 %d 条，子关卡 %d，角色 %d。"),
			*SmallQueue.QueueName, *LightFolder.FolderName, static_cast<int32>(FolderSetting->Mode),
			*FString::Join(FolderSetting->TargetFolders, TEXT(",")), FolderSetting->LightNameRules.Num(), SublevelCount, CharCount);
	}
	else
	{
		UE_LOG(LogCGRenderManager, Log,
			TEXT("[CGRenderManager] 隔离配置：%s / %s（%s 队列不做文件夹隔离），子关卡 %d，角色 %d。"),
			*SmallQueue.QueueName, *LightFolder.FolderName, TemplateLabel, SublevelCount, CharCount);
	}
}

void FCGConfigAssembler::ApplyOutputSettings(UMoviePipelinePrimaryConfig* Config, const FCGRenderSettings& Settings, const TSharedPtr<FCGRenderManagerShot>& Shot, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder)
{
	if (!Config || !Shot.IsValid())
	{
		return;
	}

	const bool bAOVQueue = IsAOVTemplate(SmallQueue.Template);

	const FCGGlobalOutputSettings& Output = Settings.Output;
	FString BaseDir = ResolveBaseOutputDir(Settings);

	if (Output.Naming.bFolderShotNumber)
	{
		BaseDir = FPaths::Combine(BaseDir, Shot->ShotNumber);
	}
	if (Output.Naming.bFolderQueueName && !SmallQueue.QueueName.IsEmpty())
	{
		BaseDir = FPaths::Combine(BaseDir, SmallQueue.QueueName);
	}

	// 文件夹层级组合：小文件夹（灯光层）→ 输出目录追加灯光层。
	// AOV：Aov_All 不加灯光层；Characters / Scene 加灯光层。
	bool bAppendLightFolder = Output.Naming.bFolderSmallFolder && !LightFolder.FolderName.IsEmpty();
	if (bAOVQueue)
	{
		const bool bAllAOV = IsAOVQueueName(SmallQueue.QueueName);
		bAppendLightFolder = bAppendLightFolder && !bAllAOV;
	}
	if (bAppendLightFolder)
	{
		BaseDir = FPaths::Combine(BaseDir, LightFolder.FolderName);
	}

	// 文件名组合：按 NameOrder 依次取「已勾选」的段，空值直接跳过，避免出现连续分隔符。
	// 「小文件夹」不再强制追加 —— 是否出现完全由开关决定。
	TArray<FString> NameParts;
	for (const FString& Key : Output.Naming.NameOrder)
	{
		FString Part;
		if (Key == TEXT("ShotNumber") && Output.Naming.bNameShotNumber)
		{
			Part = Shot->ShotNumber;
		}
		else if (Key == TEXT("QueueName") && Output.Naming.bNameQueueName)
		{
			Part = SmallQueue.QueueName;
		}
		else if (Key == TEXT("BigFolder") && Output.Naming.bNameBigFolder)
		{
			// 灯光层所属的 _Light 大文件夹；固定层（Color / Emissive / AOV）没有大文件夹，
			// 旧版 LightingData.json 未记录大文件夹时该段保持为空并被跳过。
			Part = LightFolder.ParentFolder;
		}
		else if (Key == TEXT("SmallFolder") && Output.Naming.bNameSmallFolder)
		{
			Part = LightFolder.FolderName;
		}
		else if (Key == TEXT("Custom1") && Output.Naming.bCustomName1)
		{
			Part = Output.Naming.CustomName1;
		}
		else if (Key == TEXT("Custom2") && Output.Naming.bCustomName2)
		{
			Part = Output.Naming.CustomName2;
		}

		if (!Part.IsEmpty())
		{
			NameParts.Add(Part);
		}
	}

	// 所有段统一用同一个分隔符拼接（原来灯光层那一段固定写死 "_"）。
	const FString Separator = Output.Naming.Separator.IsEmpty() ? FString(TEXT("_")) : Output.Naming.Separator;
	const FString FileNameBase = NameParts.Num() > 0 ? FString::Join(NameParts, *Separator) : FString(TEXT("Shot"));
	const FString FileName = FileNameBase + TEXT(".{frame_number}");

	if (UMoviePipelineOutputSetting* OutputSetting = Cast<UMoviePipelineOutputSetting>(Config->FindOrAddSettingByClass(UMoviePipelineOutputSetting::StaticClass())))
	{
		OutputSetting->OutputDirectory.Path = BaseDir;
		OutputSetting->FileNameFormat = FileName;

		// 帧段三模式：默认 / 自定义起止帧 / 自定义关键帧。
		// MRQ 的输出帧设置默认就是「不覆盖」，直接渲染序列自身的播放区间（bUseCustomPlaybackRange 默认 false）；
		// 所以「默认模式」只表示不写覆盖，不能把模板里勾过/残留的自定义区间带进新 Job。
		switch (Shot->FrameMode)
		{
		case ECGFrameMode::CustomRange:
			{
				// 起止帧顺序兜底（UI 已校验，这里防手改 JSON 造成的空区间）。
				const int32 StartFrame = FMath::Min(Shot->StartFrame, Shot->EndFrame);
				const int32 EndFrame = FMath::Max(Shot->StartFrame, Shot->EndFrame);

				OutputSetting->bUseCustomPlaybackRange = true;
				OutputSetting->CustomStartFrame = StartFrame;
				// MRQ 的播放区间是左闭右开 [Start, End)，结束帧 +1 才能包含 EndFrame 本身。
				OutputSetting->CustomEndFrame = EndFrame + 1;
			}
			break;
		case ECGFrameMode::Keyframe:
			{
				int32 Keyframe = 0;
				if (!TryParseFrameNumber(Shot->Keyframes, Keyframe))
				{
					// 关键帧为空或非法：退回跟随 Sequencer，避免静默渲染第 0 帧。
					OutputSetting->bUseCustomPlaybackRange = false;
					break;
				}

				OutputSetting->bUseCustomPlaybackRange = true;
				OutputSetting->CustomStartFrame = Keyframe;
				OutputSetting->CustomEndFrame = Keyframe + 1;
			}
			break;
		default:
			// 默认模式：不写覆盖，渲染序列自身的播放区间。
			OutputSetting->bUseCustomPlaybackRange = false;
			break;
		}

		// 输出尺寸：勾选「半尺寸」时把主配置（MoviePipelinePrimaryConfig）里的输出分辨率 X/Y 各除以 2。
		if (Output.bHalfResolution)
		{
			const FIntPoint SourceResolution = OutputSetting->OutputResolution;
			if (SourceResolution.X > 0 && SourceResolution.Y > 0)
			{
				OutputSetting->OutputResolution = FIntPoint(
					FMath::Max(1, SourceResolution.X / 2),
					FMath::Max(1, SourceResolution.Y / 2));

				UE_LOG(LogCGRenderManager, Log,
					TEXT("[CGRenderManager] 镜头 %s / 小队列 \"%s\" / 灯光层 \"%s\"：输出尺寸按半尺寸 %dx%d → %dx%d。"),
					*Shot->ShotNumber, *SmallQueue.QueueName, *LightFolder.FolderName,
					SourceResolution.X, SourceResolution.Y,
					OutputSetting->OutputResolution.X, OutputSetting->OutputResolution.Y);
			}
		}
	}

	const TCHAR* OutputClassPath = Output.bFormatEXR
		? TEXT("/Script/MovieRenderPipelineRenderPasses.MoviePipelineImageSequenceOutput_EXR")
		: TEXT("/Script/MovieRenderPipelineRenderPasses.MoviePipelineImageSequenceOutput_PNG");

	const TCHAR* OtherOutputClassPath = Output.bFormatEXR
		? TEXT("/Script/MovieRenderPipelineRenderPasses.MoviePipelineImageSequenceOutput_PNG")
		: TEXT("/Script/MovieRenderPipelineRenderPasses.MoviePipelineImageSequenceOutput_EXR");

	if (UClass* OutputClass = FindObject<UClass>(nullptr, OutputClassPath))
	{
		Config->FindOrAddSettingByClass(OutputClass);
	}

	if (UClass* OtherOutputClass = FindObject<UClass>(nullptr, OtherOutputClassPath))
	{
		if (UMoviePipelineSetting* OtherSetting = Config->FindSettingByClass(OtherOutputClass, true))
		{
			Config->RemoveSetting(OtherSetting);
		}
	}
}

void FCGConfigAssembler::ApplyEmissiveSetting(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder)
{
	if (!Config || SmallQueue.MaterialCollection.IsNull())
	{
		return;
	}

	// AOV / ID 渲染不判定自发光：不写材质参数集，直接跳过。
	if (IsSeparateDataTemplate(SmallQueue.Template))
	{
		return;
	}

	// 自发光通道表：旧数据（队列里还没有通道表）回退到单个 "Emissive" 标量，保持旧行为。
	TArray<FString> ChannelNames = SmallQueue.EmissiveChannels;
	if (ChannelNames.Num() == 0)
	{
		ChannelNames.Add(TEXT("Emissive"));
	}

	TArray<FCGEmissiveOverride> Overrides;
	auto BuildUniformOverrides = [&Overrides](const TArray<FString>& InChannelNames, float InValue)
	{
		Overrides.Reset();
		for (const FString& ChannelName : InChannelNames)
		{
			FCGEmissiveOverride Override;
			Override.ParameterName = ChannelName;
			Override.Value = InValue;
			Overrides.Add(Override);
		}
	};

	switch (LightFolder.Kind)
	{
	case ECGLightLayerKind::Normal:
	case ECGLightLayerKind::ColorAll:
		// 普通灯光层 / Color 层：只有勾选「屏蔽灯光层自发光」才写（全部通道 = 0）；不勾选则不写任何参数。
		if (!SmallQueue.bHideLightLayerEmissive)
		{
			return;
		}
		BuildUniformOverrides(ChannelNames, 0.0f);
		break;
	case ECGLightLayerKind::EmissiveNone:
		// EmissiveAll：所有自发光通道都保留（=1），同时不渲染任何灯光层。
		BuildUniformOverrides(ChannelNames, 1.0f);
		break;
	case ECGLightLayerKind::EmissiveChannel:
	{
		// 自发光通道层：只保留自己这个通道（=1），其它通道全部屏蔽（=0）。
		const FString& OwnChannel = LightFolder.ParameterName.IsEmpty() ? LightFolder.FolderName : LightFolder.ParameterName;
		Overrides.Reserve(ChannelNames.Num());
		for (const FString& ChannelName : ChannelNames)
		{
			const bool bOwnChannel = ChannelName.Equals(OwnChannel, ESearchCase::IgnoreCase);
			FCGEmissiveOverride Override;
			Override.ParameterName = ChannelName;
			Override.Value = bOwnChannel ? 1.0f : 0.0f;
			Overrides.Add(Override);
		}
		break;
	}
	default:
		return;
	}

	if (Overrides.Num() == 0)
	{
		return;
	}

	if (UCGEmissiveSetting* EmissiveSetting = Cast<UCGEmissiveSetting>(Config->FindOrAddSettingByClass(UCGEmissiveSetting::StaticClass())))
	{
		EmissiveSetting->Collection = SmallQueue.MaterialCollection;
		EmissiveSetting->Overrides = MoveTemp(Overrides);
	}
}

bool FCGConfigAssembler::ApplyFogHoldoutSetting(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder)
{
	if (!Config)
	{
		return false;
	}

	// AOV / ID 以及 Color/Emissive 等固定层不参与场景 Fog Holdout。
	bool bApplyHoldout = false;
	ECGFogHoldoutFamily Family = ECGFogHoldoutFamily::None;
	if (!IsSeparateDataTemplate(SmallQueue.Template) && LightFolder.Kind == ECGLightLayerKind::Normal)
	{
		Family = ClassifyFogHoldoutLayerName(LightFolder.FolderName);
		if (Family == ECGFogHoldoutFamily::FogT)
		{
			bApplyHoldout = SmallQueue.bHoldoutFogTLayers;
		}
		else if (Family == ECGFogHoldoutFamily::Fog)
		{
			bApplyHoldout = SmallQueue.bHoldoutFogLayers;
		}
	}

	UCGFogHoldoutSetting* ExistingSetting = Cast<UCGFogHoldoutSetting>(
		Config->FindSettingByClass(UCGFogHoldoutSetting::StaticClass(), true));
	if (!bApplyHoldout)
	{
		// 模板若残留旧设置，先移除，避免禁用后仍生效。
		if (ExistingSetting)
		{
			Config->RemoveSetting(ExistingSetting);
		}
		if (Family != ECGFogHoldoutFamily::None)
		{
			UE_LOG(LogCGRenderManager, Log,
				TEXT("[CGRenderManager] Fog Holdout：%s / %s（%s 层），开关未勾选或模板不适用，不启用。"),
				*SmallQueue.QueueName, *LightFolder.FolderName,
				Family == ECGFogHoldoutFamily::FogT ? TEXT("FogT") : TEXT("Fog"));
		}
		return false;
	}

	UCGFogHoldoutSetting* Setting = Cast<UCGFogHoldoutSetting>(
		Config->FindOrAddSettingByClass(UCGFogHoldoutSetting::StaticClass()));
	if (!Setting)
	{
		return false;
	}
	Setting->bApplyHoldout = true;
	Setting->TargetLayerName = LightFolder.FolderName;
	Setting->PreservedActorNames.Reset();
	for (const FCGActorState& State : SmallQueue.Actors)
	{
		const FString ActorName = State.ActorName.TrimStartAndEnd();
		if (!ActorName.IsEmpty())
		{
			Setting->PreservedActorNames.AddUnique(ActorName);
		}
	}

	UE_LOG(LogCGRenderManager, Log,
		TEXT("[CGRenderManager] Fog Holdout：%s / %s（%s 层）启用，跳过角色可见性名单 %d 个。"),
		*SmallQueue.QueueName, *LightFolder.FolderName,
		Family == ECGFogHoldoutFamily::FogT ? TEXT("FogT") : TEXT("Fog"),
		Setting->PreservedActorNames.Num());
	return true;
}

void FCGConfigAssembler::ApplyAccumulatorAlpha(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue, bool bFogHoldoutActive)
{
	// 默认不勾选：不覆盖 MRQ 主设置里「渲染（延迟渲染 / 路径追踪器）→ 累加器包含透明度」。
	// 但 Fog Holdout 的“黑色本体 + Alpha 0”依赖累加器输出透明度，因此 Holdout 生效的 Job 必须自动开启。
	if (!Config || (!SmallQueue.bAccumulatorIncludesAlpha && !bFogHoldoutActive))
	{
		return;
	}

	// 延迟渲染与路径追踪的 Pass 都派生自 UMoviePipelineDeferredPassBase，统一按基类查找。
	TArray<UMoviePipelineDeferredPassBase*> Passes = Config->FindSettings<UMoviePipelineDeferredPassBase>(true);
	for (UMoviePipelineDeferredPassBase* Pass : Passes)
	{
		if (Pass)
		{
			Pass->bAccumulatorIncludesAlpha = true;
		}
	}

	if (bFogHoldoutActive)
	{
		UE_LOG(LogCGRenderManager, Log,
			TEXT("[CGRenderManager] Fog Holdout：自动开启累加器包含透明度，覆盖 %d 个 Pass 为 True。"),
			Passes.Num());
	}
	else
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[CGRenderManager] 累加器包含透明度：已勾选，覆盖 %d 个 Pass 为 True。"), Passes.Num());
	}
}
