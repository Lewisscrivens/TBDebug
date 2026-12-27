// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Performance.h"

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "TBDebugStats.h"

UTBDebugWindow_Performance::UTBDebugWindow_Performance()
{
	WindowSettings.WindowTitle = "Performance";
	WindowSettings.MenuTitle = "Performance";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Frame timings and hitches, recorded over time";
	WindowSettings.WindowSize = FVector2D(750.0, 650.0);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_Performance::OnWindowCreated()
{
	Super::OnWindowCreated();

	const TPair<FName, const char*> GraphLines[] =
	{
		{ TBDebugStats::Performance_FrameTime, "Frame" },
		{ TBDebugStats::Performance_GameThreadTime, "Game" },
		{ TBDebugStats::Performance_RenderThreadTime, "Render" },
		{ TBDebugStats::Performance_RHIThreadTime, "RHI" },
		{ TBDebugStats::Performance_GPUTime, "GPU" },
		{ TBDebugStats::Performance_FrameBudget, "Budget" },
		{ TBDebugStats::Performance_Hitch, "Hitch" }
	};

	TimingsGraph.bExternalSamples = true;
	TimingsGraph.Entries.Empty();
	for (const TPair<FName, const char*>& GraphLine : GraphLines)
	{
		FTBDebugGraphEntry& Entry = TimingsGraph.Entries.AddDefaulted_GetRef();
		Entry.SourceName = GraphLine.Key;
		Entry.DisplayName = GraphLine.Value;
		Entry.Unit = "ms";
	}

	UTBDebugPerformanceManager* const PerformanceManager = FTBDebugLibrary::GetPerformanceManager();
	if (IsValid(PerformanceManager))
	{
		PerformanceManager->SetRecording(true);
	}
}

void UTBDebugWindow_Performance::OnWindowRemoved()
{
	// Keep recording if it's set to record without the window.
	UTBDebugPerformanceManager* const PerformanceManager = FTBDebugLibrary::GetPerformanceManager();
	if (IsValid(PerformanceManager) && !PerformanceManager->bRecordOnStart)
	{
		PerformanceManager->SetRecording(false);
	}

	Super::OnWindowRemoved();
}

void UTBDebugWindow_Performance::DrawWindowContents()
{
	UTBDebugPerformanceManager* const PerformanceManager = FTBDebugLibrary::GetPerformanceManager();
	if (!IsValid(PerformanceManager))
	{
		return;
	}

	DrawMenuBar(PerformanceManager);

	if (!ImGui::BeginTabBar("##PerformanceTabBar"))
	{
		return;
	}

	const ImGuiTabItemFlags TimingsTabFlags = bShowTimingsTab ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
	bShowTimingsTab = false;
	if (ImGui::BeginTabItem("Timings", nullptr, TimingsTabFlags))
	{
		DrawTimingsTab(PerformanceManager);
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem(ImGui::FormatTemp("Hitches (%d)###Hitches", PerformanceManager->GetHitches().Num())))
	{
		if (ImGui::BeginChild("##HitchesChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
		{
			DrawHitchesTab(PerformanceManager);
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	ImGui::EndTabBar();
}

void UTBDebugWindow_Performance::DrawMenuBar(UTBDebugPerformanceManager* InPerformanceManager)
{
	if (!ImGui::BeginMenuBar())
	{
		return;
	}

	const bool bRecording = InPerformanceManager->IsRecording();
	if (ImGui::MenuItem(bRecording ? ICON_FA_PAUSE "###Record" : ICON_FA_PLAY "###Record"))
	{
		InPerformanceManager->SetRecording(!bRecording);
	}
	ImGui::HoveredTooltip("%s", bRecording ? "Pause recording" : "Record");

	if (ImGui::BeginMenu("Options"))
	{
		if (ImGui::BeginTable("##PerformanceOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("History (s)");
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(100.0f);
			ImGui::DragFloat("##HistorySeconds", &InPerformanceManager->HistorySeconds, 5.0f, 10.0f, 36000.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::HoveredTooltip("How long recorded frames are kept for. Hold Ctrl and scroll on the graph to show more of them.");
			if (ImGui::IsItemDeactivatedAfterEdit())
			{
				InPerformanceManager->SaveConfig();
			}

			ImGui::EndTable();
		}

		ImGui::AlignTextToFramePadding();
		if (ImGui::MenuItem("Record On Start", nullptr, &InPerformanceManager->bRecordOnStart))
		{
			InPerformanceManager->SaveConfig();
		}
		ImGui::HoveredTooltip("Start recording with the game, and keep recording while this window is closed.");

		ImGui::AlignTextToFramePadding();
		if (ImGui::MenuItem("Export CSV"))
		{
			FString FilePath = "";
			if (InPerformanceManager->ExportCSV(FilePath))
			{
				FPlatformProcess::ExploreFolder(*FilePath);
			}
		}
		ImGui::HoveredTooltip("Write every recorded frame to a CSV file in Saved/TBDebug/Performance.");

		ImGui::AlignTextToFramePadding();
		if (ImGui::MenuItem("Reset"))
		{
			InPerformanceManager->Reset();
			GraphEndTime = 0.0;
		}
		ImGui::HoveredTooltip("Remove every recorded frame and hitch.");

		ImGui::EndMenu();
	}

	ImGui::EndMenuBar();
}

void UTBDebugWindow_Performance::DrawTimingsTab(UTBDebugPerformanceManager* InPerformanceManager)
{
	UpdateTimings(InPerformanceManager);
	DrawTimingsTable(InPerformanceManager);

	ImGui::Spacing();
	ImGui::TextAligned("Budget (ms)");
	ImGui::SameLine();
	ImGui::SetNextItemWidth(100.0f);
	ImGui::DragFloat("##FrameBudget", &InPerformanceManager->FrameBudget, 0.05f, 0.1f, 1000.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::HoveredTooltip("How long a frame is meant to take. Timings over it are red.");
	bool bSaveBudget = ImGui::IsItemDeactivatedAfterEdit();

	const int32 FrameRates[] = { 30, 60, 120 };
	for (const int32 FrameRate : FrameRates)
	{
		ImGui::SameLine();
		if (ImGui::Button(ImGui::FormatTemp("%d", FrameRate)))
		{
			InPerformanceManager->FrameBudget = 1000.0f / FrameRate;
			bSaveBudget = true;
		}
		ImGui::HoveredTooltip("Budget for %d FPS", FrameRate);
	}

	if (bSaveBudget)
	{
		InPerformanceManager->SaveConfig();
	}

	if (GraphEndTime > 0.0)
	{
		ImGui::SameLine();
		if (ImGui::Button("Show Latest"))
		{
			GraphEndTime = 0.0;
		}
		ImGui::HoveredTooltip("The graph is showing a hitch. Go back to following the newest frame.");
	}

	// Keep a minimum height, so that the tab scrolls when the window is too small.
	constexpr float MinGraphHeight = 150.0f;
	if (ImGui::BeginChild("##TimingsGraph", ImVec2(0.0f, FMath::Max(ImGui::GetContentRegionAvail().y, MinGraphHeight))))
	{
		FTBDebugWidgetLibrary::DrawGraph(TimingsGraph, true);
	}

	ImGui::EndChild();
}

void UTBDebugWindow_Performance::DrawTimingsTable(const UTBDebugPerformanceManager* InPerformanceManager) const
{
	if (!ImGui::BeginTable("##TimingsTable", 5, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg))
	{
		return;
	}

	ImGui::TableSetupColumn("Timing (ms)", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn("Current", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn("Average", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn("Min", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn("Max", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableHeadersRow();

	const UTBDebugGraphManager* const GraphManager = FTBDebugLibrary::GetGraphManager();
	for (const ETBDebugTiming Timing : TEnumRange<ETBDebugTiming>())
	{
		const int32 TimingIdx = static_cast<int32>(Timing);
		const FTBDebugGraphSource* const Source = IsValid(GraphManager) ? GraphManager->FindGraphSource(TimingsGraph.Entries[TimingIdx].SourceName) : nullptr;
		const FColor TimingColor = Source ? Source->Color.Get(FColor::White) : FColor::White;

		ImGui::TableNextRowFirstColumn();
		ImGui::TextColored(ImGui::ToImVec4(TimingColor), "%s", TCHAR_TO_UTF8(*TimingsGraph.Entries[TimingIdx].DisplayName));

		const double Values[] = { Stats[TimingIdx].Current, Stats[TimingIdx].Average, Stats[TimingIdx].Min, Stats[TimingIdx].Max };
		for (const double Value : Values)
		{
			ImGui::TableNextColumn();
			if (Value > InPerformanceManager->FrameBudget)
			{
				ImGui::TextColored(ImGui::ToImVec4(FColor(255, 90, 90)), "%.2f", Value);
			}
			else
			{
				ImGui::Text("%.2f", Value);
			}
		}
	}

	auto DrawRow = [] (const char* InLabel, const char* InFormat, const FTBDebugPerformanceStat& InStat)
	{
		ImGui::TableNextRowFirstColumn();
		ImGui::TextUnformatted(InLabel);

		const double Values[] = { InStat.Current, InStat.Average, InStat.Min, InStat.Max };
		for (const double Value : Values)
		{
			ImGui::TableNextColumn();
			ImGui::Text(InFormat, Value);
		}
	};

	// Convert a frame time to a frame rate.
	auto GetFrameRate = [] (double InFrameTime)
	{
		return InFrameTime > 0.0 ? 1000.0 / InFrameTime : 0.0;
	};

	const FTBDebugPerformanceStat& FrameStat = Stats[static_cast<int32>(ETBDebugTiming::Frame)];
	DrawRow("FPS", "%.1f",
	{
		.Current = GetFrameRate(FrameStat.Current),
		.Average = GetFrameRate(FrameStat.Average),
		.Min = GetFrameRate(FrameStat.Max),
		.Max = GetFrameRate(FrameStat.Min)
	});

	DrawRow("Draw Calls", "%.0f", Stats[FTBDebugFrameSample::NumTimings]);
	DrawRow("Primitives", "%.0f", Stats[FTBDebugFrameSample::NumTimings + 1]);

	ImGui::EndTable();
}

void UTBDebugWindow_Performance::UpdateTimings(const UTBDebugPerformanceManager* InPerformanceManager)
{
	TimingsGraph.MaxHistorySeconds = InPerformanceManager->HistorySeconds;
	TimingsGraph.HistorySeconds = FMath::Min(TimingsGraph.HistorySeconds, TimingsGraph.MaxHistorySeconds);

	const TDeque<FTBDebugFrameSample>& Samples = InPerformanceManager->GetSamples();
	if (Samples.IsEmpty())
	{
		UTBDebugGraphManager::ClearGraph(TimingsGraph);
		return;
	}

	// Samples are in order of time, so use a binary search to find the first one after a time.
	auto FindFirstAfter = [&Samples] (double InTime)
	{
		int32 First = 0;
		int32 Last = Samples.Num();
		while (First < Last)
		{
			const int32 Middle = (First + Last) / 2;
			if (Samples[Middle].Time < InTime)
			{
				First = Middle + 1;
			}
			else
			{
				Last = Middle;
			}
		}

		return First;
	};

	const double EndTime = GraphEndTime > 0.0 ? GraphEndTime : Samples.Last().Time;
	const double StartTime = EndTime - TimingsGraph.HistorySeconds;
	TimingsGraph.LastSampleTime = EndTime;

	// Include one more on each side, so that the lines reach the edges of the plot.
	const int32 StartIdx = FMath::Max(FindFirstAfter(StartTime) - 1, 0);
	const int32 EndIdx = FMath::Min(FindFirstAfter(EndTime) + 1, Samples.Num());
	const int32 NumShown = EndIdx - StartIdx;

	// There can be far more frames than pixels, so only draw the lowest and highest of each group of frames.
	constexpr int32 MaxGroups = 1000;
	const int32 GroupSize = FMath::Max(FMath::DivideAndRoundUp(NumShown, MaxGroups), 1);
	const int32 MaxPoints = FMath::DivideAndRoundUp(NumShown, GroupSize) * 2 + 1;

	FTBDebugPerformanceStat NewStats[NumStats] = {};
	for (int32 StatIdx = 0; StatIdx < NumStats; ++StatIdx)
	{
		auto GetValue = [StatIdx] (const FTBDebugFrameSample& InSample) -> double
		{
			if (StatIdx < FTBDebugFrameSample::NumTimings)
			{
				return InSample.Timings[StatIdx];
			}

			return StatIdx == FTBDebugFrameSample::NumTimings ? InSample.DrawCalls : InSample.Primitives;
		};

		const bool bPlotted = StatIdx < FTBDebugFrameSample::NumTimings;
		TTBImGuiRingBuffer<FVector2D> Points(bPlotted ? MaxPoints : 1);

		double Total = 0.0;
		double Min = GetValue(Samples[StartIdx]);
		double Max = Min;
		for (int32 GroupStart = StartIdx; GroupStart < EndIdx; GroupStart += GroupSize)
		{
			FVector2D Lowest(Samples[GroupStart].Time, GetValue(Samples[GroupStart]));
			FVector2D Highest = Lowest;
			for (int32 SampleIdx = GroupStart; SampleIdx < FMath::Min(GroupStart + GroupSize, EndIdx); ++SampleIdx)
			{
				const FTBDebugFrameSample& Sample = Samples[SampleIdx];
				const double Value = GetValue(Sample);
				Total += Value;
				if (Value < Lowest.Y)
				{
					Lowest = FVector2D(Sample.Time, Value);
				}

				if (Value > Highest.Y)
				{
					Highest = FVector2D(Sample.Time, Value);
				}
			}

			Min = FMath::Min(Min, Lowest.Y);
			Max = FMath::Max(Max, Highest.Y);
			if (bPlotted)
			{
				const bool bLowestFirst = Lowest.X < Highest.X;
				Points.AddElement(bLowestFirst ? Lowest : Highest);
				if (GroupSize > 1)
				{
					Points.AddElement(bLowestFirst ? Highest : Lowest);
				}
			}
		}

		NewStats[StatIdx].Current = GetValue(Samples[EndIdx - 1]);
		NewStats[StatIdx].Average = Total / NumShown;
		NewStats[StatIdx].Min = Min;
		NewStats[StatIdx].Max = Max;
		if (bPlotted)
		{
			TimingsGraph.Entries[StatIdx].Points = MoveTemp(Points);
		}
	}

	TTBImGuiRingBuffer<FVector2D> BudgetPoints(2);
	BudgetPoints.AddElement(FVector2D(StartTime, InPerformanceManager->FrameBudget));
	BudgetPoints.AddElement(FVector2D(EndTime, InPerformanceManager->FrameBudget));
	TimingsGraph.Entries[FTBDebugFrameSample::NumTimings].Points = MoveTemp(BudgetPoints);

	// Draw a vertical line at the time of each hitch.
	const TArray<FTBDebugFrameSample>& Hitches = InPerformanceManager->GetHitches();
	TTBImGuiRingBuffer<FVector2D> HitchPoints(FMath::Max(Hitches.Num(), 1));
	for (const FTBDebugFrameSample& Hitch : Hitches)
	{
		if (Hitch.Time >= StartTime && Hitch.Time <= EndTime)
		{
			HitchPoints.AddElement(FVector2D(Hitch.Time, Hitch.Time));
		}
	}

	TimingsGraph.Entries.Last().Points = MoveTemp(HitchPoints);

	constexpr double StatsInterval = 0.25;
	const double CurrentTime = FPlatformTime::Seconds() - GStartTime;
	if (CurrentTime - LastStatsTime >= StatsInterval)
	{
		LastStatsTime = CurrentTime;
		for (int32 StatIdx = 0; StatIdx < NumStats; ++StatIdx)
		{
			Stats[StatIdx] = NewStats[StatIdx];
		}
	}
}

void UTBDebugWindow_Performance::DrawHitchesTab(UTBDebugPerformanceManager* InPerformanceManager)
{
	if (ImGui::BeginMenuBar())
	{
		if (ImGui::MenuItem(ICON_FA_TRASH_CAN "###ClearHitches"))
		{
			InPerformanceManager->ClearHitches();
		}
		ImGui::HoveredTooltip("Clear all hitches");

		ImGui::TextUnformatted("Threshold (ms)");
		ImGui::SetNextItemWidth(80.0f);
		ImGui::InputFloat("##HitchThreshold", &InPerformanceManager->HitchThreshold, 0.0f, 0.0f, "%.0f");
		ImGui::HoveredTooltip("Frames that take this long or longer are listed.");
		if (ImGui::IsItemDeactivatedAfterEdit())
		{
			InPerformanceManager->HitchThreshold = FMath::Max(InPerformanceManager->HitchThreshold, 1.0f);
			InPerformanceManager->SaveConfig();
		}

		ImGui::EndMenuBar();
	}

	if (!ImGui::BeginTable("##HitchesTable", 7, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("Time (s)", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn("Frame", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn("Frame (ms)", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide);
	ImGui::TableSetupColumn("Game (ms)", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn("Render (ms)", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn("RHI (ms)", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultHide);
	ImGui::TableSetupColumn("GPU (ms)", ImGuiTableColumnFlags_WidthStretch);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	const TArray<FTBDebugFrameSample>& Hitches = InPerformanceManager->GetHitches();

	ImGuiListClipper Clipper;
	Clipper.Begin(Hitches.Num());
	while (Clipper.Step())
	{
		for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
		{
			// Show the newest hitches at the top.
			const FTBDebugFrameSample& Hitch = Hitches[Hitches.Num() - 1 - RowIdx];

			IMGUI_ID_SCOPE(static_cast<int32>(Hitch.FrameNumber));

			ImGui::TableNextRowFirstColumn();
			ImGui::TableRowHighlightOnHovered();
			ImGui::Text("%.3f", Hitch.Time);

			if (ImGui::TableNextColumn())
			{
				ImGui::Text("%llu", Hitch.FrameNumber);
			}

			for (const float Timing : Hitch.Timings)
			{
				if (ImGui::TableNextColumn())
				{
					ImGui::Text("%.2f", Timing);
				}
			}

			if (ImGui::TableRowBeginPopupContextItem("##HitchMenu"))
			{
				if (ImGui::MenuItem("Show On Graph"))
				{
					// Put the hitch in the middle of the graph.
					GraphEndTime = Hitch.Time + TimingsGraph.HistorySeconds * 0.5;
					bShowTimingsTab = true;
				}

				ImGui::EndPopup();
			}
		}
	}

	ImGui::EndTable();
}
