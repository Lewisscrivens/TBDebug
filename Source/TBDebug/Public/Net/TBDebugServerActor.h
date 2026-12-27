// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <GameFramework/Actor.h>

#include "TBDebugServerActor.generated.h"

class APlayerController;

/// @brief Base class for debug actors spawned on the server at a client's request and replicated back to that client only.
/// @note Spawn these through UTBDebugServerLiaisonComponent::RequestSpawnServerActor.
/// @note Useful for self-contained replication debug tools per window / system.
UCLASS(Abstract)
class TBDEBUG_API ATBDebugServerActor : public AActor
{
	GENERATED_BODY()

	friend class UTBDebugServerLiaisonComponent;

public:

	ATBDebugServerActor();

	/// Begin AActor Override
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/// End AActor Override

	/// @brief Get the player controller that requested this actor.
	APlayerController* GetOwningPlayerController() const;

protected:

	/// ID of the spawn request that created this actor, used by the requesting client to find its callback.
	UPROPERTY(Replicated)
	int32 SpawnRequestID = INDEX_NONE;
};
