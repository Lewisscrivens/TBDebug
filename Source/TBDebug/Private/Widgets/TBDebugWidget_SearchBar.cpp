// Copyright Lewis Scrivens. All Rights Reserved.

#include "Widgets/TBDebugWidget_SearchBar.h"

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
#include <imgui_internal.h>
THIRD_PARTY_INCLUDES_END

#include "Library/TBDebugLibrary.h"

bool FTBSearchResult::HasPressedIndex() const
{
	return PressedIndex > INDEX_NONE;
}

bool FTBDebugWidget_SearchBar::IsSearchActive() const
{
	return !FText::FromString(SearchFilter).IsEmptyOrWhitespace();
}

bool FTBDebugWidget_SearchBar::HasSearchChanged() const
{
	return bSearchChanged;
}

FString FTBDebugWidget_SearchBar::ToString() const
{
	return SearchFilter ? UTF8_TO_TCHAR(SearchFilter) : FString();
}

TArray<FString> FTBDebugWidget_SearchBar::ToStrings() const
{
	FString FullString = SearchFilter ? UTF8_TO_TCHAR(SearchFilter) : FString();
	if (FullString.IsEmpty())
	{
		return {};
	}

	TArray<FString> SearchStrings;
	FullString.ParseIntoArray(SearchStrings, TEXT(" "), true);
	return SearchStrings;
}

FTBSearchResult FTBDebugWidget_SearchBar::Draw()
{
	IMGUI_ID_SCOPE(this);
	
	ImGuiInputTextFlags InputFlags = ImGuiInputTextFlags_EnterReturnsTrue;
	if (bWantsFocus)
	{
		// Set active keyboard input without moving the mouse.
		ImGui::GetCurrentContext()->InputTextReactivateId = ImGui::GetID("##SearchBox");
		InputFlags |= ImGuiInputTextFlags_AutoSelectAll;
		bWantsFocus = false;
	}

	const bool bTextCommited = ImGui::InputTextWithHint("##SearchBox", "Search...", SearchFilter,
		IM_ARRAYSIZE(SearchFilter), InputFlags);

	bSearchChanged = ImGui::IsItemEdited();
	if (bSearchChanged)
	{
		LastSearchModificationTime = FTBDebugLibrary::GetWorldTimeSeconds();
		bSearchPendingUpdate = true;
	}

	if (bSearchPendingUpdate && FTBDebugLibrary::GetWorldTimeSeconds() > LastSearchModificationTime + ModificationUpdateRate)
	{
		OnSearchUpdatedEvent.Broadcast();
		bSearchPendingUpdate = false;
	}

	// Early out if we have no drop down items to draw in a child popup window.
	if (DropDownItems.IsEmpty())
	{
		return bTextCommited;
	}

	const bool bSearchHasText = IsSearchActive();
	const FString SearchString = ToString();
	
	TArray<FTBSearchDropDownItem> FilteredDropDownItems;
	for (const FTBSearchDropDownItem& Item : DropDownItems)
	{
		if (bSearchHasText && !Item.Name.Contains(SearchString))
		{
			continue;
		}

		FilteredDropDownItems.Push(Item);
	}

	const ImVec2 SearchBarSize = ImGui::GetItemRectSize();
	const bool bTextInputActive = ImGui::IsItemActive();
	if (bTextInputActive && bSearchHasText)
	{
		ImGui::OpenPopup("##SearchBarMenu");
		bDropDownOpen = true;
	}
	else if (bDropDownOpen)
	{
		bDropDownOpen = false;
	}

	auto OnSelection = [this]
	{
		if (bClearOnSelection)
		{
			ClearSearchFilter();
		}

		DropDownSelectedIndex = INDEX_NONE;
		ImGui::CloseCurrentPopup();
		ImGui::EndPopup();
	};
	
	const int32 DropdownItemsNum = FilteredDropDownItems.Num();
	ImGui::SetNextWindowSizeConstraints(ImVec2(SearchBarSize.x, 0),ImVec2(SearchBarSize.x, MaxSizeY));
	ImGui::SetNextWindowPos(ImVec2(ImGui::GetItemRectMin().x, ImGui::GetItemRectMax().y));
	
	if (ImGui::BeginPopup("##SearchBarMenu", ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoResize | ImGuiWindowFlags_ChildWindow | ImGuiWindowFlags_NoNav))
	{
		// Close the drop down once the search text has been cleared.
		if (!bSearchHasText)
		{
			DropDownSelectedIndex = INDEX_NONE;
			ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
			return FTBSearchResult();
		}

		HandleDropdownNavigation(DropdownItemsNum - 1);
		
		if (bTextCommited && DropDownSelectedIndex != INDEX_NONE)
		{
			if (FilteredDropDownItems.IsValidIndex(DropDownSelectedIndex))
			{
				const int32 SelectedIndex = FilteredDropDownItems[DropDownSelectedIndex].Index;
				OnSelection();
				return SelectedIndex;
			}
		}

		// Set selection to the first item when typing if no navigation has taken place.
		if (bSearchChanged && DropDownSelectedIndex == INDEX_NONE)
		{
			DropDownSelectedIndex = 0;
		}
		
		for (int32 ItemIdx = 0; ItemIdx < DropdownItemsNum; ++ItemIdx)
		{
			const FTBSearchDropDownItem& Item = FilteredDropDownItems[ItemIdx];

			const bool bItemNavSelected = DropDownSelectedIndex != INDEX_NONE ? ItemIdx == DropDownSelectedIndex : false;
			if (bItemNavSelected)
			{
				ImGui::SetScrollHereY();
			}
			
			if (ImGui::Selectable(TCHAR_TO_UTF8(*Item.Name), false, bItemNavSelected ? ImGuiSelectableFlags_Highlight : 0))
			{
				OnSelection();
				return Item.Index;
			}

			if (ImGui::IsItemHovered())
			{
				if (Item.Tooltip.IsSet())
				{
					ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*Item.Tooltip.GetValue()));
				}
				
				bDropDownMouseHovered = true;
				DropDownSelectedIndex = ItemIdx;
			}
			else if (bDropDownMouseHovered)
			{
				bDropDownMouseHovered = false;
				DropDownSelectedIndex = INDEX_NONE;
			}

			if (bTextCommited || (!bTextInputActive && !ImGui::IsWindowFocused()))
			{
				ImGui::CloseCurrentPopup();
			}
		}

		ImGui::EndPopup();
	}

	return FTBSearchResult();
}

