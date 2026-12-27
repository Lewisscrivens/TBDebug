// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Watch.h"

#include <EngineUtils.h>
#include <HAL/PlatformApplicationMisc.h>
#include <UObject/UnrealType.h>

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugPropertyLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Managers/TBDebugWatchManager.h"
#include "Managers/TBDebugWindowManager.h"

THIRD_PARTY_INCLUDES_START
#include <imgui_internal.h>
THIRD_PARTY_INCLUDES_END

UTBDebugWindow_Watch::UTBDebugWindow_Watch()
{
	WindowSettings.WindowTitle = "Watch";
	WindowSettings.MenuTitle = "Watch";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Current values of the property addresses being watched";
	WindowSettings.WindowSize = FVector2D(500.0, 260.0);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_Watch::DrawWindowContents()
{
	UTBDebugWatchManager* const WatchManager = FTBDebugLibrary::GetWatchManager();
	if (!IsValid(WatchManager))
	{
		return;
	}

	DrawMenuBar(WatchManager);

	if (!WatchManager->GetWatchProperties().IsEmpty())
	{
		DrawWatchTable(WatchManager);
	}
}

void UTBDebugWindow_Watch::DrawMenuBar(UTBDebugWatchManager* InWatchManager)
{
	if (ImGui::BeginMenuBar())
	{
		FTBDebugWidgetLibrary::DrawReadOnlyButton(bReadOnly);
		
		if (ImGui::BeginMenu("Options"))
		{
			if (ImGui::MenuItem("Clear"))
			{
				InWatchManager->ClearWatchProperties();
			}

			ImGui::HoveredTooltip("Stop watching everything.");

			if (ImGui::MenuItem("Refresh"))
			{
				InWatchManager->RefreshWatchProperties(GetWorld());
			}

			ImGui::HoveredTooltip("Look again for the objects of the watches shown as unavailable.");

			ImGui::Separator();

			ImGui::TextAligned("Record Buffer");
			ImGui::SameLine();
			ImGui::SetNextItemWidth(100.0f);
			ImGui::DragInt("##MaxRecordHistory", &InWatchManager->MaxRecordHistory, 16.0f, 64, 1000000, "%d", ImGuiSliderFlags_AlwaysClamp);
			ImGui::HoveredTooltip("Number of values that each recorded watch keeps.");
			if (ImGui::IsItemDeactivatedAfterEdit())
			{
				InWatchManager->SaveConfig();
			}

			ImGui::EndMenu();
		}

		if (BeginScrollingMenu("Add"))
		{
			DrawAddMenu(InWatchManager);
			ImGui::EndMenu();
		}

		const TArray<FString> GroupNames = InWatchManager->GetSavedWatchGroupNames();
		if (ImGui::BeginMenu("Load", !GroupNames.IsEmpty()))
		{
			for (const FString& GroupName : GroupNames)
			{
				if (ImGui::Selectable(TCHAR_TO_UTF8(*GroupName)))
				{
					InWatchManager->LoadWatchGroup(GroupName, GetWorld());
				}

				if (ImGui::BeginPopupContextItem())
				{
					if (ImGui::Selectable("Delete"))
					{
						InWatchManager->DeleteSavedWatchGroup(GroupName);
					}

					ImGui::EndPopup();
				}
			}

			ImGui::EndMenu();
		}

		if (ImGui::BeginPopupContextItem("##SavedWatchGroupsMenu"))
		{
			if (ImGui::Selectable("Delete All"))
			{
				InWatchManager->ClearSavedWatchGroups();
			}

			ImGui::EndPopup();
		}

		if (ImGui::BeginMenu("Save"))
		{
			ImGui::SetNextItemWidth(200.0f);
			ImGui::InputTextWithHint("##WatchGroupNameInput", "Name...", NewGroupName, IM_ARRAYSIZE(NewGroupName));
			ImGui::SameLine();

			{
				IMGUI_DISABLE_CONDITION_SCOPE(InWatchManager->GetWatchProperties().IsEmpty());

				if (ImGui::Button("Save"))
				{
					InWatchManager->SaveWatchGroup(UTF8_TO_TCHAR(NewGroupName));
					NewGroupName[0] = 0;
					ImGui::CloseCurrentPopup();
				}
			}

			ImGui::EndMenu();
		}

		ImGui::EndMenuBar();
	}
}

void UTBDebugWindow_Watch::DrawAddMenu(UTBDebugWatchManager* InWatchManager)
{
	if (ImGui::IsWindowAppearing())
	{
		ActorEntries.Empty();
		for (TActorIterator<AActor> ActorIt(GetWorld()); ActorIt; ++ActorIt)
		{
			ActorEntries.Add({ .Name = FTBDebugLibrary::GetObjectNameWithContext(*ActorIt, ETBNameContextLevel::Minimal), .ActorWeak = *ActorIt });
		}

		ActorEntries.Sort([] (const FActorEntry& First, const FActorEntry& Second)
		{
			return First.Name < Second.Name;
		});
	}

	const FString SearchString = BeginMenuSearch(0);

	TArray<int32> VisibleRows;
	VisibleRows.Reserve(ActorEntries.Num());
	for (int32 EntryIdx = 0; EntryIdx < ActorEntries.Num(); ++EntryIdx)
	{
		if (ActorEntries[EntryIdx].ActorWeak.IsValid() && (SearchString.IsEmpty() || ActorEntries[EntryIdx].Name.Contains(SearchString)))
		{
			VisibleRows.Add(EntryIdx);
		}
	}

	ImGuiListClipper Clipper;
	Clipper.Begin(VisibleRows.Num());
	while (Clipper.Step())
	{
		for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
		{
			const FActorEntry& ActorEntry = ActorEntries[VisibleRows[RowIdx]];
			AActor* const Actor = ActorEntry.ActorWeak.Get();

			IMGUI_ID_SCOPE(Actor);

			if (BeginScrollingMenu(TCHAR_TO_UTF8(*ActorEntry.Name)))
			{
				DrawPropertyMenus_Recursive(InWatchManager, Actor, Actor->GetClass(), Actor, "", 1);
				ImGui::EndMenu();
			}
		}
	}

	EndMenuSearch();
}

void UTBDebugWindow_Watch::DrawPropertyMenus_Recursive(UTBDebugWatchManager* InWatchManager, UObject* InOwner, const UStruct* InStruct, const void* InContainer, const FString& InPathPrefix, int32 InDepth)
{
	const FString SearchString = BeginMenuSearch(InDepth);

	for (TFieldIterator<FProperty> PropertyIt(InStruct); PropertyIt; ++PropertyIt)
	{
		const FProperty* const Property = *PropertyIt;
		const FString DisplayName = FTBDebugPropertyLibrary::GetPropertyDisplayName(Property);
		if (!SearchString.IsEmpty() && !DisplayName.Contains(SearchString))
		{
			continue;
		}

		IMGUI_ID_SCOPE(Property);

		if (!BeginScrollingMenu(ImGui::FormatTemp("%s (%s)", TCHAR_TO_UTF8(*DisplayName), TCHAR_TO_UTF8(*Property->GetCPPType()))))
		{
			continue;
		}

		const FString PropertyPath = InPathPrefix + Property->GetName();
		if (ImGui::MenuItem(ICON_FA_EYE " Watch"))
		{
			InWatchManager->AddWatchProperty(InOwner, PropertyPath);
		}

		if (ImGui::MenuItem(ICON_FA_CIRCLE " Watch & Record"))
		{
			InWatchManager->AddWatchProperty(InOwner, PropertyPath, true);
		}

		const FStructProperty* const StructProperty = CastField<FStructProperty>(Property);
		const FObjectPropertyBase* const ObjectProperty = CastField<FObjectPropertyBase>(Property);
		UObject* const Object = ObjectProperty ? ObjectProperty->GetObjectPropertyValue_InContainer(InContainer) : nullptr;
		if (InDepth < MaxMenuDepth - 1 && StructProperty && StructProperty->Struct->PropertyLink)
		{
			ImGui::Separator();
			DrawPropertyMenus_Recursive(InWatchManager, InOwner, StructProperty->Struct, StructProperty->ContainerPtrToValuePtr<void>(InContainer), PropertyPath + ".", InDepth + 1);
		}
		else if (InDepth < MaxMenuDepth - 1 && IsValid(Object))
		{
			// Watches can't follow an object reference, so watch the property on the object it references instead.
			ImGui::Separator();
			DrawPropertyMenus_Recursive(InWatchManager, Object, Object->GetClass(), Object, "", InDepth + 1);
		}

		ImGui::EndMenu();
	}

	EndMenuSearch();
}

bool UTBDebugWindow_Watch::BeginScrollingMenu(const char* InLabel)
{
	constexpr float MinMenuWidth = 250.0f;
	constexpr float MaxMenuHeight = 400.0f;
	ImGui::SetNextWindowSizeConstraints(ImVec2(MinMenuWidth, 0.0f), ImVec2(FLT_MAX, MaxMenuHeight));
	if (!ImGui::BeginMenu(InLabel))
	{
		return false;
	}

	// Start from how far the menu is scrolled, so that everything up to its search bar stays in place.
	ImGui::SetCursorPosY(ImGui::GetCursorPosY() + ImGui::GetScrollY());
	return true;
}

FString UTBDebugWindow_Watch::BeginMenuSearch(int32 InDepth)
{
	FTBDebugWidget_SearchBar& SearchFilter = MenuSearchFilters[InDepth];
	if (ImGui::IsWindowAppearing())
	{
		SearchFilter.ClearSearchFilter();
		if (InDepth == 0)
		{
			SearchFilter.Focus();
		}
	}

	const ImVec2 StartPos = ImGui::GetCursorPos();
	ImGui::SetNextItemSpan();
	SearchFilter.Draw();

	// Typing stops the menus under it from opening, so stop typing when the mouse moves to them.
	const bool bMouseMoved = ImGui::GetIO().MouseDelta.x != 0.0f || ImGui::GetIO().MouseDelta.y != 0.0f;
	if (ImGui::IsItemActive() && !ImGui::IsItemHovered() && bMouseMoved && ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem))
	{
		ImGui::ClearActiveID();
	}

	const float ItemsTop = ImGui::GetItemRectMax().y + ImGui::GetStyle().ItemSpacing.y;
	ImGui::SetCursorPos(ImVec2(StartPos.x, StartPos.y - ImGui::GetScrollY() + ImGui::GetFrameHeightWithSpacing()));

	// Clip the items at the bottom of the search bar, so that you can't see or click them through it.
	const ImRect ClipRect = ImGui::GetCurrentWindow()->ClipRect;
	ImGui::PushClipRect(ImVec2(ClipRect.Min.x, ItemsTop), ClipRect.Max, true);

	return SearchFilter.ToString();
}

