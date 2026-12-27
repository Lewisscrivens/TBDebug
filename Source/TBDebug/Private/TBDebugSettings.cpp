// Copyright Lewis Scrivens. All Rights Reserved.

#include "TBDebugSettings.h"

#include "Net/TBDebugServerLiaisonComponent.h"
#include "Net/TBDebugServerProxy.h"

UTBDebugSettings::UTBDebugSettings()
	: ServerLiaisonClass(UTBDebugServerLiaisonComponent::StaticClass())
	, ServerProxyClass(ATBDebugServerProxy::StaticClass())
{
}

const UTBDebugSettings* UTBDebugSettings::Get()
{
	return GetDefault<UTBDebugSettings>();
}

FName UTBDebugSettings::GetCategoryName() const
{
	return TEXT("Toolbox");
}

const TSubclassOf<UTBDebugServerLiaisonComponent>& UTBDebugSettings::GetServerLiaisonClass() const
{
	return ServerLiaisonClass;
}

const TSubclassOf<ATBDebugServerProxy>& UTBDebugSettings::GetServerProxyClass() const
{
	return ServerProxyClass;
}
