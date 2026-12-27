// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include "TBDebugUserSettings.generated.h"

DECLARE_MULTICAST_DELEGATE(FTBDebugUserSettingsEvent);

UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugUserSettings : public UObject
{
	GENERATED_BODY()

public:
	
	/// @brief Load config data and apply user-settings.
	void Initialize();

	/// @brief Ran after all other management classes have been initialized.
	void PostInitialize() {}

	/// @brief Draw ImGui content for the user settings.
	void Draw();
	
	/// @brief Apply any config changes to the ImGui context.
	/// @note This should only be done during the ImGui scope.
	void ApplyUserSettings();

	/// Ran when any user settings are modified.
	FTBDebugUserSettingsEvent OnUserSettingsModified;

	/// Should viewport dock-space be enabled?
	UPROPERTY(Config)
	bool bViewportDockspace = true;

	/// Should always draw open windows, even when the debugger is not active.
	UPROPERTY(Config)
	bool bAlwaysDrawOpenWindows = true;

	/// Pass mouse/keyboard input through the game viewport if ImGui doesn't need it.
	UPROPERTY(Config)
	bool bInputPassthrough = true;

	/// Give the menu bar search box keyboard focus when the debugger is opened.
	UPROPERTY(Config)
	bool bFocusSearchOnOpen = true;
	
protected:

	bool bPendingApplySettings = false;
};
