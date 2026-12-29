#include "CGUpdateInstaller.h"

#include "CGLog.h"
#include "Dom/JsonObject.h"
#include "FileUtilities/ZipArchiveReader.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformMisc.h"
#include "HttpModule.h"
#include "Interfaces/IPluginManager.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <bcrypt.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace
{
	const TCHAR* const ReleaseDownloadUrlPrefix = TEXT("https://github.com/Vito-O-Y/CGRenderManager/releases/download/");
	const TCHAR* const ExpectedPluginFolderName = TEXT("CGRenderManager");
	const TCHAR* const UpluginRelativePath = TEXT("CGRenderManager.uplugin");
	const TCHAR* const DllRelativePath = TEXT("Binaries/Win64/UnrealEditor-CGRenderManager.dll");
	const TCHAR* const HelperRelativePath = TEXT("Binaries/Win64/CGRenderManagerUpdate.exe");
	const int64 MaxDownloadBytes = 1024LL * 1024LL * 1024LL;
	const int64 MaxExtractedBytes = 512LL * 1024LL * 1024LL;

	bool IsSha256Hex(const FString& Value)
	{
		if (Value.Len() != 64)
		{
			return false;
		}
		for (const TCHAR Ch : Value)
		{
			const bool bDigit = Ch >= TEXT('0') && Ch <= TEXT('9');
			const bool bLower = Ch >= TEXT('a') && Ch <= TEXT('f');
			if (!bDigit && !bLower)
			{
				return false;
			}
		}
		return true;
	}

	bool ComputeSha256Hex(const void* Data, int64 Size, FString& OutHex)
	{
		OutHex.Reset();
		if (Data == nullptr || Size <= 0 || Size > MAX_uint32)
		{
			return false;
		}

#if PLATFORM_WINDOWS
		// UE 5.6 的 FPlatformMisc::GetSHA256Signature 在 Windows 上没有实现，
		// 直接调用会触发 "No SHA256 Platform implementation" 断言。
		// 这里使用 Windows CNG（BCrypt），与独立更新器校验 DLL 时使用的是同一套实现。
		BCRYPT_ALG_HANDLE Algorithm = nullptr;
		BCRYPT_HASH_HANDLE Hash = nullptr;
		TArray<uint8> HashObject;
		bool bOk = false;
		if (BCryptOpenAlgorithmProvider(&Algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0)
		{
			DWORD ObjectLength = 0;
			DWORD ResultLength = 0;
			if (BCryptGetProperty(Algorithm, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&ObjectLength), sizeof(ObjectLength), &ResultLength, 0) >= 0
				&& ObjectLength > 0)
			{
				HashObject.SetNumUninitialized(static_cast<int32>(ObjectLength));
				if (BCryptCreateHash(Algorithm, &Hash, HashObject.GetData(), ObjectLength, nullptr, 0, 0) >= 0)
				{
					const NTSTATUS HashStatus = BCryptHashData(
						Hash,
						const_cast<PUCHAR>(static_cast<const UCHAR*>(Data)),
						static_cast<ULONG>(Size),
						0);
					uint8 Digest[32] = {};
					if (HashStatus >= 0 && BCryptFinishHash(Hash, Digest, sizeof(Digest), 0) >= 0)
					{
						const TCHAR* const HexDigits = TEXT("0123456789abcdef");
						OutHex.Reserve(64);
						for (const uint8 Byte : Digest)
						{
							OutHex.AppendChar(HexDigits[Byte >> 4]);
							OutHex.AppendChar(HexDigits[Byte & 0x0F]);
						}
						bOk = IsSha256Hex(OutHex);
					}
				}
			}
		}
		if (Hash != nullptr)
		{
			BCryptDestroyHash(Hash);
		}
		if (Algorithm != nullptr)
		{
			BCryptCloseAlgorithmProvider(Algorithm, 0);
		}
		return bOk;
#else
		return false;
#endif
	}

	FCGUpdateInstallResult MakeFailedResult(const FCGUpdateCheckResult& Update, const FString& ErrorMessage)
	{
		FCGUpdateInstallResult Result;
		Result.Status = ECGUpdateInstallStatus::Failed;
		Result.LatestVersion = Update.LatestVersion;
		Result.EngineVersion = Update.EngineVersion;
		Result.ErrorMessage = ErrorMessage;
		return Result;
	}

	bool FileExistsAndNonEmpty(const FString& FilePath)
	{
		return IFileManager::Get().FileExists(*FilePath) && IFileManager::Get().FileSize(*FilePath) > 0;
	}

	FString GetEditorRestartArguments()
	{
		FString Args = FCommandLine::Get();
		const FString Exe = FPlatformProcess::ExecutablePath();
		const FString QuotedExe = FString::Printf(TEXT("\"%s\""), *Exe);
		if (Args.StartsWith(QuotedExe, ESearchCase::IgnoreCase))
		{
			Args.RightChopInline(QuotedExe.Len());
		}
		else if (Args.StartsWith(Exe, ESearchCase::IgnoreCase)
			&& (Args.Len() == Exe.Len() || FChar::IsWhitespace(Args[Exe.Len()])))
		{
			Args.RightChopInline(Exe.Len());
		}
		Args.TrimStartInline();
		return Args;
	}
}

