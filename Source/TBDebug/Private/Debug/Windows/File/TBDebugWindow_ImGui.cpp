// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/File/TBDebugWindow_ImGui.h"

#include <imgui.h>
#include <implot.h>

UTBDebugWindow_ImGui_Demo::UTBDebugWindow_ImGui_Demo()
{
	WindowSettings.MenuTitle = "ImGui Demo";
	WindowSettings.MenuCategory = "File.ImGui";
	WindowSettings.MenuTooltip = "ImGui demo window, showing all ImGui features";
}

void UTBDebugWindow_ImGui_Demo::DrawWindow()
{
	ImGui::ShowDemoWindow(&bWindowOpen);
}

UTBDebugWindow_ImGui_PlotDemo::UTBDebugWindow_ImGui_PlotDemo()
{
	WindowSettings.MenuTitle = "ImGui Plot Demo";
	WindowSettings.MenuCategory = "File.ImGui";
	WindowSettings.MenuTooltip = "ImGui plots demo window, showing all ImPlot features";
}

void UTBDebugWindow_ImGui_PlotDemo::DrawWindow()
{
	ImPlot::ShowDemoWindow(&bWindowOpen);
}

UTBDebugWindow_ImGui_DebugLog::UTBDebugWindow_ImGui_DebugLog()
{
	WindowSettings.MenuTitle = "ImGui Debug Log";
	WindowSettings.MenuCategory = "File.ImGui";
	WindowSettings.MenuTooltip = "Displays a simplified log of important dear ImGui events";
}

void UTBDebugWindow_ImGui_DebugLog::DrawWindow()
{
	ImGui::ShowDebugLogWindow(&bWindowOpen);
}

UTBDebugWindow_ImGui_Metric::UTBDebugWindow_ImGui_Metric()
{
	WindowSettings.MenuTitle = "ImGui Metric";
	WindowSettings.MenuCategory = "File.ImGui";
	WindowSettings.MenuTooltip = "Displays ImGui events for windows, draw commands, various internal states, etc.";
}

void UTBDebugWindow_ImGui_Metric::DrawWindow()
{
	ImGui::ShowMetricsWindow(&bWindowOpen);
}

//  DISABLED after creation of the UTBDebugWindow_Theme
// 
// 	UTBDebugWindow_ImGui_StyleEditor::UTBDebugWindow_ImGui_StyleEditor()
// 	{
// 		WindowSettings.WindowTitle = "ImGui Style Editor";
// 		WindowSettings.WindowMenuTitle = "Style Editor";
// 		WindowSettings.WindowCategory = "File.ImGui";
// 	}
// 	
// 	void UTBDebugWindow_ImGui_StyleEditor::DrawWindowContents()
// 	{
// 		ImGui::ShowStyleEditor();
// 	}