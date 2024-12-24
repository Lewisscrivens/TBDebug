// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include <imgui.h>

#include "TBDebugThemeManager.generated.h"

DECLARE_MULTICAST_DELEGATE(FTBDebugThemeChangedEvent);

USTRUCT()
struct FTBDebugThemeData
{
	GENERATED_BODY()

	TMap<FString, ImGuiStyle> Themes;
};

UCLASS(Config = DebugToolbox)
class DEBUGTOOLBOX_API UTBDebugThemeManager : public UObject
{
	GENERATED_BODY()

public:

	UTBDebugThemeManager();

	/// @brief Load config data and apply last theme from user-settings.
	void Initialise();
	
	/// @brief Apply a given theme from a theme name.
	void ApplyTheme(const FString& ThemeName);
	
	/// @brief Apply the Unreal TB ImGui theme.
	void ApplyUnrealTheme();

	/// @brief Return saved themes from config along with default and unreal.
	TArray<FString> GetThemeNames() const;

	/// @brief Returns the name of the active theme.
	FString GetActiveThemeName() const;

	/// @brief Creates a new theme.
	bool CreateOrOverwriteTheme(const FString& ThemeName, const ImGuiStyle& Style);

	/// @brief Attempts to delete a given theme.
	void TryDeleteTheme(const FString& ThemeName);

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