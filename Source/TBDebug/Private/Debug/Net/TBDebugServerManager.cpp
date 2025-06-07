// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Net/TBDebugServerManager.h"

#include <Net/UnrealNetwork.h>

#include "Debug/Library/TBDebugLibrary.h"

ATBDebugServerManager::ATBDebugServerManager()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	bReplicates = true;
	bAlwaysRelevant = true;
	bNetLoadOnClient = true;
	SetReplicatingMovement(false);
}

float ATBDebugServerManager::GetServerFrameRate() const
{
	return FrameRate;
}

void ATBDebugServerManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (HasAuthority())
	{
		FrameRate = FTBDebugLibrary::GetCurrentFrameRate();
	}
}

void ATBDebugServerManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	/// Mark properties for replication.
	DOREPLIFETIME_CONDITION(ATBDebugServerManager, FrameRate, COND_AutonomousOnly);
}