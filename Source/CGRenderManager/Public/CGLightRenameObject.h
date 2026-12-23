#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "UObject/WeakObjectPtr.h"
#include "CGLightRenameObject.generated.h"

/**
 * 「灯光改名」页面命名规则的数据对象。
 *
 * 命名规则：勾选「大文件夹 / 小文件夹 / 自定义」中的若干段，**按勾选顺序**拼接成前缀，
 * 末尾拼上 Actor 名称。扫描结果也挂在这个对象上（Items）。
 */
UCLASS()
class CGRENDERMANAGER_API UCGLightRenameObject : public UObject
{
	GENERATED_BODY()

public:
	/** 大文件夹：Actor 文件夹路径里 xxx_Light 那一段。 */
	UPROPERTY(EditAnywhere, Category = "Naming", meta = (DisplayName = "大文件夹"))
	bool bUseBigFolder = false;

	/** 小文件夹：_Light 下的下一级文件夹。 */
	UPROPERTY(EditAnywhere, Category = "Naming", meta = (DisplayName = "小文件夹"))
	bool bUseSmallFolder = false;

	/** 自定义段：勾选后在「原物件名称」之前插入一段自定义文字。 */
	UPROPERTY(EditAnywhere, Category = "Naming", meta = (DisplayName = "自定义"))
	bool bUseCustom = false;

	UPROPERTY(EditAnywhere, Category = "Naming", meta = (DisplayName = "自定义内容"))
	FString CustomText;

	/** 段的勾选顺序，决定拼接顺序；初始三个段都不勾选，第一次勾上的排在前面。 */
	TArray<FString> SegmentOrder;

	/**
	 * 「扫描场景灯光」的结果：当前 Map 内、Outliner 文件夹路径中 xxx_Light 下子文件夹里的 Actor。
	 * 每项记录 Actor 指针、扫描瞬间的 ActorLabel 与所属大/小文件夹。
	 */
	struct FCGLightRenameItem
	{
		/** 扫描到的 Actor（改名时用；Actor 被删除后失效，改名会跳过）。 */
		FWeakObjectPtr ActorPtr;

		/** 扫描瞬间的 ActorLabel：用于列表显示兜底与排序。 */
		FString OriginalLabel;

		FString BigFolder;
		FString SmallFolder;

		/** 扫描结果列表里的勾选框：一键改名只处理勾选的 Actor（扫描时默认全部勾选）。 */
		bool bSelected = true;
	};

	/** 扫描结果；点「扫描场景灯光」时整体重建。 */
	TArray<FCGLightRenameItem> Items;

	/** 切换某个段并维护勾选顺序：勾上追加到末尾，取消则移除。 */
	void SetSegmentToggle(bool& Flag, const FString& Key, bool bEnabled)
	{
		Flag = bEnabled;

		SegmentOrder.Remove(Key);
		if (bEnabled)
		{
			SegmentOrder.Add(Key);
		}
	}

	/** 示例文本：用占位名展示当前勾选与顺序，末尾固定「原物件名称」。 */
	FString BuildExampleText() const
	{
		const FString CustomValue = CustomText.IsEmpty() ? FString(TEXT("自定义")) : CustomText;
		const FString Head = ComposeOrdered(TEXT("大文件夹"), TEXT("小文件夹"), CustomValue);
		return Head.IsEmpty() ? FString(TEXT("原物件名称")) : Head + TEXT("_原物件名称");
	}

	/** 前缀部分（大/小/自定义段按勾选顺序拼接）；改名时由它拼出目标名。 */
	FString BuildRenamedHead(const FString& BigFolder, const FString& SmallFolder) const
	{
		return ComposeOrdered(BigFolder, SmallFolder, CustomText);
	}

private:
	/** 按 SegmentOrder 依次取各段的值，跳过空值。 */
	FString ComposeOrdered(const FString& BigValue, const FString& SmallValue, const FString& CustomValue) const
	{
		TArray<FString> Parts;
		for (const FString& Key : SegmentOrder)
		{
			const FString* Value = nullptr;
			if (Key == TEXT("BigFolder"))
			{
				Value = &BigValue;
			}
			else if (Key == TEXT("SmallFolder"))
			{
				Value = &SmallValue;
			}
			else if (Key == TEXT("Custom"))
			{
				Value = &CustomValue;
			}

			if (Value != nullptr && !Value->IsEmpty())
			{
				Parts.Add(*Value);
			}
		}

		return FString::Join(Parts, TEXT("_"));
	}
};
