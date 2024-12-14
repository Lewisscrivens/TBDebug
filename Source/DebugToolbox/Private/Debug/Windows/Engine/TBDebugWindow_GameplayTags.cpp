// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_GameplayTags.h"

#include <GameplayTagsManager.h>

#include <imgui.h>

#include "Debug/Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_GameplayTags::UTBDebugWindow_GameplayTags()
{
	WindowSettings.WindowTitle = "Gameplay Tags";
	WindowSettings.MenuTitle = "Gameplay Tags";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.bEnableMenuBar = true;
	WindowSettings.MenuTooltip = "Registered gameplay tags";
}

void UTBDebugWindow_GameplayTags::DrawWindowContents()
{
	if (ImGui::BeginMenuBar())
	{
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		SearchFilter.Draw();
		ImGui::EndMenuBar();
	}
	
	const UGameplayTagsManager& Manager = UGameplayTagsManager::Get();
	TArray<TSharedPtr<FGameplayTagNode>> AllTagRootNodes;
	Manager.GetFilteredGameplayRootTags("", AllTagRootNodes);
	
	TArray<FString> SelectedTags = {};
	const FString SearchString = SearchFilter.ToString();
	UTBDebugWidgetLibrary::DrawGameplayTagNodeTree(AllTagRootNodes, SelectedTags, false, SearchString);
}