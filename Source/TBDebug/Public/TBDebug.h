// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Modules/ModuleManager.h>

class FTBDebugModule : public IModuleInterface
{
public:
	
	/// Begin IModuleInterface Override
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
	/// End IModuleInterface Override
};
