// Copyright Lewis Scrivens. All Rights Reserved.

#include "Types/TBDebugTraceTypes.h"

#include <Engine/Engine.h>
#include <ProfilingDebugging/TraceAuxiliary.h>

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
THIRD_PARTY_INCLUDES_END

#include "Widgets/TBDebugWidget_SearchBar.h"

#if UE_TRACE_ENABLED && WITH_TRACE_UTILITIES

DEFINE_LOG_CATEGORY_STATIC(LogTBDebugTrace, Log, All);

void FTBDebugTraceSettings::Initialize()
{
	TArray<FTBTraceChannel> OldChannelData = TraceChannels;
	TraceChannels.Empty();
	
	UE::Trace::EnumerateChannels([] (const UE::Trace::FChannelInfo& Info, void* User)
	{
		if (Info.bIsReadOnly)
		{
			return true;
		}
		
		TArray<FTBTraceChannel>* const Channels = static_cast<TArray<FTBTraceChannel>*>(User);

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

	Algo::SortBy(TraceChannels, [] (const FTBTraceChannel& Entry) { return Entry.Name; }, [] (const FString& Rhs, const FString& Lhs)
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
	
	ImGui::AlignTextToFramePadding();
	if (ImGui::BeginMenu("Channels"))
	{
		static FTBDebugWidget_SearchBar ChannelSearchBar;
		ImGui::SetNextItemSpan();
		ChannelSearchBar.Draw();

		// Make the menu wide enough for every channel so that it doesn't resize while searching.
		float ListWidth = 0.0f;
		for (const FTBTraceChannel& Channel : TraceChannels)
		{
			ListWidth = FMath::Max(ListWidth, ImGui::CalcTextSize(TCHAR_TO_UTF8(*Channel.FriendlyName)).x);
		}

		const ImGuiStyle& Style = ImGui::GetStyle();
		ListWidth += ImGui::GetFontSize() * 2.0f + Style.ItemSpacing.x * 3.0f + Style.ScrollbarSize;

		// Only scroll the channels so that the search bar stays at the top.
		ImGui::SetNextWindowSizeConstraints(ImVec2(ListWidth, 0.0f), ImVec2(ListWidth, 550.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Style.ItemSpacing.x, 0.0f));
		const bool bDrawChannels = ImGui::BeginChild("##ChannelsChild", ImVec2(ListWidth, 0.0f), ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding);
		ImGui::PopStyleVar();

		if (bDrawChannels)
		{
			// Keep the menu open so that multiple channels can be selected.
			ImGui::PushItemFlag(ImGuiItemFlags_AutoClosePopups, false);

			for (FTBTraceChannel& Channel : TraceChannels)
			{
				if (ChannelSearchBar.IsSearchActive() && !Channel.FriendlyName.Contains(ChannelSearchBar.ToString()))
				{
					continue;
				}
			
				if (ImGui::MenuItem(TCHAR_TO_UTF8(*Channel.FriendlyName), nullptr, &Channel.bIsEnabled))
				{
					UE::Trace::ToggleChannel(*Channel.Name, Channel.bIsEnabled);
					bModified = true;
				}

				if (!Channel.Description.IsEmpty())
				{
					ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*Channel.Description));
				}
			}

			ImGui::PopItemFlag();
		}

		ImGui::EndChild();

		ImGui::EndMenu();
	}
	
	if (ImGui::BeginPopupContextItem("##ChannelsContext"))
	{
		auto SetEnabledChannels = [this, &bModified] (const TArray<FTBTraceChannel>& InEnabledChannels)
		{
			for (FTBTraceChannel& Channel : TraceChannels)
			{
				const bool bEnable = InEnabledChannels.Contains(Channel);
				if (Channel.bIsEnabled != bEnable)
				{
					Channel.bIsEnabled = bEnable;
					UE::Trace::ToggleChannel(*Channel.Name, bEnable);
					bModified = true;
				}
			}
		};

		if (ImGui::MenuItem("Defaults"))
		{
			SetEnabledChannels(FTBDebugTraceSettings().TraceChannels);
		}

		if (ImGui::MenuItem("Clear"))
		{
			SetEnabledChannels({});
		}

		ImGui::EndPopup();
	}

	ImGui::AlignTextToFramePadding();
	if (ImGui::MenuItem("Stat Named Events", nullptr, &bStatNamedEvents))
	{
		GCycleStatsShouldEmitNamedEvents = bStatNamedEvents;
		bModified = true;
	}
	ImGui::HoveredTooltip("Should stat named events be\nenabled in traces?");

	if (ImGui::BeginTable("##TraceSettingsTable", 2, ImGuiTableFlags_SizingFixedSame))
	{
		ImGui::TableSetupColumn("");
		ImGui::TableSetupColumn("");
			
		ImGui::TableNextRowFirstColumn();
		
		ImGui::TextAligned("Net Trace Verbosity");
		
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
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
		if (ImGui::BeginCombo("##TraceOutputOptionCombo", TCHAR_TO_UTF8(*SelectedTraceOutputString)))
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

		ImGui::AlignTextToFramePadding();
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
