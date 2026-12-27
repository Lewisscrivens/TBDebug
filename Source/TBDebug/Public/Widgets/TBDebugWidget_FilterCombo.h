// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Misc/CoreMisc.h>

typedef int ImGuiComboFlags;

/// @brief Combo box helper for drawing a combo box with a search filter.
/// @note Draw contents of the combo between Begin() and End() where Begin is true.
struct TBDEBUG_API FTBDebugWidget_FilterCombo
{
	FTBDebugWidget_FilterCombo() = default;
	FTBDebugWidget_FilterCombo(float InMaxHeight, float InFixedWidth = 0.0f)
		: MaxHeight(InMaxHeight)
		, MinWidth(InFixedWidth)
	{}
	
	/// @brief Draw the combo button and popup when pressed.
	/// @param InLabel The label / ID for the combo widget.
	/// @param InPreviewValue The value previewed in the combo widget unless ImGuiComboFlags_NoPreview is flagged.
	/// @param InFlags The flags to pass to the regular ImGui::BeginCombo item.
	/// @returns True if the combo drop down is open, false otherwise.
	bool Begin(const char* InLabel, const char* InPreviewValue, ImGuiComboFlags InFlags = 0);
	
	/// @brief End the scope of the filter combo box widget.
	void End();

	/// @brief Returns true if the combo popup is open, false otherwise.
	bool IsComboOpen() const;
	
	/// @brief Returns the search filter as a string.
	FString GetSearchFilter() const;

	/// @brief Set the current search text input.
	/// @param InSearchString Search string to set the text input to.
	void SetSearchString(const FString& InSearchString);

	/// @brief Clears the current search text.
	void ClearSearchFilter();

	/// @brief Max vertical height of the combo popup box.
	float MaxHeight = 200.0f;

	/// @brief Min width of the combo popup box.
	float MinWidth = 0.0f;
	
protected:
	
	char SearchFilter[256] = "";
	
	FString ComboID;
	FString SelectedValue;
};
