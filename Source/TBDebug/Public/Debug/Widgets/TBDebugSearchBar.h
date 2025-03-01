// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

/// @brief Drop down item name and tooltip to render as an
/// ImGui::Selectable in the dropdown menu.
struct TBDEBUG_API FTBSearchDropDownItem
{
	FTBSearchDropDownItem() = delete;
	FTBSearchDropDownItem(const FString& InName, const int32 InItemIdx, const TOptional<FString> InTooltip = {})
		: Name(InName)
		, Index(InItemIdx)
		, Tooltip(InTooltip)
	{}
	
	FString Name;
	int32 Index = INDEX_NONE;
	TOptional<FString> Tooltip = TOptional<FString>();
};

/// @brief Drop down parameters to control a search box dropdown menu
/// This includes items, open/control direction etc.
struct TBDEBUG_API FTBSearchBoxDropDownParams
{
	FTBSearchBoxDropDownParams() = default;
	FTBSearchBoxDropDownParams(const TArray<FTBSearchDropDownItem>& InDropDownItems)
		: DropDownItems(InDropDownItems)
	{}
	
	/// @brief Returns true if we should render the drop-down menu for a
	/// given search bar. False otherwise.
	bool IsDropDownActive() const;
	
	TArray<FTBSearchDropDownItem> DropDownItems;
	
	/// Clear search text when anything is selected from the drop-down.
	bool bClearOnSelection = true;
	
	/// The max size in the Y axis for the drop-down popup.
	float MaxSizeY = 300.0f;

	/// #TODO Add option for vertical drop down?
};

/// @brief Search result returned when enter is pressed or in the case we have an
/// active drop down menu, when something is selected.
struct TBDEBUG_API FTBSearchBoxResult
{
	FTBSearchBoxResult() = default;
	FTBSearchBoxResult(bool bEnterPressed)
		: bTextCommited(bEnterPressed)
	{}
	
	FTBSearchBoxResult(int32 PressedIdx)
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

/// @brief Search bar helper for unreal to ImGui.
struct TBDEBUG_API FTBDebugSearchBar
{
	/// @brief Returns true if the search filter has any text input.
	bool IsSearchActive() const;

	/// @brief Returns the search filter text as a unreal string.
	FString ToString() const;

	/// @brief Draw's the search bar.
	FTBSearchBoxResult Draw(const FTBSearchBoxDropDownParams& DropDownParams = FTBSearchBoxDropDownParams());

	/// @brief Set the current search text input.
	void SetSearchFilter(const FString& Input);

	/// @brief Clears the current search text.
	void ClearSearchFilter();

	/// @brief Seperated logic for handling drop down input.
	void HandleDropdownNavigation(const int32 MaxItems);

private:
	
	char SearchFilter[256] = "";
	
	TOptional<int32> DropDownSelectedIndex = {};
	bool bDropDownMouseHovered = false;
	bool bDropDownOpen = false;
};