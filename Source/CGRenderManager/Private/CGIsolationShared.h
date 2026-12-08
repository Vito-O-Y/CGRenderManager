#pragma once

#include "CoreMinimal.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "MoviePipeline.h"

/** 只有活着的 PIE 世界才能被隔离/子关卡设置修改，编辑器世界的关卡流送绝不能碰。 */
inline bool IsUsableIsolationWorld(const UWorld* World)
{
	if (!World || !IsValid(World))
	{
		return false;
	}
	return World->IsPlayInEditor();
}

/** 日志用：世界包路径 + 类型 + PIE 标记，便于确认隔离到底作用在哪个世界上。 */
inline FString DescribeIsolationWorld(const UWorld* World)
{
	if (!World)
	{
		return TEXT("null");
	}
	return FString::Printf(TEXT("%s（包 %s，类型 %d，PIE %d）"),
		*World->GetName(),
		*World->GetPackage()->GetName(),
		static_cast<int32>(World->WorldType),
		World->IsPlayInEditor() ? 1 : 0);
}

/**
 * 解析隔离设置要作用的渲染世界。
 * 只接受「活的 PIE 世界」：管线自身的 PIE 世界 → GEditor->PlayWorld → GEngine 里任意 PIE 世界 → 设置自身世界。
 * 渲染结束/任务空档期没有任何 PIE 世界时返回 nullptr，绝不回退到编辑器世界。
 */
inline UWorld* ResolveIsolationWorld(const UObject* Setting, UMoviePipeline* InPipeline)
{
	UWorld* PipelineWorld = InPipeline ? InPipeline->GetWorld() : nullptr;
	if (IsUsableIsolationWorld(PipelineWorld))
	{
		return PipelineWorld;
	}

	if (GEditor && IsUsableIsolationWorld(GEditor->PlayWorld))
	{
		return GEditor->PlayWorld;
	}

	if (GEngine)
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::PIE && IsUsableIsolationWorld(Context.World()))
			{
				return Context.World();
			}
		}
	}

	UWorld* SettingWorld = Setting ? Setting->GetWorld() : nullptr;
	if (IsUsableIsolationWorld(SettingWorld))
	{
		return SettingWorld;
	}

	return nullptr;
}