void UTBDebugWindow_Watch::EndMenuSearch()
{
	// This is still set if nothing was drawn under the search bar, and ImGui doesn't allow a menu to end like that.
	if (ImGui::GetCurrentWindow()->DC.IsSetPos)
	{
		ImGui::TextDisabled("Nothing found.");
	}

	ImGui::PopClipRect();
}

void UTBDebugWindow_Watch::OpenHistoryWindow(const TSharedPtr<FTBDebugWatchHistory>& InHistory)
{
	UTBDebugWindowManager* const WindowManager = FTBDebugLibrary::GetWindowManager();
	if (!IsValid(WindowManager) || !InHistory.IsValid())
	{
		return;
	}

	FTBDebugWindowSettings HistoryWindowSettings;
	HistoryWindowSettings.WindowTitle = FString::Printf(TEXT("History (%s)"), *InHistory->Name);
	HistoryWindowSettings.WindowSize = FVector2D(500.0f, 400.0f);
	HistoryWindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
	HistoryWindowSettings.bRegisterInMenuBar = false;

	WindowManager->RequestCustomWindow(FTBDebugWindowEvent::CreateLambda([InHistory]
	{
		const TArray<FTBDebugWatchRecord>& Records = InHistory->Records;
		if (ImGui::BeginMenuBar())
		{
			if (ImGui::MenuItem("Copy All"))
			{
				FString Text = "";
				for (const FTBDebugWatchRecord& Record : Records)
				{
					Text += FString::Printf(TEXT("%.3f\t%llu\t%s%s"), Record.Time, Record.FrameNumber, *Record.Value, LINE_TERMINATOR);
				}

				FPlatformApplicationMisc::ClipboardCopy(*Text);
			}

			if (ImGui::MenuItem("Export CSV"))
			{
				FString FilePath = "";
				if (UTBDebugWatchManager::ExportWatchHistory(*InHistory, FilePath))
				{
					FPlatformProcess::ExploreFolder(*FilePath);
				}
			}
			ImGui::HoveredTooltip("Write the values to a CSV file in Saved/TBDebug/Watches.");

			ImGui::EndMenuBar();
		}

		if (!ImGui::BeginTable("##HistoryTable", 3, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
			ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY))
		{
			return;
		}

		ImGui::TableSetupColumn("Time (s)", ImGuiTableColumnFlags_WidthStretch, 0.2f);
		ImGui::TableSetupColumn("Frame", ImGuiTableColumnFlags_WidthStretch, 0.2f);
		ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableHeadersRow();

		ImGuiListClipper Clipper;
		Clipper.Begin(Records.Num());
		while (Clipper.Step())
		{
			for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
			{
				// Show the newest records at the top.
				const FTBDebugWatchRecord& Record = Records[Records.Num() - 1 - RowIdx];

				ImGui::TableNextRowFirstColumn();
				ImGui::Text("%.3f", Record.Time);

				ImGui::TableNextColumn();
				ImGui::Text("%llu", Record.FrameNumber);

				ImGui::TableNextColumn();
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*Record.Value));
			}
		}

		ImGui::EndTable();
	}), HistoryWindowSettings);
}

