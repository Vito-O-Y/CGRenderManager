using UnrealBuildTool;

public class CGRenderManager : ModuleRules
{
    public CGRenderManager(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "CoreUObject",
                "Engine",
                // CGRenderIsolationSettings.h exposes UMoviePipelineSetting in its public API.
                "MovieRenderPipelineCore"
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "Slate",
                "SlateCore",
                "UnrealEd",
                "LevelEditor",
                "ToolMenus",
                "Projects",
                "Json",
                "HTTP",
                "InputCore",
                "PropertyEditor",
                "AssetRegistry",
                "LevelSequence",
                "MovieScene",
                "UniversalObjectLocator",
                "JsonUtilities",
                "FileUtilities",
                "MainFrame",
                "MovieRenderPipelineEditor",
                "MovieRenderPipelineRenderPasses",
                "HairStrandsCore",
                "GeometryCache",
                "DesktopPlatform"
            }
        );

        // CGUpdateInstaller.cpp uses Windows CNG directly for SHA256 verification.
        PublicSystemLibraries.Add("bcrypt.lib");
    }
}
