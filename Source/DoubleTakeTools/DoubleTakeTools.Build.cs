using UnrealBuildTool;
public class DoubleTakeTools : ModuleRules
{
    public DoubleTakeTools(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new [] {
            "Core", "CoreUObject", "Engine", "UnrealEd", "MaterialEditor", "AssetRegistry", "AudioEditor", "ImageCore", "DoubleTake"
        });
    }
}