FCGUpdateInstaller::~FCGUpdateInstaller()
{
	Cancel();
}

void FCGUpdateInstaller::Cancel()
{
	++ActiveRequestSerial;
	bBusy = false;
	Completion = nullptr;
	if (Request.IsValid())
	{
		Request->CancelRequest();
		Request.Reset();
	}
}

FString FCGUpdateInstaller::GetPluginBaseDir()
{
	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(ExpectedPluginFolderName);
	if (!Plugin.IsValid())
	{
		return FString();
	}
	return FPaths::ConvertRelativePathToFull(Plugin->GetBaseDir());
}

FString FCGUpdateInstaller::GetUpdateRootDir()
{
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("CGRenderManager"), TEXT("Update")));
}

FString FCGUpdateInstaller::GetUpdaterExePath(const FString& PluginDir)
{
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(PluginDir, HelperRelativePath));
}

bool FCGUpdateInstaller::IsUpdaterAvailable(const FString& PluginDir)
{
	return !PluginDir.IsEmpty() && FileExistsAndNonEmpty(GetUpdaterExePath(PluginDir));
}

bool FCGUpdateInstaller::ComputeFileSha256(const FString& FilePath, FString& OutHex)
{
	OutHex.Reset();
	TArray<uint8> Data;
	if (!FFileHelper::LoadFileToArray(Data, *FilePath) || Data.Num() == 0)
	{
		return false;
	}
	return ComputeSha256Hex(Data.GetData(), Data.Num(), OutHex);
}

bool FCGUpdateInstaller::LaunchUpdater(const FString& RuntimeHelperPath, const FString& ManifestPath, int32& OutProcessId, FString& OutError)
{
	OutProcessId = 0;
	OutError.Reset();
	if (!FileExistsAndNonEmpty(RuntimeHelperPath))
	{
		OutError = TEXT("缺少自动更新器程序");
		return false;
	}
	if (!FileExistsAndNonEmpty(ManifestPath))
	{
		OutError = TEXT("缺少更新清单文件");
		return false;
	}

	const FString Params = FString::Printf(TEXT("--manifest \"%s\""), *ManifestPath);
	uint32 ProcessId = 0;
	FProcHandle Process = FPlatformProcess::CreateProc(
		*RuntimeHelperPath,
		*Params,
		true,
		false,
		false,
		&ProcessId,
		0,
		nullptr,
		nullptr);
	if (!Process.IsValid() || ProcessId == 0)
	{
		if (Process.IsValid())
		{
			FPlatformProcess::CloseProc(Process);
		}
		OutError = TEXT("无法启动自动更新器");
		return false;
	}
	FPlatformProcess::CloseProc(Process);
	OutProcessId = static_cast<int32>(ProcessId);
	return true;
}

