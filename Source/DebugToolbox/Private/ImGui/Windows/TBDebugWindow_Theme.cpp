// Copyright Lewis Scrivens. All Rights Reserved.

#include "ImGui/Windows/TBDebugWindow_Theme.h"

#include <imgui.h>

#include "ImGui/TBDebugSubsystems.h"
#include "ImGui/TBDebugThemeManager.h"

UTBDebugWindow_Theme::UTBDebugWindow_Theme()
{
	WindowSettings.WindowTitle = "Theme";
	WindowSettings.MenuTitle = "Theme";
	WindowSettings.MenuCategory = "File.Settings";
	WindowSettings.WindowSize = FVector2D(600.0f, 500.0f);
	WindowSettings.MenuTooltip = "ImGui theme manipulation tool";
}

void UTBDebugWindow_Theme::DrawWindowContents()
{
	Super::DrawWindowContents();

	ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
	SearchFilter.Draw();
	
	const FString SearchString = SearchFilter.ToString();
	const bool bSearchFilterActive = SearchFilter.IsSearchActive();
	
	if (ImGui::BeginTabBar("##ThemeTabs"))
	{
		if (ImGui::BeginTabItem("Options"))
		{
			DrawOptions();
			ImGui::EndTabItem();
		}
		
		if (ImGui::BeginTabItem("Sizes"))
		{
			DrawSizes(bSearchFilterActive, SearchString);
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Colors"))
		{
			DrawColors(bSearchFilterActive, SearchString);
			ImGui::EndTabItem();
		}

		ImGui::EndTabBar();
	}
}

void UTBDebugWindow_Theme::Deinitialise()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return;
	}

	UTBDebugThemeManager* const Themes = DebugSubsystem->GetThemeManager();
	if (!IsValid(Themes))
	{
		return;
	}

	Themes->ApplyTheme(Themes->GetActiveThemeName());
}

void UTBDebugWindow_Theme::DrawOptions()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return;
	}

	UTBDebugThemeManager* const Themes = DebugSubsystem->GetThemeManager();
	if (!IsValid(Themes))
	{
		return;
	}

	ImGui::Spacing();
	ImGui::Text("Select Theme");
	ImGui::Separator();
	ImGui::Spacing();
	
	const TArray<FString> ThemeNames = Themes->GetThemeNames();
	const FString ActiveThemeName = Themes->GetActiveThemeName();
	if (ImGui::BeginCombo("##ThemeNamesCombo", TCHAR_TO_ANSI(*ActiveThemeName)))
	{
		for (const FString ThemeName : ThemeNames)
		{
			if (ImGui::Selectable(TCHAR_TO_ANSI(*ThemeName), ActiveThemeName == ThemeName))
			{
				Themes->ApplyTheme(ThemeName);
			}
		}

		ImGui::EndCombo();
	}

	ImGui::Spacing();
	ImGui::Text("Create Theme");
	ImGui::Separator();
	ImGui::Spacing();
	ImGui::InputTextWithHint("##ThemeName", "Enter Theme Name...", NewThemeName, IM_ARRAYSIZE(NewThemeName));
	const FString ProposedThemeName = ANSI_TO_TCHAR(NewThemeName);
	
	ImGui::Spacing();
	if (ImGui::Button("Save"))
	{
		if (Themes->CreateOrOverwriteTheme(ProposedThemeName, ImGui::GetStyle()))
		{
			Themes->ApplyTheme(ProposedThemeName);
		}
	}

	ImGui::SameLine();
	if (ImGui::Button("Delete"))
	{
		Themes->TryDeleteTheme(ProposedThemeName);
		if (ActiveThemeName == ProposedThemeName)
		{
			Themes->ApplyTheme("Unreal");
		}
	}
}

