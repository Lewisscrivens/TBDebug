// Copyright Lewis Scrivens. All Rights Reserved.

#include "Subsystems/TBDebugReplicationSubsystem.h"

#include <Engine/World.h>
#include <GameFramework/PlayerController.h>

#include "TBDebugSettings.h"
#include "Net/TBDebugServerLiaisonComponent.h"
#include "Net/TBDebugServerProxy.h"

DEFINE_LOG_CATEGORY_STATIC(LogTBDebugReplicationSubsystem, Log, All);

UTBDebugReplicationSubsystem* UTBDebugReplicationSubsystem::Get(const UWorld* InWorld)
{
	if (!IsValid(InWorld))
	{
		return nullptr;
	}
	
	return InWorld->GetSubsystem<UTBDebugReplicationSubsystem>();
}

bool UTBDebugReplicationSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTBDebugReplicationSubsystem::Initialize(FSubsystemCollectionBase& InCollection)
{
	Super::Initialize(InCollection);

	UWorld* const World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}
	
	OnActorSpawnedHandle = World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &ThisClass::HandleActorSpawned));
}

void UTBDebugReplicationSubsystem::Deinitialize()
{
	if (UWorld* const World = GetWorld())
	{
		if (OnActorSpawnedHandle.IsValid())
		{
			World->RemoveOnActorSpawnedHandler(OnActorSpawnedHandle);
		}
	}
	
	OnActorSpawnedHandle.Reset();
	ServerProxy = nullptr;

	Super::Deinitialize();
}

void UTBDebugReplicationSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	
	if (!IsServerWorld())
	{
		return;
	}
	
	SpawnServerProxy();
	
	// Controllers that already exist (for example, the listen server host) were spawned before begin play.
	for (FConstPlayerControllerIterator It = InWorld.GetPlayerControllerIterator(); It; ++It)
	{
		CreateServerLiaison(It->Get());
	}
}

bool UTBDebugReplicationSubsystem::IsServerWorld() const
{
	const UWorld* const World = GetWorld();
	if (!IsValid(World))
	{
		return false;
	}
	
	const ENetMode NetMode = World->GetNetMode();
	return NetMode == NM_DedicatedServer || NetMode == NM_ListenServer;
}

void UTBDebugReplicationSubsystem::SpawnServerProxy()
{
	if (IsValid(ServerProxy))
	{
		return;
	}

	UWorld* const World = GetWorld();
	const UTBDebugSettings* const ToolboxSettings = UTBDebugSettings::Get();
	if (!IsValid(World) || !IsValid(ToolboxSettings) || !IsValid(ToolboxSettings->GetServerProxyClass()))
	{
		return;
	}

	// Create a debug server proxy that will exist on all clients and be owned by the server to communicate debug
	// information from the Server -> Clients.
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.ObjectFlags |= RF_Transient;
	ATBDebugServerProxy* const NewServerProxy = World->SpawnActor<ATBDebugServerProxy>(ToolboxSettings->GetServerProxyClass(), SpawnParams);
	if (!IsValid(NewServerProxy))
	{
		UE_LOG(LogTBDebugReplicationSubsystem, Warning, TEXT("Failed to spawn the debug server proxy!"));
		return;
	}

	RegisterServerProxy(NewServerProxy);
}

void UTBDebugReplicationSubsystem::HandleActorSpawned(AActor* InActor)
{
	if (!IsServerWorld())
	{
		return;
	}

	if (APlayerController* const PlayerController = Cast<APlayerController>(InActor))
	{
		CreateServerLiaison(PlayerController);
	}
}

void UTBDebugReplicationSubsystem::CreateServerLiaison(APlayerController* InController)
{
	if (!IsValid(InController))
	{
		return;
	}
	
	const UTBDebugSettings* const ToolboxSettings = UTBDebugSettings::Get();
	if (!IsValid(ToolboxSettings) || !IsValid(ToolboxSettings->GetServerLiaisonClass()))
	{
		return;
	}
	
	// Already exists.
	if (GetValid(InController->FindComponentByClass<UTBDebugServerLiaisonComponent>()))
	{
		return;
	}
	
	UTBDebugServerLiaisonComponent* const DebugServerLiaisonComponent = NewObject<UTBDebugServerLiaisonComponent>(InController, ToolboxSettings->GetServerLiaisonClass());
	InController->FinishAddComponent(DebugServerLiaisonComponent, false, FTransform::Identity);
}

ATBDebugServerProxy* UTBDebugReplicationSubsystem::GetServerProxy() const
{
	return GetValid(ServerProxy);
}

UTBDebugServerLiaisonComponent* UTBDebugReplicationSubsystem::GetServerLiaison(const APlayerController* InPlayerController) const
{
	if (!IsValid(InPlayerController))
	{
		return nullptr;
	}

	return InPlayerController->FindComponentByClass<UTBDebugServerLiaisonComponent>();
}

void UTBDebugReplicationSubsystem::RegisterServerProxy(ATBDebugServerProxy* InServerProxy)
{
	if (IsValid(InServerProxy))
	{
		ServerProxy = InServerProxy;
	}
}

void UTBDebugReplicationSubsystem::UnregisterServerProxy(ATBDebugServerProxy* InServerProxy)
{
	if (ServerProxy == InServerProxy)
	{
		ServerProxy = nullptr;
	}
}