void FTBDebugWidget_SearchBar::SetSearchString(const FString& InSearchString)
{
	strncpy_s(SearchFilter, TCHAR_TO_UTF8(*InSearchString), sizeof(SearchFilter) - 1);
	SearchFilter[sizeof(SearchFilter) - 1] = '\0';
}

void FTBDebugWidget_SearchBar::ClearSearchFilter()
{
	SearchFilter[0] = '\0';
	DropDownSelectedIndex = INDEX_NONE;
}

void FTBDebugWidget_SearchBar::Focus()
{
	bWantsFocus = true;
}

void FTBDebugWidget_SearchBar::HandleDropdownNavigation(const int32 InNumItems)
{
	if (DropDownSelectedIndex == INDEX_NONE)
	{
		if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))
		{
			DropDownSelectedIndex = 0;
		}

		return;
	}
	
	if (DropDownSelectedIndex > InNumItems)
	{
		DropDownSelectedIndex = InNumItems;
	}
	
	TOptional<int32> NavigationOffset = {};
	if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))
	{
		NavigationOffset = DropDownSelectedIndex + 1;
	}
	else if (ImGui::IsKeyPressed(ImGuiKey_UpArrow))
	{
		NavigationOffset = DropDownSelectedIndex - 1;
	}

	if (NavigationOffset.IsSet())
	{
		DropDownSelectedIndex = FMath::Clamp(NavigationOffset.GetValue(), 0, InNumItems);
	}
}
