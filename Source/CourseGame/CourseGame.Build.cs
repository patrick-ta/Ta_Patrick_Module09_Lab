using UnrealBuildTool;
public class CourseGame : ModuleRules
{
    public CourseGame(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicIncludePaths.Add(ModuleDirectory);
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "Paper2D", "EnhancedInput", "UMG", "Slate", "SlateCore", "AIModule", "GameplayTasks", "NavigationSystem" });
    }
}