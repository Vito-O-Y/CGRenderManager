#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "Templates/SharedPointer.h"

class IHttpRequest;

/** 联网检查更新的最终结果。 */
enum class ECGUpdateCheckStatus : uint8
{
	Idle,
	Checking,
	UpToDate,
	UpdateAvailable,
	Ahead,
	Failed
};

struct FCGUpdateCheckResult
{
	ECGUpdateCheckStatus Status = ECGUpdateCheckStatus::Failed;
	FString CurrentVersion;
	FString LatestVersion;
	FString EngineVersion;
	FString DownloadAssetName;
	FString DownloadUrl;
	/** GitHub Release asset 的 SHA256（小写十六进制，不带 sha256: 前缀）。 */
	FString DownloadSha256;
	/** GitHub Release asset 的字节数；为 0 时表示未提供。 */
	int64 DownloadSize = 0;
	FString ErrorMessage;
};

/**
 * 读取 GitHub 仓库的最新正式 Release 并与当前插件版本比较。
 *
 * 只负责网络请求、JSON 解析和版本比较，不依赖 Slate；回调固定在游戏线程执行。
 * 同一个实例同一时间只保留一个请求，销毁或 Cancel() 后旧请求的回调会被忽略。
 */
class FCGUpdateChecker : public TSharedFromThis<FCGUpdateChecker>
{
public:
	FCGUpdateChecker() = default;
	~FCGUpdateChecker();

	void Start(const FString& CurrentVersion, TFunction<void(const FCGUpdateCheckResult&)> OnComplete);
	void Cancel();
	bool IsChecking() const { return bChecking; }

	/**
	 * 解析 主版本.次版本.补丁版本 三段整数。
	 * 允许前导 v/V 和 - / + 后缀；后缀不参与比较。
	 */
	static bool ParseVersion(const FString& VersionText, int32& OutMajor, int32& OutMinor, int32& OutPatch);

	/** 返回负数表示 Left 低于 Right，0 表示相同，正数表示 Left 高于 Right。 */
	static int32 CompareVersions(const FString& Left, const FString& Right, bool& bOutValid);

private:
	void HandleResponse(int32 RequestSerial, bool bConnectedSuccessfully, int32 ResponseCode, const FString& ResponseContent, const FString& FailureReason);
	void Complete(const FCGUpdateCheckResult& Result);

	TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> Request;
	TFunction<void(const FCGUpdateCheckResult&)> Completion;
	FString PendingCurrentVersion;
	int32 ActiveRequestSerial = 0;
	bool bChecking = false;
};
