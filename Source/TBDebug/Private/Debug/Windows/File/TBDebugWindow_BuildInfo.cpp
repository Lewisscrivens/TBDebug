// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/File/TBDebugWindow_BuildInfo.h"

UTBDebugWindow_BuildInfo::UTBDebugWindow_BuildInfo()
{
	WindowSettings.WindowTitle = "Build Info";
	WindowSettings.MenuTitle = "Info";
	WindowSettings.MenuCategory = "File";
	WindowSettings.MenuTooltip = "Current build configuration data";
	WindowSettings.WindowSize = FVector2D(350.0f, 150.0f);
	WindowSettings.MenuPriority = 1;
}

void UTBDebugWindow_BuildInfo::DrawWindowContents()
{
	if (ImGui::BeginTable("##BuildInfoTable", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		ImGui::TableNextRowFirstColumn();
		
		ImGui::Text("Build Configuration");
		ImGui::TableNextColumn();
		ImGui::Text(TCHAR_TO_ANSI(LexToString(FApp::GetBuildConfiguration())));

		ImGui::TableNextRowFirstColumn();

		ImGui::Text("Build Target");
		ImGui::TableNextColumn();
		ImGui::Text(TCHAR_TO_ANSI(LexToString(FApp::GetBuildTargetType())));

		ImGui::TableNextRowFirstColumn();

		ImGui::Text("Build Version");
		ImGui::TableNextColumn();
		ImGui::Text(TCHAR_TO_ANSI(FApp::GetBuildVersion()));

		ImGui::TableNextRowFirstColumn();
		
		ImGui::Text("Build URL");
		ImGui::TableNextColumn();
		ImGui::Text(TCHAR_TO_ANSI(FApp::GetBuildURL()));

		ImGui::TableNextRowFirstColumn();

		ImGui::Text("Build Date");
		ImGui::TableNextColumn();
		ImGui::Text(TCHAR_TO_ANSI(*FApp::GetBuildDate()));
		
		ImGui::EndTable();
	}
}