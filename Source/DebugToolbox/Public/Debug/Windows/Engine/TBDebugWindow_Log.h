// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Widgets/TBDebugSearchBar.h"

#include "TBDebugWindow_Log.generated.h"

class FTBDebugWindowLogOutput;

struct FTBLogEntry
{
	FTBLogEntry(const FString& LogMsg)
		: Msg(LogMsg)
	{}
	
	FString Msg = "";
	FString MsgId = "";
	TOptional<FColor> Color = {};
};

/// @brief Debug Window that captures all logs.
/// Basically the output log from the editor made available via ImGui.
UCLASS()
class DEBUGTOOLBOX_API UTBDebugWindow_Log : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Log();
	
	/// Begin UTBDebugWindow Override
	virtual void DrawMenuBar() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Will add a log message to the LogBuffer and along with a log entry, so we
	/// can later draw each message from the buffer individually.
	static void AddLogMessage(const TCHAR* Msg, const ELogVerbosity::Type Verbosity, const FName& Category);

	/// @brief Will clear the LogBuffer and LogEntries.
	static void ClearLog(); 

protected:
	
	static TArray<FTBLogEntry> LogEntries;
	static FTBDebugWindowLogOutput LogOutput;
	FTBDebugSearchBar SearchFilter;
	
private:
	
	float LastCheckedMaxScrollY = TNumericLimits<float>::Max();
};