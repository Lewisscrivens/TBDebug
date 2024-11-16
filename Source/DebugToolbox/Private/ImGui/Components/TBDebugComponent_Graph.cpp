// Copyright Lewis Scrivens. All Rights Reserved.

#include "ImGui/Components/TBDebugComponent_Graph.h"

#include <imgui.h>

#include "Icons/IconsFontAwesome6.h"
#include "ImGui/Library/TBDebugImGuiLibrary.h"

// #TODO Add CSV output/input options for graphs

ImPlotPoint PlotPointGetter(int PlotPointIndex, void* Data)
{
	const TRingBuffer<FVector2D>* Buffer = static_cast<TRingBuffer<FVector2D>*>(Data);
	if (!Buffer || !Buffer->IsValidIndex(PlotPointIndex))
	{
		return ImPlotPoint();
	}

	const FVector2D& Point = Buffer->GetAtIndexNoCheck(PlotPointIndex);
	return ImPlotPoint(Point.X, Point.Y);
}

ImPlotPoint PlotPointShadedGetter(int PlotPointIndex, void* Data)
{
	return ImPlotPoint(PlotPointGetter(PlotPointIndex, Data).x, 0.0f);
}

float FTBPlotAxisSettings::GetMin() const
{
	return AxisMin + AxisOffset;
}

float FTBPlotAxisSettings::GetMax() const
{
	return AxisMax + AxisOffset;
}

ImPlotCond FTBPlotAxisSettings::ShouldUpdateAxisBounds()
{
	if (bUpdateNextFrame)
	{
		bUpdateNextFrame = false;
		return ImPlotCond_Always;
	}

	return AxisCondition;
}

void FTBDebugPlot_Text::Draw()
{
	if (TextColor.IsSet())
	{
		ImPlot::PushStyleColor(ImPlotCol_InlayText, ImGui::ConvertToImU32(TextColor.GetValue()));
	}
	
	ImPlot::PlotText(TCHAR_TO_ANSI(*Text), TextLocation.X, TextLocation.Y, ImVec2(),
		bVerticalText ? ImPlotTextFlags_Vertical : ImPlotTextFlags_None);
	
	if (TextColor.IsSet())
	{
		ImPlot::PopStyleColor();
	}
}

FTBDebugPlotBase::FTBDebugPlotBase(const FString& InPlotName, const TOptional<FColor>& InPlotColor,
                                   const TOptional<int32>& InFixedSize)
	: PlotName(InPlotName)
	, PlotColor(InPlotColor)
	, FixedSize(InFixedSize)
{
	if (FixedSize.IsSet())
	{
		PlotEntries.Reserve(FixedSize.GetValue());
	}
}

void FTBDebugPlotBase::DrawAverageValue()
{
	float SumY = 0.0f;
	int32 Count = 0;
	const int32 StartIndex = PlotEntries.Num() > 10 ? PlotEntries.Num() - 10 : PlotEntries.Num();
	if (StartIndex != 0)
	{
		for (int32 i = PlotEntries.Num() - 1; i >= StartIndex; --i)
		{
			const FVector2D& PlotPoint = PlotEntries[i];
			SumY += PlotPoint.Y;
			++Count;
		}
	}
	
	ImGui::Text(TCHAR_TO_ANSI(*PlotName));
	ImGui::TableNextColumn();

	const float AverageY = Count > 0 ? SumY / Count : 0.0f;
	ImGui::Text(TCHAR_TO_ANSI(*FString::SanitizeFloat(AverageY)));
}

void FTBDebugPlotBase::DrawLatestValue()
{
	ImGui::Text(TCHAR_TO_ANSI(*PlotName));
	ImGui::TableNextColumn();

	const int32 LatestIndex = PlotEntries.Num() - 1;
	const float LatestY = PlotEntries.IsValidIndex(LatestIndex) ? PlotEntries.GetAtIndexNoCheck(LatestIndex).Y : 0.0f;
	ImGui::Text(TCHAR_TO_ANSI(*FString::SanitizeFloat(LatestY)));
}

