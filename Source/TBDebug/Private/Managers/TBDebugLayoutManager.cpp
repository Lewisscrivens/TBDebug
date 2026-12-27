// Copyright Lewis Scrivens. All Rights Reserved.

#include "Managers/TBDebugLayoutManager.h"

#include <HAL/PlatformFileManager.h>
#include <Misc/Paths.h>

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
THIRD_PARTY_INCLUDES_END

#include "Subsystems/TBDebugSubsystem.h"
#include "TBDebugUserSettings.h"
#include "Managers/TBDebugMenuBarManager.h"
#include "Managers/TBDebugWindowManager.h"
#include "Library/TBDebugLibrary.h"
#include "Types/TBDebugMenuTypes.h"
#include "Windows/TBDebugWindow_Base.h"

static const char* LayoutErrorPopupName = "Layouts Error";

void UTBDebugLayoutManager::Initialize()
{
	LoadValidateConfig();

	UTBDebugMenuBarManager* const MenuBarManager = FTBDebugLibrary::GetMenuBarManager();
	if (!ensureMsgf(IsValid(MenuBarManager), TEXT("No menu bar to register layout options?!")))
	{
		return;
	}
	
	UTBDebugSubsystem* const DebugSubsystem = Cast<UTBDebugSubsystem>(GetOuter());
	if (ensureMsgf(IsValid(DebugSubsystem), TEXT("No owning subsystem?!")))
	{
		DebugSubsystem->OnPreDraw().AddUObject(this, &ThisClass::DrawLayout);
	}
	
	{
		FTBDebugMenuItem_Custom CustomLayoutsMenuItem = FTBDebugMenuItem_Custom("Saved", "Layout", 200);
		CustomLayoutsMenuItem.OnDraw().BindUObject(this, &UTBDebugLayoutManager::DrawCustomLayouts);
		CustomLayoutsMenuItem.OnIsActive().BindLambda([this]
		{
			return IsDockspaceEnabled() && !LayoutData.IsEmpty();
		});
	
		MenuBarManager->RegisterMenuItem(CustomLayoutsMenuItem);
	}
	
	{
		FTBDebugMenuItem_Button NewLayoutMenuItem = FTBDebugMenuItem_Button("New Layout", "Layout");
		NewLayoutMenuItem.OnIsActive().BindUObject(this, &UTBDebugLayoutManager::IsDockspaceEnabled);
		NewLayoutMenuItem.OnButtonPressed().BindLambda([this]
		{
			bNewLayoutOpen = true;
		});
	
		MenuBarManager->RegisterMenuItem(NewLayoutMenuItem);
	}
}

void UTBDebugLayoutManager::Deinitialize()
{
	if (UTBDebugSubsystem* const DebugSubsystem = Cast<UTBDebugSubsystem>(GetOuter()))
	{
		DebugSubsystem->OnPreDraw().RemoveAll(this);
	}
}

