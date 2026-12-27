// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Managers/TBDebugGraphManager.h"
#include "Managers/TBDebugPerformanceManager.h"
#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Performance.generated.h"

/// @brief The values of one row in the performance window's table.
struct FTBDebugPerformanceStat
{
	double Current = 0.0;
	double Average = 0.0;
	double Min = 0.0;
	double Max = 0.0;
};

/// @brief Records how long frames take, and shows the timings and hitches that were recorded.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Performance : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Performance();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void OnWindowRemoved() override;
	/// End UTBDebugWindow Override

	/// @brief Draw the record button and the options.
	void DrawMenuBar(UTBDebugPerformanceManager* InPerformanceManager);

	/// @brief Draw the timings, the frame budget and their graph.
	void DrawTimingsTab(UTBDebugPerformanceManager* InPerformanceManager);

	/// @brief Draw the table of the current, average, lowest and highest timings.
	void DrawTimingsTable(const UTBDebugPerformanceManager* InPerformanceManager) const;

	/// @brief Draw the frames that took too long.
	void DrawHitchesTab(UTBDebugPerformanceManager* InPerformanceManager);

	/// @brief Fill the graph and the table from the recorded frames that are shown.
	void UpdateTimings(const UTBDebugPerformanceManager* InPerformanceManager);

private:

	/// Graph the recorded frames are drawn on, which is filled from the recording instead of being sampled.
	FTBDebugGraph TimingsGraph;

	/// The timings in the order of ETBDebugTiming, then draw calls and primitives.
	static constexpr int32 NumStats = FTBDebugFrameSample::NumTimings + 2;
	FTBDebugPerformanceStat Stats[NumStats] = {};

	/// Time the table was last updated, as values that change every frame cannot be read.
	double LastStatsTime = 0.0;

	/// Time at the right of the graph, zero to follow the newest frame.
	double GraphEndTime = 0.0;

	/// True until the timings tab has been brought to the front.
	bool bShowTimingsTab = false;
};
