// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_Log.h"

#include <Logging/LogVerbosity.h>

class FTBDebugWindowLogOutput : public FOutputDevice
{
public:
	
	FTBDebugWindowLogOutput()
	{
		if (GLog)
		{
			GLog->AddOutputDevice(this);
		}
	}
	
	virtual ~FTBDebugWindowLogOutput() override
	{
		if (GLog)
		{
			GLog->RemoveOutputDevice(this);
		}
	}
	
	virtual void Serialize(const TCHAR* LogMessage, ELogVerbosity::Type Verbosity, const FName& Category) override
	{
		UTBDebugWindow_Log::AddLogMessage(LogMessage, Verbosity, Category);
	}
};

TArray<FTBLogEntry> UTBDebugWindow_Log::LogBuffer;
FTBDebugWindowLogOutput UTBDebugWindow_Log::LogOutput;

UTBDebugWindow_Log::UTBDebugWindow_Log()
{
	WindowSettings.WindowTitle = "Log";
	WindowSettings.MenuTitle = "Log";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Engine output log";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
}

void UTBDebugWindow_Log::DrawMenuBar()
{
	if (ImGui::BeginMenuBar())
	{
		if (ImGui::MenuItem("Clear"))
		{
			ClearLog();
		}

		ImGui::SameLine();
		ImGui::Dummy(ImVec2(1.0f, 0.0f));
		ImGui::SameLine();
		
		ImGui::SetNextItemSpan();
		SearchFilter.Draw();

		ImGui::EndMenuBar();
	}
}

void UTBDebugWindow_Log::DrawWindowContents()
{
	DrawMenuBar();
	
	TArray<FTBLogEntry> FilteredLogEntries;
	if (!SearchFilter.IsSearchActive())
	{
		FilteredLogEntries.Append(LogBuffer);
	}
	else
	{
		for (const FTBLogEntry& LogEntry : LogBuffer)
		{
			if (LogEntry.Msg.IsEmpty() || !LogEntry.Msg.Contains(SearchFilter.ToString()))
			{
				continue;
			}

			FilteredLogEntries.Push(LogEntry);
		}
	}
	
	ImGui::BeginChild("##log", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysHorizontalScrollbar);
	
	ImGuiListClipper Clipper;
	Clipper.Begin(FilteredLogEntries.Num());
	while (Clipper.Step())
	{
		for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
		{
			const FTBLogEntry& LogEntry = FilteredLogEntries[i];
			
			const bool bHasColor = LogEntry.Color.IsSet();
			if (bHasColor)
			{
				ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ToImU32(LogEntry.Color.GetValue()));
			}

			{
				IMGUI_ID_SCOPE(TCHAR_TO_ANSI(*LogEntry.MsgId));
				ImGui::TextSelectable(TCHAR_TO_ANSI(*LogEntry.Msg));
			}
			
			if (bHasColor)
			{
				ImGui::PopStyleColor();
			}
		}
	}

	const float CurrentMaxScrollY = ImGui::GetScrollMaxY();
	const float CurrentScrollY = ImGui::GetScrollY();
	if (LastCheckedMaxScrollY == CurrentScrollY && CurrentMaxScrollY > CurrentScrollY)
	{
		ImGui::SetScrollY(CurrentMaxScrollY);
	}

	LastCheckedMaxScrollY = CurrentMaxScrollY;
	ImGui::EndChild();
}

void UTBDebugWindow_Log::AddLogMessage(const TCHAR* InMsg, const ELogVerbosity::Type InVerbosity, const FName& InCategory)
{
	if (!InMsg)
	{
		return;
	}

	FString LogMsg;
	const FString LogCategoryString = InCategory.ToString();
	LogMsg.Append("[" + LogCategoryString + "] ");
	LogMsg.Append(ToString(InVerbosity));
	LogMsg.Append(": ");
	LogMsg.Append(InMsg);
	
	FTBLogEntry NewLogEntry = FTBLogEntry(LogMsg);
	NewLogEntry.MsgId = FGuid::NewGuid().ToString();

	switch (InVerbosity)
	{
	case ELogVerbosity::Fatal:
	case ELogVerbosity::Error:
		NewLogEntry.Color = FColor::Red;
	break;
	case ELogVerbosity::Warning:
		NewLogEntry.Color = FColor::Yellow;
	break;
	default: break;
	}
	
	LogBuffer.Add(NewLogEntry);
}

void UTBDebugWindow_Log::ClearLog()
{
	LogBuffer.Empty();
}