void FCGUpdateInstaller::Start(
	const FCGUpdateCheckResult& Update,
	const FString& PluginDir,
	TFunction<void(const FCGUpdateInstallResult&)> OnComplete)
{
	if (bBusy)
	{
		if (OnComplete)
		{
			OnComplete(MakeFailedResult(Update, TEXT("已有更新正在下载或准备安装")));
		}
		return;
	}

	auto Fail = [&Update, &OnComplete](const FString& Error)
	{
		if (OnComplete)
		{
			OnComplete(MakeFailedResult(Update, Error));
		}
	};

	if (Update.Status != ECGUpdateCheckStatus::UpdateAvailable
		|| Update.DownloadUrl.IsEmpty()
		|| !Update.DownloadUrl.StartsWith(ReleaseDownloadUrlPrefix, ESearchCase::CaseSensitive)
		|| !Update.DownloadAssetName.EndsWith(TEXT(".zip"), ESearchCase::CaseSensitive)
		|| Update.DownloadAssetName.Contains(TEXT("/"))
		|| Update.DownloadAssetName.Contains(TEXT("\\"))
		|| !IsSha256Hex(Update.DownloadSha256)
		|| Update.DownloadSize <= 0
		|| Update.DownloadSize > MaxDownloadBytes)
	{
		Fail(TEXT("更新信息无效或缺少预编译包校验信息"));
		return;
	}

	FString CleanPluginDir = FPaths::ConvertRelativePathToFull(PluginDir);
	FPaths::NormalizeDirectoryName(CleanPluginDir);
	if (CleanPluginDir.IsEmpty() || !FileExistsAndNonEmpty(FPaths::Combine(CleanPluginDir, UpluginRelativePath)))
	{
		Fail(TEXT("无法定位当前插件目录"));
		return;
	}
	if (!IsUpdaterAvailable(CleanPluginDir))
	{
		Fail(TEXT("当前插件缺少自动更新器程序"));
		return;
	}

	PendingUpdate = Update;
	PendingPluginDir = CleanPluginDir;
	PendingToken = FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"))
		+ TEXT("_") + FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
	const FString RootDir = GetUpdateRootDir();
	PendingDownloadPath = FPaths::Combine(RootDir, TEXT("Downloads"), PendingToken + TEXT("_") + Update.DownloadAssetName);
	PendingDownloadPartPath = PendingDownloadPath + TEXT(".part");
	PendingStageRootDir = FPaths::Combine(RootDir, TEXT("Staging"), PendingToken);
	PendingStageDir = FPaths::Combine(PendingStageRootDir, ExpectedPluginFolderName);
	PendingRuntimeDir = FPaths::Combine(RootDir, TEXT("Runtime"), PendingToken);
	PendingManifestPath = FPaths::Combine(PendingRuntimeDir, TEXT("manifest.ini"));
	PendingBackupRoot = FPaths::Combine(RootDir, TEXT("Backups"));
	PendingLogPath = FPaths::Combine(PendingRuntimeDir, TEXT("update.log"));
	PendingResultPath = FPaths::Combine(PendingRuntimeDir, TEXT("result.txt"));

	// Complete 依赖这个成员回调把结果通知给 UI。必须在发起请求前保存，
	// 否则请求失败或暂存校验失败时 OnComplete 会被静默丢弃，界面一直停在“下载中”。
	Completion = MoveTemp(OnComplete);

	const int32 RequestSerial = ++ActiveRequestSerial;
	bBusy = true;

	// 优先复用 Downloads 中已下载且与当前 Release 附件完全匹配的更新包，避免重复从 GitHub 下载。
	FString CachedDownloadPath;
	if (FindCachedUpdatePackage(Update, CachedDownloadPath))
	{
		PendingDownloadPath = CachedDownloadPath;
		PendingDownloadPartPath.Reset();
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新安装] 复用本地 Downloads 中匹配的更新包，跳过 GitHub 下载：%s"), *PendingDownloadPath);
		StagePendingDownload();
		return;
	}

	Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(Update.DownloadUrl);
	Request->SetVerb(TEXT("GET"));
	Request->SetHeader(TEXT("User-Agent"), FString::Printf(TEXT("CGRenderManager/%s"), *Update.CurrentVersion));
	Request->SetHeader(TEXT("Accept"), TEXT("application/octet-stream"));
	Request->SetHeader(TEXT("Cache-Control"), TEXT("no-cache"));
	Request->SetTimeout(180.0f);
	Request->SetDelegateThreadPolicy(EHttpRequestDelegateThreadPolicy::CompleteOnGameThread);

	TWeakPtr<FCGUpdateInstaller> WeakSelf = AsShared();
	Request->OnProcessRequestComplete().BindLambda(
		[WeakSelf, RequestSerial](FHttpRequestPtr, FHttpResponsePtr Response, bool bConnectedSuccessfully)
		{
			if (TSharedPtr<FCGUpdateInstaller> Pinned = WeakSelf.Pin())
			{
				const int32 ResponseCode = Response.IsValid() ? Response->GetResponseCode() : 0;
				const TArray<uint8> Content = Response.IsValid() ? Response->GetContent() : TArray<uint8>();
				const FString FailureReason = Response.IsValid() ? FString(LexToString(Response->GetFailureReason())) : FString();
				Pinned->HandleDownloadResponse(RequestSerial, bConnectedSuccessfully, ResponseCode, Content, FailureReason);
			}
		});

	UE_LOG(LogCGRenderManager, Log, TEXT("[更新安装] 本地 Downloads 中没有匹配的更新包，开始从 GitHub 下载 %s（%lld 字节）"), *Update.DownloadAssetName, Update.DownloadSize);
	if (!Request->ProcessRequest())
	{
		Request.Reset();
		Complete(MakeFailedResult(PendingUpdate, TEXT("无法发起下载请求")));
	}
}

