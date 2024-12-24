// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Stats/TBDebugWindow_Stat_NetGraph.h"

#include <GameFramework/PlayerState.h>

#include <implot.h>

#include "Debug/Components/TBDebugComponent_Graph.h"
#include "Debug/Library/TBDebugImGuiLibrary.h"

// #TODO Fix issues with net graph values not showing correctly on the graph.

UTBDebugWindow_Stat_NetGraph::UTBDebugWindow_Stat_NetGraph()
{
	WindowSettings.WindowTitle = "Net Graph";
	WindowSettings.MenuTitle = "Net Graph";
	WindowSettings.MenuCategory = "Engine.Stats";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.MenuTooltip = "Graph showing detailed network traffic data";
}

void UTBDebugWindow_Stat_NetGraph::OnWindowCreated()
{
	NetGraph = NewObject<UTBDebugComponent_Graph>();
	if (IsValid(NetGraph))
	{
		FTBPlotAxisSettings& XAxisSettings = NetGraph->GetAxisSettings(ETBDebugPlotAxis::X);
		XAxisSettings.AxisMax = 10.0f;
		XAxisSettings.AxisCondition = ImPlotCond_Always;
		XAxisSettings.AxisFlags |= ImPlotAxisFlags_NoLabel;
		
		FTBPlotAxisSettings& YAxisSettings = NetGraph->GetAxisSettings(ETBDebugPlotAxis::Y);
		YAxisSettings.AxisName = "Frames (s)";
		YAxisSettings.AxisMax = 200.0f;
		YAxisSettings.AxisFlags = ImPlotAxisFlags_NoLabel;
		
		NetGraph->SetTimelineMode(ETBDebugTimelineMode::TimelineSeconds);
		NetGraph->SetDrawAverageValues(true);
		
		NetGraph->AddPlot(FTBDebugPlot_Timeline("Packets In (s)"));
		NetGraph->AddPlot(FTBDebugPlot_Timeline("Packets Out (s)"));
		NetGraph->AddPlot(FTBDebugPlot_Timeline("Packet Loss In (s)"));
		NetGraph->AddPlot(FTBDebugPlot_Timeline("Packet Loss Out (s)"));
		NetGraph->AddPlot(FTBDebugPlot_Timeline("Kbs In (s)"));
		NetGraph->AddPlot(FTBDebugPlot_Timeline("Kbs Out (s)"));
		NetGraph->AddPlot(FTBDebugPlot_Timeline("Ping (ms)"));
		
		RegisterDebugComponent(NetGraph);
	}
}

void UTBDebugWindow_Stat_NetGraph::TickWindow()
{
	Super::TickWindow();

	if (!IsValid(NetGraph))
	{
		return;
	}

	APlayerController* const PlayerController = UTBDebugImGuiLibrary::GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return;
	}

	const UNetConnection* const NetConnection = PlayerController->GetNetConnection();
	if (!IsValid(NetConnection))
	{
		return;
	}
	
	if (FTBDebugPlot_Timeline* const PacketInPlot = NetGraph->GetPlot<FTBDebugPlot_Timeline>("Packets In (s)"))
	{
		PacketInPlot->AddValue(NetConnection->InPackets);
	}

	if (FTBDebugPlot_Timeline* const PacketInPlot = NetGraph->GetPlot<FTBDebugPlot_Timeline>("Packets Out (s)"))
	{
		PacketInPlot->AddValue(NetConnection->OutPackets);
	}

	if (FTBDebugPlot_Timeline* const PacketInPlot = NetGraph->GetPlot<FTBDebugPlot_Timeline>("Packet Loss In (s)"))
	{
		PacketInPlot->AddValue(NetConnection->InPacketsLost);
	}

	if (FTBDebugPlot_Timeline* const PacketInPlot = NetGraph->GetPlot<FTBDebugPlot_Timeline>("Packet Loss Out (s)"))
	{
		PacketInPlot->AddValue(NetConnection->OutPacketsLost);
	}

	if (FTBDebugPlot_Timeline* const PacketInPlot = NetGraph->GetPlot<FTBDebugPlot_Timeline>("Kbs In (s)"))
	{
		PacketInPlot->AddValue(static_cast<float>(NetConnection->InBytes) / 1024.0f);
	}

	if (FTBDebugPlot_Timeline* const PacketInPlot = NetGraph->GetPlot<FTBDebugPlot_Timeline>("Kbs Out (s)"))
	{
		PacketInPlot->AddValue(static_cast<float>(NetConnection->OutBytes) / 1024.0f);
	}

	const APlayerState* const PlayerState = PlayerController->GetPlayerState<APlayerState>();
	if (IsValid(PlayerState))
	{
		if (FTBDebugPlot_Timeline* const PacketInPlot = NetGraph->GetPlot<FTBDebugPlot_Timeline>("Ping (ms))"))
		{
			PacketInPlot->AddValue(PlayerState->GetPingInMilliseconds());
		}
	}
}

void UTBDebugWindow_Stat_NetGraph::DrawWindowContents()
{
	if (!IsValid(NetGraph))
	{
		return;
	}
	
	NetGraph->Draw();
}

bool UTBDebugWindow_Stat_NetGraph::IsWindowEnabled() const
{
	return !UTBDebugImGuiLibrary::IsStandalone();
}