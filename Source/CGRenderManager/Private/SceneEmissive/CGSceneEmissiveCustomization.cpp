#include "SceneEmissive/CGSceneEmissiveCustomization.h"

#include "CGSceneEmissiveObject.h"

#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"

TSharedRef<IDetailCustomization> FCGSceneEmissiveCustomization::MakeInstance()
{
	return MakeShared<FCGSceneEmissiveCustomization>();
}

void FCGSceneEmissiveCustomization::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	// 按当前小队列的模板切换类别：AOV 显示「其他设置 （Aov）」，ID 显示「其他设置 （ID）」，其余显示「其他设置」。
	TArray<TWeakObjectPtr<UObject>> Objects;
	DetailBuilder.GetObjectsBeingCustomized(Objects);

	const UCGSceneEmissiveObject* EmissiveObject = Objects.Num() > 0
		? Cast<UCGSceneEmissiveObject>(Objects[0].Get())
		: nullptr;
	const bool bAOVMode = EmissiveObject != nullptr && EmissiveObject->bAOVMode;
	const bool bIDMode = EmissiveObject != nullptr && EmissiveObject->bIDMode;

	// 该字段在两个类别里都显示，位置由下面的 AddProperty 决定。
	DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bAccumulatorIncludesAlpha)));
	// Holdout 选项只在普通「其他设置」中显示，由下面的 AddProperty 决定位置。
	DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bHoldoutFogLayers)));
	DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bHoldoutFogTLayers)));

	IDetailCategoryBuilder& Scene = DetailBuilder.EditCategory(
		"Scene",
		NSLOCTEXT("CGSceneEmissive", "SceneCategory", "场景"),
		ECategoryPriority::Important);

	Scene.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, Level));
	Scene.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, Sequence));

	if (bAOVMode)
	{
		// AOV 渲染不判定自发光：材质参数集相关项整体隐藏。
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, MaterialCollection)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bHideLightLayerEmissive)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, IDIdType)));

		IDetailCategoryBuilder& AOV = DetailBuilder.EditCategory(
			"AOV",
			NSLOCTEXT("CGSceneEmissive", "AOVCategory", "其他设置 （Aov）"),
			ECategoryPriority::Default);

		AOV.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, AOVIdType));
		AOV.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bAccumulatorIncludesAlpha));
	}
	else if (bIDMode)
	{
		// ID 渲染不判定自发光：材质参数集相关项整体隐藏，只保留 ID 类型与累加器。
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, MaterialCollection)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bHideLightLayerEmissive)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, AOVIdType)));

		IDetailCategoryBuilder& ID = DetailBuilder.EditCategory(
			"ID",
			NSLOCTEXT("CGSceneEmissive", "IDCategory", "其他设置 （ID）"),
			ECategoryPriority::Default);

		ID.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, IDIdType));
		ID.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bAccumulatorIncludesAlpha));
	}
	else
	{
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, AOVIdType)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, IDIdType)));

		IDetailCategoryBuilder& Emissive = DetailBuilder.EditCategory(
			"Emissive",
			NSLOCTEXT("CGSceneEmissive", "EmissiveCategory", "其他设置"),
			ECategoryPriority::Default);

		Emissive.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, MaterialCollection));
		Emissive.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bHideLightLayerEmissive));
		Emissive.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bHoldoutFogLayers));
		Emissive.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bHoldoutFogTLayers));
		Emissive.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bAccumulatorIncludesAlpha));
	}
}
