// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/TBDebugSettings.h"

const UTBDebugSettings* UTBDebugSettings::Get()
{
	return GetDefault<UTBDebugSettings>();
}

bool UTBDebugSettings::IsImGuiDebugEnabled() const
{
	return bImGuiDebugEnabled;
}

FKey UTBDebugSettings::GetDebugKey() const
{
	return OpenDebuggerKey;
}