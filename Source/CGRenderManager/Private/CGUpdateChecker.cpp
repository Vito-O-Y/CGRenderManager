#include "CGUpdateChecker.h"

#include "CGLog.h"
#include "Dom/JsonObject.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	const TCHAR* const UpdateApiUrl = TEXT("https://api.github.com/repos/Vito-O-Y/CGRenderManager/releases/latest");
	const TCHAR* const ReleaseUrlPrefix = TEXT("https://github.com/Vito-O-Y/CGRenderManager/releases/");

	FCGUpdateCheckResult MakeFailedResult(const FString& CurrentVersion, const FString& ErrorMessage)
	{
		FCGUpdateCheckResult Result;
		Result.Status = ECGUpdateCheckStatus::Failed;
		Result.CurrentVersion = CurrentVersion;
		Result.ErrorMessage = ErrorMessage;
		return Result;
	}
}

FCGUpdateChecker::~FCGUpdateChecker()
{
	Cancel();
}

void FCGUpdateChecker::Cancel()
{
	++ActiveRequestSerial;
	bChecking = false;
	Completion = nullptr;

	if (Request.IsValid())
	{
		Request->CancelRequest();
		Request.Reset();
	}
}

void FCGUpdateChecker::Start(const FString& CurrentVersion, TFunction<void(const FCGUpdateCheckResult&)> OnComplete)
{
	if (bChecking)
	{
		// 正常情况下 UI 在请求期间会禁用按钮；这里再兜底一次，避免覆盖正在进行的回调。
		if (OnComplete)
		{
			OnComplete(MakeFailedResult(CurrentVersion, TEXT("已有更新检查正在进行")));
		}
		return;
	}

	int32 CurrentMajor = 0;
	int32 CurrentMinor = 0;
	int32 CurrentPatch = 0;
	if (!ParseVersion(CurrentVersion, CurrentMajor, CurrentMinor, CurrentPatch))
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] 当前插件版本无法解析：%s"), *CurrentVersion);
		if (OnComplete)
		{
			OnComplete(MakeFailedResult(CurrentVersion, TEXT("无法读取当前插件版本号")));
		}
		return;
	}

	bChecking = true;
	PendingCurrentVersion = FString::Printf(TEXT("%d.%d.%d"), CurrentMajor, CurrentMinor, CurrentPatch);
	Completion = MoveTemp(OnComplete);
	const int32 RequestSerial = ++ActiveRequestSerial;

	Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(UpdateApiUrl);
	Request->SetVerb(TEXT("GET"));
	Request->SetHeader(TEXT("User-Agent"), FString::Printf(TEXT("CGRenderManager/%s"), *PendingCurrentVersion));
	Request->SetHeader(TEXT("Accept"), TEXT("application/vnd.github+json"));
	Request->SetHeader(TEXT("X-GitHub-Api-Version"), TEXT("2022-11-28"));
	Request->SetHeader(TEXT("Cache-Control"), TEXT("no-cache"));
	Request->SetTimeout(15.0f);
	Request->SetDelegateThreadPolicy(EHttpRequestDelegateThreadPolicy::CompleteOnGameThread);

	TWeakPtr<FCGUpdateChecker> WeakSelf = AsShared();
	Request->OnProcessRequestComplete().BindLambda(
		[WeakSelf, RequestSerial](FHttpRequestPtr, FHttpResponsePtr Response, bool bConnectedSuccessfully)
		{
			if (TSharedPtr<FCGUpdateChecker> Pinned = WeakSelf.Pin())
			{
				const int32 ResponseCode = Response.IsValid() ? Response->GetResponseCode() : 0;
				const FString ResponseContent = Response.IsValid() ? Response->GetContentAsString() : FString();
				const FString FailureReason = Response.IsValid() ? FString(LexToString(Response->GetFailureReason())) : FString();
				Pinned->HandleResponse(RequestSerial, bConnectedSuccessfully, ResponseCode, ResponseContent, FailureReason);
			}
		});

	UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] 请求 GitHub Release：当前版本 %s"), *PendingCurrentVersion);

	if (!Request->ProcessRequest())
	{
		Request.Reset();
		Complete(ECGUpdateCheckStatus::Failed, PendingCurrentVersion, FString(), FString(), TEXT("无法发起网络请求"));
	}
}

