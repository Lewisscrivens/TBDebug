// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "TBDebugTraceTypes.generated.h"

USTRUCT()
struct FTBTraceChannel
{
	GENERATED_BODY()
	
	FTBTraceChannel() {}
	FTBTraceChannel(FString InName)
		: Name(InName)
	{}
	FTBTraceChannel(FString InName, bool bEnabled)
		: Name(InName)
		, bIsEnabled(bEnabled)
	{}

	UPROPERTY(Config)
	FString Name;

	UPROPERTY(Config)
	FString FriendlyName;

	UPROPERTY(Config)
	FString Description;

	UPROPERTY(Config)
	bool bIsEnabled = false;

	bool operator==(const FTBTraceChannel& Other) const
	{
		return Name == Other.Name;
	}
};

/// @brief Trace options for the debug trace window.
USTRUCT()
struct FTBDebugTraceSettings
{
	GENERATED_BODY()

	FTBDebugTraceSettings()
	{
		// Default trace channels, the same as the default preset of the engine.
		TraceChannels =
		{
			FTBTraceChannel("BookmarkChannel", true),
			FTBTraceChannel("CpuChannel", true),
			FTBTraceChannel("GpuChannel", true),
			FTBTraceChannel("FrameChannel", true),
			FTBTraceChannel("LogChannel", true),
			FTBTraceChannel("RegionChannel", true),
			FTBTraceChannel("ScreenshotChannel", true)
		};
	}

#if UE_TRACE_ENABLED && WITH_TRACE_UTILITIES
	/// Initialize the trace settings for the editor.
	void Initialize();
	
	/// Draw the trace settings.
	/// Returns true if anything was modified.
	bool Draw();
#endif
	
	/// Should trace with stat named events?
	UPROPERTY(Config)
	bool bStatNamedEvents = false;

	/// Should enable net trace?
	UPROPERTY(Config, meta = (ClampMin = "0", ClampMax = "3"))
	int NetTraceVerbosity = 3;

	/// Trace output location option.
	UPROPERTY(Config)
	bool bFileOutput = true;
	
	/// List of active trace channels.
	UPROPERTY(Config)
	TArray<FTBTraceChannel> TraceChannels;
};
