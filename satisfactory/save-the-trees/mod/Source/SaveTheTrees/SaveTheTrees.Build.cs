// Dependency names follow Mods/SML/Source/SML/SML.Build.cs, which is the working set for a mod that hooks the
// game from C++.

using UnrealBuildTool;

public class SaveTheTrees : ModuleRules
{
    public SaveTheTrees(ReadOnlyTargetRules Target) : base(Target)
    {
        CppStandard = CppStandardVersion.Cpp20;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bLegacyPublicIncludePaths = false;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "FactoryGame",
            "SML"
        });

        // Foliage is needed because UFoliageType (Engine/Source/Runtime/Foliage/Public/FoliageType.h) appears in
        // the signature of AFGFoliageRemovalSubsystem::RemoveFoliageInstanceHashes, one of the sinks the mod hooks.
        PrivateDependencyModuleNames.AddRange(new[]
        {
            "Foliage"
        });
    }
}
