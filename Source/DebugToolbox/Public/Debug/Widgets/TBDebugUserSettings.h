// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "TBDebugUserSettings.generated.h"

/// @brief Configuration containing and widget to draw the debug user settings for ImGui.
USTRUCT()
struct DEBUGTOOLBOX_API FTBDebugUserSettings
{
	GENERATED_BODY()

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

	/// @brief Draw the user settings for ImGui.
	/// @return True if any settings have been modified, false otherwise.
	bool Draw();
};