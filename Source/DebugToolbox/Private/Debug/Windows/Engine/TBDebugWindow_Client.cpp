// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_Client.h"

#include <imgui.h>

#include "Debug/Library/TBDebugImGuiLibrary.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Client::UTBDebugWindow_Client()
{
	WindowSettings.WindowTitle = "Client";
	WindowSettings.MenuTitle = "Client";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.MenuTooltip = "Client tools and data for active net connection";
}

void UTBDebugWindow_Client::DrawWindowContents()
{
	APlayerController* const PlayerController = UTBDebugImGuiLibrary::GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		ImGui::Text("No player controller!");
	}

	const UNetConnection* const NetConnection = PlayerController->GetNetConnection();
	if (!IsValid(NetConnection))
	{
		ImGui::Text("No net connection!");
	}

	if (ImGui::TreeNodeEx("General", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (ImGui::BeginTable("", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);
		
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Player Controller");
			ImGui::Spacing();

			ImGui::TableNextColumn();
			ImGui::Text(TCHAR_TO_ANSI(*PlayerController->GetName()));
			ImGui::SameLine();
			UTBDebugWidgetLibrary::DrawViewActorButton(PlayerController);

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Player Name");
			ImGui::Spacing();

			ImGui::TableNextColumn();
			ImGui::Text(TCHAR_TO_ANSI(*NetConnection->GetPlayerOnlinePlatformName().ToString()));

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Pawn");
			ImGui::Spacing();

			ImGui::TableNextColumn();
			APawn* const ControlledPawn = PlayerController->GetPawn();
			ImGui::Text(TCHAR_TO_ANSI(*GetNameSafe(ControlledPawn)));
			if (IsValid(ControlledPawn))
			{
				ImGui::SameLine();
				UTBDebugWidgetLibrary::DrawViewActorButton(ControlledPawn);
			}

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Net ID");
			ImGui::Spacing();

			ImGui::TableNextColumn();
			ImGui::TextSelectable(TCHAR_TO_ANSI(*NetConnection->PlayerId.ToString()));
			
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Connection State");
			ImGui::Spacing();

			ImGui::TableNextColumn();
			ImGui::Text(TCHAR_TO_ANSI(LexToString(NetConnection->GetConnectionState())));

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Login State");
			ImGui::Spacing();

			ImGui::TableNextColumn();
			ImGui::Text(TCHAR_TO_ANSI(EClientLoginState::ToString(NetConnection->ClientLoginState)));

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Remote Address");
			ImGui::Spacing();

			ImGui::TableNextColumn();
			if (NetConnection->RemoteAddr.IsValid())
			{
				ImGui::TextSelectable(TCHAR_TO_ANSI(*NetConnection->RemoteAddr->ToString(true)));
			}
			else
			{
				ImGui::Text("None");
			}

			ImGui::EndTable();
		}

		ImGui::TreePop();
	}
	
	// World info
	
	// Number of actors
	// Number of actors networked
	
	// RPC history child window
}

bool UTBDebugWindow_Client::IsWindowEnabled() const
{
	return !UTBDebugImGuiLibrary::IsStandalone();
}