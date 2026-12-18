#pragma once

#include "CoreMinimal.h"

/** 四套影片流程主配置模板。 */
enum class ECGRenderTemplateType : uint8
{
	Lumen = 0,
	PathTracing = 1,
	AOV = 2,
	ID = 3
};

/**
 * 单个渲染模板：通过 Asset Picker 采集项目中的 UMoviePipelinePrimaryConfig。
 * 只保存资产路径，提交时复制到 Job，不修改用户原有的主配置。
 */
struct FCGRenderTemplate
{
	FString Name;
	ECGRenderTemplateType Type = ECGRenderTemplateType::Lumen;
	FString Description;
	FString SourceConfigPath;
};

/** 输出文件夹层级与文件名组合规则。 */
struct FCGOutputNamingRule
{
	// 文件夹层级组合
	bool bFolderShotNumber = true;
	bool bFolderQueueName = true;
	bool bFolderBigFolder = false;
	bool bFolderSmallFolder = true;

	// 文件名组合
	FString Separator = TEXT("_");
	bool bNameShotNumber = true;
	bool bNameQueueName = true;
	bool bNameBigFolder = false;
	bool bNameSmallFolder = true;
	bool bCustomName1 = false;
	FString CustomName1;
	bool bCustomName2 = false;
	FString CustomName2;

	/** 勾选顺序，决定文件名各段排列顺序。 */
	TArray<FString> NameOrder = { TEXT("ShotNumber"), TEXT("QueueName"), TEXT("SmallFolder") };
};

/** 全局输出设置（独立于渲染模板）。 */
struct FCGGlobalOutputSettings
{
	/** 输出路径；留空表示使用默认「项目目录/Render」。 */
	FString OutputRoot;
	bool bFormatEXR = true;
	bool bFormatPNG = false;
	/** 输出尺寸：勾选后创建 Job 时把主配置的输出分辨率 X/Y 各除以 2。 */
	bool bHalfResolution = false;
	FCGOutputNamingRule Naming;
};

struct FCGRenderSettings
{
	TArray<FCGRenderTemplate> Templates;
	FCGGlobalOutputSettings Output;
};

inline FCGRenderTemplate MakeDefaultRenderTemplate(ECGRenderTemplateType Type)
{
	FCGRenderTemplate Template;
	Template.Type = Type;

	switch (Type)
	{
	case ECGRenderTemplateType::Lumen:
		Template.Name = TEXT("Lumen");
		Template.Description = TEXT("Deferred Rendering。常规影视灯光、场景、角色合成前渲染。");
		break;

	case ECGRenderTemplateType::PathTracing:
		Template.Name = TEXT("路径追踪");
		Template.Description = TEXT("路径追踪。高质量光线追踪、反射、全局光照渲染。");
		break;

	case ECGRenderTemplateType::AOV:
		Template.Name = TEXT("AOV");
		Template.Description = TEXT("多通道 EXR。为后期合成提供分层数据（受渲染路径与 Render Pass 支持限制）。");
		break;

	case ECGRenderTemplateType::ID:
		Template.Name = TEXT("ID");
		Template.Description = TEXT("对象 ID / 蒙版数据。独立模板与数据，用于后期按 ID 提取；不做 _Light 子文件夹拆解。");
		break;

	default:
		break;
	}

	return Template;
}

inline FCGRenderSettings MakeDefaultRenderSettings()
{
	FCGRenderSettings Settings;
	Settings.Templates.Add(MakeDefaultRenderTemplate(ECGRenderTemplateType::Lumen));
	Settings.Templates.Add(MakeDefaultRenderTemplate(ECGRenderTemplateType::PathTracing));
	Settings.Templates.Add(MakeDefaultRenderTemplate(ECGRenderTemplateType::AOV));
	Settings.Templates.Add(MakeDefaultRenderTemplate(ECGRenderTemplateType::ID));
	return Settings;
}