void FCGUpdateChecker::HandleResponse(int32 RequestSerial, bool bConnectedSuccessfully, int32 ResponseCode, const FString& ResponseContent, const FString& FailureReason)
{
	if (!bChecking || RequestSerial != ActiveRequestSerial)
	{
		return;
	}

	Request.Reset();

	if (!bConnectedSuccessfully)
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] 网络请求失败：%s"), *FailureReason);
		Complete(ECGUpdateCheckStatus::Failed, PendingCurrentVersion, FString(), FString(), TEXT("无法连接 GitHub，请检查网络后重试"));
		return;
	}

	if (ResponseCode != 200)
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] GitHub 返回 HTTP %d"), ResponseCode);
		if (ResponseCode == 403 || ResponseCode == 429)
		{
			Complete(ECGUpdateCheckStatus::Failed, PendingCurrentVersion, FString(), FString(), TEXT("GitHub 接口请求受限，请稍后再试"));
		}
		else if (ResponseCode == 404)
		{
			Complete(ECGUpdateCheckStatus::Failed, PendingCurrentVersion, FString(), FString(), TEXT("未找到 Release 信息（仓库可能暂无正式发布）"));
		}
		else
		{
			Complete(ECGUpdateCheckStatus::Failed, PendingCurrentVersion, FString(), FString(), FString::Printf(TEXT("GitHub 返回 HTTP %d"), ResponseCode));
		}
		return;
	}

	TSharedPtr<FJsonObject> RootObject;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseContent);
	if (!FJsonSerializer::Deserialize(Reader, RootObject) || !RootObject.IsValid())
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] GitHub 返回内容不是有效的 JSON"));
		Complete(ECGUpdateCheckStatus::Failed, PendingCurrentVersion, FString(), FString(), TEXT("GitHub 返回的数据无法解析"));
		return;
	}

	FString TagName;
	if (!RootObject->TryGetStringField(TEXT("tag_name"), TagName) || TagName.IsEmpty())
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] GitHub Release 缺少 tag_name"));
		Complete(ECGUpdateCheckStatus::Failed, PendingCurrentVersion, FString(), FString(), TEXT("GitHub Release 缺少版本标签"));
		return;
	}

	int32 LatestMajor = 0;
	int32 LatestMinor = 0;
	int32 LatestPatch = 0;
	if (!ParseVersion(TagName, LatestMajor, LatestMinor, LatestPatch))
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] 远端标签无法解析：%s"), *TagName);
		Complete(ECGUpdateCheckStatus::Failed, PendingCurrentVersion, FString(), FString(), FString::Printf(TEXT("无法解析最新版本标签：%s"), *TagName));
		return;
	}

	const FString LatestVersion = FString::Printf(TEXT("%d.%d.%d"), LatestMajor, LatestMinor, LatestPatch);
	FString ReleaseUrl;
	RootObject->TryGetStringField(TEXT("html_url"), ReleaseUrl);
	if (!ReleaseUrl.StartsWith(ReleaseUrlPrefix))
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] Release 地址不在允许范围内，已忽略：%s"), *ReleaseUrl);
		ReleaseUrl.Empty();
	}

	bool bCompareValid = false;
	const int32 CompareResult = CompareVersions(PendingCurrentVersion, LatestVersion, bCompareValid);
	if (!bCompareValid)
	{
		Complete(ECGUpdateCheckStatus::Failed, PendingCurrentVersion, LatestVersion, FString(), TEXT("版本比较失败"));
		return;
	}

	const ECGUpdateCheckStatus Status = CompareResult == 0
		? ECGUpdateCheckStatus::UpToDate
		: (CompareResult > 0 ? ECGUpdateCheckStatus::Ahead : ECGUpdateCheckStatus::UpdateAvailable);

	UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] 完成：当前 %s，远端 %s，Release %s"),
		*PendingCurrentVersion, *LatestVersion, ReleaseUrl.IsEmpty() ? TEXT("无") : *ReleaseUrl);
	Complete(Status, PendingCurrentVersion, LatestVersion, ReleaseUrl, FString());
}

