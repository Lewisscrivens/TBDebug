// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "TBDebugComponent_Base.h"

#include <Containers/RingBuffer.h>
#include <StructUtils/InstancedStruct.h>

#include <implot.h>

#include "TBDebugComponent_Graph.generated.h"

/// TODO: Needs a rework to simplify graph setup.
/// TODO: Add support for different looking graph types.
/// TODO: Add graph subsystem to register graphs so they can optionally persist and can update with the window closed.

UENUM()
enum class ETBDebugTimelineMode : uint8
{
	None,			  // The X-axis is not updated but can be done so manually.
	TimelineSeconds,  // The X-axis is assumed to be a world seconds timeline.
	TimelineFrame,    // The X-axis is assumed to be a frame count timeline.
};

UENUM()
enum class ETBDebugPlotAxis : uint8
{
	X,
	Y
};

USTRUCT()
struct FTBPlotAxisSettings
{
	GENERATED_BODY()

	/// Returns the min value to show for the axis, taking the AxisOffset into account.
	float GetMin() const;

	/// Returns the max value to show for the axis, taking the AxisOffset into account.
	float GetMax() const;

	/// Returns if we should update to the Min, Max and Offset values for this draw frame.
	/// @note If bUpdateNextFrame was true it will be reset to false.
	ImPlotCond ShouldUpdateAxisBounds();

	/// The axis name used to render ImGui elements like axis title etc.
	FString AxisName = "";

	/// Min value that should be shown for the axis.
	float AxisMin = 0.0f;

	/// Max value that should be shown for the axis.
	float AxisMax = 1.0f;

	/// How much to offset the Min and Max view of the axis.
	float AxisOffset = 0.0f;

	/// ImGui axis update condition.
	/// @note ImPlotCond_Once - This will only apply Min, Max and Offset once on initialisation.
	/// @note ImPlotCond_Always - This will apply Min, Max and Offset every ImGui draw frame.
	ImPlotCond AxisCondition = ImPlotCond_Once;
	
	/// ImGui axis flags.
	ImPlotAxisFlags AxisFlags = ImPlotAxisFlags_NoTickLabels;

	/// This will force an axis to update to its Min, Max and Offset values next draw frame.
	/// @note There is no point using this if AxisCondition == ImPlotCond_Always.
	bool bUpdateNextFrame = false;
};

USTRUCT()
struct FTBDebugPlot_Text
{
	GENERATED_BODY()

	FTBDebugPlot_Text() = default;
	FTBDebugPlot_Text(const FString& InText, const FVector2D& InLocation, const TOptional<FColor>& InColor = {}
		, bool bTextVertical = false)
		: Text(InText)
		, TextLocation(InLocation)
		, TextColor(InColor)
		, bVerticalText(bTextVertical)
	{}

	/// @brief Draw ImGui plot element for text.
	void Draw();
	
	FString Text;
	FVector2D TextLocation = FVector2D::ZeroVector;
	TOptional<FColor> TextColor = {};
	bool bVerticalText = false;
};

USTRUCT()
struct FTBDebugPlotBase
{
	GENERATED_BODY()

	friend class UTBDebugComponent_Graph;

	FTBDebugPlotBase() = default;
	FTBDebugPlotBase(const FString& InPlotName, const TOptional<FColor>& InPlotColor = {},
		const TOptional<int32>& InFixedSize = {});
	
	virtual ~FTBDebugPlotBase() = default;
	
	/// @brief Override this to draw a given plot type.
	virtual void DrawPlot() {}

	/// @brief Override this to draw a given value in the averages section of the main plot graph.
	virtual void DrawAverageValue();

	/// @brief Override this to draw a given value in the latest section of the main plot graph.
	virtual void DrawLatestValue();

	/// @brief Returns this plot's ability to draw in the average values section of the main plot graph.
	virtual bool CanDrawAverageValue() const { return false; }

	/// @brief Returns this plot's ability to draw in the latest values section of the main plot graph.
	virtual bool CanDrawLatestValue() const { return false; }

