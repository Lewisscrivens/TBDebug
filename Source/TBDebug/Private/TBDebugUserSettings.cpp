// Copyright Lewis Scrivens. All Rights Reserved.

#include "TBDebugUserSettings.h"

#include <imgui.h>
#include <TBImGuiContext.h>
#include <TBImGuiUtils.h>
#include <Slate/SImGuiViewportWidget.h>

#include "Subsystems/TBDebugSubsystem.h"
#include "Managers/TBDebugMenuBarManager.h"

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
	
	FTBDebugMenuItem_Custom SettingsMenuItem = FTBDebugMenuItem_Custom("Settings", "File");
	SettingsMenuItem.OnDraw().BindUObject(this, &UTBDebugUserSettings::Draw);
	MenuBarManager->RegisterMenuItem(SettingsMenuItem);
	
	LoadConfig();
	ApplyUserSettings();
}

void UTBDebugUserSettings::Draw()
{
	bool bModified = false;

	if (ImGui::MenuItem("Enable Dockspace", nullptr, &bViewportDockspace))
	{
		bModified = true;
	}
	ImGui::HoveredTooltip("Should viewport dock-space be enabled?");
	
	if (ImGui::MenuItem("Always Draw Windows", nullptr, &bAlwaysDrawOpenWindows))
	{
		bModified = true;
	}
	ImGui::HoveredTooltip("Should always draw open windows,\neven when the debugger is not active.");
	
	if (ImGui::MenuItem("Input Passthrough", nullptr, &bInputPassthrough))
	{
		bModified = true;
	}
	ImGui::HoveredTooltip("Pass mouse/keyboard input through the game viewport\nif ImGui doesn't need it.");
	
	if (ImGui::MenuItem("Focus Search On Open", nullptr, &bFocusSearchOnOpen))
	{
		bModified = true;
	}
	ImGui::HoveredTooltip("Focus keyboard input to the menu bar search box\nwhen the debugger is opened.");
	
	if (bModified)
	{
		ApplyUserSettings();
	}
}

void UTBDebugUserSettings::ApplyUserSettings()
{
	UTBDebugSubsystem* const DebugSubsystem = Cast<UTBDebugSubsystem>(GetOuter());
	UGameInstance* const GameInstance = IsValid(DebugSubsystem) ? DebugSubsystem->GetGameInstance() : nullptr;
	const FTBImGuiContextScope ContextScope(GameInstance);
	if (ContextScope.IsValid())
	{
		auto TryApplyInputPassthroughSettings = [this]
		{
			TSharedPtr<SImGuiViewportWidget> ViewportWidget = FTBImGuiUtils::GetViewportWidget<SImGuiViewportWidget>(ImGui::GetMainViewport());
			if (ViewportWidget.IsValid())
			{
				ViewportWidget->SetInputPassthrough(bInputPassthrough);
				return true;
			}
			
			return false;
		};
		
		if (!TryApplyInputPassthroughSettings())
		{
			if (UTBImGuiSubsystem* const ImGuiSubsystem = GetValid(GameInstance->GetSubsystem<UTBImGuiSubsystem>()))
			{
				ImGuiSubsystem->OnImGuiViewportInitialized().RemoveAll(this);
				ImGuiSubsystem->OnImGuiViewportInitialized().AddWeakLambda(this, [this, GameInstance]
				{
					const FTBImGuiContextScope ViewportContextScope(GameInstance);
					if (ViewportContextScope.IsValid())
					{
						if (TSharedPtr<SImGuiViewportWidget> ViewportWidget = FTBImGuiUtils::GetViewportWidget<SImGuiViewportWidget>(ImGui::GetMainViewport()))
						{
							ViewportWidget->SetInputPassthrough(bInputPassthrough);
						}
					}
				});
			}
		}
	}
	
	OnUserSettingsModified.Broadcast();
	bPendingApplySettings = false;

	SaveConfig();
}