void FCGUpdateChecker::Complete(ECGUpdateCheckStatus Status, const FString& CurrentVersion, const FString& LatestVersion, const FString& ReleaseUrl, const FString& ErrorMessage)
{
	// 调用者可能在本回调中立即发起下一次检查，先把状态和回调挪出来再通知外部。
	TFunction<void(const FCGUpdateCheckResult&)> Callback = MoveTemp(Completion);
	Completion = nullptr;
	bChecking = false;
	Request.Reset();

	FCGUpdateCheckResult Result;
	Result.Status = Status;
	Result.CurrentVersion = CurrentVersion;
	Result.LatestVersion = LatestVersion;
	Result.ReleaseUrl = ReleaseUrl;
	Result.ErrorMessage = ErrorMessage;

	if (Callback)
	{
		Callback(Result);
	}
}

bool FCGUpdateChecker::ParseVersion(const FString& VersionText, int32& OutMajor, int32& OutMinor, int32& OutPatch)
{
	FString Core = VersionText.TrimStartAndEnd();
	if (Core.StartsWith(TEXT("v")) || Core.StartsWith(TEXT("V")))
	{
		Core.RightChopInline(1);
	}

	int32 DashIndex = INDEX_NONE;
	int32 PlusIndex = INDEX_NONE;
	Core.FindChar(TEXT('-'), DashIndex);
	Core.FindChar(TEXT('+'), PlusIndex);
	int32 SuffixIndex = INDEX_NONE;
	if (DashIndex != INDEX_NONE && PlusIndex != INDEX_NONE)
	{
		SuffixIndex = FMath::Min(DashIndex, PlusIndex);
	}
	else if (DashIndex != INDEX_NONE)
	{
		SuffixIndex = DashIndex;
	}
	else if (PlusIndex != INDEX_NONE)
	{
		SuffixIndex = PlusIndex;
	}
	if (SuffixIndex != INDEX_NONE)
	{
		Core.LeftInline(SuffixIndex);
	}

	TArray<FString> Parts;
	Core.ParseIntoArray(Parts, TEXT("."), false);
	if (Parts.Num() != 3)
	{
		return false;
	}

	auto ParsePart = [](const FString& Part, int32& OutValue) -> bool
	{
		if (Part.IsEmpty())
		{
			return false;
		}

		int64 Value = 0;
		for (const TCHAR Ch : Part)
		{
			if (Ch < TEXT('0') || Ch > TEXT('9'))
			{
				return false;
			}
			Value = Value * 10 + (Ch - TEXT('0'));
			if (Value > TNumericLimits<int32>::Max())
			{
				return false;
			}
		}
		OutValue = static_cast<int32>(Value);
		return true;
	};

	return ParsePart(Parts[0], OutMajor) && ParsePart(Parts[1], OutMinor) && ParsePart(Parts[2], OutPatch);
}

int32 FCGUpdateChecker::CompareVersions(const FString& Left, const FString& Right, bool& bOutValid)
{
	int32 LeftMajor = 0;
	int32 LeftMinor = 0;
	int32 LeftPatch = 0;
	int32 RightMajor = 0;
	int32 RightMinor = 0;
	int32 RightPatch = 0;
	bOutValid = ParseVersion(Left, LeftMajor, LeftMinor, LeftPatch)
		&& ParseVersion(Right, RightMajor, RightMinor, RightPatch);
	if (!bOutValid)
	{
		return 0;
	}

	if (LeftMajor != RightMajor)
	{
		return LeftMajor < RightMajor ? -1 : 1;
	}
	if (LeftMinor != RightMinor)
	{
		return LeftMinor < RightMinor ? -1 : 1;
	}
	if (LeftPatch != RightPatch)
	{
		return LeftPatch < RightPatch ? -1 : 1;
	}
	return 0;
}
