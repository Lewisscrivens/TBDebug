// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/File/TBDebugWindow_ImGui.h"

THIRD_PARTY_INCLUDES_START
#include <implot.h>
#include <implot3d.h>
THIRD_PARTY_INCLUDES_END

#include <TBImGuiDemo.h>

#include "TBDebugSettings.h"

UTBDebugWindow_ImGuiDemo::UTBDebugWindow_ImGuiDemo()
{
	WindowSettings.MenuTitle = "ImGui Demo";
	WindowSettings.MenuCategory = "File.ImGui";
	WindowSettings.MenuTooltip = "ImGui demo window, showing all ImGui features";
	WindowSettings.WindowSize = FVector2D(600.0, 650.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_ImGuiDemo::DrawWindow()
{
	ImGui::ShowDemoWindow(&bWindowOpen);
}

bool UTBDebugWindow_ImGuiDemo::IsWindowEnabled() const
{
	const UTBDebugSettings* const DebugSettings = UTBDebugSettings::Get();
	if (IsValid(DebugSettings) && !DebugSettings->bEnableImGuiDemoContent)
	{
		return false;
	}
	
	return Super::IsWindowEnabled();
}

UTBDebugWindow_ImPlotDemo::UTBDebugWindow_ImPlotDemo()
{
	WindowSettings.MenuTitle = "ImPlot Demo";
	WindowSettings.MenuCategory = "File.ImGui";
	WindowSettings.MenuTooltip = "ImPlot demo window, showing all ImPlot features";
	WindowSettings.WindowSize = FVector2D(600.0, 650.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_ImPlotDemo::DrawWindow()
{
	ImPlot::ShowDemoWindow(&bWindowOpen);
}

bool UTBDebugWindow_ImPlotDemo::IsWindowEnabled() const
{
	const UTBDebugSettings* const DebugSettings = UTBDebugSettings::Get();
	if (IsValid(DebugSettings) && !DebugSettings->bEnableImGuiDemoContent)
	{
		return false;
	}
	
	return Super::IsWindowEnabled();
}

UTBDebugWindow_ImPlot3DDemo::UTBDebugWindow_ImPlot3DDemo()
{
	WindowSettings.MenuTitle = "ImPlot3D Demo";
	WindowSettings.MenuCategory = "File.ImGui";
	WindowSettings.MenuTooltip = "ImPlot3D demo window, showing all ImPlot3D features";
	WindowSettings.WindowSize = FVector2D(600.0, 650.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_ImPlot3DDemo::DrawWindow()
{
	ImPlot3D::ShowDemoWindow(&bWindowOpen);
}

bool UTBDebugWindow_ImPlot3DDemo::IsWindowEnabled() const
{
	const UTBDebugSettings* const DebugSettings = UTBDebugSettings::Get();
	if (IsValid(DebugSettings) && !DebugSettings->bEnableImGuiDemoContent)
	{
		return false;
	}
	
	return Super::IsWindowEnabled();
}

UTBDebugWindow_TBImGuiDemo::UTBDebugWindow_TBImGuiDemo()
{
	WindowSettings.MenuTitle = "TBImGui Demo";
	WindowSettings.MenuCategory = "File.ImGui";
	WindowSettings.MenuTooltip = "TBImGui demo window, shows specific Unreal related ImGui features";
	WindowSettings.WindowSize = FVector2D(600.0, 650.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_TBImGuiDemo::DrawWindow()
{
	FTBImGuiDemo::ShowWindow(&bWindowOpen);
}

bool UTBDebugWindow_TBImGuiDemo::IsWindowEnabled() const
{
	const UTBDebugSettings* const DebugSettings = UTBDebugSettings::Get();
	if (IsValid(DebugSettings) && !DebugSettings->bEnableImGuiDemoContent)
	{
		return false;
	}
	
	return Super::IsWindowEnabled();
}

UTBDebugWindow_ImGuiDebugLog::UTBDebugWindow_ImGuiDebugLog()
{
	WindowSettings.MenuTitle = "ImGui Debug Log";
	WindowSettings.MenuCategory = "File.ImGui";
	WindowSettings.MenuTooltip = "Displays a simplified log of important dear ImGui events";
	WindowSettings.WindowSize = FVector2D(600.0, 650.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_ImGuiDebugLog::DrawWindow()
{
	ImGui::ShowDebugLogWindow(&bWindowOpen);
}

UTBDebugWindow_ImGuiMetric::UTBDebugWindow_ImGuiMetric()
{
	WindowSettings.MenuTitle = "ImGui Metric";
	WindowSettings.MenuCategory = "File.ImGui";
	WindowSettings.MenuTooltip = "Displays ImGui events for windows, draw commands, various internal states, etc.";
	WindowSettings.WindowSize = FVector2D(600.0, 650.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_ImGuiMetric::DrawWindow()
{
	ImGui::ShowMetricsWindow(&bWindowOpen);
}
