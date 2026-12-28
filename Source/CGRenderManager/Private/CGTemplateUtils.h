#pragma once

#include "CoreMinimal.h"
#include "CGRenderSettingsData.h"

/** 小队列模板是否为 AOV。 */
inline bool IsAOVTemplate(ECGQueueTemplate Template)
{
	return Template == ECGQueueTemplate::AOV;
}

/** 小队列模板是否为 ID。 */
inline bool IsIDTemplate(ECGQueueTemplate Template)
{
	return Template == ECGQueueTemplate::ID;
}

/** 是否使用独立数据（AOV / ID）：与 Lumen/路径追踪的灯光层数据互不共用。 */
inline bool IsSeparateDataTemplate(ECGQueueTemplate Template)
{
	return IsAOVTemplate(Template) || IsIDTemplate(Template);
}
