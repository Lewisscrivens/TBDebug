// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_Server.h"

#include "Debug/TBDebugServerLiaison.h"
#include "Debug/Library/TBDebugLibrary.h"

UTBDebugWindow_Server::UTBDebugWindow_Server()
{
	WindowSettings.WindowTitle = "Server";
	WindowSettings.MenuTitle = "Server";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Server tools and data for active net connection";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
}

void UTBDebugWindow_Server::DrawWindowContents()
{
	DrawServerMetrics();
}

bool UTBDebugWindow_Server::IsWindowEnabled() const
{
	return !FTBDebugLibrary::IsStandalone();
}

void UTBDebugWindow_Server::DrawServerMetrics()
{
	const ATBDebugServerLiaison* const DebugServerLiaison = FTBDebugLibrary::GetLocalDebugLiaison();
	if (!IsValid(DebugServerLiaison))
	{
		ImGui::Text("Cannot draw metrics, null DebugServerLiaison!");
		return;
	}

	// Maybe move this info to the server window?
	// Session ID
	// Connected players
	// etc.
}