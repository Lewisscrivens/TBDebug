// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Widgets/TBDebugWidget_SearchBar.h"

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

/// @brief Output log viewer via ImGui.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Log : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Log();
	
	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Will add a log message to the LogBuffer and along with a log entry, so we
	/// can later draw each message from the buffer individually via ImGui.
	/// @param InMsg Message to add to the log.
	/// @param InVerbosity Verbosity to log the message at.
	/// @param InCategory Logging category name for the message.
	static void AddLogMessage(const TCHAR* InMsg, const ELogVerbosity::Type InVerbosity, const FName& InCategory);

	/// @brief Will clear the LogBuffer and LogEntries.
	static void ClearLog(); 

protected:

	/// @brief Render log window options in menu bar.
	void DrawMenuBar();
	
	static TArray<FTBLogEntry> LogBuffer;
	static FTBDebugWindowLogOutput LogOutput;
	FTBDebugWidget_SearchBar SearchFilter;
	
private:
	
	float LastCheckedMaxScrollY = TNumericLimits<float>::Max();
};