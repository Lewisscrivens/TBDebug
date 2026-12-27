// Copyright Lewis Scrivens. All Rights Reserved.

using UnrealBuildTool;

public class TBDebug : ModuleRules
{
	public TBDebug(ReadOnlyTargetRules Target) : base(Target)
	{
		if (Target.Configuration == UnrealTargetConfiguration.Shipping)
		{
			throw new BuildException("TBDebug must not be in Shipping builds. Only add it as a dependency when Target.Configuration is not Shipping.");
		}

		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", 
			"CoreUObject", 
			"Engine",
			"Slate",
			"SlateCore",
			"PhysicsCore",
			"DeveloperSettings",
			"GameplayTags",
			"InputCore",
			"TBImGui",
			"TBDebugDraw"
		});
		
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"CoreOnline",
			"RenderCore",
			"ApplicationCore",
			"EngineSettings",
			"NetCore",
			"Projects",
			"Sockets",
			"RHI",
			"UMG",
			"Json",
			"AudioMixer",
			"AudioMixerCore",
			"AudioExtensions",
			"AudioCaptureCore",
			"MeshDescription",
			"StaticMeshDescription",
		});
		
		// Native file dialogs are only available on desktop platforms.
		bool bWithFileDialogs = Target.Platform.IsInGroup(UnrealPlatformGroup.Desktop);
		if (bWithFileDialogs)
		{
			PrivateDependencyModuleNames.Add("DesktopPlatform");
		}
		
		bool bWithTraceUtilities = IsPluginEnabled("TraceUtilities");
		
		if (Target.bBuildEditor)
		{
			PublicDependencyModuleNames.AddRange(new string[]
			{
				"UnrealEd"
			});

			if (bWithTraceUtilities)
			{
				PrivateDependencyModuleNames.AddRange(new string[]
				{
					"EditorTraceUtilities"
				});
			}
		}

		if (bWithTraceUtilities)
		{
			PublicDefinitions.Add("WITH_TRACE_UTILITIES=1");
			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"TraceUtilities",
				"TraceLog"
			});
		}
		else
		{
			PublicDefinitions.Add("WITH_TRACE_UTILITIES=0");
		}
		
		PublicDefinitions.Add(bWithFileDialogs ? "WITH_DESKTOP_FILE_DIALOGS=1" : "WITH_DESKTOP_FILE_DIALOGS=0");
		
		// Optional debug window functionality, windows are not registered if these are missing.
		AddOptionalPluginDependency("OnlineSubsystem", new[] { "OnlineSubsystem", "OnlineSubsystemUtils" }, "WITH_ONLINE_SUBSYSTEM", "OnlineSubsystemUtils");
		AddOptionalPluginDependency("EnhancedInput", new[] { "EnhancedInput" }, "WITH_ENHANCED_INPUT");
		AddOptionalPluginDependency("DataRegistry", new[] { "DataRegistry" }, "WITH_DATA_REGISTRY");
	}
	
	private void AddOptionalPluginDependency(string pluginName, string[] moduleNames, string definition, string additionalPluginName = null)
	{
		bool bEnabled = IsPluginEnabled(pluginName) && (additionalPluginName == null || IsPluginEnabled(additionalPluginName));
		if (bEnabled)
		{
			PrivateDependencyModuleNames.AddRange(moduleNames);
		}
		
		PublicDefinitions.Add(definition + (bEnabled ? "=1" : "=0"));
	}
	
	public bool IsPluginEnabled(string pluginName)
	{
		PluginInfo Plugin = Plugins.GetPlugin(pluginName);
		if (Plugin == null)
		{
			return false;
		}
		
		if (Target.ProjectFile == null)
		{
			return Plugin.IsEnabledByDefault(false);
		}
		
		ProjectDescriptor Project = ProjectDescriptor.FromFile(Target.ProjectFile);
		return Plugins.IsPluginEnabledForTarget(Plugin, Project, Target.Platform, Target.Configuration, Target.Type);
	}
}
