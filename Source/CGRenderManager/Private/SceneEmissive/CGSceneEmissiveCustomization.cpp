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
	// 按当前小队列的模板切换类别：AOV 时显示「其他设置 （Aov）」，其余显示「其他设置」。
	TArray<TWeakObjectPtr<UObject>> Objects;
	DetailBuilder.GetObjectsBeingCustomized(Objects);

	const UCGSceneEmissiveObject* EmissiveObject = Objects.Num() > 0
		? Cast<UCGSceneEmissiveObject>(Objects[0].Get())
		: nullptr;
	const bool bAOVMode = EmissiveObject != nullptr && EmissiveObject->bAOVMode;

	// 该字段在两个类别里都显示，位置由下面的 AddProperty 决定。
	DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bAccumulatorIncludesAlpha)));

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

		IDetailCategoryBuilder& AOV = DetailBuilder.EditCategory(
			"AOV",
			NSLOCTEXT("CGSceneEmissive", "AOVCategory", "其他设置 （Aov）"),
			ECategoryPriority::Default);

		AOV.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, AOVIdType));
		AOV.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bAccumulatorIncludesAlpha));
	}
	else
	{
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, AOVIdType)));

		IDetailCategoryBuilder& Emissive = DetailBuilder.EditCategory(
			"Emissive",
			NSLOCTEXT("CGSceneEmissive", "EmissiveCategory", "其他设置"),
			ECategoryPriority::Default);

		Emissive.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, MaterialCollection));
		Emissive.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bHideLightLayerEmissive));
		Emissive.AddProperty(GET_MEMBER_NAME_CHECKED(UCGSceneEmissiveObject, bAccumulatorIncludesAlpha));
	}
}