void FCGUpdateInstaller::HandleDownloadResponse(
	int32 RequestSerial,
	bool bConnectedSuccessfully,
	int32 ResponseCode,
	const TArray<uint8>& Content,
	const FString& FailureReason)
{
	if (!bBusy || RequestSerial != ActiveRequestSerial)
	{
		return;
	}
	Request.Reset();

	auto Fail = [this](const FString& Error)
	{
		IFileManager::Get().Delete(*PendingDownloadPartPath, false, true, true);
		Complete(MakeFailedResult(PendingUpdate, Error));
	};

	if (!bConnectedSuccessfully)
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新安装] 下载失败：%s"), *FailureReason);
		Fail(TEXT("下载失败，无法连接 GitHub，请检查网络后重试"));
		return;
	}
	if (ResponseCode != 200)
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新安装] 下载返回 HTTP %d"), ResponseCode);
		if (ResponseCode == 403 || ResponseCode == 429)
		{
			Fail(TEXT("下载请求受限，请稍后重试"));
		}
		else if (ResponseCode == 404)
		{
			Fail(TEXT("预编译包下载地址不存在"));
		}
		else
		{
			Fail(FString::Printf(TEXT("下载失败（HTTP %d）"), ResponseCode));
		}
		return;
	}
	if (Content.Num() == 0)
	{
		Fail(TEXT("下载的预编译包为空"));
		return;
	}
	if (static_cast<int64>(Content.Num()) != PendingUpdate.DownloadSize)
	{
		Fail(FString::Printf(TEXT("预编译包大小不一致（收到 %d 字节，应为 %lld 字节）"), Content.Num(), PendingUpdate.DownloadSize));
		return;
	}

	FString ActualSha256;
	if (!ComputeSha256Hex(Content.GetData(), Content.Num(), ActualSha256))
	{
		Fail(TEXT("无法校验预编译包 SHA256"));
		return;
	}
	if (!ActualSha256.Equals(PendingUpdate.DownloadSha256, ESearchCase::IgnoreCase))
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新安装] ZIP SHA256 不一致：期望 %s，实际 %s"), *PendingUpdate.DownloadSha256, *ActualSha256);
		Fail(TEXT("预编译包 SHA256 校验失败"));
		return;
	}

	IFileManager& FileManager = IFileManager::Get();
	const FString DownloadDir = FPaths::GetPath(PendingDownloadPath);
	if (!FileManager.MakeDirectory(*DownloadDir, true)
		|| !FFileHelper::SaveArrayToFile(Content, *PendingDownloadPartPath)
		|| !FileManager.Move(*PendingDownloadPath, *PendingDownloadPartPath, true, true))
	{
		Fail(TEXT("无法保存下载的预编译包"));
		return;
	}
	UE_LOG(LogCGRenderManager, Log, TEXT("[更新安装] 下载完成并通过 SHA256 校验：%s"), *PendingDownloadPath);

	StagePendingDownload();
}

