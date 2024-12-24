// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Stats/TBDebugWindow_Stat_UnitGraph.h"

#include <implot.h>

#include "Debug/Components/TBDebugComponent_Graph.h"

UTBDebugWindow_Stat_UnitGraph::UTBDebugWindow_Stat_UnitGraph()
{
	WindowSettings.WindowTitle = "Unit Graph";
	WindowSettings.MenuTitle = "Unit Graph";
	WindowSettings.MenuCategory = "Engine.Stats";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.MenuTooltip = "Graph showing UnitGraph data";
}

void UTBDebugWindow_Stat_UnitGraph::OnWindowCreated()
{
	UnitGraph = NewObject<UTBDebugComponent_Graph>();
	if (IsValid(UnitGraph))
	{
		FTBPlotAxisSettings& XAxisSettings = UnitGraph->GetAxisSettings(ETBDebugPlotAxis::X);
		XAxisSettings.AxisMax = 10.0f;
		XAxisSettings.AxisCondition = ImPlotCond_Always;
		XAxisSettings.AxisFlags |= ImPlotAxisFlags_NoLabel;
		
		FTBPlotAxisSettings& YAxisSettings = UnitGraph->GetAxisSettings(ETBDebugPlotAxis::Y);
		YAxisSettings.AxisName = "Time (Ms)";
		YAxisSettings.AxisMax = 50.0f;
		YAxisSettings.AxisFlags = ImPlotAxisFlags_None;

		UnitGraph->SetTimelineMode(ETBDebugTimelineMode::TimelineSeconds);
		UnitGraph->SetDrawAverageValues(true);
		
		UnitGraph->AddPlot(FTBDebugPlot_Timeline("Frame", false, FColor::Green));
		UnitGraph->AddPlot(FTBDebugPlot_Timeline("Game", false, FColor::Red));
		UnitGraph->AddPlot(FTBDebugPlot_Timeline("Draw", false, FColor::Blue));
		UnitGraph->AddPlot(FTBDebugPlot_Timeline("RHIT", false, FColor::Purple));
		UnitGraph->AddPlot(FTBDebugPlot_Timeline("GPU", false, FColor::Yellow));
		RegisterDebugComponent(UnitGraph);
	}
}

void UTBDebugWindow_Stat_UnitGraph::TickWindow()
{
	Super::TickWindow();

	if (FTBDebugPlot_Timeline* const FramePlot = UnitGraph->GetPlot<FTBDebugPlot_Timeline>("Frame"))
	{
		const float FrameTimeMs = (FApp::GetCurrentTime() - FApp::GetLastTime()) * 1000.0f;
		FramePlot->AddValue(FrameTimeMs);
	}

	if (FTBDebugPlot_Timeline* const GamePlot = UnitGraph->GetPlot<FTBDebugPlot_Timeline>("Game"))
	{
		const float GameThreadTimeMs = FPlatformTime::ToMilliseconds(GGameThreadTime);
		GamePlot->AddValue(GameThreadTimeMs);
	}

	if (FTBDebugPlot_Timeline* const DrawPlot = UnitGraph->GetPlot<FTBDebugPlot_Timeline>("Draw"))
	{
		const float RenderThreadTimeMs = FPlatformTime::ToMilliseconds(GRenderThreadTime);
		DrawPlot->AddValue(RenderThreadTimeMs);
	}

	if (FTBDebugPlot_Timeline* const RHITPlot = UnitGraph->GetPlot<FTBDebugPlot_Timeline>("RHIT"))
	{
		const float RHITTimeMs = FPlatformTime::ToMilliseconds(GRHIThreadTime);
		RHITPlot->AddValue(RHITTimeMs);
	}

	if (FTBDebugPlot_Timeline* const GPUPlot = UnitGraph->GetPlot<FTBDebugPlot_Timeline>("GPU"))
	{
		const float GPUFrameTimeMs = FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0));
		GPUPlot->AddValue(GPUFrameTimeMs);
	}
}

void UTBDebugWindow_Stat_UnitGraph::DrawWindowContents()
{
	if (!IsValid(UnitGraph))
	{
		return;
	}
	
	UnitGraph->Draw();
}