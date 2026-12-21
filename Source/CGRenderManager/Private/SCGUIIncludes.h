#pragma once

/**
 * SCG 面板实现文件的公共包含。
 *
 * 原本 SCGMainWindow.cpp 与 5 个 SCG*Page.cpp 各自复制了同一份约 56 行的 include 块，
 * 统一收在这里：新增页面或新增依赖只改一处；各文件内只保留自己特有的 include
 * （例如 Framework/Application/SlateApplication.h、几何缓存组件等）。
 */
#include "SCGMainWindow.h"

// ---- 本插件数据层 ----
#include "CGConfigTemplatesObject.h"
#include "CGEditorHelpers.h"
#include "CGLightingStore.h"
#include "CGOutputSettingsObject.h"
#include "CGRenderIsolationSettings.h"
#include "CGRenderManagerStyle.h"
#include "CGUIStyle.h"
#include "CGUIWidgets.h"
#include "CGRenderSettingsStore.h"
#include "CGSceneEmissiveObject.h"
#include "CGShotStore.h"

// ---- 基础模板 ----
#include "Templates/Function.h"

// ---- 引擎 / 编辑器 ----
#include "Animation/SkeletalMeshActor.h"
#include "AssetRegistry/AssetData.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/ActorComponent.h"
#include "Editor.h"
#include "Engine/LevelStreaming.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Docking/TabManager.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "GeometryCacheActor.h"
#include "GroomActor.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "LevelSequence.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UniversalObjectLocatorResolveParams.h"

// ---- Movie Render Queue ----
#include "MoviePipeline.h"
#include "MoviePipelineOutputSetting.h"
#include "MoviePipelinePIEExecutor.h"
#include "MoviePipelinePrimaryConfig.h"
#include "MoviePipelineQueue.h"
#include "MoviePipelineQueueSubsystem.h"
#include "MoviePipelineSetting.h"
#include "MovieScene.h"
#include "MovieSceneBinding.h"
#include "MovieScenePossessable.h"
#include "MovieSceneSpawnable.h"
#include "Sections/MovieSceneSubSection.h"

// ---- 细节面板（PropertyEditor） ----
#include "IDetailsView.h"
#include "PropertyCustomizationHelpers.h"
#include "PropertyEditorModule.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/UnrealType.h"

// ---- Slate ----
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SHyperlink.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