bool FCGUpdateInstaller::FindCachedUpdatePackage(const FCGUpdateCheckResult& Update, FString& OutPath) const
{
	OutPath.Reset();
	const FString DownloadDir = FPaths::Combine(GetUpdateRootDir(), TEXT("Downloads"));
	if (!IFileManager::Get().DirectoryExists(*DownloadDir))
	{
		return false;
	}

	TArray<FString> CandidatePaths;
	IFileManager::Get().FindFilesRecursive(CandidatePaths, *DownloadDir, TEXT("*.zip"), true, false);
	for (const FString& CandidatePath : CandidatePaths)
	{
		if (IFileManager::Get().FileSize(*CandidatePath) != Update.DownloadSize)
		{
			continue;
		}
		FString ActualSha256;
		if (!ComputeFileSha256(CandidatePath, ActualSha256))
		{
			UE_LOG(LogCGRenderManager, Log, TEXT("[更新安装] 无法校验本地候选更新包，跳过：%s"), *CandidatePath);
			continue;
		}
		if (ActualSha256.Equals(Update.DownloadSha256, ESearchCase::IgnoreCase))
		{
			OutPath = CandidatePath;
			return true;
		}
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新安装] 本地更新包 SHA256 不匹配，跳过：%s（期望 %s，实际 %s）"), *CandidatePath, *Update.DownloadSha256, *ActualSha256);
	}
	return false;
}

void FCGUpdateInstaller::StagePendingDownload()
{
	FCGUpdateInstallResult Result;
	Result.Status = ECGUpdateInstallStatus::Staging;
	Result.LatestVersion = PendingUpdate.LatestVersion;
	Result.EngineVersion = PendingUpdate.EngineVersion;
	Result.DownloadPath = PendingDownloadPath;
	if (!StageDownloadedZip(Result))
	{
		IFileManager::Get().DeleteDirectory(*PendingStageRootDir, false, true);
		Complete(MakeFailedResult(PendingUpdate, Result.ErrorMessage));
		return;
	}

	Result.Status = ECGUpdateInstallStatus::Ready;
	Complete(Result);
}

