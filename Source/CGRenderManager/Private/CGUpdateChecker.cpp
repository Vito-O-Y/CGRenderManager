#include "CGUpdateChecker.h"

#include "CGLog.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	const TCHAR* const UpdateApiUrl = TEXT("https://api.github.com/repos/Vito-O-Y/CGRenderManager/releases/latest");
	const TCHAR* const ReleaseDownloadUrlPrefix = TEXT("https://github.com/Vito-O-Y/CGRenderManager/releases/download/");
	const TCHAR* const PrecompiledAssetPrefix = TEXT("CGRenderManager_Precompiled_");
	const TCHAR* const ZipSuffix = TEXT(".zip");

	FCGUpdateCheckResult MakeFailedResult(const FString& CurrentVersion, const FString& ErrorMessage)
	{
		FCGUpdateCheckResult Result;
		Result.Status = ECGUpdateCheckStatus::Failed;
		Result.CurrentVersion = CurrentVersion;
		Result.ErrorMessage = ErrorMessage;
		return Result;
	}

	bool ParseUnsignedVersionPart(const FString& Part, int32& OutValue)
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
	}

	bool ParseAssetEngineVersion(const FString& VersionToken, int32& OutMajor, int32& OutMinor, int32& OutPatch, bool& bOutHasPatch)
	{
		TArray<FString> Parts;
		VersionToken.ParseIntoArray(Parts, TEXT("."), false);
		if (Parts.Num() < 2 || Parts.Num() > 3)
		{
			return false;
		}

		bOutHasPatch = Parts.Num() == 3;
		OutPatch = 0;
		if (!ParseUnsignedVersionPart(Parts[0], OutMajor) || !ParseUnsignedVersionPart(Parts[1], OutMinor))
		{
			return false;
		}
		return !bOutHasPatch || ParseUnsignedVersionPart(Parts[2], OutPatch);
	}

	bool NormalizeSha256Digest(const FString& Digest, FString& OutHex)
	{
		if (!Digest.StartsWith(TEXT("sha256:"), ESearchCase::IgnoreCase))
		{
			return false;
		}
		FString Hex = Digest.Mid(7);
		if (Hex.Len() != 64)
		{
			return false;
		}
		for (TCHAR& Ch : Hex)
		{
			if (Ch >= TEXT('A') && Ch <= TEXT('F'))
			{
				Ch = static_cast<TCHAR>(Ch - TEXT('A') + TEXT('a'));
			}
			const bool bDigit = Ch >= TEXT('0') && Ch <= TEXT('9');
			const bool bLower = Ch >= TEXT('a') && Ch <= TEXT('f');
			if (!bDigit && !bLower)
			{
				return false;
			}
		}
		OutHex = MoveTemp(Hex);
		return true;
	}

	/** 当前引擎的展示版本号取自 Engine/Build/Build.version（例如 5.6.1），与预编译附件名的 UE 版本段对应。 */
	bool GetCurrentEngineVersion(int32& OutMajor, int32& OutMinor, int32& OutPatch)
	{
		const FString BuildVersionPath = FPaths::Combine(FPaths::EngineDir(), TEXT("Build/Build.version"));
		FString BuildVersionJson;
		if (!FFileHelper::LoadFileToString(BuildVersionJson, *BuildVersionPath))
		{
			UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] 无法读取 UE 版本文件：%s"), *BuildVersionPath);
			return false;
		}

		TSharedPtr<FJsonObject> RootObject;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BuildVersionJson);
		if (!FJsonSerializer::Deserialize(Reader, RootObject) || !RootObject.IsValid())
		{
			UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] UE 版本文件不是有效的 JSON：%s"), *BuildVersionPath);
			return false;
		}

		if (!RootObject->TryGetNumberField(TEXT("MajorVersion"), OutMajor)
			|| !RootObject->TryGetNumberField(TEXT("MinorVersion"), OutMinor)
			|| !RootObject->TryGetNumberField(TEXT("PatchVersion"), OutPatch)
			|| OutMajor < 0 || OutMinor < 0 || OutPatch < 0)
		{
			UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] UE 版本文件缺少有效的版本字段：%s"), *BuildVersionPath);
			return false;
		}
		return true;
	}

	/**
	 * 只选择 CGRenderManager_Precompiled_<UE版本>.zip 形式的附件。
	 * 三段版本（5.6.1）要求主/次/补丁完全一致；两段版本（5.5）匹配同主/次版本。
	 */
	bool TrySelectPrecompiledAsset(
		const TSharedPtr<FJsonObject>& RootObject,
		int32 EngineMajor,
		int32 EngineMinor,
		int32 EnginePatch,
		FString& OutAssetName,
		FString& OutDownloadUrl,
		FString& OutSha256,
		int64& OutDownloadSize,
		bool& bOutFoundMatchingWithoutDigest)
	{
		bOutFoundMatchingWithoutDigest = false;
		const TArray<TSharedPtr<FJsonValue>>* Assets = nullptr;
		if (!RootObject->TryGetArrayField(TEXT("assets"), Assets) || !Assets)
		{
			return false;
		}

		const int32 AssetPrefixLen = FCString::Strlen(PrecompiledAssetPrefix);
		const int32 ZipSuffixLen = FCString::Strlen(ZipSuffix);
		int32 BestRank = 0;
		for (const TSharedPtr<FJsonValue>& AssetValue : *Assets)
		{
			const TSharedPtr<FJsonObject> Asset = AssetValue.IsValid() ? AssetValue->AsObject() : nullptr;
			if (!Asset.IsValid())
			{
				continue;
			}

			FString AssetName;
			FString DownloadUrl;
			if (!Asset->TryGetStringField(TEXT("name"), AssetName)
				|| !Asset->TryGetStringField(TEXT("browser_download_url"), DownloadUrl))
			{
				continue;
			}
			if (!AssetName.StartsWith(PrecompiledAssetPrefix, ESearchCase::CaseSensitive)
				|| !AssetName.EndsWith(ZipSuffix, ESearchCase::CaseSensitive))
			{
				continue;
			}

			const int32 VersionTokenLen = AssetName.Len() - AssetPrefixLen - ZipSuffixLen;
			if (VersionTokenLen <= 0)
			{
				continue;
			}
			int32 AssetMajor = 0;
			int32 AssetMinor = 0;
			int32 AssetPatch = 0;
			bool bHasPatch = false;
			if (!ParseAssetEngineVersion(AssetName.Mid(AssetPrefixLen, VersionTokenLen), AssetMajor, AssetMinor, AssetPatch, bHasPatch))
			{
				continue;
			}
			if (AssetMajor != EngineMajor || AssetMinor != EngineMinor || (bHasPatch && AssetPatch != EnginePatch))
			{
				continue;
			}
			if (!DownloadUrl.StartsWith(ReleaseDownloadUrlPrefix, ESearchCase::CaseSensitive))
			{
				UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] 预编译包下载地址不在允许范围内，已忽略：%s"), *DownloadUrl);
				continue;
			}

			FString AssetDigest;
			FString AssetSha256;
			double AssetSizeValue = 0.0;
			if (!Asset->TryGetStringField(TEXT("digest"), AssetDigest)
				|| !NormalizeSha256Digest(AssetDigest, AssetSha256)
				|| !Asset->TryGetNumberField(TEXT("size"), AssetSizeValue)
				|| AssetSizeValue <= 0.0
				|| AssetSizeValue > 1024.0 * 1024.0 * 1024.0)
			{
				bOutFoundMatchingWithoutDigest = true;
				UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] 预编译包缺少有效的 SHA256 或大小信息，已忽略：%s"), *AssetName);
				continue;
			}

			const int32 Rank = bHasPatch ? 2 : 1;
			if (Rank > BestRank)
			{
				BestRank = Rank;
				OutAssetName = AssetName;
				OutDownloadUrl = DownloadUrl;
				OutSha256 = MoveTemp(AssetSha256);
				OutDownloadSize = static_cast<int64>(AssetSizeValue);
			}
		}
		return BestRank > 0;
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
		Complete(MakeFailedResult(PendingCurrentVersion, TEXT("无法发起网络请求")));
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
		Complete(MakeFailedResult(PendingCurrentVersion, TEXT("无法连接 GitHub，请检查网络后重试")));
		return;
	}

	if (ResponseCode != 200)
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] GitHub 返回 HTTP %d"), ResponseCode);
		if (ResponseCode == 403 || ResponseCode == 429)
		{
			Complete(MakeFailedResult(PendingCurrentVersion, TEXT("GitHub 接口请求受限，请稍后再试")));
		}
		else if (ResponseCode == 404)
		{
			Complete(MakeFailedResult(PendingCurrentVersion, TEXT("未找到 Release 信息（仓库可能暂无正式发布）")));
		}
		else
		{
			Complete(MakeFailedResult(PendingCurrentVersion, FString::Printf(TEXT("GitHub 返回 HTTP %d"), ResponseCode)));
		}
		return;
	}

	TSharedPtr<FJsonObject> RootObject;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseContent);
	if (!FJsonSerializer::Deserialize(Reader, RootObject) || !RootObject.IsValid())
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] GitHub 返回内容不是有效的 JSON"));
		Complete(MakeFailedResult(PendingCurrentVersion, TEXT("GitHub 返回的数据无法解析")));
		return;
	}

	FString TagName;
	if (!RootObject->TryGetStringField(TEXT("tag_name"), TagName) || TagName.IsEmpty())
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] GitHub Release 缺少 tag_name"));
		Complete(MakeFailedResult(PendingCurrentVersion, TEXT("GitHub Release 缺少版本标签")));
		return;
	}

	int32 LatestMajor = 0;
	int32 LatestMinor = 0;
	int32 LatestPatch = 0;
	if (!ParseVersion(TagName, LatestMajor, LatestMinor, LatestPatch))
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] 远端标签无法解析：%s"), *TagName);
		Complete(MakeFailedResult(PendingCurrentVersion, FString::Printf(TEXT("无法解析最新版本标签：%s"), *TagName)));
		return;
	}

	const FString LatestVersion = FString::Printf(TEXT("%d.%d.%d"), LatestMajor, LatestMinor, LatestPatch);

	bool bCompareValid = false;
	const int32 CompareResult = CompareVersions(PendingCurrentVersion, LatestVersion, bCompareValid);
	if (!bCompareValid)
	{
		Complete(MakeFailedResult(PendingCurrentVersion, TEXT("版本比较失败")));
		return;
	}

	FCGUpdateCheckResult Result;
	Result.CurrentVersion = PendingCurrentVersion;
	Result.LatestVersion = LatestVersion;
	if (CompareResult == 0)
	{
		Result.Status = ECGUpdateCheckStatus::UpToDate;
	}
	else if (CompareResult > 0)
	{
		Result.Status = ECGUpdateCheckStatus::Ahead;
	}
	else
	{
		Result.Status = ECGUpdateCheckStatus::UpdateAvailable;

		// 版本比较仍使用 Git 标签；只有确实存在更新时才选择与当前 UE 版本匹配的预编译包。
		int32 EngineMajor = 0;
		int32 EngineMinor = 0;
		int32 EnginePatch = 0;
		if (!GetCurrentEngineVersion(EngineMajor, EngineMinor, EnginePatch))
		{
			Result.ErrorMessage = TEXT("无法识别当前 UE 版本，无法选择预编译包");
		}
		else
		{
			Result.EngineVersion = FString::Printf(TEXT("%d.%d.%d"), EngineMajor, EngineMinor, EnginePatch);
			bool bFoundMatchingWithoutDigest = false;
			if (!TrySelectPrecompiledAsset(
				RootObject,
				EngineMajor,
				EngineMinor,
				EnginePatch,
				Result.DownloadAssetName,
				Result.DownloadUrl,
				Result.DownloadSha256,
				Result.DownloadSize,
				bFoundMatchingWithoutDigest))
			{
				Result.ErrorMessage = bFoundMatchingWithoutDigest
					? FString::Printf(TEXT("匹配的 UE %s 预编译包缺少 SHA256 校验信息，无法自动更新"), *Result.EngineVersion)
					: FString::Printf(TEXT("未找到适用于 UE %s 的预编译包"), *Result.EngineVersion);
			}
		}
	}

	if (Result.Status == ECGUpdateCheckStatus::UpdateAvailable && Result.DownloadUrl.IsEmpty())
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] 完成：当前 %s，远端 %s，UE %s，无可用预编译包：%s"),
			*PendingCurrentVersion,
			*LatestVersion,
			Result.EngineVersion.IsEmpty() ? TEXT("未知") : *Result.EngineVersion,
			*Result.ErrorMessage);
	}
	else if (!Result.DownloadUrl.IsEmpty())
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] 完成：当前 %s，远端 %s，UE %s，预编译包 %s，下载地址 %s"),
			*PendingCurrentVersion,
			*LatestVersion,
			*Result.EngineVersion,
			*Result.DownloadAssetName,
			*Result.DownloadUrl);
	}
	else
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新检查] 完成：当前 %s，远端 %s，状态 %d"),
			*PendingCurrentVersion, *LatestVersion, static_cast<int32>(Result.Status));
	}
	Complete(Result);
}

void FCGUpdateChecker::Complete(const FCGUpdateCheckResult& Result)
{
	// 调用者可能在本回调中立即发起下一次检查，先把状态和回调挪出来再通知外部。
	TFunction<void(const FCGUpdateCheckResult&)> Callback = MoveTemp(Completion);
	Completion = nullptr;
	bChecking = false;
	Request.Reset();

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
