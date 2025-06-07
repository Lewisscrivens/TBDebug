// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/TBDebugUserSettings.h"

#include <imgui.h>
#include <ImGuiConfig.h>
#include <ImGuiContext.h>

#include "Debug/Managers/TBDebugMenuBarManager.h"
#include "Debug/TBDebugSubsystems.h"

void UTBDebugUserSettings::Initialize()
{
	UTBDebugSubsystem* const DebugSubsystem = Cast<UTBDebugSubsystem>(GetOuter());
	if (!ensureMsgf(IsValid(DebugSubsystem), TEXT("No owning subsystem?!")))
	{
		return;
	}

	UTBDebugMenuBarManager* const MenuBarManager = DebugSubsystem->GetMenuBarManager();
	if (!ensureMsgf(IsValid(MenuBarManager), TEXT("No menu bar to register layout options?!")))
	{
		return;
	}
	
	FTBDebugMenuItem_Custom SettingsMenuItem = FTBDebugMenuItem_Custom("Settings", "File",
		FTBDebugMenuEvent::CreateUObject(this, &UTBDebugUserSettings::Draw));

	MenuBarManager->RegisterMenuItem(SettingsMenuItem);
	
	LoadConfig();
	ApplyUserSettings();
}

void UTBDebugUserSettings::Draw()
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
	
	if (bModified)
	{
		ApplyUserSettings();
	}
}

void UTBDebugUserSettings::ApplyUserSettings()
{
	const ImGui::FScopedContext ScopedContext;
	ScopedContext->SetInputMousePassthrough(bMousePassthrough);
	ScopedContext->SetInputKeyboardPassthrough(bKeyboardPassthrough);
	
	OnUserSettingsModified.Broadcast();
	bPendingApplySettings = false;

	SaveConfig();
}