// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <TBImGuiTypes.h>

THIRD_PARTY_INCLUDES_START
#include <implot.h>
THIRD_PARTY_INCLUDES_END

struct FRealCurve;
struct FRuntimeVectorCurve;

class TBDEBUG_API FTBDebugUtils
{
public:
	
#pragma region Table
	
	// Default table flags to use across most tables.
	static const ImGuiTableFlags DebugTableFlags;
	
#pragma endregion
	
#pragma region Plots
	
	/// Getter for ImPlot point data stored with a ring buffer contained FVector2D data.
	static ImPlotPoint ImGuiRingBuffer_PlotPointGetter_Vector2D(int PlotPointIndex, void* Data);
	
	/// Getter for ImPlot point data stored with a ring buffer contained FVector2D data for shaded lines. (Only returns the X-value)
	static ImPlotPoint ImGuiRingBuffer_PlotPointGetter_Shaded_Vector2D(int PlotPointIndex, void* Data);
	
	/// Return an average value of across a given number of frames. (Y-value)
	static double ImGuiRingBuffer_GetAverage_Vector2D(const TTBImGuiRingBuffer<FVector2D>& Buffer, int32 FrameCount, bool bXAxis = false);

	/// @brief Plot a curve as a line across the whole plot, with a marker for each key.
	/// @note Must be called between ImPlot::BeginPlot and ImPlot::EndPlot, once the plot has been set up.
	/// @param InLabel Name of the curve in the plot's legend.
	/// @param InCurve Curve to plot, nothing is drawn if it has no keys.
	/// @param InColor Color of the line and its markers, the plot picks one if unset.
	static void PlotCurve(const FString& InLabel, const FRealCurve& InCurve, const TOptional<FColor>& InColor = {});

	/// @brief Returns true if any axis of a vector curve has a key.
	static bool HasCurveKeys(const FRuntimeVectorCurve& InCurve);
	
#pragma endregion
};
