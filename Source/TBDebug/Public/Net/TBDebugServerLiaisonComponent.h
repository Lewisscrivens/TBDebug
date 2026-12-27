// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Components/ActorComponent.h>

#include "TBDebugServerLiaisonComponent.generated.h"

class APawn;
class APlayerState;

class ATBDebugServerActor;

DECLARE_DELEGATE_OneParam(FTBDebugServerActorSpawnCallback, ATBDebugServerActor* /* ServerActor */);

/// @brief Used as a middle-man for TBDebug Client -> Server communication.
/// @note Created per client connection on the server and autonomous proxy (owner only).
/// @note A place to put debug ServerRPC's you wish to call from debug tools.
/// @note It can be extended by making a child to the UTBDebugServerLiaisonComponent and changing the default ServerLiaisonClass in the TBDebug project settings.
/// (This way we avoid having to make use of the player controller class)
UCLASS()
class TBDEBUG_API UTBDebugServerLiaisonComponent : public UActorComponent
{
	GENERATED_BODY()
	
	friend class ATBDebugServerActor;
	
public:
	
	UTBDebugServerLiaisonComponent();

	/// Begin UActorComponent Override
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/// End UActorComponent Override
	
	/// @brief Request a debug actor to be spawned on the server and replicated back down to the client.
	/// @note The actor will be destroyed along with the owning player controller, or when manually destroyed with DestroyServerActor_Server.
	void RequestSpawnServerActor(const TSubclassOf<ATBDebugServerActor>& InClass, const FTBDebugServerActorSpawnCallback& InCallback);
	
	/// @brief Destroy a debug actor this liaison spawned.
	UFUNCTION(Server, Reliable)
	void DestroyServerActor_Server(ATBDebugServerActor* InServerActor);
	
	/// @brief Set the server time dilation.
	UFUNCTION(Server, Reliable)
	void SetTimeDilation_Server(float InTimeDilation);

	/// @brief Set the gravity of the server's world.
	UFUNCTION(Server, Reliable)
	void SetGravity_Server(float InGravityZ);

	/// @brief Teleport the owning player's pawn to a world location.
	UFUNCTION(Server, Reliable)
	void TeleportPlayerTo_Server(const FVector& InLocation);

	/// @brief Teleport any pawn to a world location.
	UFUNCTION(Server, Reliable)
	void TeleportPawnTo_Server(APawn* InPawn, const FVector& InLocation);

	/// @brief Kick a player from the game and its session.
	UFUNCTION(Server, Reliable)
	void KickPlayer_Server(APlayerState* InPlayerState);

	/// @brief Move the server and every connected player to another level.
	/// @param InLevelPath Package path of the level, with any options after it.
	UFUNCTION(Server, Reliable)
	void ServerTravel_Server(const FString& InLevelPath);
	
protected:
	
	/// @brief Spawn the given debug server actor on the server.
	/// @note InClass is passed by value, UHT generates a const parms member for const& TSubclassOf RPC params that fails to compile.
	UFUNCTION(Server, Reliable)
	void SpawnServerActor_Server(TSubclassOf<ATBDebugServerActor> InClass, int32 InRequestID);
	
	/// @brief Tell the owning client its spawn request failed, so the callback can still fire.
	UFUNCTION(Client, Reliable)
	void SpawnServerActorFailed_Client(int32 InRequestID);
	
	/// @brief Ran when a requested actor reaches the requesting machine.
	void HandleServerActorSpawned(ATBDebugServerActor* InServerActor);
	
	/// Actors this liaison spawned on the server, destroyed when the liaison goes away.
	UPROPERTY(Transient)
	TArray<TObjectPtr<ATBDebugServerActor>> SpawnedServerActors;
	
private:
	
	/// Callbacks waiting for their actor to replicate.
	/// Key: Request ID.
	/// Value: Callback to fire when the actor is spawned on the requesting client.
	TMap<int32, FTBDebugServerActorSpawnCallback> PendingSpawnRequests;
	
	/// Next ID handed out by RequestSpawnServerActor.
	int32 NextSpawnRequestID = 0;
};
