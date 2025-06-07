// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include "TBDebugUserSettings.generated.h"

DECLARE_MULTICAST_DELEGATE(FTBDebugUserSettingsEvent);

UCLASS(Config = TBDebug)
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
	
	/// @brief Mark the settings as modified so they are saved and applied next ImGui frame.
	void MarkDirty();
	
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

	/// Pass keyboard input through the game viewport if ImGui doesn't need it.
	UPROPERTY(Config)
	bool bKeyboardPassthrough = true;

	/// Pass mouse input through the game viewport if ImGui doesn't need it.
	UPROPERTY(Config)
	bool bMousePassthrough = true;

protected:

	bool bPendingApplySettings = false;
};