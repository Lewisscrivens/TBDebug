// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Types/TBDebugTraceTypes.h"

#include <imgui.h>

#include "Debug/Widgets/TBDebugWidget_SearchBar.h"

DEFINE_LOG_CATEGORY_STATIC(LogTBDebugTrace, All, Log);

#if WITH_TRACE_UTILITIES && UE_TRACE_ENABLED
void FTBDebugTraceSettings::Initialize()
{
	TArray<FTBTraceChannel> OldChannelData = TraceChannels;
	TraceChannels.Empty();
	
	UE::Trace::EnumerateChannels([](const UE::Trace::FChannelInfo& Info, void* User)
	{
		if (Info.bIsReadOnly)
		{
			return true;
		}
		
		TArray<FTBTraceChannel>* Channels = (TArray<FTBTraceChannel>*) User;

		FTBTraceChannel NewChannelInfo;
		NewChannelInfo.Name = Info.Name;
		NewChannelInfo.FriendlyName = FString(Info.Name).Replace(TEXT("Channel"), TEXT(""));
		NewChannelInfo.Description = Info.Desc;
		NewChannelInfo.bIsEnabled = Info.bIsEnabled;
		Channels->Add(NewChannelInfo);
		return true;
	},
	&TraceChannels);

	for (FTBTraceChannel& TraceChannel : TraceChannels)
	{
		if (const FTBTraceChannel* const FoundChannel = OldChannelData.FindByKey(TraceChannel.Name))
		{
			TraceChannel.bIsEnabled = FoundChannel->bIsEnabled;
			UE::Trace::ToggleChannel(*TraceChannel.Name, TraceChannel.bIsEnabled);
		}
	}

	Algo::SortBy(TraceChannels, [](const FTBTraceChannel& Entry) { return Entry.Name; }, [](const FString& Rhs, const FString& Lhs)
	{
		return Rhs.Compare(Lhs) < 0;
	});

	GCycleStatsShouldEmitNamedEvents = bStatNamedEvents;

	check(GEngine);
	GEngine->Exec(nullptr, *FString::Printf(TEXT("NetTrace.SetTraceVerbosity %i"), NetTraceVerbosity));
}

bool FTBDebugTraceSettings::Draw()
{
	bool bModified = false;

	ImGui::SetNextWindowSize(ImVec2(160.0f, -1.0f));
	ImGui::SetNextWindowSizeConstraints(ImVec2(-1.0f, 50.0f), ImVec2(-1.0f, 600.0f));
	if (ImGui::BeginMenu("Channels"))
	{
		static FTBDebugWidget_SearchBar ChannelSearchBar;
		ImGui::SetNextItemSpan();
		ChannelSearchBar.Draw();
		
		for (FTBTraceChannel& Channel : TraceChannels)
		{
			if (ChannelSearchBar.IsSearchActive() && !Channel.FriendlyName.Contains(ChannelSearchBar.ToString()))
			{
				continue;
			}
			
			if (ImGui::CheckboxSelectable(TCHAR_TO_ANSI(*Channel.FriendlyName), Channel.bIsEnabled, ImGuiSelectableFlags_NoAutoClosePopups))
			{
				UE::Trace::ToggleChannel(*Channel.Name, Channel.bIsEnabled);
				bModified = true;
			}

			if (!Channel.Description.IsEmpty())
			{
				ImGui::HoveredTooltip(TCHAR_TO_ANSI(*Channel.Description));
			}
		}
		
		ImGui::EndMenu();
	}
	
	if (ImGui::BeginTable("##TraceSettingsTable", 2, ImGuiTableFlags_SizingFixedSame))
	{
		ImGui::TableSetupColumn("");
		ImGui::TableSetupColumn("");
			
		ImGui::TableNextRowFirstColumn();
		
		ImGui::TextAligned("Stat Named Events");
		ImGui::HoveredTooltip("Should stat named events be\nenabled in traces?");

		ImGui::TableNextColumn();
		if (ImGui::Checkbox("##StatNamedEventsCheckbox", &bStatNamedEvents))
		{
			GCycleStatsShouldEmitNamedEvents = bStatNamedEvents;
			bModified = true;
		}

		ImGui::TableNextRowFirstColumn();
		
		ImGui::TextAligned("Net Trace Verbosity");
		
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(20.0f);
		if (ImGui::DragInt("##NetTraceVerbosityInt", &NetTraceVerbosity, 0.1f, 0, 3))
		{
			check(GEngine);
			GEngine->Exec(nullptr, *FString::Printf(TEXT("NetTrace.SetTraceVerbosity %i"), NetTraceVerbosity));
			bModified = true;
		}

		ImGui::TableNextRowFirstColumn();
		
		ImGui::TextAligned("Trace Output");
		ImGui::HoveredTooltip("Output to a file or trace-host server.");
		
		ImGui::TableNextColumn();
		FString SelectedTraceOutputString = bFileOutput ? "File" : "Host";
		if (ImGui::BeginCombo("##TraceOutputOptionCombo", TCHAR_TO_ANSI(*SelectedTraceOutputString)))
		{
			if (ImGui::Selectable("File", "File" == SelectedTraceOutputString))
			{
				bFileOutput = true;
				bModified = true;
			}

			if (ImGui::Selectable("Host", "Host" == SelectedTraceOutputString))
			{
				bFileOutput = false;
				bModified = true;
			}

			ImGui::EndCombo();
		}

		ImGui::TableNextRowFirstColumn();
		
		const bool bIsTracing = UE::Trace::IsTracing();
		if (bIsTracing)
		{
			ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ToImVec4(FColor::Red));
		}

		const char* const TraceString = bIsTracing ? "Stop Trace" : "Start Trace";
		const bool bTraceButtonPressed = ImGui::Selectable(TraceString, false, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_NoAutoClosePopups);
		if (bIsTracing)
		{
			ImGui::PopStyleColor();
		}
		
		if (bTraceButtonPressed)
		{
			if (UE::Trace::IsTracing())
			{
				bool bResult = FTraceAuxiliary::Stop();
				if (!bResult)
				{
					UE_LOG(LogTBDebugTrace, Warning, TEXT("Trace cannot be stopped! No trace connection found!"));
				}
			}
			else
			{
				bool bResult;
				if (bFileOutput)
				{
					bResult = FTraceAuxiliary::Start(FTraceAuxiliary::EConnectionType::File, nullptr, nullptr);
				}
				else
				{
					bResult = FTraceAuxiliary::Start(FTraceAuxiliary::EConnectionType::Network, TEXT("localhost"), nullptr);
				}

				if (!bResult)
				{
					UE_LOG(LogTBDebugTrace, Warning, TEXT("Trace cannot be started! No trace connection found!"));
				}
			}
		}

		ImGui::EndTable();
	}

	return bModified;
}
#endif