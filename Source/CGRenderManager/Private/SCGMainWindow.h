#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "CGShotData.h"
#include "CGRenderSettingsData.h"
#include "CGLightingData.h"

class SWidgetSwitcher;
class SVerticalBox;
class SBorder;
class IDetailsView;
class UCGOutputSettingsObject;
class UCGConfigTemplatesObject;
class UCGSceneEmissiveObject;
class UCGLightRenameObject;
class UMoviePipelinePIEExecutor;
class UMoviePipelinePrimaryConfig;
struct FPropertyChangedEvent;
class AActor;
class UWorld;
class ULevelSequence;
class UMaterialParameterCollection;

class SCGMainWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCGMainWindow) {}
	SLATE_END_ARGS()

	SCGMainWindow();
	virtual ~SCGMainWindow();

	void Construct(const FArguments& InArgs);

private:
	enum class EPage : int32
	{
		Shots = 0,
		RenderSettings,
		LightRename,
		Layers,
		Submit
	};

	void SetActivePage(EPage NewPage);
	void CreateDetailViews();
	TSharedRef<SWidget> MakeSidebar();
	TSharedRef<SWidget> MakeNavigationButton(const FText& Label, EPage Page);
	TSharedRef<SWidget> MakePageHeader(const FText& Title, const FText& Description);

	// 镜头管理：项目内 JSON 持久化。
	TSharedRef<SWidget> MakeShotsPage();
	void LoadShots();
	bool SaveShots();
	void AddShot();
	void DeleteShot(const TSharedPtr<FCGRenderManagerShot>& Shot);
	void RebuildShotList();
	TSharedRef<SWidget> MakeShotRow(const TSharedPtr<FCGRenderManagerShot>& Shot);
	/** 镜头帧范围模式按钮（默认/自定义帧/关键帧）：三段分段控件里的单个按钮，选中与未选中两套样式。 */
	TSharedRef<SWidget> MakeShotFrameModeButton(const TSharedPtr<FCGRenderManagerShot>& Shot, ECGFrameMode Mode, const FText& Label);
	/** 镜头卡首行右侧的「帧范围模式：」标签 + 三段分段控件。 */
	TSharedRef<SWidget> MakeShotModeSegment(const TSharedPtr<FCGRenderManagerShot>& Shot);
	/** 镜头卡底行左侧的「生效范围」提示（无提示时返回 SNullWidget）。 */
	TSharedRef<SWidget> MakeShotRangeTip(const TSharedPtr<FCGRenderManagerShot>& Shot);
	/** 镜头卡底行：生效范围提示（左）+ 删除按钮（右）。 */
	TSharedRef<SWidget> MakeShotFooterRow(const TSharedPtr<FCGRenderManagerShot>& Shot);
	/** 删除原地确认条：替换底行显示，确认后才真正删除镜头。 */
	TSharedRef<SWidget> MakeShotDeleteConfirmRow(const TSharedPtr<FCGRenderManagerShot>& Shot);
	TSharedRef<SWidget> MakeShotFieldsRow(const TSharedPtr<FCGRenderManagerShot>& Shot);
	TSharedRef<SWidget> MakeShotNumberField(const TSharedPtr<FCGRenderManagerShot>& Shot);
	TSharedRef<SWidget> MakeShotFrameField(const TSharedPtr<FCGRenderManagerShot>& Shot, bool bStartFrame);
	TSharedRef<SWidget> MakeShotKeyframeField(const TSharedPtr<FCGRenderManagerShot>& Shot);

	// 渲染参数：Dark Studio Slate 面板 + UE 原生资产选择器。
	TSharedRef<SWidget> MakeRenderSettingsPage();
	void RebuildRenderSettings();
	TSharedRef<SWidget> MakeConfigTemplatesSection();
	TSharedRef<SWidget> MakeOutputSection();
	void LoadSettings();
	bool SaveSettings();

	// 配置模板与 JSON 数据同步。
	void OnTemplateSettingsChanged(const FPropertyChangedEvent& PropertyChangedEvent);
	void SyncTemplatesObjectFromSettings();
	void SyncSettingsFromTemplatesObject();

	// 输出与 JSON 数据同步。
	void OnOutputSettingsChanged(const FPropertyChangedEvent& PropertyChangedEvent);
	void SyncOutputObjectFromSettings();
	void SyncSettingsFromOutputObject();

	// 灯光改名：命名规则面板 + 扫描 / 改名按钮（当前仅界面）。
	TSharedRef<SWidget> MakeLightRenamePage();
	FReply OnScanLightsClicked();
	FReply OnRenameLightsClicked();
	void RebuildLightRenameList();

	// 灯光拆解：镜头 -> 小队列 -> Level / 可见性。
	TSharedRef<SWidget> MakeLightingPage();
	void LoadLighting();
	bool SaveLighting();
	void RebuildLightingShotList();
	void RebuildLightingQueueList();

	/** 详情页数据视图：模板（Lumen/路径追踪 / AOV / ID）决定读取哪一套数据。 */
	struct FCGLightingDetailView
	{
		bool bAOV = false;
		bool bID = false;
		TArray<FCGActorState>* Actors = nullptr;
		TArray<FCGSublevelState>* Sublevels = nullptr;
		TArray<FCGLightFolderState>* Folders = nullptr;
	};

	FCGLightingDetailView ResolveLightingDetailView(FCGSmallQueue& Queue);
	void RebuildLightingDetail();
	TSharedRef<SWidget> MakeLightingArea(const FText& Title, TSharedRef<SWidget> Body, const FString& StateKey);
	/** Dark Studio 风格的折叠分区：标题行由调用方提供（可带计数徽标 / 按钮），展开状态沿用 CGUIState。 */
	TSharedRef<SWidget> MakeLightingExpandable(TSharedRef<SWidget> HeaderContent, TSharedRef<SWidget> Body, const FString& StateKey, bool bDefaultExpanded = true);
	TSharedRef<SWidget> MakeLightingToggleRow(const FString& Label, bool* Value);
	TSharedRef<SWidget> MakeLightingActorArea(const FCGLightingDetailView& View);
	/** 重建「角色可见性」的批量按钮行与角色行（按搜索词过滤），搜索框本身不重建，保持输入焦点。 */
	void RebuildLightingActorRows();
	/** 把当前可见列表里给定下标的角色统一设为某状态，并保存/重建。 */
	void ApplyBulkActorVisibility(const TArray<int32>& Indices, ECGActorVisibility State);
	/** 角色行上的单状态按钮（可见/仅阴影/完全隐藏/坚持），四个状态共用同一套高亮与点击逻辑。 */
	TSharedRef<SWidget> MakeActorStateButton(int32 ActorIndex, ECGActorVisibility State, const FText& Label, const FText& Tip);
	TSharedRef<SWidget> MakeLightingFolderArea(const FCGLightingDetailView& View, FCGSmallQueue& Queue);
	TSharedRef<SWidget> MakeLightingSublevelArea(const FCGLightingDetailView& View);
	/** 按名字归类灯光的规则编辑区（规则文字 → 目标灯光层）。 */
	TSharedRef<SWidget> MakeLightingNameRuleArea(FCGSmallQueue& Queue);
	/** 名字归类规则改动后：保存；关卡已指定就重扫（层列表立即反映规则），再重建详情面板。 */
	void RefreshAfterLightNameRuleChanged();
	void SelectLightingShot(int32 ShotIndex);
	void SelectLightingQueue(int32 QueueIndex);
	FReply OnAddLightingQueueClicked();
	FReply OnRemoveLightingQueueClicked();
	FReply OnCopyLightingQueueClicked(int32 QueueIndex);

	/** 小队列拖动排序：把 FromIndex 移到 ToIndex 位置（ToIndex 为移除后插入位置）。 */
	void MoveLightingQueue(int32 FromIndex, int32 ToIndex);
	FReply OnScanLightingClicked();
	/** 扫描当前小队列（关卡 + 定序器）并保存、重建详情；bAutoCreateNameRules 只在用户点「扫描关卡/定序器」时为真。 */
	FReply ScanLightingQueue(bool bAutoCreateNameRules);
	void ScanSublevelsAndFolders(UWorld* SceneWorld, FCGSmallQueue& Queue, ECGQueueTemplate Template, bool bAutoCreateNameRules);

	/** 定序器扫描的中间状态。 */
	struct FCGActorScanContext
	{
		ULevelSequence* Sequence = nullptr;
		UWorld* ContextWorld = nullptr;
		TArray<FCGActorState> Actors;
		int32 BindingCount = 0;
		/** 直接跳过的摄像机绑定数（摄像机不进「角色可见性」）。 */
		int32 SkippedCameras = 0;
		/** 停用并禁用评估的绑定数（不参与求值，也不进「角色可见性」）。 */
		int32 SkippedDeactivated = 0;
		/** 判定为角色却取不到名字的绑定（诊断用）。 */
		TArray<FString> UnresolvedBindingNames;
	};

	void ScanActors(ULevelSequence* Sequence, UWorld* ContextWorld, FCGSmallQueue& Queue, ECGQueueTemplate Template);
	void CollectBoundActors(FCGActorScanContext& Context);
	void SyncActorStates(FCGSmallQueue& Queue, ECGQueueTemplate Template, const TArray<FCGActorState>& ScannedActors);
	FCGSmallQueue* GetSelectedQueue();
	void ApplyQueueNamePreset(const FString& ShotNumber, int32 QueueIndex, const FString& Name);
	void SyncSceneEmissiveFromQueue();
	void OnSceneEmissiveChanged(const FPropertyChangedEvent& PropertyChangedEvent);
	/** 重扫当前小队列材质参数集里的自发光通道（Emissive* 标量参数），并补齐/移除对应的 EmissiveChannel 固定层。返回是否有变化。 */
	bool RefreshEmissiveChannels(FCGSmallQueue& Queue);

	// 提交渲染：生成 MRQ Job。
	TSharedRef<SWidget> MakeSubmitPage();
	void RebuildSubmitList();
	FString ResolveBaseOutputDir() const;
	FReply OnGenerateMRQJobs();
	/** MRQ 队列是否仍在渲染（含收尾）。渲染期间禁止重新生成 Job —— 会清空并打断当前队列。 */
	bool IsRenderInProgress() const;
	FReply OnRetryFailedJobs();
	UMoviePipelinePrimaryConfig* MakeJobTemplateConfig(ECGQueueTemplate Template);
	void ApplyObjectIdTypeSetting(UMoviePipelinePrimaryConfig* Config, ECGAOVIdType IdType);
	void ApplyIsolationSettings(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder);
	void ApplyOutputSettings(UMoviePipelinePrimaryConfig* Config, const TSharedPtr<FCGRenderManagerShot>& Shot, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder);
	void ApplyEmissiveSetting(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder);
	/** 勾选「累加器包含透明度」时，把延迟渲染/路径追踪 Pass 的该参数覆盖为 True；未勾选不写。 */
	void ApplyAccumulatorAlpha(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue);
	void BindJobCallbacks(UMoviePipelinePIEExecutor* Executor);

	struct FCGQueueJobRow
	{
		FString Name;
		/** 所属镜头编号：Job 生成时记录，用于列表精确分组（不再按名字前缀反推）。 */
		FString ShotNumber;
		/** 展示用灯光层名（小队列名_灯光层）。 */
		FString LayerName;
		FString Status = TEXT("排队中");
		FLinearColor Color = FLinearColor(0.55f, 0.55f, 0.55f, 1.0f);
	};
	TArray<FCGQueueJobRow> SubmitJobRows;
	FReply OnOpenMovieRenderQueue();
	/** 提交清单里单个 Job 行需要增量刷新的控件（状态胶囊、失败底色与左侧竖条）。 */
	struct FCGSubmitJobWidgets
	{
		TSharedPtr<STextBlock> StatusText;
		TSharedPtr<STextBlock> StatusIcon;
		TSharedPtr<SBorder> StatusBadge;
		TSharedPtr<SBorder> RowBorder;
		TSharedPtr<SBorder> FailStrip;
	};
	TMap<FString, FCGSubmitJobWidgets> SubmitJobWidgets;
	/** 每个镜头标题右侧的「N 完成 · M 失败」汇总控件。 */
	struct FCGSubmitShotSummaryWidgets
	{
		TSharedPtr<STextBlock> DoneText;
		TSharedPtr<STextBlock> SeparatorText;
		TSharedPtr<STextBlock> FailedText;
	};
	TMap<FString, FCGSubmitShotSummaryWidgets> SubmitShotSummaries;
	TSharedPtr<STextBlock> SubmitCountText;
	TSharedPtr<SWidget> SubmitRetryScope;
	TSharedPtr<STextBlock> SubmitRetryFailedText;
	TSharedPtr<STextBlock> SubmitRetryDoneText;

	EPage ActivePage = EPage::Shots;
	TSharedPtr<SWidgetSwitcher> PageSwitcher;
	TSharedPtr<SVerticalBox> ShotListBox;
	TArray<TSharedPtr<FCGRenderManagerShot>> Shots;
	/** 正在等待「删除镜头」二次确认的镜头；只改界面状态，不写入 JSON。 */
	TWeakPtr<FCGRenderManagerShot> PendingDeleteShot;

	FCGRenderSettings RenderSettings;
	TSharedPtr<SVerticalBox> RenderSettingsRoot;

	UCGConfigTemplatesObject* TemplatesObject = nullptr;

	UCGOutputSettingsObject* OutputSettingsObject = nullptr;

	UCGSceneEmissiveObject* SceneEmissiveObject = nullptr;
	TSharedPtr<IDetailsView> SceneEmissiveDetailsView;

	// 灯光改名（扫描结果树 + 命名规则）
	UCGLightRenameObject* LightRenameObject = nullptr;
	TSharedPtr<SVerticalBox> LightRenameListBox;
	/** 是否点过「扫描场景灯光」：用于区分「未扫描」与「扫描到 0 个」两种空状态。 */
	bool bLightRenameScanned = false;
	/** 上次「一键改名」的统计（已改名 / 跳过 / 未勾选）：只放页面内存，改名后写入，重新扫描清空。 */
	bool bLightRenameHasLastResult = false;
	int32 LightRenameLastRenamedCount = 0;
	int32 LightRenameLastSkippedCount = 0;
	int32 LightRenameLastUnselectedCount = 0;

	// 灯光拆解状态
	TMap<FString, TArray<FCGSmallQueue>> LightingQueues;
	TSharedPtr<SVerticalBox> LightingShotList;
	TSharedPtr<SVerticalBox> LightingQueueList;
	TSharedPtr<SVerticalBox> LightingDetailRoot;
	/** 角色可见性列表的搜索关键字（不持久化，切换镜头/小队列时清空）。 */
	FString LightingActorSearch;
	/** 搜索输入框，供「清除」按钮清空文本。 */
	TSharedPtr<SEditableTextBox> LightingActorSearchBox;
	/** 角色行容器：搜索词或角色状态变化时只重建这里，搜索框保持焦点。 */
	TSharedPtr<SVerticalBox> LightingActorRowsBox;
	/** 角色行对应的数据数组（由当前详情视图决定，AOV 与非 AOV 指向不同数组）。 */
	TArray<FCGActorState>* LightingActorRowsActors = nullptr;
	int32 LightingShotIndex = -1;
	int32 LightingQueueIndex = -1;
	TArray<TSharedPtr<FString>> TemplateOptions;
	TSharedPtr<SVerticalBox> SubmitList;
	FTSTicker::FDelegateHandle SubmitTickerHandle;
	FDelegateHandle SubmitKeyDownHandle;
	void RefreshSubmitStatuses();
};
