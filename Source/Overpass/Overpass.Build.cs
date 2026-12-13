using UnrealBuildTool;

public class Overpass : ModuleRules
{
    public Overpass(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new [] {
            "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "SlateCore"
        });
    }
}
