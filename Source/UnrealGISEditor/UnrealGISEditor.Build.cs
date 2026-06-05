using UnrealBuildTool;

public class UnrealGISEditor : ModuleRules
{
	public UnrealGISEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"UnrealEd",
			"UnrealGIS"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			"ToolMenus",
			"EditorStyle",
			"DesktopPlatform",
			"InputCore",
			"LevelEditor",
			"ProceduralMeshComponent"
		});
	}
}
