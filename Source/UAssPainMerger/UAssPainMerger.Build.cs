using UnrealBuildTool;

// Editor-only module: applies merges of .uasset files made as merge text (UAssReader) in the editor.
// See README.md in the plugin folder.
public class UAssPainMerger : ModuleRules
{
	public UAssPainMerger(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"UnrealEd",
			"BlueprintGraph",
			"Kismet",
			"AssetRegistry",
			"EditorSubsystem",
			"Slate",
			"SlateCore",
			"InputCore",
			"ToolMenus",
			"WorkspaceMenuStructure",
			"UMG",
			// Only the tests use it, to build Widget Blueprints.
			"UMGEditor",
		});
	}
}
