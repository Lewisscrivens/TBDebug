// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/TBDebugSettings.h"

#include "Debug/TBDebugServerLiaison.h"
#include "Debug/TBDebugServerManager.h"

UTBDebugSettings::UTBDebugSettings()
	: ServerLiaisonClass(ATBDebugServerLiaison::StaticClass())
	, ServerManagerClass(ATBDebugServerManager::StaticClass())
{
}

const UTBDebugSettings* UTBDebugSettings::Get()
{
	return GetDefault<UTBDebugSettings>();
}

FKey UTBDebugSettings::GetDebugKey() const
{
	return OpenDebuggerKey;
}

const TSubclassOf<ATBDebugServerLiaison>& UTBDebugSettings::GetServerLiaisonClass() const
{
	return ServerLiaisonClass;
}

const TSubclassOf<ATBDebugServerManager>& UTBDebugSettings::GetServerManagerClass() const
{
	return ServerManagerClass;
}