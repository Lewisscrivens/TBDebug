// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Widgets/TBDebugUserSettings.h"

#include <imgui.h>

bool FTBDebugUserSettings::Draw()
{
	bool bModified = false;

	if (ImGui::BeginTable("##DebugUserSettingsTable", 2, ImGuiTableFlags_SizingFixedSame))
	{
		ImGui::TableSetupColumn("");
		ImGui::TableSetupColumn("");
			
		ImGui::TableNextRowFirstColumn();
		
		ImGui::TextAligned("Enable Dockspace");
		ImGui::HoveredTooltip("Should viewport dock-space be enabled?");

		ImGui::TableNextColumn();
		if (ImGui::Checkbox("##ViewportDockspaceCheckbox", &bViewportDockspace))
		{
			bModified = true;
		}

		ImGui::TableNextRowFirstColumn();
		
		ImGui::TextAligned("Always Draw Windows");
		ImGui::HoveredTooltip("Should always draw open windows,\neven when the debugger is not active.");
		
		ImGui::TableNextColumn();
		if (ImGui::Checkbox("##AlwaysDrawOpenWindows", &bAlwaysDrawOpenWindows))
		{
			bModified = true;
		}
		
		ImGui::TableNextRowFirstColumn();
		
		ImGui::TextAligned("Keyboard Passthrough");
		ImGui::HoveredTooltip("Pass keyboard input through the game viewport\nif ImGui doesn't need it.");
		
		ImGui::TableNextColumn();
		if (ImGui::Checkbox("##KeyboardPassthrough", &bKeyboardPassthrough))
		{
			bModified = true;
		}
		
		ImGui::TableNextRowFirstColumn();
		
		ImGui::TextAligned("Mouse Passthrough");
		ImGui::HoveredTooltip("Pass mouse input through the game viewport\nif ImGui doesn't need it.");
		
		ImGui::TableNextColumn();
		if (ImGui::Checkbox("##MousePassthrough", &bMousePassthrough))
		{
			bModified = true;
		}

		ImGui::EndTable();
	}

	return bModified;
}