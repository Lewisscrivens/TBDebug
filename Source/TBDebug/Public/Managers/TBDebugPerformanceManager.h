// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Containers/Deque.h>
#include <Misc/EnumRange.h>
#include <UObject/Object.h>

#include "TBDebugPerformanceManager.generated.h"

/// @brief A part of the frame that is timed.
UENUM()
enum class ETBDebugTiming : uint8
{
	Frame, 		/// The whole frame.
	Game, 		/// Work on the game thread.
	Render, 	/// Work on the render thread.
	RHI, 		/// Work on the thread that talks to the graphics driver.
	GPU 		/// Work on the graphics card.
};

ENUM_RANGE_BY_FIRST_AND_LAST(ETBDebugTiming, ETBDebugTiming::Frame, ETBDebugTiming::GPU)

/// @brief The performance of a single frame.
struct FTBDebugFrameSample
{
	static constexpr int32 NumTimings = static_cast<int32>(ETBDebugTiming::GPU) + 1;

	float GetTiming(ETBDebugTiming InTiming) const
	{
		return Timings[static_cast<int32>(InTiming)];
	}

	/// Seconds since the engine started.
	double Time = 0.0;

	uint64 FrameNumber = 0;

	/// Milliseconds spent on each part of the frame.
	float Timings[NumTimings] = {};

	int32 DrawCalls = 0;
	int32 Primitives = 0;

	/// @note More metrics can be added here on a project by project basis, for now this is enough generically.
};

/// @brief Records the performance of every frame, and the ones that took too long.
UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugPerformanceManager : public UObject
{
	GENERATED_BODY()

	friend class UTBDebugSubsystem;

public:

	/// @brief Start or pause recording.
	void SetRecording(bool bRecord);

	/// @brief Returns true while frames are being recorded, false otherwise.
	bool IsRecording() const;

	/// @brief Get the recorded frames, oldest first.
	const TDeque<FTBDebugFrameSample>& GetSamples() const;

	/// @brief Get the recorded frames that took longer than the hitch threshold, oldest first.
	const TArray<FTBDebugFrameSample>& GetHitches() const;

	/// @brief Forget every hitch.
	void ClearHitches();

	/// @brief Forget every recorded frame and hitch.
	void Reset();

	/// @brief Write every recorded frame to a CSV file in Saved/TBDebug/Performance.
	/// @param OutFilePath Full path of the file that was written.
	/// @returns False if nothing is recorded or the file could not be written.
	bool ExportCSV(FString& OutFilePath) const;

	/// If true, recording starts with the game, without the performance window ever being opened.
	UPROPERTY(Config)
	bool bRecordOnStart = false;

	/// Seconds that recorded frames and hitches are kept for.
	UPROPERTY(Config)
	float HistorySeconds = 1800.0f;

	/// Milliseconds a frame is meant to take.
	UPROPERTY(Config)
	float FrameBudget = 1000.0f / 60.0f;

	/// Milliseconds a frame has to take to be a hitch.
	UPROPERTY(Config)
	float HitchThreshold = 50.0f;

private:

	/// @brief Read the config and start recording if it is set to.
	void Initialize();

	/// @brief Record the last frame.
	void Tick(float DeltaSeconds);

	TDeque<FTBDebugFrameSample> Samples;
	TArray<FTBDebugFrameSample> Hitches;

	bool bRecording = false;
};
