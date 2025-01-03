// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/TBDebugLayoutManager.h"

#include <imgui.h>

#include "Debug/TBDebugMenuBar.h"
#include "Debug/TBDebugWindowManager.h"
#include "Debug/Library/TBDebugImGuiLibrary.h"
#include "Debug/Types/TBDebugMenuTypes.h"
#include "Debug/Windows/TBDebugWindow_Base.h"

void UTBDebugLayoutManager::Initialise()
{
	LoadValidateConfig();

	UTBDebugMenuBar* const MenuBar = UTBDebugImGuiLibrary::GetMenuBar();
	if (!ensureMsgf(IsValid(MenuBar), TEXT("No menu bar to register layout options?!")))
	{
		return;
	}

	FTBDebugMenuItem_Custom CustomLayoutsMenuItem = FTBDebugMenuItem_Custom("Custom", "Layout",
	FTBDebugMenuEvent::CreateUObject(this, &UTBDebugLayoutManager::DrawCustomLayouts),
	FTBDebugMenuIsActiveEvent::CreateLambda([this]{ return !LayoutData.IsEmpty(); }), 200);
	MenuBar->RegisterMenuItem(CustomLayoutsMenuItem);

	FTBDebugMenuItem_Button NewLayoutMenuItem = FTBDebugMenuItem_Button("New Layout", "Layout",
	FTBDebugMenuEvent::CreateLambda([this]
	{
		bNewLayoutOpen = true;
	}));
	
	MenuBar->RegisterMenuItem(NewLayoutMenuItem);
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

void UTBDebugLayoutManager::SaveLayout(const FString& Name)
{
	UTBDebugWindowManager* const WindowManager = UTBDebugImGuiLibrary::GetWindowManager();
	if (!ensureMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot save window layout!")))
	{
		return;
	}

	const FString LayoutConfigPath = GetLayoutConfigPath(Name);
	ImGui::SaveIniSettingsToDisk(TCHAR_TO_ANSI(*LayoutConfigPath));

	FTBDebugLayoutConfig NewLayoutData = FTBDebugLayoutConfig(Name);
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

void UTBDebugLayoutManager::LoadLayout(const FString& Name)
{
	UTBDebugWindowManager* const WindowManager = UTBDebugImGuiLibrary::GetWindowManager();
	if (!ensureMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot load window layout!")))
	{
		return;
	}

	const int32 LayoutDataIndex = LayoutData.IndexOfByKey(Name);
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

void UTBDebugLayoutManager::DeleteLayout(const FString& Name)
{
	const int32 LayoutDataIndex = LayoutData.IndexOfByKey(Name);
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

bool UTBDebugLayoutManager::IsValidLayoutName(const FString& Name) const
{
	if (Name.IsEmpty())
	{
		return false;
	}

	// Could use this here too, but I want to be able to overwrite them simply by providing the same name.
	// LayoutData.Contains(Name)

	return true;
}

FString UTBDebugLayoutManager::GetLayoutConfigPath(const FString& Name) const
{
#if WITH_EDITOR
	
#if UE_VERSION_OLDER_THAN(5, 5, 0)
	const int32 PieSessionId = GPlayInEditorID;
#else
	const int32 PieSessionId = UE::GetPlayInEditorID();
#endif
	
	return ImGui::ConfigDir() / FString::Printf(TEXT("ImGui_%i_Layout_%s.ini"), PieSessionId, *Name);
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

		ImGui::PushID(TCHAR_TO_ANSI(*LayoutConfig.Name));
		if (ImGui::BeginPopupContextItem("##CustomLayoutContextMenu"))
		{
			if (ImGui::Selectable("Delete"))
			{
				DeleteLayoutName = LayoutConfig.Name;
			}

			ImGui::EndPopup();
		}
		ImGui::PopID();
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