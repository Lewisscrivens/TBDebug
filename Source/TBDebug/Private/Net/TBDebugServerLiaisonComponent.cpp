// Copyright Lewis Scrivens. All Rights Reserved.

#include "Net/TBDebugServerLiaisonComponent.h"

#include <Engine/World.h>
#include <GameFramework/GameModeBase.h>
#include <GameFramework/GameSession.h>
#include <GameFramework/Pawn.h>
#include <GameFramework/PlayerController.h>
#include <GameFramework/PlayerState.h>
#include <GameFramework/WorldSettings.h>

#include "Library/TBDebugLibrary.h"
#include "Net/TBDebugServerActor.h"

DEFINE_LOG_CATEGORY_STATIC(LogTBDebugServerLiaisonComponent, Log, All);

UTBDebugServerLiaisonComponent::UTBDebugServerLiaisonComponent()
{
	SetIsReplicatedByDefault(true);
}

void UTBDebugServerLiaisonComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Clean up anything this liaison spawned.
	if (EndPlayReason == EEndPlayReason::Destroyed && GetOwnerRole() == ROLE_Authority)
	{
		for (ATBDebugServerActor* const ServerActor : SpawnedServerActors)
		{
			if (IsValid(ServerActor))
			{
				ServerActor->Destroy();
			}
		}
	}
	
	SpawnedServerActors.Empty();
	PendingSpawnRequests.Empty();
	
	Super::EndPlay(EndPlayReason);
}

void UTBDebugServerLiaisonComponent::SetTimeDilation_Server_Implementation(float InTimeDilation)
{
	UWorld* const World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}
		
	AWorldSettings* const WorldSettings = World->GetWorldSettings();
	if (!IsValid(WorldSettings))
	{
		return;
	}
	
	WorldSettings->SetTimeDilation(InTimeDilation);
}

void UTBDebugServerLiaisonComponent::SetGravity_Server_Implementation(float InGravityZ)
{
	FTBDebugLibrary::SetGravity(GetWorld(), InGravityZ);
}

void UTBDebugServerLiaisonComponent::TeleportPlayerTo_Server_Implementation(const FVector& InLocation)
{
	const APlayerController* const PlayerController = Cast<APlayerController>(GetOwner());
	if (!IsValid(PlayerController))
	{
		return;
	}

	APawn* const Pawn = PlayerController->GetPawn();
	if (!IsValid(Pawn))
	{
		return;
	}

	Pawn->TeleportTo(InLocation, Pawn->GetActorRotation());
}

void UTBDebugServerLiaisonComponent::TeleportPawnTo_Server_Implementation(APawn* InPawn, const FVector& InLocation)
{
	if (IsValid(InPawn))
	{
		InPawn->TeleportTo(InLocation, InPawn->GetActorRotation());
	}
}

void UTBDebugServerLiaisonComponent::KickPlayer_Server_Implementation(APlayerState* InPlayerState)
{
	const UWorld* const World = GetWorld();
	const AGameModeBase* const GameMode = IsValid(World) ? World->GetAuthGameMode() : nullptr;
	APlayerController* const PlayerController = IsValid(InPlayerState) ? InPlayerState->GetPlayerController() : nullptr;
	if (IsValid(GameMode) && IsValid(GameMode->GameSession) && IsValid(PlayerController))
	{
		GameMode->GameSession->KickPlayer(PlayerController, FText::FromString("Kicked from the debugger."));
	}
}

void UTBDebugServerLiaisonComponent::ServerTravel_Server_Implementation(const FString& InLevelPath)
{
	UWorld* const World = GetWorld();
	if (IsValid(World))
	{
		World->ServerTravel(InLevelPath);
	}
}

void UTBDebugServerLiaisonComponent::RequestSpawnServerActor(const TSubclassOf<ATBDebugServerActor>& InClass, const FTBDebugServerActorSpawnCallback& InCallback)
{
	const APlayerController* const PlayerController = Cast<APlayerController>(GetOwner());
	if (!ensureMsgf(IsValid(PlayerController) && PlayerController->IsLocalController(), TEXT("Spawn requests must come from the local player's liaison! Cannot spawn %s!"), *GetNameSafe(InClass)))
	{
		InCallback.ExecuteIfBound(nullptr);
		return;
	}
	
	if (!IsValid(InClass))
	{
		InCallback.ExecuteIfBound(nullptr);
		return;
	}
	
	const int32 RequestID = NextSpawnRequestID++;
	PendingSpawnRequests.Add(RequestID, InCallback);
	SpawnServerActor_Server(InClass, RequestID);
}

void UTBDebugServerLiaisonComponent::DestroyServerActor_Server_Implementation(ATBDebugServerActor* InServerActor)
{
	// Only allow a client to destroy actors it created.
	if (!IsValid(InServerActor) || SpawnedServerActors.Remove(InServerActor) == 0)
	{
		return;
	}

	InServerActor->Destroy();
}

void UTBDebugServerLiaisonComponent::SpawnServerActor_Server_Implementation(TSubclassOf<ATBDebugServerActor> InClass, int32 InRequestID)
{
	UWorld* const World = GetWorld();
	APlayerController* const PlayerController = Cast<APlayerController>(GetOwner());
	if (!IsValid(World) || !IsValid(PlayerController))
	{
		SpawnServerActorFailed_Client(InRequestID);
		return;
	}
	
	if (!IsValid(InClass) || !InClass->IsChildOf(ATBDebugServerActor::StaticClass()) || InClass->HasAnyClassFlags(CLASS_Abstract))
	{
		UE_LOG(LogTBDebugServerLiaisonComponent, Warning, TEXT("Invalid debug server actor class %s requested! Cannot spawn it!"), *GetNameSafe(InClass));
		SpawnServerActorFailed_Client(InRequestID);
		return;
	}

	ATBDebugServerActor* const ServerActor = World->SpawnActorDeferred<ATBDebugServerActor>(InClass, FTransform::Identity, PlayerController, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!IsValid(ServerActor))
	{
		UE_LOG(LogTBDebugServerLiaisonComponent, Warning, TEXT("Failed to spawn debug server actor %s! Cannot complete spawn request!"), *GetNameSafe(InClass));
		SpawnServerActorFailed_Client(InRequestID);
		return;
	}
	
	ServerActor->SpawnRequestID = InRequestID;
	SpawnedServerActors.Add(ServerActor);
	ServerActor->FinishSpawning(FTransform::Identity);
}

void UTBDebugServerLiaisonComponent::SpawnServerActorFailed_Client_Implementation(int32 InRequestID)
{
	FTBDebugServerActorSpawnCallback Callback;
	if (PendingSpawnRequests.RemoveAndCopyValue(InRequestID, Callback))
	{
		Callback.ExecuteIfBound(nullptr);
	}
}

void UTBDebugServerLiaisonComponent::HandleServerActorSpawned(ATBDebugServerActor* InServerActor)
{
	if (!IsValid(InServerActor))
	{
		return;
	}
	
	FTBDebugServerActorSpawnCallback Callback;
	if (PendingSpawnRequests.RemoveAndCopyValue(InServerActor->SpawnRequestID, Callback))
	{
		Callback.ExecuteIfBound(InServerActor);
	}
}
