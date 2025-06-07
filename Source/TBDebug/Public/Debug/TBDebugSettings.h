// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Engine/DeveloperSettings.h>

#include <InputCoreTypes.h>

#include "TBDebugSettings.generated.h"

class ATBDebugServerLiaison;
class ATBDebugServerManager;

/// @brief TBDebug config settings.
UCLASS(Config="Game", DefaultConfig, autoexpandcategories=("Pooling"), meta = (DisplayName = "Debug Toolbox"), AutoExpandCategories=("Debug"))
class TBDEBUG_API UTBDebugSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:

	UTBDebugSettings();
	
	static const UTBDebugSettings* Get();
	
	/// @brief Return the input chord for opening the ImGui tools.
	FKey GetDebugKey() const;

	/// @brief Returns the debug server liaison class to spawn per player.
	const TSubclassOf<ATBDebugServerLiaison>& GetServerLiaisonClass() const;

	/// @brief Returns the debug server management class to spawn on the server.
	const TSubclassOf<ATBDebugServerManager>& GetServerManagerClass() const;

protected:
	
	/// The input key that should open the debugger.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Debug|General")
	FKey OpenDebuggerKey = EKeys::Semicolon;
	
	/// Debug server liaison class to spawn per client.
	/// @note This is not spawned in standalone!
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Debug|Objects")
	TSubclassOf<ATBDebugServerLiaison> ServerLiaisonClass = nullptr;

	/// Debug server management class to spawn on the server.
	/// @note This is not spawned in standalone!
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Debug|Objects")
	TSubclassOf<ATBDebugServerManager> ServerManagerClass = nullptr;
};