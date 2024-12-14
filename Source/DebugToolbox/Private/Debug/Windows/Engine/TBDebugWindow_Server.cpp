// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_Server.h"

#include <imgui.h>

#include "Debug/TBDebugServerLiaison.h"
#include "Debug/TBDebugSubsystems.h"
#include "Debug/Library/TBDebugImGuiLibrary.h"

UTBDebugWindow_Server::UTBDebugWindow_Server()
{
	WindowSettings.WindowTitle = "Server";
	WindowSettings.MenuTitle = "Server";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.MenuTooltip = "Server tools and data for active net connection";
}

void UTBDebugWindow_Server::DrawWindowContents()
{
	DrawServerMetrics();
}

bool UTBDebugWindow_Server::IsWindowEnabled() const
{
	return !UTBDebugImGuiLibrary::IsStandalone();
}

void UTBDebugWindow_Server::DrawServerMetrics()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	check(IsValid(DebugSubsystem));

	const ATBDebugServerLiaison* const DebugServerLiaison = DebugSubsystem->GetDebugServerLiaison();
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