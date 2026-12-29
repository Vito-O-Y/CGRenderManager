#pragma once

#include "CoreMinimal.h"
#include "CGUpdateChecker.h"
#include "Templates/Function.h"
#include "Templates/SharedPointer.h"

class IHttpRequest;

/** 自动更新安装器所处阶段；Ready 表示新插件已下载并通过全部校验，可以安全替换。 */
enum class ECGUpdateInstallStatus : uint8
{
	Idle,
	Downloading,
	Staging,
	Ready,
	Failed
};

struct FCGUpdateInstallResult
{
	ECGUpdateInstallStatus Status = ECGUpdateInstallStatus::Failed;
	FString ErrorMessage;
	FString LatestVersion;
	FString EngineVersion;
	FString DownloadPath;
	/** 已校验的新版 CGRenderManager 插件目录（暂存目录）。 */
	FString StageDir;
	/** 暂存目录的父目录，取消或清理时只删这个目录。 */
	FString StageRootDir;
	FString ManifestPath;
	FString BackupRoot;
	FString RuntimeHelperPath;
	FString DllPath;
	FString DllSha256;
};

/**
 * 自动更新安装器：下载 GitHub Release 中匹配当前 UE 版本的 Precompiled 包，
 * 校验 SHA256、解压暂存、检查包内版本/UE 兼容标记并准备独立更新器所需的清单。
 *
 * 真正替换插件目录和重启编辑器由独立的 CGRenderManagerUpdate.exe 在编辑器退出后完成。
 * 本类只负责“下载、校验、暂存、准备重启”，不直接写当前插件目录。
 */
class FCGUpdateInstaller : public TSharedFromThis<FCGUpdateInstaller>
{
public:
	FCGUpdateInstaller() = default;
	~FCGUpdateInstaller();

	void Start(
		const FCGUpdateCheckResult& Update,
		const FString& PluginDir,
		TFunction<void(const FCGUpdateInstallResult&)> OnComplete);
	void Cancel();
	bool IsBusy() const { return bBusy; }

	static FString GetPluginBaseDir();
	static FString GetUpdateRootDir();
	static FString GetUpdaterExePath(const FString& PluginDir);
	static bool IsUpdaterAvailable(const FString& PluginDir);
	static bool LaunchUpdater(const FString& RuntimeHelperPath, const FString& ManifestPath, int32& OutProcessId, FString& OutError);
	static bool ComputeFileSha256(const FString& FilePath, FString& OutHex);

private:
	void HandleDownloadResponse(
		int32 RequestSerial,
		bool bConnectedSuccessfully,
		int32 ResponseCode,
		const TArray<uint8>& Content,
		const FString& FailureReason);
	bool FindCachedUpdatePackage(const FCGUpdateCheckResult& Update, FString& OutPath) const;
	void StagePendingDownload();
	bool StageDownloadedZip(FCGUpdateInstallResult& OutResult);
	void Complete(const FCGUpdateInstallResult& Result);

	TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> Request;
	TFunction<void(const FCGUpdateInstallResult&)> Completion;
	FCGUpdateCheckResult PendingUpdate;
	FString PendingPluginDir;
	FString PendingToken;
	FString PendingDownloadPath;
	FString PendingDownloadPartPath;
	FString PendingStageRootDir;
	FString PendingStageDir;
	FString PendingRuntimeDir;
	FString PendingManifestPath;
	FString PendingBackupRoot;
	FString PendingLogPath;
	FString PendingResultPath;
	int32 ActiveRequestSerial = 0;
	bool bBusy = false;
};