bool FCGUpdateInstaller::StageDownloadedZip(FCGUpdateInstallResult& OutResult)
{
	IFileManager& FileManager = IFileManager::Get();
	FString Error;
	auto Fail = [&Error, &OutResult](const FString& Message)
	{
		Error = Message;
		OutResult.ErrorMessage = Message;
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新安装] 暂存校验失败：%s"), *Message);
		return false;
	};

	OutResult.StageRootDir = PendingStageRootDir;
	OutResult.StageDir = PendingStageDir;
	OutResult.BackupRoot = PendingBackupRoot;
	OutResult.ManifestPath = PendingManifestPath;
	OutResult.RuntimeHelperPath = FPaths::Combine(PendingRuntimeDir, TEXT("CGRenderManagerUpdate.exe"));

	FileManager.DeleteDirectory(*PendingStageRootDir, false, true);
	if (!FileManager.MakeDirectory(*PendingStageDir, true))
	{
		return Fail(TEXT("无法创建更新暂存目录"));
	}

	TUniquePtr<IFileHandle> FileHandle(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*PendingDownloadPath, false));
	if (!FileHandle.IsValid())
	{
		return Fail(TEXT("无法读取下载的预编译包"));
	}
	FZipArchiveReader Reader(FileHandle.Release());
	if (!Reader.IsValid())
	{
		return Fail(TEXT("下载的文件不是有效的 ZIP 包"));
	}

	const TArray<FString> EntryNames = Reader.GetFileNames();
	if (EntryNames.Num() == 0 || EntryNames.Num() > 200000)
	{
		return Fail(TEXT("预编译包内容为空或文件数量异常"));
	}

	TSet<FString> SeenFiles;
	int64 TotalBytes = 0;
	bool bHasUplugin = false;
	bool bHasDll = false;
	bool bHasHelper = false;
	for (const FString& RawEntry : EntryNames)
	{
		FString Entry = RawEntry;
		Entry.ReplaceInline(TEXT("\\"), TEXT("/"));
		const bool bDirectoryEntry = Entry.EndsWith(TEXT("/"));
		while (Entry.EndsWith(TEXT("/")))
		{
			Entry.LeftChopInline(1);
		}
		if (Entry.IsEmpty())
		{
			continue;
		}
		if (Entry.StartsWith(TEXT("/")) || Entry.Contains(TEXT(":")))
		{
			return Fail(FString::Printf(TEXT("预编译包包含非法路径：%s"), *RawEntry));
		}

		TArray<FString> Parts;
		Entry.ParseIntoArray(Parts, TEXT("/"), true);
		if (Parts.Num() == 0 || !Parts[0].Equals(ExpectedPluginFolderName, ESearchCase::CaseSensitive))
		{
			return Fail(FString::Printf(TEXT("预编译包根目录不是 CGRenderManager：%s"), *RawEntry));
		}
		for (const FString& Part : Parts)
		{
			if (Part == TEXT(".") || Part == TEXT("..") || Part.IsEmpty())
			{
				return Fail(FString::Printf(TEXT("预编译包包含非法路径：%s"), *RawEntry));
			}
		}
		if (Parts.Num() == 1)
		{
			if (bDirectoryEntry)
			{
				continue;
			}
			return Fail(FString::Printf(TEXT("预编译包包含非法文件：%s"), *RawEntry));
		}

		FString Relative = Entry.Mid(Parts[0].Len());
		if (Relative.StartsWith(TEXT("/")))
		{
			Relative.RightChopInline(1);
		}
		const FString RelativeKey = Relative.ToLower();
		if (bDirectoryEntry)
		{
			continue;
		}
		if (SeenFiles.Contains(RelativeKey))
		{
			return Fail(FString::Printf(TEXT("预编译包包含重复文件：%s"), *Relative));
		}
		SeenFiles.Add(RelativeKey);

		TArray<uint8> Data;
		if (!Reader.TryReadFile(RawEntry, Data))
		{
			return Fail(FString::Printf(TEXT("无法读取预编译包内文件：%s"), *Relative));
		}
		TotalBytes += Data.Num();
		if (TotalBytes > MaxExtractedBytes)
		{
			return Fail(TEXT("预编译包解压后体积超过安全限制"));
		}

		const FString OutPath = FPaths::Combine(PendingStageDir, Relative);
		if (!FileManager.MakeDirectory(*FPaths::GetPath(OutPath), true)
			|| !FFileHelper::SaveArrayToFile(Data, *OutPath))
		{
			return Fail(FString::Printf(TEXT("无法写入暂存文件：%s"), *Relative));
		}

		if (RelativeKey == TEXT("cgrrendermanager.uplugin"))
		{
			bHasUplugin = true;
		}
		else if (RelativeKey == TEXT("binaries/win64/unrealeditor-cgrrendermanager.dll"))
		{
			bHasDll = true;
		}
		else if (RelativeKey == TEXT("binaries/win64/cgrrendermanagerupdate.exe"))
		{
			bHasHelper = true;
		}
	}

	if (!bHasUplugin || !bHasDll || !bHasHelper)
	{
		// ZIP 条目名可能使用反斜杠或其它等价写法；是否可用于更新以实际解压结果为准。
		UE_LOG(LogCGRenderManager, Log,
			TEXT("[更新安装] 预编译包路径标记异常（uplugin=%d，DLL=%d，更新器=%d），改用暂存目录文件检查"),
			bHasUplugin ? 1 : 0, bHasDll ? 1 : 0, bHasHelper ? 1 : 0);
	}

	const bool bHasUpluginFile = FileExistsAndNonEmpty(FPaths::Combine(PendingStageDir, UpluginRelativePath));
	const bool bHasDllFile = FileExistsAndNonEmpty(FPaths::Combine(PendingStageDir, DllRelativePath));
	const bool bHasHelperFile = FileExistsAndNonEmpty(FPaths::Combine(PendingStageDir, HelperRelativePath));
	if (!bHasUpluginFile || !bHasDllFile || !bHasHelperFile)
	{
		UE_LOG(LogCGRenderManager, Log,
			TEXT("[更新安装] 暂存目录缺少必要文件：uplugin=%d，DLL=%d，更新器=%d（已发现文件 %d 个）"),
			bHasUpluginFile ? 1 : 0, bHasDllFile ? 1 : 0, bHasHelperFile ? 1 : 0, SeenFiles.Num());
		return Fail(TEXT("预编译包缺少主插件描述文件、运行时 DLL 或自动更新器"));
	}

	const FString UpluginPath = FPaths::Combine(PendingStageDir, UpluginRelativePath);
	FString UpluginContent;
	if (!FFileHelper::LoadFileToString(UpluginContent, *UpluginPath))
	{
		return Fail(TEXT("无法读取预编译包内的插件描述文件"));
	}
	TSharedPtr<FJsonObject> RootObject;
	const TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(UpluginContent);
	if (!FJsonSerializer::Deserialize(JsonReader, RootObject) || !RootObject.IsValid())
	{
		return Fail(TEXT("预编译包内的插件描述文件不是有效 JSON"));
	}

	FString InstalledVersionName;
	bool bInstalled = false;
	FString InstalledEngineVersion;
	if (!RootObject->TryGetStringField(TEXT("VersionName"), InstalledVersionName)
		|| !RootObject->TryGetBoolField(TEXT("Installed"), bInstalled)
		|| !RootObject->TryGetStringField(TEXT("EngineVersion"), InstalledEngineVersion))
	{
		return Fail(TEXT("预编译包的插件描述文件缺少版本或引擎信息"));
	}
	if (!bInstalled)
	{
		return Fail(TEXT("预编译包未标记为已安装版本（Installed=false）"));
	}
	bool bVersionValid = false;
	if (FCGUpdateChecker::CompareVersions(InstalledVersionName, PendingUpdate.LatestVersion, bVersionValid) != 0 || !bVersionValid)
	{
		return Fail(FString::Printf(TEXT("预编译包版本 %s 与 Release 标签 %s 不一致"), *InstalledVersionName, *PendingUpdate.LatestVersion));
	}

	int32 InstalledEngineMajor = 0;
	int32 InstalledEngineMinor = 0;
	int32 InstalledEnginePatch = 0;
	FString EngineCoreText = InstalledEngineVersion;
	int32 DashIndex = INDEX_NONE;
	if (EngineCoreText.FindChar(TEXT('-'), DashIndex))
	{
		EngineCoreText.LeftInline(DashIndex);
	}
	TArray<FString> EngineParts;
	EngineCoreText.ParseIntoArray(EngineParts, TEXT("."), false);
	bool bEngineParsed = EngineParts.Num() >= 2;
	auto ParseEnginePart = [](const FString& Part, int32& OutValue) -> bool
	{
		if (Part.IsEmpty())
		{
			return false;
		}
		for (const TCHAR Ch : Part)
		{
			if (Ch < TEXT('0') || Ch > TEXT('9'))
			{
				return false;
			}
		}
		OutValue = FCString::Atoi(*Part);
		return true;
	};
	bEngineParsed = bEngineParsed
		&& ParseEnginePart(EngineParts[0], InstalledEngineMajor)
		&& ParseEnginePart(EngineParts[1], InstalledEngineMinor)
		&& (EngineParts.Num() < 3 || ParseEnginePart(EngineParts[2], InstalledEnginePatch));
	int32 ExpectedMajor = 0;
	int32 ExpectedMinor = 0;
	int32 ExpectedPatch = 0;
	if (!bEngineParsed
		|| !FCGUpdateChecker::ParseVersion(PendingUpdate.EngineVersion, ExpectedMajor, ExpectedMinor, ExpectedPatch)
		|| InstalledEngineMajor != ExpectedMajor
		|| InstalledEngineMinor != ExpectedMinor)
	{
		return Fail(FString::Printf(TEXT("预编译包引擎版本 %s 与当前 UE %s 不匹配"), *InstalledEngineVersion, *PendingUpdate.EngineVersion));
	}
	// 预编译包的 EngineVersion 沿用引擎 Build.version 的打包口径（非 license 版本 Patch 显示为 0），
	// 因此这里校验主/次版本，补丁版本由上面已匹配的 Precompiled_<Major.Minor.Patch>.zip 附件名保证。

	const FString DllPath = FPaths::Combine(PendingStageDir, DllRelativePath);
	FString DllSha256;
	if (!ComputeFileSha256(DllPath, DllSha256))
	{
		return Fail(TEXT("无法计算预编译包 DLL 的 SHA256"));
	}

	if (!FileManager.MakeDirectory(*PendingRuntimeDir, true))
	{
		return Fail(TEXT("无法创建更新运行目录"));
	}
	const FString HelperSource = FPaths::Combine(PendingStageDir, HelperRelativePath);
	if (FileManager.Copy(*OutResult.RuntimeHelperPath, *HelperSource, true, true) != COPY_OK)
	{
		return Fail(TEXT("无法复制自动更新器到运行目录"));
	}

	const FString EditorExe = FPlatformProcess::ExecutablePath();
	const FString EditorArgs = GetEditorRestartArguments();
	const FString EditorWorkingDir = FPaths::GetPath(EditorExe);
	auto AddManifestLine = [](FString& Text, const TCHAR* Key, const FString& Value)
	{
		Text += Key;
		Text += TEXT("=");
		// 更新器按行解析 key=value；Windows 路径与命令行参数中的反斜杠、引号保持原样，
		// 只把会破坏行结构的换行替换成空格。
		FString SingleLine = Value;
		SingleLine.ReplaceInline(TEXT("\r"), TEXT(" "));
		SingleLine.ReplaceInline(TEXT("\n"), TEXT(" "));
		Text += SingleLine;
		Text += TEXT("\n");
	};
	FString ManifestText;
	AddManifestLine(ManifestText, TEXT("parent_pid"), FString::FromInt(static_cast<int32>(FPlatformProcess::GetCurrentProcessId())));
	AddManifestLine(ManifestText, TEXT("target_dir"), PendingPluginDir);
	AddManifestLine(ManifestText, TEXT("stage_dir"), PendingStageDir);
	AddManifestLine(ManifestText, TEXT("backup_root"), PendingBackupRoot);
	AddManifestLine(ManifestText, TEXT("log_path"), PendingLogPath);
	AddManifestLine(ManifestText, TEXT("result_path"), PendingResultPath);
	AddManifestLine(ManifestText, TEXT("expected_dll_sha256"), DllSha256);
	AddManifestLine(ManifestText, TEXT("stage_version"), PendingUpdate.LatestVersion);
	AddManifestLine(ManifestText, TEXT("editor_exe"), EditorExe);
	AddManifestLine(ManifestText, TEXT("editor_args"), EditorArgs);
	AddManifestLine(ManifestText, TEXT("editor_working_dir"), EditorWorkingDir);
	AddManifestLine(ManifestText, TEXT("restart"), TEXT("1"));
	AddManifestLine(ManifestText, TEXT("wait_timeout_seconds"), TEXT("1800"));
	if (!FFileHelper::SaveStringToFile(ManifestText, *PendingManifestPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		return Fail(TEXT("无法写入更新清单"));
	}

	OutResult.DllPath = DllPath;
	OutResult.DllSha256 = DllSha256;
	OutResult.RuntimeHelperPath = FPaths::Combine(PendingRuntimeDir, TEXT("CGRenderManagerUpdate.exe"));
	UE_LOG(LogCGRenderManager, Log, TEXT("[更新安装] 预编译包已暂存并通过校验：版本 %s，UE %s，DLL SHA256 %s"), *InstalledVersionName, *InstalledEngineVersion, *DllSha256);
	return true;
}

void FCGUpdateInstaller::Complete(const FCGUpdateInstallResult& Result)
{
	// 先把状态和回调挪出来，允许调用者在回调里立即发起下一次下载。
	TFunction<void(const FCGUpdateInstallResult&)> Callback = MoveTemp(Completion);
	Completion = nullptr;
	bBusy = false;
	Request.Reset();
	++ActiveRequestSerial;
	if (Callback)
	{
		Callback(Result);
	}
}
