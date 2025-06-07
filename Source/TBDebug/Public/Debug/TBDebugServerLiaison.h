// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <GameFramework/Actor.h>

#include "TBDebugServerLiaison.generated.h"

/// @brief Used as a middle-man for TBDebug Client -> Server communication.
/// @note Created per client connection on the server and autonomous proxy.
/// @note A place to put debug ServerRPC's you wish to call from debug tools.
/// @note It can be extended by making a child to the ATBDebugServerLiaison and changing the default DebugServerLiaisonClass in the TBDebug project settings.
/// (This way we avoid making having to make use of the player controller class)
UCLASS()
class TBDEBUG_API ATBDebugServerLiaison : public AActor
{
	GENERATED_BODY()

public:

	ATBDebugServerLiaison();

	/// @brief Set the servers time dilation.
	UFUNCTION(Server, Reliable)
	void SetTimeDilation_Server(float InTimeDilation);
	
protected:
	
	/// Begin AActor Override
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	/// End AActor Override
};