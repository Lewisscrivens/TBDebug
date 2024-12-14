// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Stats/TBDebugWindow_Stat_Framerate.h"

#include <implot.h>

#include "Debug/TBDebugServerLiaison.h"
#include "Debug/TBDebugSubsystems.h"
#include "Debug/Components/TBDebugComponent_Graph.h"
#include "Debug/Library/TBDebugImGuiLibrary.h"

UTBDebugWindow_Stat_Framerate::UTBDebugWindow_Stat_Framerate()
{
	WindowSettings.WindowTitle = "FPS";
	WindowSettings.MenuTitle = "FPS";
	WindowSettings.MenuCategory = "Engine.Stats";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.MenuTooltip = "Graph showing Client & Server FPS";
}

void UTBDebugWindow_Stat_Framerate::Initialise()
{
	FPSGraph = NewObject<UTBDebugComponent_Graph>();
	if (IsValid(FPSGraph))
	{
		FTBPlotAxisSettings& XAxisSettings = FPSGraph->GetAxisSettings(ETBDebugPlotAxis::X);
		XAxisSettings.AxisMax = 10.0f;
		XAxisSettings.AxisCondition = ImPlotCond_Always;
		XAxisSettings.AxisFlags |= ImPlotAxisFlags_NoLabel;
		
		FTBPlotAxisSettings& YAxisSettings = FPSGraph->GetAxisSettings(ETBDebugPlotAxis::Y);
		YAxisSettings.AxisName = "Frames (s)";
		YAxisSettings.AxisMax = 200.0f;
		YAxisSettings.AxisFlags = ImPlotAxisFlags_None;

		FPSGraph->SetTimelineMode(ETBDebugTimelineMode::TimelineFrame);
		FPSGraph->SetDrawAverageValues(true);

		FPSGraph->AddPlot(FTBDebugPlot_Timeline("Client FPS", true));
		if (!UTBDebugImGuiLibrary::IsStandalone())
		{
			FPSGraph->AddPlot(FTBDebugPlot_Timeline("Server FPS", true));
		}
		
		RegisterDebugComponent(FPSGraph);
	}
}

void UTBDebugWindow_Stat_Framerate::TickWindow()
{
	Super::TickWindow();
	
	if (IsValid(FPSGraph))
	{
		if (FTBDebugPlot_Timeline* const ClientFPSPlot = FPSGraph->GetPlot<FTBDebugPlot_Timeline>("Client FPS"))
		{
			ClientFPSPlot->AddValue(UTBDebugImGuiLibrary::GetCurrentFrameRate());
		}

		if (FTBDebugPlot_Timeline* const ServerFPSPlot = FPSGraph->GetPlot<FTBDebugPlot_Timeline>("Server FPS"))
		{
			UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
			check(IsValid(DebugSubsystem));

			const ATBDebugServerLiaison* const DebugServerLiaison = DebugSubsystem->GetDebugServerLiaison();
			if (IsValid(DebugServerLiaison))
			{
				ServerFPSPlot->AddValue(DebugServerLiaison->GetServerFrameRate());
			}
		}
	}
}

void UTBDebugWindow_Stat_Framerate::DrawWindowContents()
{
	if (!IsValid(FPSGraph))
	{
		return;
	}

	FPSGraph->Draw();
}