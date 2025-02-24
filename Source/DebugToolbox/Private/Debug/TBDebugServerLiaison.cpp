// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/TBDebugServerLiaison.h"

#include <Net/UnrealNetwork.h>

#include "Debug/TBDebugSubsystems.h"
#include "Debug/Library/TBDebugLibrary.h"

ATBDebugServerLiaison::ATBDebugServerLiaison()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	bReplicates = true;
	bAlwaysRelevant = true;
	bOnlyRelevantToOwner = true;
	
	SetReplicatingMovement(false);
}

float ATBDebugServerLiaison::GetServerFrameRate() const
{
	return CachedFrameRate;
}

void ATBDebugServerLiaison::BeginPlay()
{
	Super::BeginPlay();

	// For auto proxies, we need to assign the server liaison directly since the subsystem has no replication.
	if (GetLocalRole() != ROLE_Authority)
	{
		UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
		if (!ensureMsgf(IsValid(DebugSubsystem), TEXT("Debug subsystem is null?! Cannot finish initialising the server liaison actor!")))
		{
			return;
		}

		APlayerController* const LocalController = FTBDebugLibrary::GetLocalPlayerController();
		if (!ensureMsgf(IsValid(LocalController), TEXT("Local player controller is null?! Cannot store debug liaison locally!")))
		{
			return;
		}
		
		DebugSubsystem->DebugServerLiaisons.Add(LocalController, this);
	}
}

void ATBDebugServerLiaison::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Cache debug values
	CachedFrameRate = FTBDebugLibrary::GetCurrentFrameRate();
}

void ATBDebugServerLiaison::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	/// Mark properties for replication.
	DOREPLIFETIME(ATBDebugServerLiaison, CachedFrameRate);
}