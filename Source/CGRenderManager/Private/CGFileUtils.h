#pragma once

#include "CoreMinimal.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "CGLog.h"

/**
 * JSON 文件原子保存：先写临时文件，把旧版本留一份为 <文件名>.bak，最后整文件替换。
 * 这样写盘中途崩溃/断电时，磁盘上至少保留一份完整可读的旧配置。
 */
inline bool SaveJsonAtomically(const FString& FilePath, const FString& JsonText)
{
	IFileManager& FileManager = IFileManager::Get();

	const FString Directory = FPaths::GetPath(FilePath);
	if (!Directory.IsEmpty())
	{
		FileManager.MakeDirectory(*Directory, true);
	}

	const FString TempPath = FilePath + TEXT(".tmp");
	if (!FFileHelper::SaveStringToFile(JsonText, *TempPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogCGRenderManager, Error, TEXT("[CGRenderManager] 临时文件写入失败: %s"), *TempPath);
		FileManager.Delete(*TempPath, false);
		return false;
	}

	// 旧版本统一备份到 <目录>/backup/ 下；失败也继续替换，避免因为备份失败导致配置无法保存。
	if (FileManager.FileExists(*FilePath))
	{
		const FString BackupDirectory = FPaths::Combine(FPaths::GetPath(FilePath), TEXT("backup"));
		FileManager.MakeDirectory(*BackupDirectory, true);
		const FString BackupPath = FPaths::Combine(BackupDirectory, FPaths::GetCleanFilename(FilePath) + TEXT(".bak"));
		FileManager.Delete(*BackupPath, false);
		FileManager.Copy(*BackupPath, *FilePath, true);
	}

	if (!FileManager.Move(*FilePath, *TempPath))
	{
		UE_LOG(LogCGRenderManager, Error, TEXT("[CGRenderManager] 替换配置失败: %s"), *FilePath);
		FileManager.Delete(*TempPath, false);
		return false;
	}
	return true;
}
