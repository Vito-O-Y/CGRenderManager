#include "SCGMainWindow.h"

#include "SCGUIIncludes.h"
#include "MoviePipelineDeferredPasses.h"

#define LOCTEXT_NAMESPACE "SCGMainWindow"

FString SCGMainWindow::ResolveBaseOutputDir() const
{
	FString Base = RenderSettings.Output.OutputRoot;
	if (Base.IsEmpty())
	{
		Base = FPaths::Combine(FPaths::ProjectDir(), TEXT("Render"));
	}
	else if (FPaths::IsRelative(Base))
	{
		Base = FPaths::Combine(FPaths::ProjectDir(), Base);
	}
	return Base;
}

TSharedRef<SWidget> SCGMainWindow::MakeSubmitPage()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakePageHeader(
				LOCTEXT("RenderQueueTitle", "提交渲染"),
				LOCTEXT("ShortcutHint", "检查镜头与小队列任务，生成原生 MRQ Job 并执行渲染；快捷键 F12"))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 12)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
			.Padding(FMargin(14.0f, 10.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(LOCTEXT("SubmitWorkspaceTitle", "渲染任务控制台"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
						.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
					[
						SNew(STextBlock).Text(LOCTEXT("SubmitWorkspaceHint", "提交前请确认镜头启用状态、灯光拆解队列及输出目录。"))
						.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0, 0, 0)
				[
					SNew(SButton)
					.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Primary"))
					.Text(LOCTEXT("SubmitQueue", "提交队列"))
					.ToolTipText(LOCTEXT("SubmitQueueTip", "清空 MRQ 队列、按勾选项生成 Job 并开始渲染；渲染进行中不可用"))
					.IsEnabled_Lambda([this]() { return !IsRenderInProgress(); })
					.OnClicked(this, &SCGMainWindow::OnGenerateMRQJobs)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0, 0, 0)
				[
					SNew(SButton)
					.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Secondary"))
					.Text(LOCTEXT("RetryFailed", "重试失败"))
					.ToolTipText(LOCTEXT("RetryFailedTip", "只保留失败的 Job 重新渲染；渲染进行中不可用"))
					.IsEnabled_Lambda([this]() { return !IsRenderInProgress(); })
					.OnClicked(this, &SCGMainWindow::OnRetryFailedJobs)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0, 0, 0)
				[
					SNew(SButton)
					.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Quiet"))
					.Text(LOCTEXT("OpenMovieRenderQueue", "打开 MRQ 队列"))
					.OnClicked(this, &SCGMainWindow::OnOpenMovieRenderQueue)
				]
			]
		]
		+ SVerticalBox::Slot().FillHeight(1.0f)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
			.Padding(FMargin(14.0f, 12.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
				[
					SNew(STextBlock).Text(LOCTEXT("SubmitListTitle", "任务清单 / 执行状态"))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
					.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
				]
				+ SVerticalBox::Slot().FillHeight(1.0f)
				[
					SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel"))
				.Padding(FMargin(8.0f))
				[
					SNew(SScrollBox)
					+ SScrollBox::Slot()
					[ SAssignNew(SubmitList, SVerticalBox) ]
				]
				]
			]
		];
}

void SCGMainWindow::RefreshSubmitStatuses()
{
	for (const FCGQueueJobRow& Row : SubmitJobRows)
	{
		TSharedPtr<STextBlock>* Text = SubmitStatusTexts.Find(Row.Name);
		if (Text && Text->IsValid())
		{
			(*Text)->SetText(FText::FromString(Row.Status));
			(*Text)->SetColorAndOpacity(FSlateColor(Row.Color));
		}
	}
}
void SCGMainWindow::BindJobCallbacks(UMoviePipelinePIEExecutor* Executor)
{
	if (!Executor)
	{
		return;
	}

	TWeakPtr<SWidget> WeakSelf = SharedThis(this);

	Executor->OnIndividualJobStarted().AddLambda([WeakSelf](UMoviePipelineExecutorJob* Job)
	{
		TSharedPtr<SCGMainWindow> Self = StaticCastSharedPtr<SCGMainWindow>(WeakSelf.Pin());
		if (!Self.IsValid() || !Job)
		{
			return;
		}
		for (FCGQueueJobRow& Row : Self->SubmitJobRows)
		{
			if (Row.Name == Job->JobName)
			{
				Row.Status = TEXT("渲染中");
				Row.Color = FLinearColor(0.3f, 0.6f, 1.0f, 1.0f);
			}
		}
		Self->RefreshSubmitStatuses();
	});

	Executor->OnIndividualJobWorkFinished().AddLambda([WeakSelf](FMoviePipelineOutputData Data)
	{
		TSharedPtr<SCGMainWindow> Self = StaticCastSharedPtr<SCGMainWindow>(WeakSelf.Pin());
		if (!Self.IsValid() || !Data.Job)
		{
			return;
		}
		for (FCGQueueJobRow& Row : Self->SubmitJobRows)
		{
			if (Row.Name == Data.Job->JobName)
			{
				Row.Status = Data.bSuccess ? TEXT("渲染完成") : TEXT("渲染失败");
				Row.Color = Data.bSuccess
					? FLinearColor(0.35f, 0.85f, 0.35f, 1.0f)
					: FLinearColor(0.95f, 0.3f, 0.3f, 1.0f);
			}
		}
		Self->RefreshSubmitStatuses();
	});

	// 整体结束（含 ESC 取消）：未完成的 Job 统一标记失败。
	Executor->OnExecutorFinished().AddLambda([WeakSelf](UMoviePipelineExecutorBase*, bool bSuccess)
	{
		TSharedPtr<SCGMainWindow> Self = StaticCastSharedPtr<SCGMainWindow>(WeakSelf.Pin());
		if (!Self.IsValid())
		{
			return;
		}

		if (!bSuccess)
		{
			for (FCGQueueJobRow& Row : Self->SubmitJobRows)
			{
				if (Row.Status != TEXT("渲染完成"))
				{
					Row.Status = TEXT("渲染失败");
					Row.Color = FLinearColor(0.95f, 0.3f, 0.3f, 1.0f);
				}
			}
		}

		Self->RefreshSubmitStatuses();
	});
}

void SCGMainWindow::RebuildSubmitList()
{
	if (!SubmitList.IsValid())
	{
		return;
	}

	SubmitList->ClearChildren();
	SubmitStatusTexts.Reset();

	UMoviePipelineQueue* Queue = nullptr;
	if (GEditor)
	{
		if (UMoviePipelineQueueSubsystem* QueueSubsystem = GEditor->GetEditorSubsystem<UMoviePipelineQueueSubsystem>())
		{
			Queue = QueueSubsystem->GetQueue();
		}
	}

	const FString BaseDir = ResolveBaseOutputDir();

	for (const TSharedPtr<FCGRenderManagerShot>& Shot : Shots)
	{
		if (!Shot.IsValid())
		{
			continue;
		}

		const TArray<FCGSmallQueue>* Queues = LightingQueues.Find(Shot->ShotNumber);
		const int32 TemplateCount = Queues ? Queues->Num() : 0;
		const FString ShotDir = FPaths::Combine(BaseDir, Shot->ShotNumber);

		SubmitList->AddSlot().AutoHeight().Padding(0, 8, 0, 0)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
			.Padding(FMargin(12.0f, 9.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.3f)
				[ SNew(STextBlock).Text(FText::FromString(Shot->ShotNumber)).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section")).ColorAndOpacity(FCGUIStyle::ColorTextPrimary()) ]
				+ SHorizontalBox::Slot().FillWidth(0.25f)
				[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d 个小队列"), TemplateCount))).ColorAndOpacity(FCGUIStyle::ColorTextSecondary()) ]
				+ SHorizontalBox::Slot().FillWidth(0.45f).VAlign(VAlign_Center)
				[
					SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Center)
					[
						SNew(SButton)
						.ButtonStyle(FAppStyle::Get(), "SimpleButton")
						.ContentPadding(FMargin(0.0f))
						.OnClicked_Lambda([ShotDir]()
						{
							const FString FullDir = FPaths::ConvertRelativePathToFull(ShotDir);
							IFileManager::Get().MakeDirectory(*FullDir, true);
							FPlatformProcess::ExploreFolder(*FullDir);
							return FReply::Handled();
						})
						[
							SNew(STextBlock)
							.Text(FText::FromString(ShotDir))
							.ColorAndOpacity(FSlateColor(FCGUIStyle::ColorAccent()))
						]
					]
				]
			]
		];

		for (const FCGQueueJobRow& Row : SubmitJobRows)
		{
			// 精确按镜头编号分组：前缀匹配会让 Shot001 命中 Shot0010 的 Job。
			if (Row.ShotNumber != Shot->ShotNumber)
			{
				continue;
			}

			TSharedPtr<STextBlock> StatusText;

			SubmitList->AddSlot().AutoHeight().Padding(24.0f, 2.0f, 0.0f, 0.0f)
			[
				SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel"))
				.Padding(FMargin(10.0f, 5.0f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.3f).VAlign(VAlign_Center)
					[ SNew(STextBlock).Text(FText::FromString(Row.LayerName)).ColorAndOpacity(FCGUIStyle::ColorTextPrimary()) ]
					+ SHorizontalBox::Slot().FillWidth(0.25f).VAlign(VAlign_Center)
					[ SAssignNew(StatusText, STextBlock).Text(FText::FromString(Row.Status)).ColorAndOpacity(FSlateColor(Row.Color)) ]
				]
			];

			if (StatusText.IsValid())
			{
				SubmitStatusTexts.Add(Row.Name, StatusText);
			}
		}
	}
}


UMoviePipelinePrimaryConfig* SCGMainWindow::MakeJobTemplateConfig(ECGQueueTemplate Template)
{
	const int32 TemplateIndex = static_cast<int32>(Template);
	if (!RenderSettings.Templates.IsValidIndex(TemplateIndex))
	{
		return nullptr;
	}

	const FString& ConfigPath = RenderSettings.Templates[TemplateIndex].SourceConfigPath;
	if (ConfigPath.IsEmpty())
	{
		return nullptr;
	}

	return Cast<UMoviePipelinePrimaryConfig>(FSoftObjectPath(ConfigPath).TryLoad());
}

void SCGMainWindow::ApplyObjectIdTypeSetting(UMoviePipelinePrimaryConfig* Config, ECGAOVIdType IdType)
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

void SCGMainWindow::ApplyIsolationSettings(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder)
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

void SCGMainWindow::ApplyOutputSettings(UMoviePipelinePrimaryConfig* Config, const TSharedPtr<FCGRenderManagerShot>& Shot, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder)
{
	if (!Config || !Shot.IsValid())
	{
		return;
	}

	const bool bAOVQueue = IsAOVTemplate(SmallQueue.Template);

	const FCGGlobalOutputSettings& Output = RenderSettings.Output;
	FString BaseDir = ResolveBaseOutputDir();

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
			// 灯光层所属的 _Light 大文件夹；固定层（Color / Emissive / AOV）没有大文件夹，自动跳过。
			Part = LightFolder.ParentFolder;
			if (Part.IsEmpty() && LightFolder.Kind == ECGLightLayerKind::Normal)
			{
				// 旧版 LightingData.json 没有记录大文件夹，提示重新扫描一次即可补上。
				UE_LOG(LogCGRenderManager, Warning,
					TEXT("[CGRenderManager] 镜头 %s 的灯光层 \"%s\" 没有记录大文件夹，文件名中的「大文件夹」段会被跳过。请在灯光拆解页重新「扫描关卡/定序器」。"),
					*Shot->ShotNumber, *LightFolder.FolderName);
			}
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
					if (!Shot->Keyframes.TrimStartAndEnd().IsEmpty())
					{
						UE_LOG(LogCGRenderManager, Warning,
							TEXT("[CGRenderManager] 镜头 %s 的关键帧 \"%s\" 无效，改为跟随 Sequencer 帧段。"),
							*Shot->ShotNumber, *Shot->Keyframes);
					}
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
			if (SourceResolution.X <= 0 || SourceResolution.Y <= 0)
			{
				UE_LOG(LogCGRenderManager, Warning,
					TEXT("[CGRenderManager] 镜头 %s 的输出分辨率无效（%dx%d），已跳过「半尺寸」。"),
					*Shot->ShotNumber, SourceResolution.X, SourceResolution.Y);
			}
			else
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

void SCGMainWindow::ApplyEmissiveSetting(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder)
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
		bool bOwnChannelFound = false;
		Overrides.Reserve(ChannelNames.Num());
		for (const FString& ChannelName : ChannelNames)
		{
			const bool bOwnChannel = ChannelName.Equals(OwnChannel, ESearchCase::IgnoreCase);
			bOwnChannelFound |= bOwnChannel;
			FCGEmissiveOverride Override;
			Override.ParameterName = ChannelName;
			Override.Value = bOwnChannel ? 1.0f : 0.0f;
			Overrides.Add(Override);
		}
		if (!bOwnChannelFound)
		{
			UE_LOG(LogCGRenderManager, Warning,
				TEXT("[CGRenderManager] 自发光通道层「%s」在材质参数集的通道表里找不到同名参数（可能已被改名/删除）：本 Job 该层的所有自发光通道都为 0，请重新扫描。"),
				*OwnChannel);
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

void SCGMainWindow::ApplyAccumulatorAlpha(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue)
{
	// 默认不勾选：不覆盖 MRQ 主设置里「渲染（延迟渲染 / 路径追踪器）→ 累加器包含透明度」。
	if (!Config || !SmallQueue.bAccumulatorIncludesAlpha)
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

	UE_LOG(LogCGRenderManager, Log, TEXT("[CGRenderManager] 累加器包含透明度：已勾选，覆盖 %d 个 Pass 为 True。"), Passes.Num());
}

bool SCGMainWindow::IsRenderInProgress() const
{
	const UMoviePipelineQueueSubsystem* QueueSubsystem = GEditor ? GEditor->GetEditorSubsystem<UMoviePipelineQueueSubsystem>() : nullptr;
	if (!QueueSubsystem)
	{
		return false;
	}

	// 执行器存在即表示队列还在跑（含 finalize/收尾阶段）；此时 DeleteAllJobs 会直接打断它。
	return QueueSubsystem->GetActiveExecutor() != nullptr;
}

FReply SCGMainWindow::OnGenerateMRQJobs(){
	if (!GEditor)
	{
		return FReply::Handled();
	}

	// 渲染进行中禁止重建队列：本函数第一件事就是 DeleteAllJobs，会打断正在运行的渲染。
	if (IsRenderInProgress())
	{
		UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 渲染进行中，忽略本次提交（避免打断当前队列）。"));
		return FReply::Handled();
	}

	UMoviePipelineQueueSubsystem* QueueSubsystem = GEditor->GetEditorSubsystem<UMoviePipelineQueueSubsystem>();
	UMoviePipelineQueue* Queue = QueueSubsystem ? QueueSubsystem->GetQueue() : nullptr;
	if (!Queue)
	{
		return FReply::Handled();
	}

	Queue->DeleteAllJobs();
	SubmitJobRows.Reset();

	int32 JobCount = 0;
	for (const TSharedPtr<FCGRenderManagerShot>& Shot : Shots)
	{
		if (!Shot.IsValid() || !Shot->bEnabled)
		{
			continue;
		}

		TArray<FCGSmallQueue>* Queues = LightingQueues.Find(Shot->ShotNumber);
		if (!Queues)
		{
			continue;
		}

		for (const FCGSmallQueue& SmallQueue : *Queues)
		{
			if (!SmallQueue.bEnabled)
			{
				continue;
			}

			const bool bAOVQueue = IsAOVTemplate(SmallQueue.Template);
			const bool bIDQueue = IsIDTemplate(SmallQueue.Template);

			// AOV 使用独立数据，不再回退 Lumen/路径追踪的开关；空数据时提示重新扫描，避免静默无隔离。
			if (bAOVQueue && SmallQueue.AOVSublevels.Num() == 0 && SmallQueue.AOVActors.Num() == 0
				&& (SmallQueue.Sublevels.Num() > 0 || SmallQueue.Actors.Num() > 0))
			{
				UE_LOG(LogCGRenderManager, Warning,
					TEXT("[CGRenderManager] 镜头 %s / 小队列 \"%s\" 使用 AOV 模板，但 AOV 的子关卡与角色数据为空：本 Job 不应用子关卡/角色隔离。请切到 AOV 模板后重新「扫描关卡/定序器」。"),
					*Shot->ShotNumber, *SmallQueue.QueueName);
			}
			// ID 同样使用独立数据：空数据时提示重新扫描，避免静默无隔离。
			if (bIDQueue && SmallQueue.IDSublevels.Num() == 0 && SmallQueue.IDActors.Num() == 0
				&& (SmallQueue.Sublevels.Num() > 0 || SmallQueue.Actors.Num() > 0))
			{
				UE_LOG(LogCGRenderManager, Warning,
					TEXT("[CGRenderManager] 镜头 %s / 小队列「%s」使用 ID 模板，但 ID 的子关卡与角色数据为空：本 Job 不应用子关卡/角色隔离。请切到 ID 模板后重新「扫描关卡/定序器」。"),
					*Shot->ShotNumber, *SmallQueue.QueueName);
			}
			const TArray<FCGLightFolderState>& QueueLightFolders = bAOVQueue ? SmallQueue.AOVLightFolders : (bIDQueue ? SmallQueue.IDLightFolders : SmallQueue.LightFolders);

			// 文件名与输出目录都不含灯光层时，同一队列的多个灯光层会写到同名文件互相覆盖。
			int32 EnabledLayerCount = 0;
			for (const FCGLightFolderState& Layer : QueueLightFolders)
			{
				if (Layer.bEnabled && Layer.ActorCount != 0)
				{
					++EnabledLayerCount;
				}
			}
			if (EnabledLayerCount > 1 && !RenderSettings.Output.Naming.bNameSmallFolder && !RenderSettings.Output.Naming.bFolderSmallFolder)
			{
				UE_LOG(LogCGRenderManager, Warning,
					TEXT("[CGRenderManager] 镜头 %s / 小队列 \"%s\"：文件名与输出目录都不含灯光层，%d 个灯光层会写入同名文件并互相覆盖。请在「文件名组合」或「文件夹层级」中勾选「小文件夹」。"),
					*Shot->ShotNumber, *SmallQueue.QueueName, EnabledLayerCount);
			}

			for (const FCGLightFolderState& LightFolder : QueueLightFolders)
			{
				// 未勾选或空文件夹（扫描到 0 个 Actor）不渲染。
				if (!LightFolder.bEnabled || LightFolder.ActorCount == 0)
				{
					continue;
				}

				UMoviePipelineExecutorJob* Job = Queue->AllocateNewJob(UMoviePipelineExecutorJob::StaticClass());
				if (!Job)
				{
					continue;
				}

				Job->JobName = FString::Printf(TEXT("%s_%s_%s"), *Shot->ShotNumber, *SmallQueue.QueueName, *LightFolder.FolderName);
				Job->UserData = bAOVQueue ? FString() : LightFolder.FolderName;
				Job->Sequence = SmallQueue.Sequence.ToSoftObjectPath();
				Job->Map = SmallQueue.Level.ToSoftObjectPath();

				UMoviePipelinePrimaryConfig* TemplateConfig = MakeJobTemplateConfig(SmallQueue.Template);
				if (!TemplateConfig)
				{
					// 模板未配置：回收该 Job，避免队列里留下无法渲染的空配置条目。
					Queue->DeleteJob(Job);
					continue;
				}
				Job->SetConfiguration(TemplateConfig);

				UMoviePipelinePrimaryConfig* Config = Job->GetConfiguration();
				if (!Config)
				{
					// 配置复制失败：同样回收，不让残 Job 进入渲染队列。
					Queue->DeleteJob(Job);
					continue;
				}

				if (bAOVQueue)
				{
					ApplyObjectIdTypeSetting(Config, SmallQueue.AOVIdType);
				}
				else if (bIDQueue)
				{
					ApplyObjectIdTypeSetting(Config, SmallQueue.IDIdType);
				}
				ApplyIsolationSettings(Config, SmallQueue, LightFolder);
				ApplyEmissiveSetting(Config, SmallQueue, LightFolder);
				ApplyAccumulatorAlpha(Config, SmallQueue);
				ApplyOutputSettings(Config, Shot, SmallQueue, LightFolder);

				// Job 归属在生成时就记录下来，避免后续按名字前缀反推（Shot001 会串到 Shot0010）。
				FCGQueueJobRow Row;
				Row.Name = Job->JobName;
				Row.ShotNumber = Shot->ShotNumber;
				Row.LayerName = FString::Printf(TEXT("%s_%s"), *SmallQueue.QueueName, *LightFolder.FolderName);
				SubmitJobRows.Add(Row);

				++JobCount;
			}
		}
	}

	// 结构变化：重建一次列表，之后由 ticker 增量刷新状态。
	RebuildSubmitList();

	if (JobCount > 0)
	{
		UMoviePipelineExecutorBase* Executor = QueueSubsystem->RenderQueueWithExecutor(UMoviePipelinePIEExecutor::StaticClass());
		if (UMoviePipelinePIEExecutor* PIEExecutor = Cast<UMoviePipelinePIEExecutor>(Executor))
		{
			BindJobCallbacks(PIEExecutor);
		}
	}

	return FReply::Handled();
}


FReply SCGMainWindow::OnOpenMovieRenderQueue()
{
	FGlobalTabmanager::Get()->TryInvokeTab(FName(TEXT("MoviePipelineQueue")));
	return FReply::Handled();
}

FReply SCGMainWindow::OnRetryFailedJobs()
{
	if (!GEditor)
	{
		return FReply::Handled();
	}

	// 渲染进行中：本函数会删除队列里未失败的 Job，等于打断当前渲染。
	if (IsRenderInProgress())
	{
		UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 渲染进行中，等当前队列结束后再重试失败项。"));
		return FReply::Handled();
	}

	TSet<FString> FailedNames;
	for (const FCGQueueJobRow& Row : SubmitJobRows)
	{
		if (Row.Status == TEXT("渲染失败"))
		{
			FailedNames.Add(Row.Name);
		}
	}

	if (FailedNames.Num() == 0)
	{
		return FReply::Handled();
	}

	UMoviePipelineQueueSubsystem* QueueSubsystem = GEditor->GetEditorSubsystem<UMoviePipelineQueueSubsystem>();
	UMoviePipelineQueue* Queue = QueueSubsystem ? QueueSubsystem->GetQueue() : nullptr;
	if (!Queue)
	{
		return FReply::Handled();
	}

	// 只保留失败的 Job，重新渲染。
	TArray<UMoviePipelineExecutorJob*> Jobs = Queue->GetJobs();
	for (UMoviePipelineExecutorJob* Job : Jobs)
	{
		if (Job && !FailedNames.Contains(Job->JobName))
		{
			Queue->DeleteJob(Job);
		}
	}

	// 只保留失败行：清空已完成/已取消的条目。
	SubmitJobRows.RemoveAll([](const FCGQueueJobRow& Row)
	{
		return Row.Status != TEXT("渲染失败");
	});

	for (FCGQueueJobRow& Row : SubmitJobRows)
	{
		Row.Status = TEXT("排队中");
		Row.Color = FLinearColor(0.55f, 0.55f, 0.55f, 1.0f);
	}

	if (UMoviePipelineExecutorBase* Executor = QueueSubsystem->RenderQueueWithExecutor(UMoviePipelinePIEExecutor::StaticClass()))
	{
		if (UMoviePipelinePIEExecutor* PIEExecutor = Cast<UMoviePipelinePIEExecutor>(Executor))
		{
			BindJobCallbacks(PIEExecutor);
		}
	}

	RebuildSubmitList();
	return FReply::Handled();
}


#undef LOCTEXT_NAMESPACE
