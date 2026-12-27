// Copyright Lewis Scrivens. All Rights Reserved.

#include "Utils/TBDebugUtils.h"

#include <Curves/CurveVector.h>
#include <Curves/RealCurve.h>

constexpr ImGuiTableFlags FTBDebugUtils::DebugTableFlags = ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
   ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_PadOuterX;

ImPlotPoint FTBDebugUtils::ImGuiRingBuffer_PlotPointGetter_Vector2D(int PlotPointIndex, void* Data)
{
	const TTBImGuiRingBuffer<FVector2D>* Buffer = static_cast<TTBImGuiRingBuffer<FVector2D>*>(Data);
	if (!Buffer)
	{
		return ImPlotPoint();
	}
	
	// Apply offset to plot index to support oldest to newest value when the buffer is full.
	const int32 OffsetIndex = (Buffer->GetWriteOffset() + PlotPointIndex) % Buffer->Num();
	if (!Buffer->IsValidIndex(OffsetIndex))
	{
		return ImPlotPoint();
	}
	
	const FVector2D& Point = Buffer->GetElement(OffsetIndex);
	return ImPlotPoint(Point.X, Point.Y);
}

ImPlotPoint FTBDebugUtils::ImGuiRingBuffer_PlotPointGetter_Shaded_Vector2D(int PlotPointIndex, void* Data)
{
	return ImPlotPoint(ImGuiRingBuffer_PlotPointGetter_Vector2D(PlotPointIndex, Data).x, 0.0f);
}

double FTBDebugUtils::ImGuiRingBuffer_GetAverage_Vector2D(const TTBImGuiRingBuffer<FVector2D>& Buffer, int32 FrameCount, bool bXAxis)
{
	const int32 Count = FMath::Min(FrameCount, Buffer.Num());
	if (Count <= 0)
	{
		return 0.0;
	}
			
	const int32 Stride = Buffer.Num();
	int32 Idx = (Buffer.GetWriteOffset() - 1 + Stride) % Stride;
			
	double Sum = 0.0;
	for (int32 i = 0; i < Count; ++i)
	{
		Sum += bXAxis ? Buffer.GetElement(Idx).X : Buffer.GetElement(Idx).Y;
		Idx = (Idx - 1 + Stride) % Stride;
	}
	    	
	return Sum / Count;
}

void FTBDebugUtils::PlotCurve(const FString& InLabel, const FRealCurve& InCurve, const TOptional<FColor>& InColor)
{
	if (InCurve.GetNumKeys() == 0)
	{
		return;
	}

	TArray<double> KeyTimes;
	TArray<double> KeyValues;
	for (TArray<FKeyHandle>::TConstIterator KeyIt = InCurve.GetKeyHandleIterator(); KeyIt; ++KeyIt)
	{
		const TPair<float, float> Key = InCurve.GetKeyTimeValuePair(*KeyIt);
		KeyTimes.Add(Key.Key);
		KeyValues.Add(Key.Value);
	}

	ImPlotSpec LineSpec;
	if (InColor.IsSet())
	{
		LineSpec.LineColor = ImGui::ToImVec4(InColor.GetValue());
	}

	auto PlotRange = [&InLabel, &InCurve, &LineSpec] (double InStartTime, double InEndTime, ImPlotItemFlags InFlags)
	{
		if (InStartTime >= InEndTime)
		{
			return;
		}

		constexpr int32 NumSamples = 512;

		TArray<double> Times;
		TArray<double> Values;
		Times.Reserve(NumSamples);
		Values.Reserve(NumSamples);
		for (int32 i = 0; i < NumSamples; ++i)
		{
			const double Time = FMath::Lerp(InStartTime, InEndTime, static_cast<double>(i) / (NumSamples - 1));
			Times.Add(Time);
			Values.Add(InCurve.Eval(Time));
		}

		ImPlotSpec RangeSpec = LineSpec;
		RangeSpec.Flags = InFlags;
		ImPlot::PlotLine(TCHAR_TO_UTF8(*InLabel), Times.GetData(), Values.GetData(), NumSamples, RangeSpec);
	};

	// Draw the curve to the edges of the plot, as it carries on past its first and last keys.
	// Leave those parts out of the fit, otherwise fitting the plot would never bring the keys back into view.
	float MinTime = 0.0f;
	float MaxTime = 0.0f;
	InCurve.GetTimeRange(MinTime, MaxTime);

	const ImPlotRange VisibleTimes = ImPlot::GetPlotLimits().X;
	PlotRange(MinTime, MaxTime, ImPlotItemFlags_None);
	PlotRange(VisibleTimes.Min, FMath::Min<double>(MinTime, VisibleTimes.Max), ImPlotItemFlags_NoFit);
	PlotRange(FMath::Max<double>(MaxTime, VisibleTimes.Min), VisibleTimes.Max, ImPlotItemFlags_NoFit);

	// Draw the keys as markers on top of the line.
	ImPlotSpec KeySpec = LineSpec;
	KeySpec.Marker = ImPlotMarker_Circle;
	KeySpec.Flags = ImPlotItemFlags_NoLegend;
	ImPlot::PlotScatter(TCHAR_TO_UTF8(*FString::Printf(TEXT("%s keys"), *InLabel)), KeyTimes.GetData(), KeyValues.GetData(), KeyTimes.Num(), KeySpec);
}

bool FTBDebugUtils::HasCurveKeys(const FRuntimeVectorCurve& InCurve)
{
	for (int32 i = 0; i < 3; ++i)
	{
		const FRichCurve* const Curve = InCurve.GetRichCurveConst(i);
		if (Curve && Curve->GetNumKeys() > 0)
		{
			return true;
		}
	}

	return false;
}
