// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Containers/Array.h>
#include <Containers/UnrealString.h>

struct ImGuiStyle;

/// @brief Themes that are defined in code.
namespace TBDebugThemes
{
	TBDEBUG_API extern const FString Theme_Default;
	TBDEBUG_API extern const FString Theme_Unreal;
	TBDEBUG_API extern const FString Theme_Amber;
	TBDEBUG_API extern const FString Theme_Amethyst;
	TBDEBUG_API extern const FString Theme_Charcoal;
	TBDEBUG_API extern const FString Theme_Crimson;
	TBDEBUG_API extern const FString Theme_Cyberpunk;
	TBDEBUG_API extern const FString Theme_DarkForest;
	TBDEBUG_API extern const FString Theme_DeepOcean;
	TBDEBUG_API extern const FString Theme_Dracula;
	TBDEBUG_API extern const FString Theme_Forest;
	TBDEBUG_API extern const FString Theme_HalfLife;
	TBDEBUG_API extern const FString Theme_HotDog;
	TBDEBUG_API extern const FString Theme_Mist;
	TBDEBUG_API extern const FString Theme_Mocha;
	TBDEBUG_API extern const FString Theme_Neon;
	TBDEBUG_API extern const FString Theme_Paper;
	TBDEBUG_API extern const FString Theme_Purple;
	TBDEBUG_API extern const FString Theme_Rose;
	TBDEBUG_API extern const FString Theme_Ruby;
	TBDEBUG_API extern const FString Theme_Sapphire;
	TBDEBUG_API extern const FString Theme_Steel;
	TBDEBUG_API extern const FString Theme_WindowsTerminal;
	TBDEBUG_API extern const FString Theme_WindowsXP;

	/// @brief Get the names of the themes that are defined in code.
	TBDEBUG_API TArray<FString> GetThemeNames();

	/// @brief Apply a theme that is defined in code to a style.
	/// @param InThemeName Name of the theme to apply.
	/// @param OutStyle Style that is reset and then set to the theme.
	/// @returns True if the theme is defined in code, false otherwise.
	TBDEBUG_API bool ApplyTheme(const FString& InThemeName, ImGuiStyle& OutStyle);
}