void UTBDebugWindow_Watch::DrawWatchTable(UTBDebugWatchManager* InWatchManager)
{
	if (!ImGui::BeginTable("##WatchTable", 5, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_Resizable | ImGuiTableFlags_Hideable
			| ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("##Record", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoResize | ImGuiTableColumnFlags_NoHide);
	ImGui::TableSetupColumn("Object", ImGuiTableColumnFlags_WidthStretch, 0.25f);
	ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthStretch, 0.25f);
	ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.3f);
	ImGui::TableSetupColumn("Address", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultHide, 0.2f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	int32 RemoveIndex = INDEX_NONE;

	const TArray<FTBDebugWatchProperty>& Watches = InWatchManager->GetWatchProperties();
	for (int32 i = 0; i < Watches.Num(); ++i)
	{
		const FTBDebugWatchProperty& Watch = Watches[i];
		UObject* const Owner = Watch.OwnerWeak.Get();

		IMGUI_ID_SCOPE(i);

		ImGui::TableNextRowFirstColumn();

		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ToImVec4(Watch.bRecording ? FColor(255, 90, 90) : FColor(90, 210, 110)));
		const bool bPressed = ImGui::TextButton(Watch.bRecording ? ICON_FA_SQUARE "###Record" : ICON_FA_CIRCLE "###Record");
		ImGui::PopStyleColor();
		ImGui::HoveredTooltip("%s", Watch.bRecording ? "Stop recording" : "Record the value each time it changes");
		if (bPressed)
		{
			InWatchManager->SetWatchRecording(i, !Watch.bRecording);
		}

		ImGui::TableNextColumn();
		if (IsValid(Owner))
		{
			ImGui::TextAligned("%s", TCHAR_TO_UTF8(*Owner->GetName()));
		}
		else
		{
			ImGui::TextDisabled("%s", TCHAR_TO_UTF8(*Watch.OwnerPath));
		}

		ImGui::TableNextColumn();
		ImGui::TextAligned("%s", TCHAR_TO_UTF8(*Watch.PropertyPath));

		ImGui::TableNextColumn();

		FString AddressText;

		const FProperty* Property = nullptr;
		void* Container = nullptr;
		if (UTBDebugWatchManager::ResolveWatchProperty(Watch, Property, Container))
		{
			if (!bReadOnly)
			{
				ImGui::SetNextItemSpan();
				FTBDebugPropertyLibrary::DrawProperty(Property, Container, Owner);

				// The row's menu doesn't open when a widget is clicked, so open it from the widget as well.
				ImGui::OpenPopupOnItemClick("##WatchItemMenu", ImGuiPopupFlags_MouseButtonRight);
			}
			else
			{
				FString ValueText;
				Property->ExportTextItem_InContainer(ValueText, Container, nullptr, Owner, PPF_None);
				ImGui::TextAligned("%s", TCHAR_TO_UTF8(*ValueText));
			}

			AddressText = FString::Printf(TEXT("0x%p"), Property->ContainerPtrToValuePtr<void>(Container));
		}
		else
		{
			ImGui::TextDisabled("Unavailable");
		}

		ImGui::TableNextColumn();
		ImGui::TextAligned("%s", TCHAR_TO_UTF8(*AddressText));

		if (ImGui::TableRowBeginPopupContextItem("##WatchItemMenu"))
		{
			if (IsValid(Owner) && ImGui::Selectable("Open Object"))
			{
				FTBDebugLibrary::OpenObjectWindow(Owner);
			}

			const bool bHasRecords = Watch.History.IsValid() && !Watch.History->Records.IsEmpty();
			if (bHasRecords && ImGui::Selectable("View History"))
			{
				OpenHistoryWindow(Watch.History);
			}

			if (bHasRecords && ImGui::Selectable("Clear History"))
			{
				InWatchManager->ClearWatchHistory(i);
			}

			if (!AddressText.IsEmpty() && ImGui::Selectable("Copy Address"))
			{
				FPlatformApplicationMisc::ClipboardCopy(*AddressText);
			}

			if (ImGui::Selectable("Remove"))
			{
				RemoveIndex = i;
			}

			ImGui::EndPopup();
		}
	}

	ImGui::EndTable();

	if (RemoveIndex != INDEX_NONE)
	{
		InWatchManager->RemoveWatchProperty(RemoveIndex);
	}
}
