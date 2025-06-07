// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <GameFramework/Actor.h>

#include "TBDebugServerManager.generated.h"

/// @brief Used as a middle-man for debug information / RPC's for Server -> Clients.
/// @note It can be extended by making a child to the ATBDebugServerManager and changing the default DebugServerManagerClass in the TBDebug project settings.
UCLASS()
class TBDEBUG_API ATBDebugServerManager : public AActor
{
	GENERATED_BODY()

public:

	ATBDebugServerManager();

	/// @brief Get the servers current frame rate per second.
	float GetServerFrameRate() const;

protected:
	
	/// Begin AActor Override
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/// End AActor Override
	
	/// The servers cached frame rate per second.
	UPROPERTY(Replicated)
	float FrameRate = 0.0f;
};