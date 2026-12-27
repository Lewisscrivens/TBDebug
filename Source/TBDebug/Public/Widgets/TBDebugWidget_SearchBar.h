// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Misc/CoreMisc.h>

/// @brief Drop down item name and tooltip to render as an
/// ImGui::Selectable in the dropdown menu.
struct TBDEBUG_API FTBSearchDropDownItem
{
	FTBSearchDropDownItem() = delete;
	explicit FTBSearchDropDownItem(const FString& InName, const int32 InItemIdx, const TOptional<FString>& InTooltip = {})
		: Name(InName)
		, Index(InItemIdx)
		, Tooltip(InTooltip)
	{}
	
	FString Name;
	int32 Index = INDEX_NONE;
	TOptional<FString> Tooltip = TOptional<FString>();
};

/// @brief Search result returned when enter is pressed, or in the case we have an
/// active drop down menu, when something is selected.
struct TBDEBUG_API FTBSearchResult
{
	FTBSearchResult() = default;
	FTBSearchResult(bool bEnterPressed)
		: bTextCommited(bEnterPressed)
	{}
	
	FTBSearchResult(int32 PressedIdx)
		: bTextCommited(true)
		, PressedIndex(PressedIdx)
	{}
	
	explicit FORCEINLINE operator bool() const
	{
		return bTextCommited || PressedIndex != INDEX_NONE;
	}
	
	bool HasPressedIndex() const;
	
	bool bTextCommited = false;
	int32 PressedIndex = INDEX_NONE;
};

DECLARE_MULTICAST_DELEGATE(FTBSearchUpdatedEvent);

/// @brief Search bar helper for unreal to ImGui.
struct TBDEBUG_API FTBDebugWidget_SearchBar
{
	/// @brief Returns true if the search filter has any text input.
	bool IsSearchActive() const;

	/// @brief Returns true if the search filter has been changed this frame.
	bool HasSearchChanged() const;

	/// @brief Returns the search filter text as an unreal string.
	FString ToString() const;

	/// @brief Returns the search filter text as a list of unreal strings.
	TArray<FString> ToStrings() const;

	/// @brief Draw's the search bar.
	FTBSearchResult Draw();

	/// @brief Set the current search text input.
	/// @param InSearchString Search string to set the text input to.
	void SetSearchString(const FString& InSearchString);

	/// @brief Clears the current search text.
	void ClearSearchFilter();

	/// @brief Give the search bar keyboard focus the next time it is drawn.
	void Focus();

protected:

	/// @brief Seperated logic for handling drop-down input.
	/// @param InNumItems Number of items being navigated.
	void HandleDropdownNavigation(const int32 InNumItems);

public:

	/// Broadcast when the search has changed and the last modification
	/// was over the update limit.
	FTBSearchUpdatedEvent OnSearchUpdatedEvent;

	/// Clear search text when anything is selected from the drop-down.
	bool bClearOnSelection = true;
	
	/// The max size in the Y axis for the drop-down popup.
	float MaxSizeY = 300.0f;
	
	/// Frequency to call OnSearchUpdatedEvent when the search text has been changed between draw frames.
	float ModificationUpdateRate = 0.25f;

	/// List of items to draw in a child popup window while searching.
	TArray<FTBSearchDropDownItem> DropDownItems;
	
protected:
	
	char SearchFilter[256] = "";
	
	int32 DropDownSelectedIndex = INDEX_NONE;
	
	bool bDropDownMouseHovered = false;
	bool bDropDownOpen = false;
	bool bSearchChanged = false;
	bool bSearchPendingUpdate = false;
	bool bWantsFocus = false;

	float LastSearchModificationTime = 0.0f;
};
