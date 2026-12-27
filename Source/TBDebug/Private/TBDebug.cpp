// Copyright Lewis Scrivens. All Rights Reserved.

#include "TBDebug.h"

#include "TBDebugSettings.h"

IMPLEMENT_MODULE(FTBDebugModule, TBDebug);

void FTBDebugModule::StartupModule()
{
	const UTBDebugSettings* const DebugSettings = UTBDebugSettings::Get();
	check(IsValid(DebugSettings));
	if (DebugSettings->bEnableLogWindow)
	{
		//FTBDebugLogCapture::Startup();
	}
}

void FTBDebugModule::ShutdownModule()
{
	//FTBDebugLogCapture::Shutdown();
}