FString FTBDebugPlotBase::GetPlotName() const
{
	return PlotName;
}

void FTBDebugPlotBase::AddPoint(const FVector2D& Position)
{
	if (bPaused)
	{
		return;
	}
	
	if (FixedSize.IsSet())
	{
		if (PlotEntries.Num() > FixedSize.GetValue() + 1)
		{
			PlotEntries.PopFront();
		}
	}
	
	PlotEntries.Emplace(Position);
}

void FTBDebugPlot_Line::DrawPlot()
{
	const ImVec4 Color = PlotColor.IsSet() ? ImGui::ConvertToImVec4(PlotColor.GetValue()) : IMPLOT_AUTO_COL;
	const float Alpha = PlotColor.IsSet() ? PlotColor.GetValue().A / 255 : 1.0f;
	
	if (!bIsShaded)
	{
		ImPlot::SetNextLineStyle(Color, Alpha);
		ImPlot::PlotLineG(TCHAR_TO_ANSI(*PlotName), PlotPointGetter, &PlotEntries, PlotEntries.Num());
		return;
	}

	ImPlot::SetNextFillStyle(Color, Alpha);
	ImPlot::PlotShadedG(TCHAR_TO_ANSI(*PlotName), PlotPointGetter, &PlotEntries, PlotPointShadedGetter,
			&PlotEntries, PlotEntries.Num());
}

void FTBDebugPlot_Line::Reset()
{
	const int32 Capacity = FixedSize.IsSet() ? FixedSize.GetValue() : 0;
	PlotEntries.Empty(Capacity);
}

void FTBDebugPlot_Timeline::AddValue(float Value)
{
	AddPoint(FVector2D(UTBDebugImGuiLibrary::GetWorldTimeSeconds(), Value));
}

void FTBDebugPlot_Scatter::DrawPlot()
{
	const ImVec4 Color = PlotColor.IsSet() ? ImGui::ConvertToImVec4(PlotColor.GetValue()) : IMPLOT_AUTO_COL;
	const ImVec4 Outline = PointOutline.IsSet() ? ImGui::ConvertToImVec4(PointOutline.GetValue()) : IMPLOT_AUTO_COL;
	ImPlot::SetNextMarkerStyle(PointMarker, PointSize, Color, IMPLOT_AUTO, Outline);
	ImPlot::PlotScatterG(TCHAR_TO_ANSI(*PlotName), PlotPointGetter, &PlotEntries, PlotEntries.Num());
}

void UTBDebugComponent_Graph::Tick()
{
	if (bPaused)
	{
		return;
	}
	
	switch (TimelineMode)
	{
		case ETBDebugTimelineMode::TimelineSeconds:
		{
			const float CurrentTimeSeconds = UTBDebugImGuiLibrary::GetWorldTimeSeconds();
			XAxisSettings.AxisOffset = CurrentTimeSeconds > XAxisSettings.AxisMax ? CurrentTimeSeconds - XAxisSettings.AxisMax : 0.0f;
		}
		break;
		case ETBDebugTimelineMode::TimelineFrame:
		{
			XAxisSettings.AxisOffset = GFrameNumber > XAxisSettings.AxisMax ? GFrameNumber - XAxisSettings.AxisMax : 0.0f;
		}
		break;
		default: break;
	}
}

