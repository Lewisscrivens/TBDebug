// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/File/TBDebugWindow_Info.h"

#include <Engine/World.h>
#include <GeneralProjectSettings.h>
#include <HAL/PlatformApplicationMisc.h>
#include <HAL/PlatformMisc.h>
#include <HAL/PlatformProcess.h>
#include <HAL/PlatformProperties.h>
#include <Internationalization/Internationalization.h>
#include <Interfaces/IPluginManager.h>
#include <Misc/App.h>
#include <Misc/EngineVersion.h>
#include <Misc/Paths.h>

#include "Internationalization/Culture.h"
#include "Subsystems/TBDebugSubsystem.h"
#include "Utils/TBDebugUtils.h"

/// @brief Get the text to show for a value, which could be empty.
static FString GetDisplayValue(const FString& InValue)
{
	return InValue.IsEmpty() ? FString("Not set") : InValue;
}

UTBDebugWindow_Info::UTBDebugWindow_Info()
{
	WindowSettings.WindowTitle = "Info";
	WindowSettings.MenuTitle = "Info";
	WindowSettings.MenuCategory = "File";
	WindowSettings.MenuTooltip = "Build and runtime information about this application";
	WindowSettings.MenuPriority = 1;
	WindowSettings.WindowSize = FVector2D(600.0, 650.0);
}

void UTBDebugWindow_Info::DrawWindowContents()
{
	const UWorld* const World = GetWorld();
	if (!IsValid(World))
	{
		ImGui::Text("No world context! Cannot display info!");
		return;
	}
	
	int32 RowIndex = 0;
	auto DrawRow = [&RowIndex] (const FString& InLabel, const FString& InValue)
	{
		IMGUI_ID_SCOPE(RowIndex);
		ImGui::TableNextRowFirstColumn();
		ImGui::Text("%s", TCHAR_TO_UTF8(*InLabel));
		ImGui::TableNextColumn();
		ImGui::TextSelectable("%s", TCHAR_TO_UTF8(*InValue));
		RowIndex++;
	};
	
	if (ImGui::CollapsingHeader("Build", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (ImGui::BeginTable("##BuildInfoTable", 2, FTBDebugUtils::DebugTableFlags))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);
			
			DrawRow("Project Name", FApp::GetProjectName());
			DrawRow("Project Version", GetDisplayValue(GetDefault<UGeneralProjectSettings>()->ProjectVersion));
			DrawRow("Engine Version", FEngineVersion::Current().ToString());
			DrawRow("Build Configuration", LexToString(FApp::GetBuildConfiguration()));
			DrawRow("Build Target", LexToString(FApp::GetBuildTargetType()));
			DrawRow("Build Version", GetDisplayValue(FApp::GetBuildVersion()));
			DrawRow("Build Branch", GetDisplayValue(FApp::GetBranchName()));
			DrawRow("Build Date", GetDisplayValue(FApp::GetBuildDate()));
			DrawRow("Build URL", GetDisplayValue(FApp::GetBuildURL()));
			DrawRow("Debug Information", FApp::GetIsWithDebugInfo() ? "Included" : "Not included");
			
			ImGui::EndTable();
		}
		
		ImGui::Spacing();
	}
	
	if (ImGui::CollapsingHeader("Runtime"))
	{
		if (ImGui::BeginTable("##RuntimeInfoTable", 2, FTBDebugUtils::DebugTableFlags))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);
			
			DrawRow("Platform", FPlatformMisc::GetUBTPlatform());
			DrawRow("Architecture", GetDisplayValue(FPlatformMisc::GetUBTArchitecture()));
			DrawRow("Cooked Content", FPlatformProperties::RequiresCookedData() ? "Yes" : "No");
			DrawRow("Runtime Context", LexToString(World->WorldType));
			DrawRow("Current Map", World->GetMapName());
			DrawRow("Network Mode", ToString(World->GetNetMode()));
			DrawRow("Localization", FInternationalization::Get().GetCurrentCulture()->GetName());
			
			ImGui::EndTable();
		}
		
		ImGui::Spacing();
	}
	
	if (ImGui::CollapsingHeader("Paths"))
	{
		if (ImGui::BeginTable("##PathsInfoTable", 2, FTBDebugUtils::DebugTableFlags))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);
			
			DrawRow("Executable", FPlatformProcess::ExecutablePath());
			DrawRow("Launch Directory", FPaths::LaunchDir());
			DrawRow("Project Directory", FPaths::ProjectDir());
			DrawRow("Config Directory", FPaths::GeneratedConfigDir());
			DrawRow("Saved Directory", FPaths::ProjectSavedDir());
			DrawRow("Log Directory", FPaths::ProjectLogDir());
			
			ImGui::EndTable();
		}
		
		ImGui::Spacing();
	}
	
	if (ImGui::CollapsingHeader("Plugins"))
	{
		TArray<TPair<FString, FString>> PluginInfoRows;
		for (const TSharedRef<IPlugin>& Plugin : IPluginManager::Get().GetEnabledPlugins())
		{
			if (Plugin->GetLoadedFrom() != EPluginLoadedFrom::Project &&
				Plugin->GetType() != EPluginType::External && Plugin->GetType() != EPluginType::Mod)
			{
				continue;
			}
		
			const FPluginDescriptor& Descriptor = Plugin->GetDescriptor();
			const FString Version = Descriptor.VersionName.IsEmpty()
				? FString::FromInt(Descriptor.Version)
				: Descriptor.VersionName;
		
			PluginInfoRows.Add({ Plugin->GetName(), Version });
		}
		
		if (PluginInfoRows.IsEmpty())
		{
			ImGui::TextUnformatted("No plugins found...");
		}
		else
		{
			PluginInfoRows.Sort([] (const TPair<FString, FString>& First, const TPair<FString, FString>& Second)
			{
				return First.Key < Second.Key;
			});
			
			if (ImGui::BeginTable("##PluginsInfoTable", 2, FTBDebugUtils::DebugTableFlags))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);
			
				for (const TPair<FString, FString>& Row : PluginInfoRows)
				{
					DrawRow(Row.Key, Row.Value);
				}
			
				ImGui::EndTable();
			}
		}
		
		ImGui::Spacing();
	}
}
