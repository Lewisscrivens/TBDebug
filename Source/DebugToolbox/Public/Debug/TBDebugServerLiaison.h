// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <GameFramework/Actor.h>

#include "TBDebugServerLiaison.generated.h"

/// @brief Used as a middle-man for spectrum Client Server communication.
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
};