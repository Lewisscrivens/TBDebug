// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/TBDebugSettings.h"

const UTBDebugSettings* UTBDebugSettings::Get()
{
	return GetDefault<UTBDebugSettings>();
}

bool UTBDebugSettings::DebugEnabled() const
{
	return bDebugEnabled;
}

bool UTBDebugSettings::ShouldDrawDebugWindowsAlways() const
{
	return bDrawDebugWindowsAlways;
}

FKey UTBDebugSettings::GetDebugKey() const
{
	return OpenDebuggerKey;
}