// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Widgets/TBDebugWidget_SearchBar.h"

#include <imgui.h>

bool FTBSearchBoxDropDownParams::IsDropDownActive() const
{
	return !DropDownItems.IsEmpty();
}

bool FTBSearchResult::HasPressedIndex() const
{
	return PressedIndex > INDEX_NONE;
}

FTBDebugWidget_SearchBar::~FTBDebugWidget_SearchBar()
{
	bool b = false;
}

bool FTBDebugWidget_SearchBar::IsSearchActive() const
{
	return !FText::FromString(SearchFilter).IsEmptyOrWhitespace();
}

FString FTBDebugWidget_SearchBar::ToString() const
{
	return SearchFilter ? ANSI_TO_TCHAR(SearchFilter) : FString();
}

FTBSearchResult FTBDebugWidget_SearchBar::Draw(const FTBSearchBoxDropDownParams& InParams)
{
	const int32 LastSearchFilterLen = strlen(SearchFilter);
	const bool bTextCommited = ImGui::InputTextWithHint("##SearchBox", "Search...", SearchFilter,
		IM_ARRAYSIZE(SearchFilter), ImGuiInputTextFlags_EnterReturnsTrue);
	
	if (!InParams.IsDropDownActive())
	{
		return bTextCommited;
	}

	const bool bSearchHasText = IsSearchActive();
	const FString SearchString = ToString();
	
	TArray<FTBSearchDropDownItem> FilteredDropDownItems;
	for (const FTBSearchDropDownItem& Item : InParams.DropDownItems)
	{
		if (bSearchHasText && !Item.Name.Contains(SearchString))
		{
			continue;
		}

		FilteredDropDownItems.Push(Item);
	}

	const ImVec2 SearchBarSize = ImGui::GetItemRectSize();
	const bool bTextInputActive = ImGui::IsItemActive();
	if (bTextInputActive)
	{
		ImGui::OpenPopup("##SearchBarMenu");
		bDropDownOpen = true;
	}
	else if (bDropDownOpen)
	{
		bDropDownOpen = false;
	}

	auto OnSelection = [this, &InParams]
	{
		if (InParams.bClearOnSelection)
		{
			ClearSearchString();
		}

		DropDownSelectedIndex.Reset();
		ImGui::CloseCurrentPopup();
		ImGui::EndPopup();
	};
	
	const int32 DropdownItemsNum = FilteredDropDownItems.Num();
	ImGui::SetNextWindowSizeConstraints(ImVec2(SearchBarSize.x, 0),ImVec2(SearchBarSize.x, InParams.MaxSizeY));
	ImGui::SetNextWindowPos(ImVec2(ImGui::GetItemRectMin().x, ImGui::GetItemRectMax().y));
	
	if (ImGui::BeginPopup("##SearchBarMenu", ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoResize | ImGuiWindowFlags_ChildWindow | ImGuiWindowFlags_NoNav))
	{
		HandleDropdownNavigation(DropdownItemsNum - 1);
		
		if (bTextCommited && DropDownSelectedIndex.IsSet())
		{
			const int32 SelectedIndex = DropDownSelectedIndex.GetValue();
			if (FilteredDropDownItems.IsValidIndex(SelectedIndex))
			{
				OnSelection();
				return FilteredDropDownItems[SelectedIndex].Index;
			}
		}

		// Set selection to the first item when typing if no navigation has taken place.
		if (LastSearchFilterLen != strlen(SearchFilter) && !DropDownSelectedIndex.IsSet())
		{
			DropDownSelectedIndex = 0;
		}
		
		for (int32 ItemIdx = 0; ItemIdx < DropdownItemsNum; ++ItemIdx)
		{
			const FTBSearchDropDownItem& Item = FilteredDropDownItems[ItemIdx];

			const bool bItemNavSelected = DropDownSelectedIndex.IsSet() ? ItemIdx == DropDownSelectedIndex : false;
			if (bItemNavSelected)
			{
				ImGui::SetScrollHereY();
			}
			
			if (ImGui::Selectable(TCHAR_TO_ANSI(*Item.Name), false, bItemNavSelected ? ImGuiSelectableFlags_Highlight : 0))
			{
				OnSelection();
				return Item.Index;
			}

			if (ImGui::IsItemHovered())
			{
				if (Item.Tooltip.IsSet())
				{
					ImGui::HoveredTooltip(TCHAR_TO_ANSI(*Item.Tooltip.GetValue()));
				}
				
				bDropDownMouseHovered = true;
				DropDownSelectedIndex = ItemIdx;
			}
			else if (bDropDownMouseHovered)
			{
				bDropDownMouseHovered = false;
				DropDownSelectedIndex.Reset();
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
	strncpy_s(SearchFilter, TCHAR_TO_ANSI(*InSearchString), sizeof(SearchFilter) - 1);
	SearchFilter[sizeof(SearchFilter) - 1] = '\0';
}

void FTBDebugWidget_SearchBar::ClearSearchString()
{
	SetSearchString("");
	DropDownSelectedIndex.Reset();
}

void FTBDebugWidget_SearchBar::HandleDropdownNavigation(const int32 InNumItems)
{
	if (!DropDownSelectedIndex.IsSet())
	{
		if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))
		{
			DropDownSelectedIndex = 0;
		}

		return;
	}
	
	if (DropDownSelectedIndex.GetValue() > InNumItems)
	{
		DropDownSelectedIndex = InNumItems;
	}
	
	TOptional<int32> NavigationOffset = {};
	if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))
	{
		NavigationOffset = DropDownSelectedIndex.GetValue() + 1;
	}
	else if (ImGui::IsKeyPressed(ImGuiKey_UpArrow))
	{
		NavigationOffset = DropDownSelectedIndex.GetValue() - 1;
	}

	if (NavigationOffset.IsSet())
	{
		DropDownSelectedIndex = FMath::Clamp(NavigationOffset.GetValue(), 0, InNumItems);
	}
}