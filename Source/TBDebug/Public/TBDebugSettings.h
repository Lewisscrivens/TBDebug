// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Engine/DeveloperSettings.h>

#include <InputCoreTypes.h>
#include <Templates/SubclassOf.h>

#include "TBDebugSettings.generated.h"

class UTBDebugServerLiaisonComponent;
class ATBDebugServerProxy;

/// @brief TBDebug config settings.
UCLASS(Config="Game", DefaultConfig, meta = (DisplayName = "Debug Toolbox"))
class TBDEBUG_API UTBDebugSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:

	UTBDebugSettings();
	
	static const UTBDebugSettings* Get();
	
	/// Begin UDeveloperSettings Override
	virtual FName GetCategoryName() const override;
	/// End UDeveloperSettings Override
	
	/// @brief Returns the debug server liaison class to spawn per player.
	const TSubclassOf<UTBDebugServerLiaisonComponent>& GetServerLiaisonClass() const;

	/// @brief Returns the debug server proxy class to spawn on the server.
	const TSubclassOf<ATBDebugServerProxy>& GetServerProxyClass() const;

	/// The input key that should open the debugger.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "General")
	FKey OpenDebuggerKey = EKeys::F6;
	
	/// The gamepad input key that should open the debugger.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "General")
	FKey OpenDebuggerGamepadKey = EKeys::Gamepad_Special_Left;
	
	/// Should ImGui demo windows be included in the debug tooling at runtime?
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "General")
	bool bEnableImGuiDemoContent = true;
	
	/// Should the ImGui log window be included in the debug tooling at runtime?
	/// @note This will add the overhead of keeping log messages in memory.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "General")
	bool bEnableLogWindow = true;

	/// Should default window sizes be scaled to the size of the viewport?
	/// @note The original sizes were set up on a 4K display at 150% scale, windows are scaled relative to that.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "General")
	bool bUseViewportWindowScaling = true;
	
protected:

	/// Debug server liaison class to spawn per client player controller.
	/// @note This is used for communication between the server and clients without the need for a custom player controller.
	/// @note This is not spawned in standalone!
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Net")
	TSubclassOf<UTBDebugServerLiaisonComponent> ServerLiaisonClass = nullptr;

	/// Debug server proxy class to spawn on the server.
	/// @note This is used to replicate debug information and events from the server to all clients.
	/// @note This is not spawned in standalone!
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Net")
	TSubclassOf<ATBDebugServerProxy> ServerProxyClass = nullptr;
};