	/// @brief Override this to reset the given plot type.
	virtual void Reset() {}
	
	/// @brief Returns the name of this plot.
	FString GetPlotName() const;

	/// @brief Add a XY point to the plot.
	virtual void AddPoint(const FVector2D& Position);

	FString PlotName = "";
	TOptional<FColor> PlotColor = {};
	
protected:
	
	bool bPaused = false;
	TOptional<int32> FixedSize = {};
	TRingBuffer<FVector2D> PlotEntries;
};

USTRUCT()
struct FTBDebugPlot_Line : public FTBDebugPlotBase
{
	GENERATED_BODY()

	FTBDebugPlot_Line() = default;
	FTBDebugPlot_Line(const FString& InPlotName, bool bShaded = false, const TOptional<FColor>& InPlotColor = {},
		const TOptional<int32>& InFixedSize = {})
		: FTBDebugPlotBase(InPlotName, InPlotColor, InFixedSize)
		, bIsShaded(bShaded)
	{}

	/// Begin FTBDebugPlotBase Override
	virtual void DrawPlot() override;
	virtual void Reset() override;
	/// End FTBDebugPlotBase Override

	bool bIsShaded = false;
};

USTRUCT()
struct FTBDebugPlot_Timeline : public FTBDebugPlot_Line
{
	GENERATED_BODY()

	FTBDebugPlot_Timeline() = default;
	FTBDebugPlot_Timeline(const FString& InPlotName, bool bShaded = false, const TOptional<FColor>& InPlotColor = {},
		const TOptional<int32>& InFixedSize = {})
		: FTBDebugPlot_Line(InPlotName, bShaded, InPlotColor, InFixedSize)
	{}

	/// Begin FTBDebugPlotBase Override
	virtual bool CanDrawAverageValue() const override { return true; }
	virtual bool CanDrawLatestValue() const override { return true; }
	/// End FTBDebugPlotBase Override
	
	/// @brief Add a value (Y) to the plot for the current world seconds.
	void AddValue(float Value);

protected:

	/// Begin FTBDebugPlotBase Override
	/// @brief Overriden here to prevent usage of AddPoint over AddValue...
	virtual void AddPoint(const FVector2D& Position) override { Super::AddPoint(Position); }
	// End FTBDebugPlotBase Override
};

USTRUCT()
struct FTBDebugPlot_Scatter : public FTBDebugPlotBase
{
	GENERATED_BODY()

	FTBDebugPlot_Scatter() = default;
    FTBDebugPlot_Scatter(const FString& InPlotName, ImPlotMarker InPointMarker = ImPlotMarker_Cross, float InPointSize = IMPLOT_AUTO, const TOptional<FColor>& InPointColor = {}, const TOptional<FColor>& InPointOutline = {})
    	: FTBDebugPlotBase(InPlotName, InPointColor)
		, PointMarker(InPointMarker)
		, PointSize(InPointSize)
		, PointOutline(InPointOutline)
    {}

	/// Begin FTBDebugPlotBase Override
	virtual void DrawPlot() override;
	virtual bool CanDrawAverageValue() const override { return true; }
	/// End FTBDebugPlotBase Override
	
	ImPlotMarker PointMarker = ImPlotMarker_Cross;
	float PointSize = -1.0f;
	TOptional<FColor> PointOutline = {};
};

struct ImVec2;

UCLASS()
class TBDEBUG_API UTBDebugComponent_Graph : public UTBDebugComponent_Base
{
	GENERATED_BODY()
	
public:
	
	/// Begin UTBDebugComponent_Base Override
	virtual void Tick() override;
	virtual void Draw() override;
	/// End UTBDebugComponent_Base Override

	/// @brief Mutable getter for the current plot flags.
	/// @returns Reference to current plots flags.
	ImPlotFlags& GetPlotFlags();

	/// @brief Mutable getter for a given axes settings.
	/// @returns Reference to the given axes settings.
	FTBPlotAxisSettings& GetAxisSettings(const ETBDebugPlotAxis Axis);

