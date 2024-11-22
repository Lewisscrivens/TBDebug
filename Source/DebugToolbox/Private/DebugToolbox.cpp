// Copyright Lewis Scrivens. All Rights Reserved.

#include "DebugToolbox.h"

#define LOCTEXT_NAMESPACE "FDebugToolboxModule"

IMPLEMENT_MODULE(FDebugToolboxModule, DebugToolbox);

void FDebugToolboxModule::StartupModule()
{
	//...
}

void FDebugToolboxModule::ShutdownModule()
{
	if (!RegisteredDebugSubmodules.IsEmpty())
	{
		FModuleManager& ModuleManager = FModuleManager::Get();
		for (const FName ModuleName : RegisteredDebugSubmodules)
		{
			if (ModuleManager.IsModuleLoaded(ModuleName))
			{
				ModuleManager.UnloadModule(ModuleName);
			}
		}

		RegisteredDebugSubmodules.Empty();
	}
}

void FDebugToolboxModule::RegisterDebugSubmodule(const FName InModuleName)
{
	if (RegisteredDebugSubmodules.Contains(InModuleName))
	{
		return;
	}
	
	FModuleManager& ModuleManager = FModuleManager::Get();
	RegisteredDebugSubmodules.Add(InModuleName);

	if (!ModuleManager.IsModuleLoaded(InModuleName))
	{
		ModuleManager.LoadModule(InModuleName);
	}
}

#undef LOCTEXT_NAMESPACE