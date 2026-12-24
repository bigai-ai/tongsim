using UnrealBuildTool;

public class TongSimProtoHRI : ModuleRules
{
	public TongSimProtoHRI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		bEnableExceptions = true;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"TongosGrpc",
				"TongSimProto"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"NavigationSystem",
				"TongSimGameplay",
				"Json",
				"JsonUtilities",
				"TongSimHRI"
			}
		);

		PrivateDefinitions.Add("SUPPRESS_PER_MODULE_INLINE_FILE");
	}
}
