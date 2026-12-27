// Copyright Lewis Scrivens. All Rights Reserved.

#include "Managers/TBDebugThemeManager.h"

#include "TBDebugThemes.h"

DEFINE_LOG_CATEGORY_STATIC(LogTBDebugThemes, Log, All);

UTBDebugThemeManager::UTBDebugThemeManager()
	: ActiveThemeName(TBDebugThemes::Theme_Unreal)
{
}

void UTBDebugThemeManager::Initialize()
{
	LoadConfig();

	// The saved custom theme could have been deleted, so fall back to the Unreal theme.
	if (!GetThemeNames().Contains(ActiveThemeName))
	{
		ActiveThemeName = TBDebugThemes::Theme_Unreal;
	}
	
	ApplyTheme(ActiveThemeName);
}

void UTBDebugThemeManager::Deinitialize()
{
	OnThemeChangedEvent.Clear();
}

TArray<FString> UTBDebugThemeManager::GetThemeNames() const
{
	TArray<FString> ThemeNames = TBDebugThemes::GetThemeNames();

	if (!DebugThemeData.Themes.IsEmpty())
	{
		TArray<FString> CustomThemes;
		DebugThemeData.Themes.GetKeys(CustomThemes);
		ThemeNames.Append(CustomThemes);
	}

	return ThemeNames;
}

FString UTBDebugThemeManager::GetActiveThemeName() const
{
	return ActiveThemeName;
}

bool UTBDebugThemeManager::CreateOrOverwriteTheme(const FString& InThemeName, const ImGuiStyle& InStyle)
{
	if (InThemeName.IsEmpty() || TBDebugThemes::GetThemeNames().Contains(InThemeName))
	{
		UE_LOG(LogTBDebugThemes, Warning, TEXT("Cannot overwrite default themes!"));
		return false;
	}
	
	FTBImGuiStyleData& NewStyle = DebugThemeData.Themes.FindOrAdd(InThemeName);
	NewStyle.Style = InStyle;
	
	SaveConfig();
	return true;
}

void UTBDebugThemeManager::TryDeleteTheme(const FString& InThemeName)
{
	if (!DebugThemeData.Themes.Contains(InThemeName))
	{
		UE_LOG(LogTBDebugThemes, Warning, TEXT("Cannot find theme %s to delete!"), *InThemeName);
		return;
	}
	
	if (TBDebugThemes::GetThemeNames().Contains(InThemeName))
	{
		UE_LOG(LogTBDebugThemes, Warning, TEXT("Cannot delete default themes!"));
		return;
	}

	DebugThemeData.Themes.Remove(InThemeName);
	SaveConfig();
}

FTBDebugThemeChangedEvent& UTBDebugThemeManager::OnThemeChanged()
{
	return OnThemeChangedEvent;
}

void UTBDebugThemeManager::ApplyTheme(const FString& InThemeName)
{
	ImGuiStyle NewStyle;
	if (!TBDebugThemes::ApplyTheme(InThemeName, NewStyle))
	{
		const FTBImGuiStyleData* const CustomTheme = DebugThemeData.Themes.Find(InThemeName);
		if (!CustomTheme)
		{
			return;
		}

		NewStyle = CustomTheme->Style;
	}

	ImGui::GetStyle() = NewStyle;

	ActiveThemeName = InThemeName;
	SaveConfig();

	OnThemeChangedEvent.Broadcast();
}