void UTBDebugLayoutManager::DrawLayout(bool bDebugEnabled)
{
	ImVec2 ScreenCentre = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(ScreenCentre, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(ImVec2(200.0f, 120.0f));

	// Draw error message popups.
	{
		// Errors can come from inside other popups and menus, so open the popup here instead.
		if (!ErrorMsg.IsEmpty() && !ImGui::IsPopupOpen(LayoutErrorPopupName))
		{
			ImGui::OpenPopup(LayoutErrorPopupName);
		}
		
		bool bErrorOpen = true;
		if (ImGui::BeginPopupModal(LayoutErrorPopupName, &bErrorOpen, ImGuiWindowFlags_NoDocking))
		{
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*ErrorMsg));
			ImGui::Separator();
			
			if (ImGui::Button("Ok", ImVec2(120, 0)))
			{
				ErrorMsg.Empty();
				ImGui::CloseCurrentPopup();
			}
		
			ImGui::EndPopup();
		}
		
		// Popup was closed using the title bar button.
		if (!bErrorOpen)
		{
			ErrorMsg.Empty();
		}
	}
	
	if (!LayoutToLoad.IsEmpty())
	{
		if (const FTBDebugLayoutConfig* const LayoutConfig = LayoutData.FindByKey(LayoutToLoad))
		{
			ImGui::LoadIniSettingsFromDisk(TCHAR_TO_UTF8(*LayoutConfig->ConfigPath));
		}
		
		LayoutToLoad.Empty();
	}

	if (bNewLayoutOpen)
	{
		ImGui::OpenPopup("New Layout");
		bNewLayoutOpen = false;
	}
	
	ImVec2 Center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(Center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
	
	if (ImGui::BeginPopupModal("New Layout", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
	{
		ImGui::Spacing();
		
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
		ImGui::SetNextItemSpan();
		ImGui::InputTextWithHint("##LayoutNameInput", "Enter Layout Name...", NewLayoutName, IM_ARRAYSIZE(NewLayoutName),
			ImGuiInputTextFlags_CallbackCharFilter, ImGui::InputTextFilter_UnrealFileSystemTypes);
		ImGui::PopStyleVar();

		ImGui::Spacing();

		const FString LayoutString = UTF8_TO_TCHAR(NewLayoutName);
		bool bValidLayoutName = IsValidLayoutName(LayoutString);
		if (!bValidLayoutName)
		{
			ImGui::BeginDisabled();
		}
		
		if (ImGui::Button("Ok", ImVec2(120, 0)))
		{
			SaveLayout(LayoutString);
			ImGui::CloseCurrentPopup();
		}

		if (!bValidLayoutName)
		{
			ImGui::EndDisabled();
		}
			
		ImGui::SetItemDefaultFocus();
		ImGui::SameLine();
		if (ImGui::Button("Cancel", ImVec2(120, 0)))
		{
			ImGui::CloseCurrentPopup();
		}
			
		ImGui::EndPopup();
	}
}

void UTBDebugLayoutManager::SaveLayout(const FString& InLayoutName)
{
	if (!IsValidLayoutName(InLayoutName))
	{
		ShowError(FString::Printf(TEXT("'%s' is not a valid layout name!"), *InLayoutName));
		return;
	}
	
	UTBDebugWindowManager* const WindowManager = FTBDebugLibrary::GetWindowManager();
	if (!ensureMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot save window layout!")))
	{
		return;
	}

	const FString LayoutConfigPath = GetLayoutConfigPath(InLayoutName);
	ImGui::SaveIniSettingsToDisk(TCHAR_TO_UTF8(*LayoutConfigPath));

	FTBDebugLayoutConfig NewLayoutData = FTBDebugLayoutConfig(InLayoutName);
	for (const UTBDebugWindow_Base* const Window : WindowManager->GetOpenWindows())
	{
		if (!IsValid(Window) || !Window->GetWindowSettings().bRegisterInMenuBar)
		{
			continue;
		}
		
		NewLayoutData.OpenWindows.Add(Window->GetClass());
	}

	NewLayoutData.ConfigPath = LayoutConfigPath;
	
	// If the name already exists, replace it so we don't end up with two layouts using the same file.
	const int32 ExistingIndex = LayoutData.IndexOfByKey(InLayoutName);
	if (ExistingIndex != INDEX_NONE)
	{
		LayoutData[ExistingIndex] = NewLayoutData;
	}
	else
	{
		LayoutData.Add(NewLayoutData);
	}
	
	SaveConfig();
}

void UTBDebugLayoutManager::LoadLayout(const FString& InLayoutName)
{
	UTBDebugWindowManager* const WindowManager = FTBDebugLibrary::GetWindowManager();
	if (!ensureMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot load window layout!")))
	{
		return;
	}

	const int32 LayoutDataIndex = LayoutData.IndexOfByKey(InLayoutName);
	if (LayoutDataIndex == INDEX_NONE)
	{
		return;
	}
	
	const FTBDebugLayoutConfig& LayoutConfig = LayoutData[LayoutDataIndex];
	if (!FPaths::FileExists(LayoutConfig.ConfigPath))
	{
		ShowError("Cannot load layout, config file no longer\nexists... Removing entry!");
		LayoutData.RemoveAt(LayoutDataIndex);
		SaveConfig();
		return;
	}
	
	WindowManager->CloseAllWindows();
	WindowManager->RequestCreateWindows(LayoutConfig.OpenWindows,
	FTBDebugWindowsRequestEvent::CreateWeakLambda(this, 
		[this, LayoutName = LayoutConfig.Name] (TArray<UTBDebugWindow_Base*> OpenedWindows)
	{
		LayoutToLoad = LayoutName;
	}));
}

void UTBDebugLayoutManager::DeleteLayout(const FString& InLayoutName)
{
	const int32 LayoutDataIndex = LayoutData.IndexOfByKey(InLayoutName);
	if (LayoutDataIndex == INDEX_NONE)
	{
		return;
	}

	const FString FilePath = LayoutData[LayoutDataIndex].ConfigPath;
	if(FPlatformFileManager::Get().GetPlatformFile().FileExists(*FilePath))
	{
		FPlatformFileManager::Get().GetPlatformFile().DeleteFile(*FilePath);
	}

	LayoutData.RemoveAt(LayoutDataIndex);
	SaveConfig();
}

bool UTBDebugLayoutManager::IsValidLayoutName(const FString& InLayoutName) const
{
	if (InLayoutName.IsEmpty())
	{
		return false;
	}

	return true;
}

FString UTBDebugLayoutManager::GetLayoutConfigPath(const FString& InLayoutName) const
{
#if WITH_EDITOR
	return ImGui::ConfigDir() / FString::Printf(TEXT("ImGui_%i_Layout_%s.ini"), UE::GetPlayInEditorID(), *InLayoutName);
#else
	return ImGui::ConfigDir() / FString::Printf(TEXT("ImGui_Layout_%s.ini"), *InLayoutName);
#endif
}

void UTBDebugLayoutManager::ShowError(const FString& InError)
{
	ErrorMsg = InError;
}

void UTBDebugLayoutManager::DrawCustomLayouts()
{
	FString LoadLayoutName = "";
	FString DeleteLayoutName = "";
	for (const FTBDebugLayoutConfig& LayoutConfig : LayoutData)
	{
		if (ImGui::Selectable(TCHAR_TO_UTF8(*LayoutConfig.Name), false))
		{
			LoadLayoutName = LayoutConfig.Name;
		}
		
		IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*LayoutConfig.Name));
		
		if (ImGui::BeginPopupContextItem())
		{
			if (ImGui::Selectable("Delete"))
			{
				DeleteLayoutName = LayoutConfig.Name;
			}

			ImGui::EndPopup();
		}
	}
	
	// Wait until the list has been drawn to load or delete a layout, as both can change the list.
	if (!LoadLayoutName.IsEmpty())
	{
		LoadLayout(LoadLayoutName);
	}
	
	if (!DeleteLayoutName.IsEmpty())
	{
		DeleteLayout(DeleteLayoutName);
	}
}

void UTBDebugLayoutManager::LoadValidateConfig()
{
	LoadConfig();
	
	const TArray<FTBDebugLayoutConfig> LayoutDataCopy = LayoutData;
	for (const FTBDebugLayoutConfig& LayoutConfig : LayoutDataCopy)
	{
		if (!FPaths::FileExists(LayoutConfig.ConfigPath))
		{
			LayoutData.Remove(LayoutConfig);
		}
	}

	SaveConfig();
}

bool UTBDebugLayoutManager::IsDockspaceEnabled() const
{
	const UTBDebugSubsystem* const DebugSubsystem = Cast<UTBDebugSubsystem>(GetOuter());
	const UTBDebugUserSettings* const UserSettings = IsValid(DebugSubsystem) ? DebugSubsystem->GetUserSettings() : nullptr;
	return IsValid(UserSettings) && UserSettings->bViewportDockspace;
}
