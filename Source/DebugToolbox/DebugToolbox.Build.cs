// Copyright Lewis Scrivens. All Rights Reserved.

using UnrealBuildTool;

public class DebugToolbox : ModuleRules
{
	public DebugToolbox(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", 
			"CoreUObject", 
			"Engine",
			"Slate",
			"SlateCore",
			"DeveloperSettings",
			"GameplayTags",
			"StructUtils",
			"InputCore",
			"ImGui"
		});
		
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"CoreOnline",
			"RenderCore",
			"ApplicationCore",
			"EngineSettings",
			"Sockets",
			"RHI"
		});
		
		if (Target.bBuildEditor)
		{
			PublicDependencyModuleNames.AddRange(new string[]
			{
				"UnrealEd"
			});
		}
	}
}

// =============================================
// How to create debug modules for other plugins
// =============================================
// 
// NOTE:
//
// This module will only load if we are building with developer tools enabled, so Test, Development and DebugGame.
// Shipping will and should automatically build without any debuggers.
//
// Creating a runtime debug module:
//
// Create a module for your plugin or project. For example say you have a plugin with the core module SomeModule
// (or a core project level module), you can make a debug module called SomeModuleDebug.
// This module should have the following public dependencies:
// { "DebugToolbox", "ImGui" }
//
// In your .uplugin file, add the following to your modules and plugin sections.
// In short this allows us to manually start/stop your debug module based on the activity of the DebugToolbox module.
//
//	"Modules": [
//	{
//		"Name": "DEBUG_MODULE_NAME_HERE",
//		"Type": "DeveloperTool",
//		"LoadingPhase": "None",
//		"AdditionalDependencies": [
//		"DebugToolbox",
//		"ImGui"
//		]
//	}]
//	
//	"Plugins": [
//	{
//		"Name": "DebugToolbox",
//		"Enabled": true,
//		"Optional": true
//	}]
//
// Loading the debug module:
//
// This is up to you on a per-implementation basis, but I would suggest doing the following.
// Load your new debug module for your plugin from the core runtime module during startup by adding 
// the following code to your StartupModule function.
//
//  #if (WITH_UNREAL_DEVELOPER_TOOLS || WITH_UNREAL_TARGET_DEVELOPER_TOOLS) 
//  	FModuleManager& ModuleManager = FModuleManager::Get();
//  	if (ModuleManager.IsModuleLoaded("DebugToolbox"))
//  	{
//  		ModuleManager.LoadModule("DEBUG_MODULE_NAME_HERE");
//  		ModuleManager.OnModulesChanged().AddLambda([] (FName ModuleName, EModuleChangeReason ChangeReason)
//  		{
//  			if (ModuleName == "DebugToolbox")
//  			{
//  				FModuleManager& ModuleManager = FModuleManager::Get();
//  				if (ChangeReason == EModuleChangeReason::ModuleLoaded)
//  				{
//  					ModuleManager.LoadModule("DEBUG_MODULE_NAME_HERE");
//  				}
//  				else if (ChangeReason == EModuleChangeReason::ModuleUnloaded)
//  				{
//  					ModuleManager.UnloadModule("DEBUG_MODULE_NAME_HERE");
//  				}
//  			}
//  		});
//  	}
//	#endif
//
// Why do it this way?
// 
// The reason I went with this method is because, you can disable the DebugToolbox plugin and that will
// prevent all other debug plugins that rely on it from starting at runtime or in the editor.
// Using custom build scripts you can choose to build with Debug tools enabled or disabled too.
// 
// Other methods?
//
// You could instead load the module anyway as an optional plugin and in your build.cs file use 
// the following code to create a macro (WITH_DEBUG_TOOLBOX) that you can check against in your debug sub module.
// However, I would advise against this as it prevents you from using UPROPERTIES since you cannot surround them
// with custom macros.
// 
// This is a start for that method, I did try it and didn't give me the results I needed.
// 
//	PublicDefinitions.Add(IsPluginEnabled("DebugToolbox") ? "WITH_DEBUG_TOOLBOX=1" : "WITH_DEBUG_TOOLBOX=0");
//	
//	public bool IsPluginEnabled(string PluginName)
//	{
//		PluginInfo Plugin = Plugins.GetPlugin(PluginName);
//		if (Plugin == null)
//		{
//			return false;
//		}
//
//		ProjectDescriptor Project = ProjectDescriptor.FromFile(Target.ProjectFile!);
//		return Plugins.IsPluginEnabledForTarget(Plugin!, Project, Target.Platform, Target.Configuration, Target.Type);
//	}  