// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_Log.h"

#include <Logging/LogVerbosity.h>

#include <imgui.h>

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

TArray<FTBLogEntry> UTBDebugWindow_Log::LogEntries;
FTBDebugWindowLogOutput UTBDebugWindow_Log::LogOutput;

UTBDebugWindow_Log::UTBDebugWindow_Log()
{
	WindowSettings.WindowTitle = "Log";
	WindowSettings.MenuTitle = "Log";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.bEnableMenuBar = true;
	WindowSettings.MenuTooltip = "Engine output log";
}

void UTBDebugWindow_Log::DrawWindowContents()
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
		
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		SearchFilter.Draw();

		ImGui::EndMenuBar();
	}
	
	TArray<FTBLogEntry> FilteredLogEntries;
	if (!SearchFilter.IsSearchActive())
	{
		FilteredLogEntries.Append(LogEntries);
	}
	else
	{
		for (const FTBLogEntry& LogEntry : LogEntries)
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

			ImGui::PushID(TCHAR_TO_ANSI(*LogEntry.MsgId));
			ImGui::TextSelectable(TCHAR_TO_ANSI(*LogEntry.Msg));
			ImGui::PopID();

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

void UTBDebugWindow_Log::AddLogMessage(const TCHAR* Msg, const ELogVerbosity::Type Verbosity, const FName& Category)
{
	if (!Msg)
	{
		return;
	}

	FString LogMsg;
	const FString LogCategoryString = Category.ToString();
	LogMsg.Append("[" + LogCategoryString + "] ");
	LogMsg.Append(ToString(Verbosity));
	LogMsg.Append(": ");
	LogMsg.Append(Msg);
	
	FTBLogEntry NewLogEntry = FTBLogEntry(LogMsg);
	NewLogEntry.MsgId = FGuid::NewGuid().ToString();

	switch (Verbosity)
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
	
	LogEntries.Add(NewLogEntry);
}

void UTBDebugWindow_Log::ClearLog()
{
	LogEntries.Empty();
}