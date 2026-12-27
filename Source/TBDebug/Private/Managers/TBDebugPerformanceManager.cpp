// Copyright Lewis Scrivens. All Rights Reserved.

#include "Managers/TBDebugPerformanceManager.h"

#include <DynamicRHI.h>
#include <Misc/App.h>
#include <Misc/FileHelper.h>
#include <Misc/Paths.h>
#include <RenderTimer.h>
#include <RHIStats.h>

#include "Subsystems/TBDebugSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogTBDebugPerformance, Log, All);

void UTBDebugPerformanceManager::Initialize()
{
	LoadConfig();
	bRecording = bRecordOnStart;

	UTBDebugSubsystem* const DebugSubsystem = Cast<UTBDebugSubsystem>(GetOuter());
	if (IsValid(DebugSubsystem))
	{
		DebugSubsystem->OnTick().AddUObject(this, &ThisClass::Tick);
	}
}

void UTBDebugPerformanceManager::Tick(float DeltaSeconds)
{
	if (!bRecording)
	{
		return;
	}

	FTBDebugFrameSample Sample;
	Sample.Time = FPlatformTime::Seconds() - GStartTime;
	Sample.FrameNumber = GFrameCounter;
	Sample.Timings[static_cast<int32>(ETBDebugTiming::Frame)] = static_cast<float>((FApp::GetCurrentTime() - FApp::GetLastTime()) * 1000.0);
	Sample.Timings[static_cast<int32>(ETBDebugTiming::Game)] = FPlatformTime::ToMilliseconds(GGameThreadTime);
	Sample.Timings[static_cast<int32>(ETBDebugTiming::Render)] = FPlatformTime::ToMilliseconds(GRenderThreadTime);
	Sample.Timings[static_cast<int32>(ETBDebugTiming::RHI)] = FPlatformTime::ToMilliseconds(GRHIThreadTime);
	Sample.Timings[static_cast<int32>(ETBDebugTiming::GPU)] = FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
	Sample.DrawCalls = GNumDrawCallsRHI[0];
	Sample.Primitives = GNumPrimitivesDrawnRHI[0];

	// The thread and GPU times can be a few frames late, so use the highest values from the frames after the hitch.
	constexpr uint64 NumLateFrames = 3;
	for (int32 HitchIdx = Hitches.Num() - 1; HitchIdx >= 0 && Sample.FrameNumber - Hitches[HitchIdx].FrameNumber <= NumLateFrames; --HitchIdx)
	{
		for (int32 TimingIdx = static_cast<int32>(ETBDebugTiming::Game); TimingIdx < FTBDebugFrameSample::NumTimings; ++TimingIdx)
		{
			float& HitchTiming = Hitches[HitchIdx].Timings[TimingIdx];
			HitchTiming = FMath::Max(HitchTiming, Sample.Timings[TimingIdx]);
		}
	}

	Samples.EmplaceLast(Sample);
	if (Sample.GetTiming(ETBDebugTiming::Frame) >= HitchThreshold)
	{
		Hitches.Add(Sample);
	}

	const double OldestTime = Sample.Time - HistorySeconds;
	while (!Samples.IsEmpty() && Samples.First().Time < OldestTime)
	{
		Samples.PopFirst();
	}

	while (!Hitches.IsEmpty() && Hitches[0].Time < OldestTime)
	{
		Hitches.RemoveAt(0);
	}
}

void UTBDebugPerformanceManager::SetRecording(bool bRecord)
{
	bRecording = bRecord;
}

bool UTBDebugPerformanceManager::IsRecording() const
{
	return bRecording;
}

const TDeque<FTBDebugFrameSample>& UTBDebugPerformanceManager::GetSamples() const
{
	return Samples;
}

const TArray<FTBDebugFrameSample>& UTBDebugPerformanceManager::GetHitches() const
{
	return Hitches;
}

void UTBDebugPerformanceManager::ClearHitches()
{
	Hitches.Empty();
}

void UTBDebugPerformanceManager::Reset()
{
	Samples.Empty();
	Hitches.Empty();
}

bool UTBDebugPerformanceManager::ExportCSV(FString& OutFilePath) const
{
	if (Samples.IsEmpty())
	{
		UE_LOG(LogTBDebugPerformance, Warning, TEXT("Cannot export performance as nothing is recorded!"));
		return false;
	}

	// Rough length of a row, so that we can reserve enough memory for the whole file.
	constexpr int32 RowLength = 80;

	FString Csv;
	Csv.Reserve((Samples.Num() + 1) * RowLength);
	Csv += TEXT("Time (s),Frame,Frame (ms),Game (ms),Render (ms),RHI (ms),GPU (ms),Draw Calls,Primitives");
	Csv += LINE_TERMINATOR;
	for (const FTBDebugFrameSample& Sample : Samples)
	{
		Csv.Appendf(TEXT("%.4f,%llu"), Sample.Time, Sample.FrameNumber);
		for (const float Timing : Sample.Timings)
		{
			Csv.Appendf(TEXT(",%.3f"), Timing);
		}

		Csv.Appendf(TEXT(",%d,%d%s"), Sample.DrawCalls, Sample.Primitives, LINE_TERMINATOR);
	}

	const FString FileName = FString::Printf(TEXT("Performance_%s.csv"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	OutFilePath = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("TBDebug/Performance") / FileName);
	if (!FFileHelper::SaveStringToFile(Csv, *OutFilePath, FFileHelper::EEncodingOptions::ForceUTF8))
	{
		UE_LOG(LogTBDebugPerformance, Warning, TEXT("Failed to export performance to %s!"), *OutFilePath);
		return false;
	}

	UE_LOG(LogTBDebugPerformance, Display, TEXT("Exported performance to %s"), *OutFilePath);
	return true;
}
