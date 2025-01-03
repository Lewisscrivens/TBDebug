// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Widgets/TBDebugSearchBar.h"

#include <imgui.h>
#include <imgui_internal.h>

bool FTBSearchBoxDropDownParams::IsDropDownActive() const
{
	return !DropDownItems.IsEmpty();
}

bool FTBDebugSearchBar::IsSearchActive() const
{
	return !FText::FromString(SearchFilter).IsEmptyOrWhitespace();
}

FString FTBDebugSearchBar::ToString() const
{
	return SearchFilter ? ANSI_TO_TCHAR(SearchFilter) : FString();
}

FTBSearchBoxResult FTBDebugSearchBar::Draw(const FTBSearchBoxDropDownParams& DropDownParams)
{
	const int32 LastSearchFilterLen = strlen(SearchFilter);
	const bool bTextCommited = ImGui::InputTextWithHint("##SearchBox", "Search...", SearchFilter,
		IM_ARRAYSIZE(SearchFilter), ImGuiInputTextFlags_EnterReturnsTrue);
	
	if (!DropDownParams.IsDropDownActive())
	{
		return bTextCommited;
	}

	const bool bSearchHasText = IsSearchActive();
	const FString SearchString = ToString();
	
	TArray<FTBSearchDropDownItem> FilteredDropDownItems;
	for (const FTBSearchDropDownItem& Item : DropDownParams.DropDownItems)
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

	auto OnSelection = [this, &DropDownParams]
	{
		if (DropDownParams.bClearOnSelection)
		{
			ClearSearchFilter();
		}

		DropDownSelectedIndex.Reset();
		ImGui::CloseCurrentPopup();
		ImGui::EndPopup();
	};
	
	const int32 DropdownItemsNum = FilteredDropDownItems.Num();
	ImGui::SetNextWindowSizeConstraints(ImVec2(SearchBarSize.x, 0),ImVec2(SearchBarSize.x, DropDownParams.MaxSizeY));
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
				return FilteredDropDownItems[SelectedIndex].ItemIdx;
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
				return Item.ItemIdx;
			}

			if (ImGui::IsItemHovered())
			{
				if (Item.Tooltip.IsSet() && ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
				{
					if (ImGui::BeginTooltipEx(ImGuiTooltipFlags_None, ImGuiWindowFlags_NoFocusOnAppearing))
					{
						ImGui::Text(TCHAR_TO_ANSI(*Item.Tooltip.GetValue()));
						ImGui::EndTooltip();
					}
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

	return FTBSearchBoxResult();
}

void FTBDebugSearchBar::SetSearchFilter(const FString& Input)
{
	strncpy_s(SearchFilter, TCHAR_TO_ANSI(*Input), sizeof(SearchFilter) - 1);
	SearchFilter[sizeof(SearchFilter) - 1] = '\0';
}

void FTBDebugSearchBar::ClearSearchFilter()
{
	SetSearchFilter("");
	DropDownSelectedIndex.Reset();
}

void FTBDebugSearchBar::HandleDropdownNavigation(const int32 MaxItems)
{
	if (!DropDownSelectedIndex.IsSet())
	{
		if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))
		{
			DropDownSelectedIndex = 0;
		}

		return;
	}
	
	if (DropDownSelectedIndex.GetValue() > MaxItems)
	{
		DropDownSelectedIndex = MaxItems;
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
		DropDownSelectedIndex = FMath::Clamp(NavigationOffset.GetValue(), 0, MaxItems);
	}
}
