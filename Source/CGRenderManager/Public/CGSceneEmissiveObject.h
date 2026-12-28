#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Templates/Function.h"
#include "CGLightingData.h"
#include "CGSceneEmissiveObject.generated.h"

class UWorld;
class ULevelSequence;
class UMaterialParameterCollection;

/**
 * 灯光拆解中「场景」与「自发光」两个细节面板类别的数据对象。
 * 由 IDetailsView + IDetailCustomization 呈现。
 */
UCLASS()
class CGRENDERMANAGER_API UCGSceneEmissiveObject : public UObject
{
	GENERATED_BODY()

public:
	TFunction<void()> OnChanged;

	void NotifyChanged()
	{
		if (OnChanged)
		{
			OnChanged();
		}
	}

	UPROPERTY(EditAnywhere, Category = "Scene", meta = (DisplayName = "关卡（地图）"))
	TSoftObjectPtr<UWorld> Level;

	UPROPERTY(EditAnywhere, Category = "Scene", meta = (DisplayName = "定序器"))
	TSoftObjectPtr<ULevelSequence> Sequence;

	/** 材质参数集：所有名字以 Emissive 开头的标量参数都算一个自发光通道；换参数集/重新扫描后自动生成对应的通道层。 */
	UPROPERTY(EditAnywhere, Category = "Emissive", meta = (DisplayName = "材质参数集", ToolTip = "材质参数集里名字以 Emissive 开头的标量参数会作为自发光通道（每个通道在「文件夹开关」里生成一层）。"))
	TSoftObjectPtr<UMaterialParameterCollection> MaterialCollection;

	/** 勾选后：普通灯光层与 Color 层渲染时把所有自发光通道设为 0（屏蔽自发光）；EmissiveAll / 自发光通道层按各自规则写 0/1。 */
	UPROPERTY(EditAnywhere, Category = "Emissive", meta = (DisplayName = "屏蔽灯光层自发光"))
	bool bHideLightLayerEmissive = false;

	/** 当前小队列 Fog / FogAll（Fog+数字）灯光层 Job 的 Holdout 开关。 */
	UPROPERTY(EditAnywhere, Category = "Emissive", meta = (DisplayName = "场景 Holdout（Fog / FogAll）", ToolTip = "仅对 Lumen / 路径追踪模板生效，且只作用于 Fog、FogAll 或 Fog + 数字的灯光层 Job。勾选后该层 Job 自动开启累加器透明度；需要项目设置开启 Alpha Output 与 Support Primitive Alpha Holdout。下一次创建 Job 时生效。"))
	bool bHoldoutFogLayers = false;

	/** 当前小队列 FogT / FogTAll（FogT+数字）灯光层 Job 的 Holdout 开关。 */
	UPROPERTY(EditAnywhere, Category = "Emissive", meta = (DisplayName = "场景 Holdout（FogT）", ToolTip = "仅对 Lumen / 路径追踪模板生效，且只作用于 FogT、FogTAll 或 FogT + 数字的灯光层 Job。勾选后该层 Job 自动开启累加器透明度；需要项目设置开启 Alpha Output 与 Support Primitive Alpha Holdout。下一次创建 Job 时生效。"))
	bool bHoldoutFogTLayers = false;

	/**
	 * 默认不勾选=不覆盖，沿用主设置（模板）里的值。
	 * 勾选后：创建 Job 时把 MRQ 主设置里延迟渲染/路径追踪器的「累加器包含透明度」覆盖为 True。
	 * 对应 Fog/FogT Holdout 生效的 Job 不需要勾选此项，也会自动开启。
	 */
	UPROPERTY(EditAnywhere, Category = "Emissive", meta = (DisplayName = "累加器包含透明度", ToolTip = "默认不勾选=不覆盖，沿用主设置（模板）里的值。"))
	bool bAccumulatorIncludesAlpha = false;

	/**
	 * 当前小队列是否为 AOV 模板。
	 * AOV 时不判定自发光，面板把「其他设置」类别换成「其他设置 （Aov）」。
	 */
	bool bAOVMode = false;

	/**
	 * 当前小队列是否为 ID 模板。
	 * ID 时不判定自发光，面板把「其他设置」类别换成「其他设置 （ID）」。
	 */
	bool bIDMode = false;

	/** AOV 模板专用：对象 ID Pass 的 ID 类型。 */
	UPROPERTY(EditAnywhere, Category = "AOV", meta = (DisplayName = "AOV ID 类型"))
	ECGAOVIdType AOVIdType = ECGAOVIdType::Full;

	/** ID 模板专用：对象 ID Pass 的 ID 类型（与 AOV 独立）。 */
	UPROPERTY(EditAnywhere, Category = "ID", meta = (DisplayName = "ID 类型"))
	ECGAOVIdType IDIdType = ECGAOVIdType::Full;
};
