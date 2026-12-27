// Copyright Lewis Scrivens. All Rights Reserved.

#include "Net/TBDebugServerProxy.h"

#include <Engine/NetDriver.h>
#include <Engine/World.h>
#include <Misc/App.h>
#include <Net/UnrealNetwork.h>

#include "Library/TBDebugLibrary.h"
#include "Subsystems/TBDebugReplicationSubsystem.h"

ATBDebugServerProxy::ATBDebugServerProxy()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	bReplicates = true;
	bAlwaysRelevant = true;
	bNetLoadOnClient = true;
	SetReplicatingMovement(false);
}

void ATBDebugServerProxy::BeginPlay()
{
	Super::BeginPlay();

	// Register from the actor itself so replicated client copies can be found too, not just the server's.
	if (UTBDebugReplicationSubsystem* const ReplicationSubsystem = UTBDebugReplicationSubsystem::Get(GetWorld()))
	{
		ReplicationSubsystem->RegisterServerProxy(this);
	}
}

void ATBDebugServerProxy::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UTBDebugReplicationSubsystem* const ReplicationSubsystem = UTBDebugReplicationSubsystem::Get(GetWorld()))
	{
		ReplicationSubsystem->UnregisterServerProxy(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ATBDebugServerProxy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!HasAuthority())
	{
		return;
	}

	FrameRate = FTBDebugLibrary::GetCurrentFrameRate();
	FrameTime = static_cast<float>(FApp::GetDeltaTime() * 1000.0);
	IdleTime = static_cast<float>(FApp::GetIdleTime() * 1000.0);

	const UWorld* const World = GetWorld();
	const UNetDriver* const NetDriver = World->GetNetDriver();
	NumActors = World->GetActorCount();
	NumConnections = IsValid(NetDriver) ? NetDriver->ClientConnections.Num() : 0;
}

void ATBDebugServerProxy::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	/// Mark properties for replication.
	DOREPLIFETIME(ATBDebugServerProxy, FrameRate);
	DOREPLIFETIME(ATBDebugServerProxy, FrameTime);
	DOREPLIFETIME(ATBDebugServerProxy, IdleTime);
	DOREPLIFETIME(ATBDebugServerProxy, NumActors);
	DOREPLIFETIME(ATBDebugServerProxy, NumConnections);
}

float ATBDebugServerProxy::GetServerFrameRate() const
{
	return FrameRate;
}

float ATBDebugServerProxy::GetServerFrameTime() const
{
	return FrameTime;
}

float ATBDebugServerProxy::GetServerIdleTime() const
{
	return IdleTime;
}

int32 ATBDebugServerProxy::GetNumServerActors() const
{
	return NumActors;
}

int32 ATBDebugServerProxy::GetNumServerConnections() const
{
	return NumConnections;
}
