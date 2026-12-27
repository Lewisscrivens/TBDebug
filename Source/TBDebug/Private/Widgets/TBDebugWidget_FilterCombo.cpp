// Copyright Lewis Scrivens. All Rights Reserved.

#include "Widgets/TBDebugWidget_FilterCombo.h"

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
THIRD_PARTY_INCLUDES_END

bool FTBDebugWidget_FilterCombo::Begin(const char* InLabel, const char* InPreviewValue, ImGuiComboFlags InFlags)
{
	ComboID = InLabel;
	SelectedValue = InPreviewValue;
	
	ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(FLT_MAX, FLT_MAX));
	if (!ImGui::BeginCombo(InLabel, InPreviewValue, InFlags))
	{
		ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*SelectedValue));
		return false;
	}
	
	ImGui::SetNextItemSpan();
	ImGui::InputTextWithHint("##SearchBox", "Search...", SearchFilter, IM_ARRAYSIZE(SearchFilter));

	ImGui::SetNextWindowSizeConstraints(ImVec2(MinWidth, 0.0f), ImVec2(FLT_MAX, MaxHeight));
	ImGui::BeginChild("##ComboOptionsChild", ImVec2(-FLT_MIN, 0.0f), ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysAutoResize, ImGuiWindowFlags_HorizontalScrollbar);
	return true;
}

void FTBDebugWidget_FilterCombo::End()
{
	ImGui::EndChild();
	ImGui::EndCombo();
}

bool FTBDebugWidget_FilterCombo::IsComboOpen() const
{
	if (ComboID.IsEmpty())
	{
		return false;
	}
	
	return ImGui::IsComboOpen(TCHAR_TO_UTF8(*ComboID));
}

FString FTBDebugWidget_FilterCombo::GetSearchFilter() const
{
	return SearchFilter ? FString(UTF8_TO_TCHAR(SearchFilter)) : FString();
}

void FTBDebugWidget_FilterCombo::SetSearchString(const FString& InSearchString)
{
	strncpy_s(SearchFilter, TCHAR_TO_UTF8(*InSearchString), sizeof(SearchFilter) - 1);
	SearchFilter[sizeof(SearchFilter) - 1] = '\0';
}

void FTBDebugWidget_FilterCombo::ClearSearchFilter()
{
	SearchFilter[0] = '\0';
}
