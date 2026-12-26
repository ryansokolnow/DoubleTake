using UnrealBuildTool;

public class DoubleTake : ModuleRules
{
    public DoubleTake(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput"
        });
        PrivateDependencyModuleNames.AddRange(new string[] {
            "Slate", "SlateCore", "NetCore", "PhysicsCore", "ProceduralMeshComponent",
            "Sockets", "Networking"
        });
        PublicIncludePaths.Add("DoubleTake");
    }
}