void UTBDebugWindow_Theme::DrawSizes(bool bSearchFilterActive, const FString& SearchString)
{
	if (ImGui::BeginTable("##SizesTable", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);
			
		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		ImGuiStyle& EditingImGuiStyle = ImGui::GetStyle();
		
		const FString AlphaText = "Alpha";
		if (!bSearchFilterActive || AlphaText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*AlphaText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##Alpha", &EditingImGuiStyle.Alpha, 0.0f, 1.0f, "%.2f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
	
		const FString DisabledAlphaText = "DisabledAlpha";
		if (!bSearchFilterActive || DisabledAlphaText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*DisabledAlphaText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##DisabledAlpha", &EditingImGuiStyle.DisabledAlpha, 0.0f, 1.0f, "%.2f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString WindowPaddingText = "WindowPadding";
		if (!bSearchFilterActive || WindowPaddingText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*WindowPaddingText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat2("##WindowPadding", (float*)&EditingImGuiStyle.WindowPadding, 0.0f, 20.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
	
		const FString WindowRoundingText = "WindowRounding";
		if (!bSearchFilterActive || WindowRoundingText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*WindowRoundingText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##WindowRounding", &EditingImGuiStyle.WindowRounding, 0.0f, 12.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
	
		const FString WindowBorderSizeText = "WindowBorderSize";
		if (!bSearchFilterActive || WindowBorderSizeText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*WindowBorderSizeText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##WindowBorderSize", &EditingImGuiStyle.WindowBorderSize, 0.0f, 1.0f, "%.2f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
	
		const FString WindowMinSizeText = "WindowMinSize";
		if (!bSearchFilterActive || WindowMinSizeText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*WindowMinSizeText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat2("##WindowMinSize", (float*)&EditingImGuiStyle.WindowMinSize, 0.0f, 100.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}

		const FString WindowTitleAlignText = "WindowTitleAlign";
		if (!bSearchFilterActive || WindowTitleAlignText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*WindowTitleAlignText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat2("##WindowTitleAlign", (float*)&EditingImGuiStyle.WindowTitleAlign, 0.0f, 1.0f, "%.2f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
	
		const FString WindowMenuButtonPositionText = "WindowMenuButtonPosition";
		if (!bSearchFilterActive || WindowMenuButtonPositionText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*WindowMenuButtonPositionText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::Combo("##WindowMenuButtonPosition", (int*)&EditingImGuiStyle.WindowMenuButtonPosition, "None\0Left\0Right\0Up\0Down");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
	
		const FString ChildRoundingText = "ChildRounding";
		if (!bSearchFilterActive || ChildRoundingText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*ChildRoundingText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##ChildRounding", &EditingImGuiStyle.ChildRounding, 0.0f, 12.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString ChildBorderSizeText = "ChildBorderSize";
		if (!bSearchFilterActive || ChildBorderSizeText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*ChildBorderSizeText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##ChildBorderSize", &EditingImGuiStyle.ChildBorderSize, 0.0f, 1.0f, "%.2f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
	
		const FString PopupRoundingText = "PopupRounding";
		if (!bSearchFilterActive || PopupRoundingText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*PopupRoundingText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##PopupRounding", &EditingImGuiStyle.PopupRounding, 0.0f, 12.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString PopupBorderSizeText = "PopupBorderSize";
		if (!bSearchFilterActive || PopupBorderSizeText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*PopupBorderSizeText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##PopupBorderSize", &EditingImGuiStyle.PopupBorderSize, 0.0f, 1.0f, "%.2f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString FramePaddingText = "FramePadding";
		if (!bSearchFilterActive || FramePaddingText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*FramePaddingText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat2("##FramePadding", (float*)&EditingImGuiStyle.FramePadding, 0.0f, 20.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
	
		const FString FrameRoundingText = "FrameRounding";
		if (!bSearchFilterActive || FrameRoundingText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*FrameRoundingText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##FrameRounding", &EditingImGuiStyle.FrameRounding, 0.0f, 12.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString FrameBorderSizeText = "FrameBorderSize";
		if (!bSearchFilterActive || FrameBorderSizeText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*FrameBorderSizeText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##FrameBorderSize", &EditingImGuiStyle.FrameBorderSize, 0.0f, 1.0f, "%.2f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString ItemSpacingText = "ItemSpacing";
		if (!bSearchFilterActive || ItemSpacingText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*ItemSpacingText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat2("##ItemSpacing", (float*)&EditingImGuiStyle.ItemSpacing, 0.0f, 20.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString ItemInnerSpacingText = "ItemInnerSpacing";
		if (!bSearchFilterActive || ItemInnerSpacingText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*ItemInnerSpacingText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat2("##ItemInnerSpacing", (float*)&EditingImGuiStyle.ItemInnerSpacing, 0.0f, 20.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString CellPaddingText = "CellPadding";
		if (!bSearchFilterActive || CellPaddingText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*CellPaddingText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat2("##CellPadding", (float*)&EditingImGuiStyle.CellPadding, 0.0f, 20.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString IndentSpacingText = "IndentSpacing";
		if (!bSearchFilterActive || IndentSpacingText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*IndentSpacingText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##IndentSpacing", &EditingImGuiStyle.IndentSpacing, 0.0f, 30.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString ColumnsMinSpacingText = "ColumnsMinSpacing";
		if (!bSearchFilterActive || ColumnsMinSpacingText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*ColumnsMinSpacingText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##ColumnsMinSpacing", &EditingImGuiStyle.ColumnsMinSpacing, 0.0f, 30.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString ScrollbarSizeText = "ScrollbarSize";
		if (!bSearchFilterActive || ScrollbarSizeText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*ScrollbarSizeText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##ScrollbarSize", &EditingImGuiStyle.ScrollbarSize, 1.0f, 20.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString ScrollbarRoundingText = "ScrollbarRounding";
		if (!bSearchFilterActive || ScrollbarRoundingText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*ScrollbarRoundingText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##ScrollbarRounding", &EditingImGuiStyle.ScrollbarRounding, 0.0f, 12.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString GrabMinSizeText = "GrabMinSize";
		if (!bSearchFilterActive || GrabMinSizeText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*GrabMinSizeText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##GrabMinSize", &EditingImGuiStyle.GrabMinSize, 1.0f, 20.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString GrabRoundingText = "GrabRounding";
		if (!bSearchFilterActive || GrabRoundingText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*GrabRoundingText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##GrabRounding", &EditingImGuiStyle.GrabRounding, 0.0f, 12.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString TabRoundingText = "TabRounding";
		if (!bSearchFilterActive || TabRoundingText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*TabRoundingText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##TabRounding", &EditingImGuiStyle.TabRounding, 0.0f, 12.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString TabBorderSizeText = "TabBorderSize";
		if (!bSearchFilterActive || TabBorderSizeText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*TabBorderSizeText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##TabBorderSize", &EditingImGuiStyle.TabBorderSize, 0.0f, 1.0f, "%.2f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString TabMinWidthForCloseButtonText = "TabMinWidthForCloseButton";
		if (!bSearchFilterActive || TabMinWidthForCloseButtonText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*TabMinWidthForCloseButtonText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat("##TabMinWidthForCloseButton", &EditingImGuiStyle.TabMinWidthForCloseButton, 0.0f, 20.0f, "%.0f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString ColorButtonPositionText = "ColorButtonPosition";
		if (!bSearchFilterActive || ColorButtonPositionText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*ColorButtonPositionText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::Combo("##ColorButtonPosition", (int*)&EditingImGuiStyle.ColorButtonPosition, "Left\0Right\0");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString ButtonTextAlignText = "ButtonTextAlign";
		if (!bSearchFilterActive || ButtonTextAlignText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*ButtonTextAlignText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat2("##ButtonTextAlign", (float*)&EditingImGuiStyle.ButtonTextAlign, 0.0f, 1.0f, "%.2f");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}
		
		const FString SelectableTextAlignText = "SelectableTextAlign";
		if (!bSearchFilterActive || SelectableTextAlignText.Contains(SearchString))
		{
			ImGui::Text(TCHAR_TO_ANSI(*SelectableTextAlignText));
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::SliderFloat2("##SelectableTextAlign", (float*)&EditingImGuiStyle.SelectableTextAlign, 0.0f, 1.0f, "%.2f");
		}
		
		ImGui::EndTable();
	}
}

void UTBDebugWindow_Theme::DrawColors(bool bSearchFilterActive, const FString& SearchString)
{
	if (ImGui::BeginTable("##CameraOptionsTable", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);
		
		ImGuiStyle& EditingImGuiStyle = ImGui::GetStyle();

		for (int i = 0; i < ImGuiCol_COUNT; i++)
		{
			const char* ColorText = ImGui::GetStyleColorName(i);
			const FString ColorString = ANSI_TO_TCHAR(ColorText);
			if (bSearchFilterActive && !ColorString.Contains(SearchString))
			{
				continue;
			}

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			ImGui::Text(ColorText);
			ImGui::TableNextColumn();
		
			ImGui::PushID(i);
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::ColorEdit4("##Color", (float*)&EditingImGuiStyle.Colors[i], ImGuiColorEditFlags_AlphaBar);
			ImGui::PopID();
		}
		
		ImGui::EndTable();
	}
}