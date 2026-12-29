#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <bcrypt.h>
#include <shellapi.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <limits>
#include <map>
#include <string>
#include <vector>

#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "shell32.lib")

namespace
{
	struct FOptions
	{
		DWORD ParentPid = 0;
		std::wstring TargetDir;
		std::wstring StageDir;
		std::wstring BackupRoot;
		std::wstring LogPath;
		std::wstring ResultPath;
		std::wstring ExpectedDllSha256;
		std::wstring StageVersion;
		std::wstring EditorExe;
		std::wstring EditorProject;
		DWORD WaitTimeoutSeconds = 1800;
		bool bRestart = false;
	};

	HANDLE GLogHandle = INVALID_HANDLE_VALUE;
	std::wstring GLogPath;

	std::wstring Trim(const std::wstring& Value)
	{
		size_t Start = 0;
		while (Start < Value.size() && (Value[Start] == L' ' || Value[Start] == L'\t' || Value[Start] == L'\r'))
		{
			++Start;
		}
		size_t End = Value.size();
		while (End > Start && (Value[End - 1] == L' ' || Value[End - 1] == L'\t' || Value[End - 1] == L'\r'))
		{
			--End;
		}
		return Value.substr(Start, End - Start);
	}

	std::wstring WideFromUtf8(const std::string& Input)
	{
		if (Input.empty())
		{
			return std::wstring();
		}
		const int Length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, Input.data(), static_cast<int>(Input.size()), nullptr, 0);
		if (Length <= 0)
		{
			return std::wstring();
		}
		std::wstring Output(static_cast<size_t>(Length), L'\0');
		MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, Input.data(), static_cast<int>(Input.size()), Output.data(), Length);
		return Output;
	}

	std::string Utf8FromWide(const std::wstring& Input)
	{
		if (Input.empty())
		{
			return std::string();
		}
		const int Length = WideCharToMultiByte(CP_UTF8, 0, Input.data(), static_cast<int>(Input.size()), nullptr, 0, nullptr, nullptr);
		if (Length <= 0)
		{
			return std::string();
		}
		std::string Output(static_cast<size_t>(Length), '\0');
		WideCharToMultiByte(CP_UTF8, 0, Input.data(), static_cast<int>(Input.size()), Output.data(), Length, nullptr, nullptr);
		return Output;
	}

	std::wstring WindowsErrorText(DWORD ErrorCode)
	{
		wchar_t* Buffer = nullptr;
		const DWORD Length = FormatMessageW(
			FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
			nullptr,
			ErrorCode,
			MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
			reinterpret_cast<LPWSTR>(&Buffer),
			0,
			nullptr);
		std::wstring Text;
		if (Length > 0 && Buffer)
		{
			Text.assign(Buffer, Length);
			while (!Text.empty() && (Text.back() == L'\r' || Text.back() == L'\n' || Text.back() == L' '))
			{
				Text.pop_back();
			}
		}
		else
		{
			Text = L"Windows error";
		}
		if (Buffer)
		{
			LocalFree(Buffer);
		}
		return Text + L" (" + std::to_wstring(ErrorCode) + L")";
	}

	std::wstring ParentDirectory(const std::wstring& Path)
	{
		const size_t Pos = Path.find_last_of(L"\\/");
		if (Pos == std::wstring::npos)
		{
			return std::wstring();
		}
		if (Pos == 2 && Path[1] == L':')
		{
			return Path.substr(0, 3);
		}
		if (Pos == 0)
		{
			return Path.substr(0, 1);
		}
		return Path.substr(0, Pos);
	}

	std::wstring JoinPath(const std::wstring& Left, const std::wstring& Right)
	{
		if (Left.empty())
		{
			return Right;
		}
		if (Right.empty())
		{
			return Left;
		}
		if (Left.back() == L'\\' || Left.back() == L'/')
		{
			return Left + Right;
		}
		return Left + L"\\" + Right;
	}

	std::wstring NormalizePath(std::wstring Path)
	{
		std::replace(Path.begin(), Path.end(), L'/', L'\\');
		while (Path.size() > 3 && (Path.back() == L'\\' || Path.back() == L'/'))
		{
			Path.pop_back();
		}
		return Path;
	}

	bool FileExists(const std::wstring& Path)
	{
		const DWORD Attributes = GetFileAttributesW(Path.c_str());
		return Attributes != INVALID_FILE_ATTRIBUTES && (Attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
	}

	bool DirectoryExists(const std::wstring& Path)
	{
		const DWORD Attributes = GetFileAttributesW(Path.c_str());
		return Attributes != INVALID_FILE_ATTRIBUTES && (Attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
	}

	bool IsUProjectFile(const std::wstring& Path)
	{
		if (Path.empty() || !FileExists(Path))
		{
			return false;
		}
		const size_t Dot = Path.find_last_of(L'.');
		return Dot != std::wstring::npos && _wcsicmp(Path.c_str() + Dot, L".uproject") == 0;
	}

	bool FindProjectFileInDirectory(const std::wstring& Directory, std::wstring& OutProject)
	{
		OutProject.clear();
		if (Directory.empty())
		{
			return false;
		}
		WIN32_FIND_DATAW Data{};
		const std::wstring Pattern = JoinPath(Directory, L"*.uproject");
		HANDLE Find = FindFirstFileW(Pattern.c_str(), &Data);
		if (Find == INVALID_HANDLE_VALUE)
		{
			return false;
		}
		std::vector<std::wstring> Candidates;
		do
		{
			if ((Data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
			{
				Candidates.push_back(JoinPath(Directory, Data.cFileName));
			}
		} while (FindNextFileW(Find, &Data));
		FindClose(Find);
		if (Candidates.empty())
		{
			return false;
		}
		if (Candidates.size() == 1)
		{
			OutProject = Candidates[0];
			return true;
		}

		// 同一目录存在多个 .uproject 时，只接受与目录同名的那一个，避免启动错误工程。
		std::wstring FolderName = Directory;
		const size_t LastSlash = FolderName.find_last_of(L"\\/");
		if (LastSlash != std::wstring::npos)
		{
			FolderName = FolderName.substr(LastSlash + 1);
		}
		for (const std::wstring& Candidate : Candidates)
		{
			std::wstring BaseName = Candidate;
			const size_t Slash = BaseName.find_last_of(L"\\/");
			if (Slash != std::wstring::npos)
			{
				BaseName = BaseName.substr(Slash + 1);
			}
			const size_t Dot = BaseName.rfind(L'.');
			if (Dot != std::wstring::npos)
			{
				BaseName.resize(Dot);
			}
			if (_wcsicmp(BaseName.c_str(), FolderName.c_str()) == 0)
			{
				OutProject = Candidate;
				return true;
			}
		}
		return false;
	}

	bool FindProjectFileForTarget(const std::wstring& TargetDir, std::wstring& OutProject)
	{
		OutProject.clear();
		std::wstring Directory = NormalizePath(TargetDir);
		for (int Level = 0; Level < 8; ++Level)
		{
			const std::wstring Parent = ParentDirectory(Directory);
			if (Parent.empty() || _wcsicmp(Parent.c_str(), Directory.c_str()) == 0)
			{
				break;
			}
			Directory = Parent;
			if (FindProjectFileInDirectory(Directory, OutProject))
			{
				return true;
			}
			if (Directory.size() <= 3)
			{
				break;
			}
		}
		return false;
	}

	bool ResolveRestartProject(const FOptions& Options, std::wstring& OutProject, std::wstring& OutSource)
	{
		// 优先从被更新的插件目录向上查找工程文件，确保一定重启“当前被更新的工程”；
		// 新清单的 editor_project 只作为插件位于非标准目录时的后备。
		if (FindProjectFileForTarget(Options.TargetDir, OutProject))
		{
			OutSource = L"target project root";
			return true;
		}
		if (IsUProjectFile(Options.EditorProject))
		{
			OutProject = Options.EditorProject;
			OutSource = L"manifest editor_project";
			return true;
		}
		return false;
	}

	bool EnsureDirectory(const std::wstring& Path)
	{
		if (Path.empty())
		{
			return false;
		}
		if (DirectoryExists(Path))
		{
			return true;
		}
		const DWORD Attributes = GetFileAttributesW(Path.c_str());
		if (Attributes != INVALID_FILE_ATTRIBUTES)
		{
			return false;
		}
		const std::wstring Parent = ParentDirectory(Path);
		if (!Parent.empty() && Parent != Path && !EnsureDirectory(Parent))
		{
			return false;
		}
		if (!CreateDirectoryW(Path.c_str(), nullptr))
		{
			return GetLastError() == ERROR_ALREADY_EXISTS && DirectoryExists(Path);
		}
		return true;
	}

	void CloseLog()
	{
		if (GLogHandle != INVALID_HANDLE_VALUE)
		{
			CloseHandle(GLogHandle);
			GLogHandle = INVALID_HANDLE_VALUE;
		}
	}

	bool OpenLog(const std::wstring& Path)
	{
		CloseLog();
		GLogPath = Path;
		if (Path.empty())
		{
			return false;
		}
		const std::wstring Parent = ParentDirectory(Path);
		if (!Parent.empty())
		{
			EnsureDirectory(Parent);
		}
		GLogHandle = CreateFileW(Path.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (GLogHandle == INVALID_HANDLE_VALUE)
		{
			return false;
		}
		LARGE_INTEGER Size{};
		if (GetFileSizeEx(GLogHandle, &Size) && Size.QuadPart > 0)
		{
			SetFilePointerEx(GLogHandle, Size, nullptr, FILE_BEGIN);
		}
		else
		{
			static const unsigned char Bom[3] = {0xEF, 0xBB, 0xBF};
			DWORD Written = 0;
			WriteFile(GLogHandle, Bom, sizeof(Bom), &Written, nullptr);
		}
		return true;
	}

	void Log(const std::wstring& Message)
	{
		SYSTEMTIME Time{};
		GetLocalTime(&Time);
		wchar_t Prefix[80] = {};
		swprintf_s(Prefix, L"[%04u-%02u-%02u %02u:%02u:%02u.%03u] ",
			Time.wYear, Time.wMonth, Time.wDay, Time.wHour, Time.wMinute, Time.wSecond, Time.wMilliseconds);
		std::wstring Line = std::wstring(Prefix) + Message + L"\r\n";
		const std::string Utf8 = Utf8FromWide(Line);
		if (GLogHandle != INVALID_HANDLE_VALUE)
		{
			DWORD Written = 0;
			WriteFile(GLogHandle, Utf8.data(), static_cast<DWORD>(Utf8.size()), &Written, nullptr);
			FlushFileBuffers(GLogHandle);
		}
		OutputDebugStringW(Line.c_str());
	}

	bool ReadFileToString(const std::wstring& Path, std::string& OutText)
	{
		HANDLE Handle = CreateFileW(Path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (Handle == INVALID_HANDLE_VALUE)
		{
			return false;
		}
		LARGE_INTEGER Size{};
		if (!GetFileSizeEx(Handle, &Size) || Size.QuadPart < 0 || Size.QuadPart > 64 * 1024 * 1024)
		{
			CloseHandle(Handle);
			return false;
		}
		OutText.resize(static_cast<size_t>(Size.QuadPart));
		size_t Offset = 0;
		while (Offset < OutText.size())
		{
			DWORD Read = 0;
			const DWORD Chunk = static_cast<DWORD>(std::min<size_t>(OutText.size() - Offset, 1024 * 1024));
			if (!ReadFile(Handle, OutText.data() + Offset, Chunk, &Read, nullptr) || Read == 0)
			{
				CloseHandle(Handle);
				return false;
			}
			Offset += Read;
		}
		CloseHandle(Handle);
		if (OutText.size() >= 3 && static_cast<unsigned char>(OutText[0]) == 0xEF && static_cast<unsigned char>(OutText[1]) == 0xBB && static_cast<unsigned char>(OutText[2]) == 0xBF)
		{
			OutText.erase(0, 3);
		}
		return true;
	}

	bool WriteUtf8File(const std::wstring& Path, const std::wstring& Text, std::wstring& OutError)
	{
		const std::wstring Parent = ParentDirectory(Path);
		if (!Parent.empty() && !EnsureDirectory(Parent))
		{
			OutError = L"无法创建目录：" + Parent;
			return false;
		}
		HANDLE Handle = CreateFileW(Path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (Handle == INVALID_HANDLE_VALUE)
		{
			OutError = L"无法写入文件：" + Path + L" — " + WindowsErrorText(GetLastError());
			return false;
		}
		static const unsigned char Bom[3] = {0xEF, 0xBB, 0xBF};
		DWORD Written = 0;
		WriteFile(Handle, Bom, sizeof(Bom), &Written, nullptr);
		const std::string Utf8 = Utf8FromWide(Text);
		bool bOk = true;
		size_t Offset = 0;
		while (Offset < Utf8.size())
		{
			const DWORD Chunk = static_cast<DWORD>(std::min<size_t>(Utf8.size() - Offset, 1024 * 1024));
			if (!WriteFile(Handle, Utf8.data() + Offset, Chunk, &Written, nullptr) || Written != Chunk)
			{
				bOk = false;
				break;
			}
			Offset += Written;
		}
		CloseHandle(Handle);
		if (!bOk)
		{
			OutError = L"写入文件失败：" + Path;
		}
		return bOk;
	}

	bool ParseUnsigned(const std::wstring& Text, unsigned long long& OutValue)
	{
		if (Text.empty())
		{
			return false;
		}
		wchar_t* End = nullptr;
		const unsigned long long Value = wcstoull(Text.c_str(), &End, 10);
		if (!End || *End != L'\0')
		{
			return false;
		}
		OutValue = Value;
		return true;
	}

	bool LoadManifest(const std::wstring& Path, FOptions& OutOptions, std::wstring& OutError)
	{
		std::string Raw;
		if (!ReadFileToString(Path, Raw))
		{
			OutError = L"无法读取更新清单：" + Path;
			return false;
		}
		const std::wstring Text = WideFromUtf8(Raw);
		if (Text.empty() && !Raw.empty())
		{
			OutError = L"更新清单不是有效的 UTF-8 文本";
			return false;
		}

		std::map<std::wstring, std::wstring> Values;
		size_t Offset = 0;
		while (Offset <= Text.size())
		{
			const size_t End = Text.find(L'\n', Offset);
			std::wstring Line = Text.substr(Offset, End == std::wstring::npos ? std::wstring::npos : End - Offset);
			if (!Line.empty() && Line.back() == L'\r')
			{
				Line.pop_back();
			}
			const std::wstring Trimmed = Trim(Line);
			if (!Trimmed.empty() && Trimmed[0] != L'#' && Trimmed[0] != L';' && Trimmed[0] != L'[')
			{
				const size_t Eq = Trimmed.find(L'=');
				if (Eq != std::wstring::npos)
				{
					Values[Trim(Trimmed.substr(0, Eq))] = Trim(Trimmed.substr(Eq + 1));
				}
			}
			if (End == std::wstring::npos)
			{
				break;
			}
			Offset = End + 1;
		}

		auto GetRequired = [&Values, &OutError](const wchar_t* Key, std::wstring& OutValue) -> bool
		{
			auto It = Values.find(Key);
			if (It == Values.end() || It->second.empty())
			{
				OutError = std::wstring(L"更新清单缺少必填项：") + Key;
				return false;
			}
			OutValue = It->second;
			return true;
		};

		std::wstring ParentPidText;
		std::wstring RestartText;
		std::wstring WaitText;
		if (!GetRequired(L"parent_pid", ParentPidText)
			|| !GetRequired(L"target_dir", OutOptions.TargetDir)
			|| !GetRequired(L"stage_dir", OutOptions.StageDir)
			|| !GetRequired(L"backup_root", OutOptions.BackupRoot)
			|| !GetRequired(L"log_path", OutOptions.LogPath)
			|| !GetRequired(L"result_path", OutOptions.ResultPath)
			|| !GetRequired(L"expected_dll_sha256", OutOptions.ExpectedDllSha256))
		{
			return false;
		}

		unsigned long long ParentPid = 0;
		if (!ParseUnsigned(ParentPidText, ParentPid) || ParentPid == 0 || ParentPid > (std::numeric_limits<DWORD>::max)())
		{
			OutError = L"parent_pid 无效";
			return false;
		}
		OutOptions.ParentPid = static_cast<DWORD>(ParentPid);
		OutOptions.TargetDir = NormalizePath(OutOptions.TargetDir);
		OutOptions.StageDir = NormalizePath(OutOptions.StageDir);
		OutOptions.BackupRoot = NormalizePath(OutOptions.BackupRoot);
		OutOptions.LogPath = NormalizePath(OutOptions.LogPath);
		OutOptions.ResultPath = NormalizePath(OutOptions.ResultPath);

		if (auto It = Values.find(L"stage_version"); It != Values.end())
		{
			OutOptions.StageVersion = It->second;
		}
		if (auto It = Values.find(L"editor_exe"); It != Values.end())
		{
			OutOptions.EditorExe = NormalizePath(It->second);
		}
		if (auto It = Values.find(L"editor_project"); It != Values.end())
		{
			OutOptions.EditorProject = NormalizePath(It->second);
		}
		if (auto It = Values.find(L"restart"); It != Values.end())
		{
			RestartText = Trim(It->second);
			OutOptions.bRestart = RestartText == L"1" || RestartText == L"true" || RestartText == L"TRUE";
		}
		if (auto It = Values.find(L"wait_timeout_seconds"); It != Values.end())
		{
			WaitText = Trim(It->second);
			unsigned long long Seconds = 0;
			if (ParseUnsigned(WaitText, Seconds) && Seconds >= 10 && Seconds <= 7 * 24 * 3600)
			{
				OutOptions.WaitTimeoutSeconds = static_cast<DWORD>(Seconds);
			}
		}

		if (OutOptions.bRestart && OutOptions.EditorExe.empty())
		{
			OutError = L"restart=1 但缺少 editor_exe";
			return false;
		}
		return true;
	}

	bool NormalizeSha256(const std::wstring& Input, std::wstring& OutHex)
	{
		std::wstring Hex = Trim(Input);
		if (Hex.size() > 7 && _wcsnicmp(Hex.c_str(), L"sha256:", 7) == 0)
		{
			Hex.erase(0, 7);
		}
		if (Hex.size() != 64)
		{
			return false;
		}
		for (wchar_t& Ch : Hex)
		{
			if (Ch >= L'A' && Ch <= L'F')
			{
				Ch = static_cast<wchar_t>(Ch - L'A' + L'a');
			}
			else if (!((Ch >= L'0' && Ch <= L'9') || (Ch >= L'a' && Ch <= L'f')))
			{
				return false;
			}
		}
		OutHex = Hex;
		return true;
	}

	bool GetFileSha256(const std::wstring& Path, std::wstring& OutHex, std::wstring& OutError)
	{
		HANDLE File = CreateFileW(Path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (File == INVALID_HANDLE_VALUE)
		{
			OutError = L"无法读取文件：" + Path + L" — " + WindowsErrorText(GetLastError());
			return false;
		}

		BCRYPT_ALG_HANDLE Alg = nullptr;
		BCRYPT_HASH_HANDLE Hash = nullptr;
		std::vector<unsigned char> HashObject;
		bool bOk = false;
		NTSTATUS Status = BCryptOpenAlgorithmProvider(&Alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0);
		if (Status < 0)
		{
			OutError = L"BCryptOpenAlgorithmProvider 失败";
		}
		else
		{
			DWORD ObjectLength = 0;
			DWORD ResultLength = 0;
			Status = BCryptGetProperty(Alg, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&ObjectLength), sizeof(ObjectLength), &ResultLength, 0);
			if (Status < 0 || ObjectLength == 0)
			{
				OutError = L"BCryptGetProperty 失败";
			}
			else
			{
				HashObject.resize(ObjectLength);
				Status = BCryptCreateHash(Alg, &Hash, HashObject.data(), ObjectLength, nullptr, 0, 0);
				if (Status < 0)
				{
					OutError = L"BCryptCreateHash 失败";
				}
				else
				{
					std::vector<unsigned char> Buffer(64 * 1024);
					bool bReadOk = true;
					for (;;)
					{
						DWORD Read = 0;
						if (!ReadFile(File, Buffer.data(), static_cast<DWORD>(Buffer.size()), &Read, nullptr))
						{
							OutError = L"读取 DLL 失败：" + WindowsErrorText(GetLastError());
							bReadOk = false;
							break;
						}
						if (Read == 0)
						{
							break;
						}
						if (BCryptHashData(Hash, Buffer.data(), Read, 0) < 0)
						{
							OutError = L"BCryptHashData 失败";
							bReadOk = false;
							break;
						}
					}
					if (bReadOk)
					{
						unsigned char Digest[32] = {};
						if (BCryptFinishHash(Hash, Digest, sizeof(Digest), 0) < 0)
						{
							OutError = L"BCryptFinishHash 失败";
						}
						else
						{
							static const wchar_t* HexDigits = L"0123456789abcdef";
							OutHex.clear();
							OutHex.reserve(64);
							for (unsigned char Byte : Digest)
							{
								OutHex.push_back(HexDigits[Byte >> 4]);
								OutHex.push_back(HexDigits[Byte & 0x0F]);
							}
							bOk = true;
						}
					}
				}
			}
		}
		if (Hash)
		{
			BCryptDestroyHash(Hash);
		}
		if (Alg)
		{
			BCryptCloseAlgorithmProvider(Alg, 0);
		}
		CloseHandle(File);
		return bOk;
	}

	bool StartsWithPath(const std::wstring& Path, const std::wstring& Prefix)
	{
		if (Prefix.size() > Path.size())
		{
			return false;
		}
		if (_wcsnicmp(Path.c_str(), Prefix.c_str(), Prefix.size()) != 0)
		{
			return false;
		}
		return Path.size() == Prefix.size() || Path[Prefix.size()] == L'\\' || Path[Prefix.size()] == L'/';
	}

	bool MoveDirectory(const std::wstring& Source, const std::wstring& Destination, std::wstring& OutError)
	{
		if (!MoveFileExW(Source.c_str(), Destination.c_str(), MOVEFILE_WRITE_THROUGH))
		{
			OutError = L"移动目录失败：" + Source + L" -> " + Destination + L" — " + WindowsErrorText(GetLastError());
			return false;
		}
		return true;
	}

	std::wstring TimestampForPath()
	{
		SYSTEMTIME Time{};
		GetLocalTime(&Time);
		wchar_t Buffer[40] = {};
		swprintf_s(Buffer, L"%04u%02u%02u_%02u%02u%02u", Time.wYear, Time.wMonth, Time.wDay, Time.wHour, Time.wMinute, Time.wSecond);
		return Buffer;
	}

	bool WriteResult(const std::wstring& Path, const std::wstring& Content)
	{
		std::wstring Error;
		return WriteUtf8File(Path, Content, Error);
	}

	std::wstring QuoteArgument(const std::wstring& Argument)
	{
		std::wstring Result = L"\"";
		size_t Backslashes = 0;
		for (const wchar_t Ch : Argument)
		{
			if (Ch == L'\\')
			{
				++Backslashes;
			}
			else if (Ch == L'"')
			{
				Result.append(Backslashes * 2 + 1, L'\\');
				Result.push_back(L'"');
				Backslashes = 0;
			}
			else
			{
				Result.append(Backslashes, L'\\');
				Result.push_back(Ch);
				Backslashes = 0;
			}
		}
		Result.append(Backslashes * 2, L'\\');
		Result.push_back(L'"');
		return Result;
	}

	int Run(const FOptions& Options)
	{
		Log(L"=== CGRenderManagerUpdate start ===");
		Log(L"Parent PID: " + std::to_wstring(Options.ParentPid));
		Log(L"Target: " + Options.TargetDir);
		Log(L"Stage: " + Options.StageDir);
		Log(L"Backup root: " + Options.BackupRoot);
		if (!Options.StageVersion.empty())
		{
			Log(L"Stage version: " + Options.StageVersion);
		}

		if (IsDebuggerPresent())
		{
			Log(L"Warning: helper is running under a debugger");
		}

		std::wstring ExpectedSha;
		if (!NormalizeSha256(Options.ExpectedDllSha256, ExpectedSha))
		{
			Log(L"Invalid expected_dll_sha256");
			WriteResult(Options.ResultPath, L"status=failed\r\nerror=invalid_manifest_sha256\r\n");
			return 3;
		}

		// 1) 等待编辑器退出。父进程已不存在时直接继续。
		HANDLE Parent = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, Options.ParentPid);
		if (!Parent)
		{
			const DWORD Error = GetLastError();
			if (Error == ERROR_INVALID_PARAMETER)
			{
				Log(L"Parent process already exited");
			}
			else
			{
				Log(L"Cannot open parent process: " + WindowsErrorText(Error));
				WriteResult(Options.ResultPath, L"status=failed\r\nerror=cannot_open_parent\r\n");
				return 4;
			}
		}
		else
		{
			Log(L"Waiting for editor process to exit");
			const DWORD WaitResult = WaitForSingleObject(Parent, Options.WaitTimeoutSeconds * 1000);
			CloseHandle(Parent);
			if (WaitResult == WAIT_TIMEOUT)
			{
				Log(L"Timed out waiting for editor to exit; installation aborted");
				WriteResult(Options.ResultPath, L"status=failed\r\nerror=wait_timeout\r\n");
				return 5;
			}
			if (WaitResult != WAIT_OBJECT_0)
			{
				Log(L"WaitForSingleObject failed: " + WindowsErrorText(GetLastError()));
				WriteResult(Options.ResultPath, L"status=failed\r\nerror=wait_failed\r\n");
				return 6;
			}
			Log(L"Editor process exited");
		}

		// 2) 移动前验证暂存包与路径关系，确保任何失败都保留旧插件。
		const std::wstring StageUplugin = JoinPath(Options.StageDir, L"CGRenderManager.uplugin");
		const std::wstring StageDll = JoinPath(JoinPath(JoinPath(Options.StageDir, L"Binaries"), L"Win64"), L"UnrealEditor-CGRenderManager.dll");
		const std::wstring StageHelper = JoinPath(JoinPath(JoinPath(Options.StageDir, L"Binaries"), L"Win64"), L"CGRenderManagerUpdate.exe");
		const std::wstring TargetUplugin = JoinPath(Options.TargetDir, L"CGRenderManager.uplugin");
		if (!DirectoryExists(Options.TargetDir) || !FileExists(TargetUplugin))
		{
			Log(L"Current plugin directory is missing or invalid: " + Options.TargetDir);
			WriteResult(Options.ResultPath, L"status=failed\r\nerror=invalid_target_dir\r\n");
			return 7;
		}
		if (!DirectoryExists(Options.StageDir) || !FileExists(StageUplugin) || !FileExists(StageDll) || !FileExists(StageHelper))
		{
			Log(L"Staged plugin package is incomplete");
			WriteResult(Options.ResultPath, L"status=failed\r\nerror=incomplete_stage\r\n");
			return 8;
		}
		if (StartsWithPath(Options.StageDir, Options.TargetDir) || StartsWithPath(Options.TargetDir, Options.StageDir)
			|| StartsWithPath(Options.BackupRoot, Options.StageDir) || StartsWithPath(Options.StageDir, Options.BackupRoot))
		{
			Log(L"Path relationship is unsafe (target/stage/backup overlap)");
			WriteResult(Options.ResultPath, L"status=failed\r\nerror=unsafe_paths\r\n");
			return 9;
		}

		std::wstring ShaError;
		std::wstring BeforeSha;
		if (!GetFileSha256(StageDll, BeforeSha, ShaError) || BeforeSha != ExpectedSha)
		{
			Log(L"Staged DLL SHA256 mismatch or unreadable: " + (ShaError.empty() ? L"hash mismatch" : ShaError));
			WriteResult(Options.ResultPath, L"status=failed\r\nerror=staged_dll_hash_mismatch\r\n");
			return 10;
		}
		Log(L"Staged DLL SHA256 verified: " + BeforeSha);

		if (!EnsureDirectory(Options.BackupRoot))
		{
			Log(L"Cannot create backup root: " + Options.BackupRoot);
			WriteResult(Options.ResultPath, L"status=failed\r\nerror=cannot_create_backup_root\r\n");
			return 11;
		}

		const std::wstring Stamp = TimestampForPath();
		std::wstring BackupDir = JoinPath(Options.BackupRoot, L"backup_" + Stamp + L"_" + std::to_wstring(GetCurrentProcessId()));
		for (int Suffix = 1; DirectoryExists(BackupDir); ++Suffix)
		{
			BackupDir = JoinPath(Options.BackupRoot, L"backup_" + Stamp + L"_" + std::to_wstring(GetCurrentProcessId()) + L"_" + std::to_wstring(Suffix));
		}

		// 3) 旧插件整体移到备份目录。失败时尚未触碰新包，直接退出。
		std::wstring MoveError;
		if (!MoveDirectory(Options.TargetDir, BackupDir, MoveError))
		{
			Log(MoveError);
			WriteResult(Options.ResultPath, L"status=failed\r\nerror=move_target_to_backup_failed\r\n");
			return 12;
		}
		Log(L"Old plugin moved to backup: " + BackupDir);

		// 4) 暂存目录成为新的插件目录。失败时回滚旧插件。
		if (!MoveDirectory(Options.StageDir, Options.TargetDir, MoveError))
		{
			Log(MoveError);
			std::wstring RollbackError;
			const bool bRollbackOk = MoveDirectory(BackupDir, Options.TargetDir, RollbackError);
			if (bRollbackOk)
			{
				Log(L"Rollback succeeded; old plugin restored");
			}
			else
			{
				Log(L"Rollback FAILED: " + RollbackError);
				Log(L"Old plugin remains at: " + BackupDir);
			}
			WriteResult(Options.ResultPath, std::wstring(L"status=failed\r\nerror=move_stage_to_target_failed\r\nrollback=") + (bRollbackOk ? L"ok" : L"failed") + L"\r\nbackup=" + BackupDir + L"\r\n");
			return 13;
		}
		Log(L"New plugin directory installed");

		// 5) 安装后再次校验，异常时回滚。
		const std::wstring InstalledDll = JoinPath(JoinPath(JoinPath(Options.TargetDir, L"Binaries"), L"Win64"), L"UnrealEditor-CGRenderManager.dll");
		std::wstring AfterSha;
		if (!GetFileSha256(InstalledDll, AfterSha, ShaError) || AfterSha != ExpectedSha)
		{
			Log(L"Installed DLL SHA256 verification failed: " + (ShaError.empty() ? L"hash mismatch" : ShaError));
			std::wstring FailedDir = JoinPath(Options.BackupRoot, L"failed_" + Stamp + L"_" + std::to_wstring(GetCurrentProcessId()));
			std::wstring MoveFailedError;
			if (MoveDirectory(Options.TargetDir, FailedDir, MoveFailedError))
			{
				std::wstring RollbackError;
				if (MoveDirectory(BackupDir, Options.TargetDir, RollbackError))
				{
					Log(L"Rollback succeeded; old plugin restored");
					WriteResult(Options.ResultPath, std::wstring(L"status=failed\r\nerror=installed_dll_hash_mismatch\r\nrollback=ok\r\nbackup=") + BackupDir + L"\r\nfailed=" + FailedDir + L"\r\n");
					return 14;
				}
				Log(L"Rollback FAILED: " + RollbackError);
				WriteResult(Options.ResultPath, std::wstring(L"status=failed\r\nerror=installed_dll_hash_mismatch\r\nrollback=failed\r\nold=") + BackupDir + L"\r\nfailed=" + FailedDir + L"\r\n");
				return 15;
			}
			Log(L"Could not move failed installation aside: " + MoveFailedError);
			WriteResult(Options.ResultPath, std::wstring(L"status=failed\r\nerror=installed_dll_hash_mismatch\r\nrollback=failed\r\nold=") + BackupDir + L"\r\n");
			return 16;
		}
		Log(L"Installed DLL SHA256 verified: " + AfterSha);

		WriteResult(
			Options.ResultPath,
			std::wstring(L"status=success\r\nversion=") + Options.StageVersion + L"\r\nbackup=" + BackupDir + L"\r\ntime=" + Stamp + L"\r\n");
		Log(L"Update installed successfully; backup kept at: " + BackupDir);

		// 6) 可选：按原始命令行重启编辑器。更新已成功安装，即使重启失败也不回滚。
		if (Options.bRestart)
		{
			if (!FileExists(Options.EditorExe))
			{
				Log(L"Editor executable not found, cannot restart: " + Options.EditorExe);
				WriteResult(Options.ResultPath, std::wstring(L"status=success\r\nversion=") + Options.StageVersion + L"\r\nbackup=" + BackupDir + L"\r\nrestart=failed\r\nerror=editor_exe_not_found\r\n");
				return 20;
			}
			std::wstring ProjectFile;
			std::wstring ProjectSource;
			if (!ResolveRestartProject(Options, ProjectFile, ProjectSource))
			{
				Log(L"Editor project file not found under target project root or manifest editor_project");
				WriteResult(Options.ResultPath, std::wstring(L"status=success\r\nversion=") + Options.StageVersion + L"\r\nbackup=" + BackupDir + L"\r\nrestart=failed\r\nerror=editor_project_not_found\r\n");
				return 22;
			}
			const std::wstring WorkingDir = ParentDirectory(ProjectFile);
			// 始终把当前工程的 .uproject 作为显式参数传给 UnrealEditor.exe；
			// 不再依赖可能为空的原始 editor_args，避免不带工程启动而打开项目浏览器。
			const std::wstring CommandLine = QuoteArgument(Options.EditorExe) + L" " + QuoteArgument(ProjectFile);
			std::vector<wchar_t> MutableCommand(CommandLine.begin(), CommandLine.end());
			MutableCommand.push_back(L'\0');
			STARTUPINFOW Startup{};
			Startup.cb = sizeof(Startup);
			PROCESS_INFORMATION Process{};
			Log(L"Restart project: " + ProjectFile + L" (resolved from " + ProjectSource + L")");
			Log(L"Starting editor: " + CommandLine);
			const BOOL bStarted = CreateProcessW(
				Options.EditorExe.c_str(),
				MutableCommand.data(),
				nullptr,
				nullptr,
				FALSE,
				0,
				nullptr,
				WorkingDir.empty() ? nullptr : WorkingDir.c_str(),
				&Startup,
				&Process);
			if (!bStarted)
			{
				Log(L"Failed to restart editor: " + WindowsErrorText(GetLastError()));
				WriteResult(Options.ResultPath, std::wstring(L"status=success\r\nversion=") + Options.StageVersion + L"\r\nbackup=" + BackupDir + L"\r\nrestart=failed\r\nerror=create_process_failed\r\n");
				return 21;
			}
			Log(L"Editor restarted; PID=" + std::to_wstring(Process.dwProcessId));
			CloseHandle(Process.hThread);
			CloseHandle(Process.hProcess);
		}

		Log(L"=== CGRenderManagerUpdate finished successfully ===");
		return 0;
	}
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
	int ArgCount = 0;
	LPWSTR* Args = CommandLineToArgvW(GetCommandLineW(), &ArgCount);
	std::wstring ManifestPath;
	if (Args && ArgCount >= 3 && _wcsicmp(Args[1], L"--manifest") == 0)
	{
		ManifestPath = Args[2];
	}
	if (Args)
	{
		LocalFree(Args);
	}
	if (ManifestPath.empty())
	{
		return 2;
	}

	OpenLog(ManifestPath + L".log");

	FOptions Options;
	std::wstring LoadError;
	if (!LoadManifest(ManifestPath, Options, LoadError))
	{
		Log(L"Manifest error: " + LoadError);
		return 3;
	}

	OpenLog(Options.LogPath);
	Log(L"Manifest loaded: " + ManifestPath);
	const int Result = Run(Options);
	Log(L"CGRenderManagerUpdate exit code: " + std::to_wstring(Result));
	CloseLog();
	return Result;
}
