// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class ALSv4 : ModuleRules
{
	public ALSv4(ReadOnlyTargetRules Target) : base(Target)
	{
		OptimizeCode = CodeOptimization.Never;
		PrivateDependencyModuleNames.AddRange(new string[] { "AnimGraphRuntime", "GameplayTags", "GameplayTasks" });
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[]
			{ "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "GameplayAbilities" });
	}
}