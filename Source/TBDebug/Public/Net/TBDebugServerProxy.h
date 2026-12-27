// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <GameFramework/Actor.h>

#include "TBDebugServerProxy.generated.h"

/// @brief Used as a middle-man for debug information / RPC's for Server -> Clients.
/// @note It can be extended by making a child to the ATBDebugServerProxy and 
/// changing the default DebugServerManagerClass in the TBDebug project settings.
UCLASS()
class TBDEBUG_API ATBDebugServerProxy : public AActor
{
	GENERATED_BODY()

public:

	ATBDebugServerProxy();

	/// Begin AActor Override
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/// End AActor Override
	
	/// @brief Get the server current frame rate per second.
	float GetServerFrameRate() const;

	/// @brief Get how long the server's last frame took in milliseconds, including the time it waited.
	float GetServerFrameTime() const;

	/// @brief Get how long the server waited in its last frame in milliseconds.
	float GetServerIdleTime() const;

	/// @brief Get the number of actors in the server's world.
	int32 GetNumServerActors() const;

	/// @brief Get the number of players connected to the server, without the host of a listen server.
	int32 GetNumServerConnections() const;
	
protected:
	
	/// The servers cached frame rate per second.
	UPROPERTY(Replicated)
	float FrameRate = 0.0f;

	/// Length of the servers last frame in milliseconds.
	UPROPERTY(Replicated)
	float FrameTime = 0.0f;

	/// Time the server spent waiting in its last frame in milliseconds.

	UPROPERTY(Replicated)
	float IdleTime = 0.0f;

	UPROPERTY(Replicated)
	int32 NumActors = 0;

	UPROPERTY(Replicated)
	int32 NumConnections = 0;
};
