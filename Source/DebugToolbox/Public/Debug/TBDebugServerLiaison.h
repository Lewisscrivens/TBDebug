// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <GameFramework/Actor.h>

#include "TBDebugServerLiaison.generated.h"

/// @brief Used as a middle-man for spectrum Client - Server communication.
/// @note Only created on the server and the autonomous proxy owner.
/// @note A useful place to put debug ServerRPC's and store any replicated data you want communicated
/// between a server and client. (This way we avoid making a user rely on a specific APlayerController via inheritance)
UCLASS()
class DEBUGTOOLBOX_API ATBDebugServerLiaison : public AActor
{
	GENERATED_BODY()

public:

	ATBDebugServerLiaison();

	/// Get the servers current frame rate per second.
	float GetServerFrameRate() const;

protected:
	
	/// Begin AActor Override
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/// End AActor Override
	
	/// The servers cached frame rate per second.
	UPROPERTY(Replicated)
	float CachedFrameRate = 0.0f;

	// TODO: Add some form of container we can store data in for replication between the auto proxy and server...
};