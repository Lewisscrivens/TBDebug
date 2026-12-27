// Copyright Lewis Scrivens. All Rights Reserved.

#include "Net/TBDebugServerActor.h"

#include <GameFramework/PlayerController.h>
#include <Net/UnrealNetwork.h>

#include "Net/TBDebugServerLiaisonComponent.h"

ATBDebugServerActor::ATBDebugServerActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bOnlyRelevantToOwner = true;
	SetReplicatingMovement(false);
}

void ATBDebugServerActor::BeginPlay()
{
	Super::BeginPlay();

	// Only the requesting machine has a pending callback.
	APlayerController* const PlayerController = GetOwningPlayerController();
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		return;
	}

	if (UTBDebugServerLiaisonComponent* const ServerLiaison = PlayerController->FindComponentByClass<UTBDebugServerLiaisonComponent>())
	{
		ServerLiaison->HandleServerActorSpawned(this);
	}
}

void ATBDebugServerActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME_CONDITION(ATBDebugServerActor, SpawnRequestID, COND_InitialOnly);
}

APlayerController* ATBDebugServerActor::GetOwningPlayerController() const
{
	return Cast<APlayerController>(GetOwner());
}
