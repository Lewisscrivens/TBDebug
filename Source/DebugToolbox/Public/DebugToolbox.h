// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Modules/ModuleManager.h>

class FDebugToolboxModule : public IModuleInterface
{
	
public:

	/// Begin IModuleInterface Override
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
	/// End IModuleInterface Override

	/// @brief Load the given module name and unload it when the DebugToolbox module is shutdown if it is still active.
	DEBUGTOOLBOX_API void RegisterDebugSubmodule(const FName InModuleName);

private:

	/// List of active debug submodules.
	TArray<FName> RegisteredDebugSubmodules;
};