void UTBDebugComponent_Graph::Draw()
{
	ImGui::PushID(GetUniqueID());
	ON_SCOPE_EXIT
	{
		ImGui::PopID();
	};

	if (ImGui::BeginChild("##PlotCanvas", GraphSize, bCanResize ? (ImGuiChildFlags_ResizeX | ImGuiChildFlags_ResizeY) : ImGuiChildFlags_None))
	{
		if (ImGui::Button(bPaused ? ICON_FA_PLAY: ICON_FA_PAUSE))
		{
			SetPaused(!bPaused);
		}
		
		ImGui::SameLine();
		if (ImGui::Button("Clear Plots"))
		{
			for (TPair<FString, FInstancedStruct>& PlotPair : PlotsMap)
			{
				if (!PlotPair.Value.IsValid())
				{
					continue;
				}
				
				FTBDebugPlotBase& PlotBase = PlotPair.Value.GetMutable<FTBDebugPlotBase>();
				PlotBase.Reset();
			}

			PlotTextList.Reset();
		}

		ImGui::SameLine();
		bool bClampViewX = XAxisSettings.AxisCondition == ImPlotCond_Always;
		ImGui::Text("Clamp View X");
		ImGui::SameLine();
		if (ImGui::Checkbox("##ClampX", &bClampViewX))
		{
			XAxisSettings.AxisCondition = bClampViewX ? ImPlotCond_Always : ImPlotCond_Once;
		}

		ImGui::SameLine();
		bool bClampViewY = YAxisSettings.AxisCondition == ImPlotCond_Always;
		ImGui::Text("Clamp View Y");
		ImGui::SameLine();
		if (ImGui::Checkbox("##ClampY", &bClampViewY))
		{
			YAxisSettings.AxisCondition = bClampViewY ? ImPlotCond_Always : ImPlotCond_Once;
		}

		// If the plots are empty, don't bother rendering average/latest values.
		if (!PlotsMap.IsEmpty())
		{
			if (ShouldDrawAverageValues() && ImGui::TreeNode("Average Values"))
			{
				if (ImGui::BeginTable("##AverageValuesTable", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable))
				{
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);
				
					for (TPair<FString, FInstancedStruct>& PlotPair : PlotsMap)
					{
						if (!PlotPair.Value.IsValid())
						{
							continue;
						}

						ImGui::TableNextRow();
						ImGui::TableNextColumn();

						FTBDebugPlotBase& PlotBase = PlotPair.Value.GetMutable<FTBDebugPlotBase>();
						PlotBase.DrawAverageValue();
					}
				
					ImGui::EndTable();
				}

				ImGui::TreePop();
			}

			if (ShouldDrawLatestValues() && ImGui::TreeNode("Latest Values"))
			{
				if (ImGui::BeginTable("##LatestValuesTable", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable))
				{
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

					for (TPair<FString, FInstancedStruct>& PlotPair : PlotsMap)
					{
						if (!PlotPair.Value.IsValid())
						{
							continue;
						}

						ImGui::TableNextRow();
						ImGui::TableNextColumn();

						FTBDebugPlotBase& PlotBase = PlotPair.Value.GetMutable<FTBDebugPlotBase>();
						PlotBase.DrawLatestValue();
					}
				
					ImGui::EndTable();
				}
			
				ImGui::TreePop();
			}
		}
		
		if (ImPlot::BeginPlot("##Plot", ImVec2(-1, -1), PlotFlags))
		{
			const char* xLabel = XAxisSettings.AxisName.IsEmpty() ? nullptr : TCHAR_TO_ANSI(*XAxisSettings.AxisName);
			const char* yLabel = YAxisSettings.AxisName.IsEmpty() ? nullptr : TCHAR_TO_ANSI(*YAxisSettings.AxisName);
			ImPlot::SetupAxes(xLabel, yLabel, XAxisSettings.AxisFlags, YAxisSettings.AxisFlags);
			
			ImPlot::SetupAxisLimits(ImAxis_X1, XAxisSettings.GetMin(), XAxisSettings.GetMax(), XAxisSettings.ShouldUpdateAxisBounds());
			ImPlot::SetupAxisLimits(ImAxis_Y1, YAxisSettings.GetMin(), YAxisSettings.GetMax(), YAxisSettings.ShouldUpdateAxisBounds());
			
			for (TPair<FString, FInstancedStruct>& PlotPair : PlotsMap)
			{
				if (!PlotPair.Value.IsValid())
				{
					continue;
				}
				
				FTBDebugPlotBase& PlotBase = PlotPair.Value.GetMutable<FTBDebugPlotBase>();
				PlotBase.DrawPlot();
			}

			for (FTBDebugPlot_Text& PlotText : PlotTextList)
			{
				PlotText.Draw();
			}
			
			ImPlot::EndPlot();
		}
	}

	ImGui::EndChild();
}

