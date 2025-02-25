// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_GameplayTags.h"

#include <GameplayTagsManager.h>

#include <imgui.h>

#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_GameplayTags::UTBDebugWindow_GameplayTags()
{
	WindowSettings.WindowTitle = "Gameplay Tags";
	WindowSettings.MenuTitle = "Gameplay Tags";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.MenuTooltip = "Registered gameplay tags";
}

void UTBDebugWindow_GameplayTags::DrawWindowContents()
{
	ImGui::SetNextItemSpan();
	SearchFilter.Draw();

	ImGui::Separator();
	
	TArray<FString> SelectedTags = {};
	const FString SearchString = SearchFilter.ToString();
	const FGameplayTagContainer RootTags = FTBDebugLibrary::GetAllGameplayRootTags();
	
	FTBDebugWidgetLibrary::DrawGameplayTagTreeForTags(RootTags, SelectedTags, false, SearchString);
}