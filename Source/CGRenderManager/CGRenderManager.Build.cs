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
                "Engine"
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
                "InputCore",
                "PropertyEditor",
                "AssetRegistry",
                "LevelSequence",
                "MovieScene",
                "UniversalObjectLocator",
                "JsonUtilities",
                "MovieRenderPipelineCore",
                "MovieRenderPipelineEditor",
                "MovieRenderPipelineRenderPasses",
                "HairStrandsCore",
                "GeometryCache",
                "DesktopPlatform"
            }
        );
    }
}