ImPlotFlags& UTBDebugComponent_Graph::GetPlotFlags()
{
	return PlotFlags;
}

FTBPlotAxisSettings& UTBDebugComponent_Graph::GetAxisSettings(const ETBDebugPlotAxis Axis)
{
	if (Axis == ETBDebugPlotAxis::X)
	{
		return XAxisSettings;
	}

	return YAxisSettings;
}

void UTBDebugComponent_Graph::SetTimelineMode(const ETBDebugTimelineMode InTimelineMode)
{
	TimelineMode = InTimelineMode;
	SetTickEnabled(TimelineMode != ETBDebugTimelineMode::None);
}

void UTBDebugComponent_Graph::SetPaused(bool bShouldPause)
{
	if (bPaused == bShouldPause)
	{
		return;
	}
	
	bPaused = bShouldPause;
	for (TPair<FString, FInstancedStruct>& PlotPair : PlotsMap)
	{
		if (!PlotPair.Value.IsValid())
		{
			continue;
		}

		FTBDebugPlotBase& PlotBase = PlotPair.Value.GetMutable<FTBDebugPlotBase>();
		PlotBase.bPaused = bPaused;
	}
}

void UTBDebugComponent_Graph::SetDrawAverageValues(bool bEnabled)
{
	bDrawAverageValues = bEnabled;
}

void UTBDebugComponent_Graph::SetDrawLatestValues(bool bEnabled)
{
	bDrawLatestValues = bEnabled;
}

void UTBDebugComponent_Graph::UpdateAxisBoundsNextFrame(const ETBDebugPlotAxis Axis)
{
	Axis == ETBDebugPlotAxis::X ? XAxisSettings.bUpdateNextFrame = true : YAxisSettings.bUpdateNextFrame = true;
}

void UTBDebugComponent_Graph::AddText(const FTBDebugPlot_Text& PlotText)
{
	PlotTextList.Add(PlotText);
}

void UTBDebugComponent_Graph::SetGraphSize(const FVector2D& InGraphSize)
{
	GraphSize = InGraphSize;
}

void UTBDebugComponent_Graph::SetCanResize(bool bCanResizeInWindow)
{
	bCanResize = bCanResizeInWindow;
}

FVector2D UTBDebugComponent_Graph::GetGraphSize() const
{
	return GraphSize;
}

bool UTBDebugComponent_Graph::ShouldDrawAverageValues() const
{
	if (!bDrawAverageValues || PlotsMap.IsEmpty())
	{
		return false;
	}
	
	for (const TPair<FString, FInstancedStruct>& PlotPair : PlotsMap)
	{
		if (!PlotPair.Value.IsValid())
		{
			continue;
		}
			
		const FTBDebugPlotBase& PlotBase = PlotPair.Value.Get<FTBDebugPlotBase>();
		if (PlotBase.CanDrawAverageValue())
		{
			return true;
		}
	}

	return false;
}

bool UTBDebugComponent_Graph::ShouldDrawLatestValues() const
{
	if (!bDrawLatestValues || PlotsMap.IsEmpty())
	{
		return false;
	}
	
	for (const TPair<FString, FInstancedStruct>& PlotPair : PlotsMap)
	{
		if (!PlotPair.Value.IsValid())
		{
			continue;
		}
			
		const FTBDebugPlotBase& PlotBase = PlotPair.Value.Get<FTBDebugPlotBase>();
		if (PlotBase.CanDrawLatestValue())
		{
			return true;
		}
	}

	return false;
}