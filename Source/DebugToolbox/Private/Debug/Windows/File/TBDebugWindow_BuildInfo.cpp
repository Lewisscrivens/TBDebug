// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/File/TBDebugWindow_BuildInfo.h"

#include <imgui.h>

UTBDebugWindow_BuildInfo::UTBDebugWindow_BuildInfo()
{
	WindowSettings.WindowTitle = "Build Info";
	WindowSettings.MenuTitle = "Info";
	WindowSettings.MenuCategory = "File";
	WindowSettings.MenuPriority = 1;
	WindowSettings.WindowSize = FVector2D(500.0f, 200.0f);
	WindowSettings.MenuTooltip = "Current build configuration data";
}

void UTBDebugWindow_BuildInfo::DrawWindowContents()
{
	if (ImGui::BeginTable("##BuildInfoTable", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("Build Configuration");
		ImGui::TableNextColumn();
		ImGui::Text(TCHAR_TO_ANSI(LexToString(FApp::GetBuildConfiguration())));

		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		ImGui::Text("Build Target");
		ImGui::TableNextColumn();
		ImGui::Text(TCHAR_TO_ANSI(LexToString(FApp::GetBuildTargetType())));

		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		ImGui::Text("Build Version");
		ImGui::TableNextColumn();
		ImGui::Text(TCHAR_TO_ANSI(FApp::GetBuildVersion()));

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("Build URL");
		ImGui::TableNextColumn();
		ImGui::Text(TCHAR_TO_ANSI(FApp::GetBuildURL()));

		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		ImGui::Text("Build Date");
		ImGui::TableNextColumn();
		ImGui::Text(TCHAR_TO_ANSI(*FApp::GetBuildDate()));
		
		ImGui::EndTable();
	}
}