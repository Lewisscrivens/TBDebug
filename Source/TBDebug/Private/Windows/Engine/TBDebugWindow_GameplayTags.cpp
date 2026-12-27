// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_GameplayTags.h"

#include <GameplayTagsManager.h>

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_GameplayTags::UTBDebugWindow_GameplayTags()
{
	WindowSettings.WindowTitle = "Gameplay Tags";
	WindowSettings.MenuTitle = "Gameplay Tags";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Registered gameplay tags";
	WindowSettings.WindowSize = FVector2D(450.0, 500.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_GameplayTags::DrawWindowContents()
{
	ImGui::SetNextItemSpan();
	SearchFilter.Draw();

	ImGui::Separator();
	
	if (ImGui::BeginChild("##GameplayTagView"))
	{
		TArray<FString> SelectedTags = {};
		const FString SearchString = SearchFilter.ToString();
		const FGameplayTagContainer RootTags = FTBDebugLibrary::GetAllGameplayRootTags();
		FTBDebugWidgetLibrary::DrawGameplayTagTree_Recursive(RootTags, SelectedTags, true, SearchString);
	}

	ImGui::EndChild();
}
