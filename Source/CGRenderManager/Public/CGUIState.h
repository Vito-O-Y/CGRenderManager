#pragma once

#include "CoreMinimal.h"

/**
 * 编辑器界面状态持久化（只记录界面记忆，不参与渲染）。
 * 路径：<Project>/Config/CGRenderManager/UIState.json
 * 结构：{ "lightingExpanded": { "<AreaKey>": true } }
 */
namespace CGUIState
{
	/** 灯光拆解页某个数据面板当前是否展开；文件里没有记录时返回 bDefaultExpanded。 */
	bool IsLightingAreaExpanded(const FString& AreaKey, bool bDefaultExpanded = true);

	/** 记录展开状态并立即落盘。 */
	void SetLightingAreaExpanded(const FString& AreaKey, bool bExpanded);

	/** 状态文件路径（日志 / 排查用）。 */
	FString GetPath();
}