	/// @brief Set's this plots mode.
	void SetTimelineMode(const ETBDebugTimelineMode InTimelineMode);

	/// @brief Pause and play this plot graph.
	/// @note While paused we still render ImGui but disable the plots abilities to register new values.
	void SetPaused(bool bShouldPause);

	/// @brief All registered plots will draw their averaged value as text.
	void SetDrawAverageValues(bool bEnabled);

	/// @brief All registered plots will draw their latest value as text.
	void SetDrawLatestValues(bool bEnabled);

	/// @brief Flag axis to update to it's Min, Max and Offset values next draw frame.
	/// @note There is no point using this if AxisCondition == ImPlotCond_Always.
	void UpdateAxisBoundsNextFrame(const ETBDebugPlotAxis Axis);

	/// @brief Add a new plot to the graph.
	template <typename T UE_REQUIRES(TIsDerivedFrom<T, FTBDebugPlotBase>::Value)>
	void AddPlot(const T& PlotData);

	/// @brief Add a new plot to the graph.
	template <typename T UE_REQUIRES(TIsDerivedFrom<T, FTBDebugPlotBase>::Value)>
	T* GetPlot(const FString& PlotName);
	
	/// @brief Add a tag/text to the graph.
	void AddText(const FTBDebugPlot_Text& PlotText);

	/// @brief Set the size of the graph widget.
	/// @note Size 0,0 will autoscale in the axes to the owning windows size.
	void SetGraphSize(const FVector2D& InGraphSize);

	/// @brief Get the current size of the graph widget.
	FVector2D GetGraphSize() const;
	
	/// @brief Allows the graph to be resized in the ImGui window.
	void SetCanResize(bool bCanResizeInWindow);

protected:

	bool ShouldDrawAverageValues() const;
	bool ShouldDrawLatestValues() const;
	
	/// List of active plots.
	UPROPERTY(Transient)
	TMap<FString, FInstancedStruct> PlotsMap;

	/// List of active plot text.
	UPROPERTY(Transient)
	TArray<FTBDebugPlot_Text> PlotTextList;
	
	ImPlotFlags PlotFlags = ImPlotFlags_None;
	ETBDebugTimelineMode TimelineMode = ETBDebugTimelineMode::None;

	// Replace booleans with a single flag based enum
	// Allow all parts of the graph to be turned off.
	// Provide default flag for setting up the graph with everything baring the average and latest values.
	// Provide default flag for just the graph itself.
	// Provide flag for bCanResize etc.
	
	bool bPaused = false;
	bool bDrawAverageValues = false;
	bool bDrawLatestValues = false;
	bool bCanResize = false;

	ImVec2 GraphSize = ImVec2(0, 0);
	
	FTBPlotAxisSettings XAxisSettings = FTBPlotAxisSettings("X Axis");
	FTBPlotAxisSettings YAxisSettings = FTBPlotAxisSettings("Y Axis");
};

template <typename T UE_REQUIRES_DEFINITION(TIsDerivedFrom<T, FTBDebugPlotBase>::Value)>
FORCEINLINE void UTBDebugComponent_Graph::AddPlot(const T& PlotData)
{
	const FInstancedStruct InstancedPlot = FInstancedStruct::Make<T>(PlotData);
	const FTBDebugPlotBase& PlotBase = InstancedPlot.Get<FTBDebugPlotBase>();
	if (!ensureMsgf(!PlotsMap.Contains(PlotBase.GetPlotName()), TEXT("Trying to register multiple plots by the same name!")))
	{
		return;
	}
		
	PlotsMap.Add(PlotBase.GetPlotName(), InstancedPlot);
}

template <typename T UE_REQUIRES_DEFINITION(TIsDerivedFrom<T, FTBDebugPlotBase>::Value)>
FORCEINLINE T* UTBDebugComponent_Graph::GetPlot(const FString& PlotName)
{
	if (!PlotsMap.Contains(PlotName))
	{
		return nullptr;
	}

	return PlotsMap.Find(PlotName)->GetMutablePtr<T>();
}