// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Managers/TBDebugLayoutManager.h"

#include <imgui.h>

#include "Debug/Managers/TBDebugMenuBarManager.h"
#include "Debug/Managers/TBDebugWindowManager.h"
#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Types/TBDebugMenuTypes.h"
#include "Debug/Windows/TBDebugWindow_Base.h"

void UTBDebugLayoutManager::Initialize()
{
	LoadValidateConfig();

	UTBDebugMenuBarManager* const MenuBarManager = FTBDebugLibrary::GetMenuBarManager();
	if (!ensureMsgf(IsValid(MenuBarManager), TEXT("No menu bar to register layout options?!")))
	{
		return;
	}

	FTBDebugMenuItem_Custom CustomLayoutsMenuItem = FTBDebugMenuItem_Custom("Custom", "Layout",
	FTBDebugMenuEvent::CreateUObject(this, &UTBDebugLayoutManager::DrawCustomLayouts),
	FTBDebugMenuIsActiveEvent::CreateLambda([this]{ return !LayoutData.IsEmpty(); }), 200);
	MenuBarManager->RegisterMenuItem(CustomLayoutsMenuItem);

	FTBDebugMenuItem_Button NewLayoutMenuItem = FTBDebugMenuItem_Button("New Layout", "Layout",
	FTBDebugMenuEvent::CreateLambda([this]
	{
		bNewLayoutOpen = true;
	}));
	
	MenuBarManager->RegisterMenuItem(NewLayoutMenuItem);
}

void UTBDebugLayoutManager::UpdateLayout()
{
	ImVec2 ScreenCentre = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(ScreenCentre, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(ImVec2(200.0f, 120.0f));

	bool bHasErrorMsg = ErrorMsg.IsEmpty();
	if (ImGui::BeginPopupModal("Layouts Error", &bHasErrorMsg, ImGuiWindowFlags_NoDocking))
	{
		ImGui::Text(TCHAR_TO_ANSI(*ErrorMsg));
		ImGui::Separator();
			
		if (ImGui::Button("Ok", ImVec2(120, 0)))
		{
			ErrorMsg.Empty();
			ImGui::CloseCurrentPopup();
		}
	}
	
	if (!LayoutToLoad.IsEmpty())
	{
		if (const FTBDebugLayoutConfig* const LayoutConfig = LayoutData.FindByKey(LayoutToLoad))
		{
			ImGui::LoadIniSettingsFromDisk(TCHAR_TO_ANSI(*LayoutConfig->ConfigPath));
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

		const FString LayoutString = ANSI_TO_TCHAR(NewLayoutName);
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
	UTBDebugWindowManager* const WindowManager = FTBDebugLibrary::GetWindowManager();
	if (!ensureMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot save window layout!")))
	{
		return;
	}

	const FString LayoutConfigPath = GetLayoutConfigPath(InLayoutName);
	ImGui::SaveIniSettingsToDisk(TCHAR_TO_ANSI(*LayoutConfigPath));

	FTBDebugLayoutConfig NewLayoutData = FTBDebugLayoutConfig(InLayoutName);
	for (const UTBDebugWindow_Base* const Window : WindowManager->GetOpenWindows())
	{
		if (!IsValid(Window))
		{
			continue;
		}

		NewLayoutData.OpenWindows.Add(Window->GetClass());
	}

	NewLayoutData.ConfigPath = LayoutConfigPath;
	LayoutData.Add(NewLayoutData);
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
	if (LayoutDataIndex != INDEX_NONE)
	{
		const FTBDebugLayoutConfig& LayoutConfig = LayoutData[LayoutDataIndex];
		if (!FPaths::FileExists(LayoutConfig.ConfigPath))
		{
			ErrorMsg = "Cannot load layout, config file no longer\nexists... Removing entry!";
			LayoutData.RemoveAt(LayoutDataIndex);
			SaveConfig();
			return;
		}

		WindowManager->CloseAllWindows();
		WindowManager->RequestCreateWindows(LayoutConfig.OpenWindows,
		FTBDebugWindowsRequestEvent::CreateLambda([this, LayoutConfig] (TArray<UTBDebugWindow_Base*> OpenedWindows)
		{
			LayoutToLoad = LayoutConfig.Name;
		}));
	}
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
	return ImGui::ConfigDir() / TEXT("ImGui_Layout.ini");
#endif
}

void UTBDebugLayoutManager::DrawCustomLayouts()
{
	FString DeleteLayoutName = "";
	for (const FTBDebugLayoutConfig& LayoutConfig : LayoutData)
	{
		if (ImGui::Selectable(TCHAR_TO_ANSI(*LayoutConfig.Name), false))
		{
			LoadLayout(LayoutConfig.Name);
		}

		IMGUI_ID_SCOPE(TCHAR_TO_ANSI(*LayoutConfig.Name));
		
		if (ImGui::BeginPopupContextItem())
		{
			if (ImGui::Selectable("Delete"))
			{
				DeleteLayoutName = LayoutConfig.Name;
			}

			ImGui::EndPopup();
		}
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