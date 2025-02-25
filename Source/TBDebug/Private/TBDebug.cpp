// Copyright Lewis Scrivens. All Rights Reserved.

#include "TBDebug.h"

#define LOCTEXT_NAMESPACE "FTBDebugModule"

IMPLEMENT_MODULE(FTBDebugModule, TBDebug);

void FTBDebugModule::StartupModule()
{
	//...
}

void FTBDebugModule::ShutdownModule()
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

void FTBDebugModule::RegisterDebugSubmodule(const FName InModuleName)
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