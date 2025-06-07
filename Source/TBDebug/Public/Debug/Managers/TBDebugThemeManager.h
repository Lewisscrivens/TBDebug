// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include <imgui.h>

#include "Debug/Types/TBDebugTypes.h"
#include "TBDebugThemeManager.generated.h"

DECLARE_MULTICAST_DELEGATE(FTBDebugThemeChangedEvent);

USTRUCT()
struct FTBDebugThemeData
{
	GENERATED_BODY()

	UPROPERTY(Config)
	TMap<FString, FImGuiStyleData> Themes;
};

UCLASS(Config = "TBDebug")
class TBDEBUG_API UTBDebugThemeManager : public UObject
{
	GENERATED_BODY()

public:

	UTBDebugThemeManager();

	/// @brief Load config data and apply last theme from user-settings.
	void Initialize();
	
	/// @brief Ran after all other management classes have been initialized.
	void PostInitialize() {}
	
	/// @brief Apply a given theme.
	/// @param InThemeName Name of the theme to apply.
	void ApplyTheme(const FString& InThemeName);
	
	/// @brief Apply the Unreal ImGui theme.
	void ApplyUnrealTheme();

	/// @brief Get a complete list of available themes.
	TArray<FString> GetThemeNames() const;

	/// @brief Get the name of the active theme.
	FString GetActiveThemeName() const;

	/// @brief Creates a new theme config or overwrite the existing one.
	/// @param InThemeName Name of the new theme.
	/// @param InStyle Style of the new theme.
	/// @returns True if the theme was successfully created, false otherwise.
	bool CreateOrOverwriteTheme(const FString& InThemeName, const ImGuiStyle& InStyle);

	/// @brief Attempts to delete a given theme from the config.
	/// @param InThemeName Theme name to delete.
	void TryDeleteTheme(const FString& InThemeName);

	FTBDebugThemeChangedEvent ThemeChangedEvent;

protected:

	/// Saved active theme name from the DebugThemeData.
	UPROPERTY(Config)
	FString ActiveThemeName;
	
	/// Saved themes.
	UPROPERTY(Config)
	FTBDebugThemeData DebugThemeData;

	ImGuiStyle DefaultTheme;
};