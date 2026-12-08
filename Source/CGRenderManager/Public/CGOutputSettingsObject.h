#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "CGOutputSettingsObject.generated.h"

/**
 * 「输出」细节面板的数据对象。
 * 通过 IDetailsView + IDetailCustomization 呈现，字段即 UPROPERTY；
 * 组合类字段由自定义细节行接管，因此归入隐藏类别 OutputRaw。
 */
UCLASS()
class CGRENDERMANAGER_API UCGOutputSettingsObject : public UObject
{
	GENERATED_BODY()

public:
	/** 自定义细节行修改后通知面板保存。 */
	TFunction<void()> OnChanged;

	void NotifyChanged()
	{
		if (OnChanged)
		{
			OnChanged();
		}
	}

	/** 切换文件名组合中的某一项，并按勾选顺序维护 NameOrder。 */
	void SetNameToggle(bool& Flag, const FString& Key, bool bEnabled)
	{
		Flag = bEnabled;
		NameOrder.Remove(Key);
		if (bEnabled)
		{
			NameOrder.Add(Key);
		}
		NotifyChanged();
	}

	/** 输出路径；留空表示使用默认「项目目录/Render」。 */
	UPROPERTY(EditAnywhere, Category = "Output", meta = (DisplayName = "输出路径"))
	FString OutputRoot;

	/** 输出格式（EXR / PNG）。 */
	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "EXR"))
	bool bFormatEXR = true;

	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "PNG"))
	bool bFormatPNG = false;

	/** 输出尺寸：勾选「半尺寸」后，创建 Job 时把主设置里的输出分辨率 X/Y 各除以 2。 */
	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "半尺寸"))
	bool bHalfResolution = false;

	// 文件名组合
	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "分隔符"))
	FString Separator = TEXT("_");

	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "镜头号"))
	bool bNameShotNumber = true;

	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "小队列名称"))
	bool bNameQueueName = true;

	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "大文件夹"))
	bool bNameBigFolder = false;

	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "小文件夹"))
	bool bNameSmallFolder = true;

	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "自定义1"))
	bool bCustomName1 = false;

	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "自定义1内容"))
	FString CustomName1;

	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "自定义2"))
	bool bCustomName2 = false;

	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "自定义2内容"))
	FString CustomName2;

	/** 勾选顺序，决定文件名各段排列顺序。 */
	TArray<FString> NameOrder;

	// 文件夹层级组合
	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "镜头号"))
	bool bFolderShotNumber = true;

	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "小队列名称"))
	bool bFolderQueueName = true;

	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "大文件夹"))
	bool bFolderBigFolder = false;

	UPROPERTY(EditAnywhere, Category = "OutputRaw", meta = (DisplayName = "小文件夹"))
	bool bFolderSmallFolder = true;
};
