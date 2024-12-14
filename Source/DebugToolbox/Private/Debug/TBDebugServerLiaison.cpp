// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/TBDebugServerLiaison.h"

#include <Net/UnrealNetwork.h>
#include <Net/Core/PushModel/PushModel.h>

#include "Debug/TBDebugSubsystems.h"
#include "Debug/Library/TBDebugImGuiLibrary.h"

ATBDebugServerLiaison::ATBDebugServerLiaison()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(false);
}

float ATBDebugServerLiaison::GetServerFrameRate() const
{
	return CachedFrameRate;
}

void ATBDebugServerLiaison::BeginPlay()
{
	Super::BeginPlay();
	
	if (GetLocalRole() != ROLE_Authority)
	{
		UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
		if (!ensureMsgf(IsValid(DebugSubsystem), TEXT("Debug subsystem is null?! Cannot finish initialising the server liason actor!")))
		{
			return;
		}

		DebugSubsystem->DebugServerLiaison = this;
	}
	else
	{
		SetActorTickEnabled(true);
	}
}

void ATBDebugServerLiaison::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	CachedFrameRate = UTBDebugImGuiLibrary::GetCurrentFrameRate();
}

void ATBDebugServerLiaison::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	//FDoRepLifetimeParams Params;
	//Params.bIsPushBased = true;
	//DOREPLIFETIME_WITH_PARAMS(ATBDebugServerLiaison, ServerStats, Params);
	//MARK_PROPERTY_DIRTY_FROM_NAME(ATBDebugServerLiaison, ServerStats, this);

	DOREPLIFETIME(ATBDebugServerLiaison, CachedFrameRate);
}