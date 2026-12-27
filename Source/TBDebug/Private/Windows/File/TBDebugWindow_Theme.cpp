// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/File/TBDebugWindow_Theme.h"

#include "TBDebugThemes.h"
#include "Managers/TBDebugThemeManager.h"
#include "Library/TBDebugLibrary.h"
#include "Utils/TBDebugUtils.h"

UTBDebugWindow_Theme::UTBDebugWindow_Theme()
{
	WindowSettings.WindowTitle = "Theme";
	WindowSettings.MenuTitle = "Theme";
	WindowSettings.MenuCategory = "File";
	WindowSettings.MenuTooltip = "ImGui theme manipulation tool";
	WindowSettings.WindowSize = FVector2D(600.0, 650.0);
}

void UTBDebugWindow_Theme::DrawWindowContents()
{
	Super::DrawWindowContents();
	
	if (ImGui::BeginTabBar("##ThemeTabs"))
	{
		if (ImGui::BeginTabItem("Manage"))
		{
			DrawManageTab();
			ImGui::EndTabItem();
		}
		else
		{
			ImGui::SetNextItemSpan();
			SearchFilter.Draw();
		}
		
		if (ImGui::BeginTabItem("Options"))
		{
			DrawOptionsTab();
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Colors"))
		{
			DrawColorsTab();
			ImGui::EndTabItem();
		}

		ImGui::EndTabBar();
	}
}

void UTBDebugWindow_Theme::OnWindowRemoved()
{
	UTBDebugThemeManager* const Themes = FTBDebugLibrary::GetThemeManager();
	if (!IsValid(Themes))
	{
		return;
	}

	Themes->ApplyTheme(Themes->GetActiveThemeName());
}

void UTBDebugWindow_Theme::DrawManageTab()
{
	UTBDebugThemeManager* const Themes = FTBDebugLibrary::GetThemeManager();
	if (!IsValid(Themes))
	{
		return;
	}

	if (ImGui::BeginChild("##OptionsTabContents"))
	{
		ImGui::Spacing();
		ImGui::Text("Select Theme");
		ImGui::Separator();
		ImGui::Spacing();
	
		const TArray<FString> ThemeNames = Themes->GetThemeNames();
		const FString ActiveThemeName = Themes->GetActiveThemeName();
		if (ImGui::BeginCombo("##ThemeNamesCombo", TCHAR_TO_UTF8(*ActiveThemeName)))
		{
			for (const FString ThemeName : ThemeNames)
			{
				if (ImGui::Selectable(TCHAR_TO_UTF8(*ThemeName), ActiveThemeName == ThemeName))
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
		const FString ProposedThemeName = UTF8_TO_TCHAR(NewThemeName);
	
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
				Themes->ApplyTheme(TBDebugThemes::Theme_Unreal);
			}
		}
	}

	ImGui::EndChild();
}

void UTBDebugWindow_Theme::DrawOptionsTab()
{
	const FString SearchString = SearchFilter.ToString();
	const bool bSearchFilterActive = SearchFilter.IsSearchActive();

	if (ImGui::BeginChild("##OptionsTabContents"))
	{
		if (ImGui::BeginTable("##OptionsTable", 2, FTBDebugUtils::DebugTableFlags))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);
				
			ImGui::TableNextRowFirstColumn();
	
			ImGuiStyle& EditingImGuiStyle = ImGui::GetStyle();
			
			const FString FontSizeBaseText = "FontSizeBase";
			if (!bSearchFilterActive || FontSizeBaseText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*FontSizeBaseText));
				ImGui::HoveredTooltip("Base font size for all ImGui text.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##FontSizeBase", &EditingImGuiStyle.FontSizeBase, 1.0f, 100.0f, "%.0f");

				ImGui::TableNextRowFirstColumn();
			}
			
			const FString FontScaleMainText = "FontScaleMain";
			if (!bSearchFilterActive || FontScaleMainText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*FontScaleMainText));
				ImGui::HoveredTooltip("Main font scale factor.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##FontScaleMain", &EditingImGuiStyle.FontScaleMain, 0.5f, 4.0f, "%.2f");

				ImGui::TableNextRowFirstColumn();
			}
			
			const FString FontScaleDpiText = "FontScaleDpi";
			if (!bSearchFilterActive || FontScaleDpiText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*FontScaleDpiText));
				ImGui::HoveredTooltip("Font scale factor based on DPI.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##FontScaleDpi", &EditingImGuiStyle.FontScaleDpi, 0.5f, 4.0f, "%.2f");
	
				ImGui::TableNextRowFirstColumn();
			}

			const FString AlphaText = "Alpha";
			if (!bSearchFilterActive || AlphaText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*AlphaText));
				ImGui::HoveredTooltip("Global alpha value for ImGui elements.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##Alpha", &EditingImGuiStyle.Alpha, 0.0f, 1.0f, "%.2f");

				ImGui::TableNextRowFirstColumn();
			}
		
			const FString DisabledAlphaText = "DisabledAlpha";
			if (!bSearchFilterActive || DisabledAlphaText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*DisabledAlphaText));
				ImGui::HoveredTooltip("Alpha value for disabled ImGui elements.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##DisabledAlpha", &EditingImGuiStyle.DisabledAlpha, 0.0f, 1.0f, "%.2f");

				ImGui::TableNextRowFirstColumn();
			}
			
			const FString WindowPaddingText = "WindowPadding";
			if (!bSearchFilterActive || WindowPaddingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*WindowPaddingText));
				ImGui::HoveredTooltip("Padding within windows.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##WindowPadding", (float*)&EditingImGuiStyle.WindowPadding, 0.0f, 20.0f, "%.0f");

				ImGui::TableNextRowFirstColumn();
			}
		
			const FString WindowRoundingText = "WindowRounding";
			if (!bSearchFilterActive || WindowRoundingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*WindowRoundingText));
				ImGui::HoveredTooltip("Radius of window corners rounding. Set to 0.0f to have rectangular windows.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##WindowRounding", &EditingImGuiStyle.WindowRounding, 0.0f, 12.0f, "%.0f");

				ImGui::TableNextRowFirstColumn();
			}
		
			const FString WindowBorderSizeText = "WindowBorderSize";
			if (!bSearchFilterActive || WindowBorderSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*WindowBorderSizeText));
				ImGui::HoveredTooltip("Thickness of border around windows.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##WindowBorderSize", &EditingImGuiStyle.WindowBorderSize, 0.0f, 1.0f, "%.2f");

				ImGui::TableNextRowFirstColumn();
			}
			
			const FString WindowBorderHoverPaddingText = "WindowBorderHoverPadding";
			if (!bSearchFilterActive || WindowBorderHoverPaddingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*WindowBorderHoverPaddingText));
				ImGui::HoveredTooltip("Hit-testing extent outside/inside resizing border. Also extend determination of hovered window.");
	
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##WindowBorderHoverPadding", &EditingImGuiStyle.WindowBorderHoverPadding, 1.0f, 20.0f, "%.0f");
	
				ImGui::TableNextRowFirstColumn();
			}
		
			const FString WindowMinSizeText = "WindowMinSize";
			if (!bSearchFilterActive || WindowMinSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*WindowMinSizeText));
				ImGui::HoveredTooltip("Minimum window size.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##WindowMinSize", (float*)&EditingImGuiStyle.WindowMinSize, 0.0f, 100.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
	
			const FString WindowTitleAlignText = "WindowTitleAlign";
			if (!bSearchFilterActive || WindowTitleAlignText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*WindowTitleAlignText));
				ImGui::HoveredTooltip("Alignment for windows title bar text.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##WindowTitleAlign", (float*)&EditingImGuiStyle.WindowTitleAlign, 0.0f, 1.0f, "%.2f");
	
				ImGui::TableNextRowFirstColumn();
			}
		
			const FString WindowMenuButtonPositionText = "WindowMenuButtonPosition";
			if (!bSearchFilterActive || WindowMenuButtonPositionText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*WindowMenuButtonPositionText));
				ImGui::HoveredTooltip("Side of the collapsing/docking button in the title bar.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				// ImGuiDir_None is -1, so offset the list index by one. ImGui only accepts None, Left and Right here.
				int32 MenuButtonPositionIndex = static_cast<int32>(EditingImGuiStyle.WindowMenuButtonPosition) + 1;
				if (ImGui::Combo("##WindowMenuButtonPosition", &MenuButtonPositionIndex, "None\0Left\0Right\0"))
				{
					EditingImGuiStyle.WindowMenuButtonPosition = static_cast<ImGuiDir>(MenuButtonPositionIndex - 1);
				}
	
				ImGui::TableNextRowFirstColumn();
			}
		
			const FString ChildRoundingText = "ChildRounding";
			if (!bSearchFilterActive || ChildRoundingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*ChildRoundingText));
				ImGui::HoveredTooltip("Radius of child window corners rounding. Set to 0.0f to have rectangular windows.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##ChildRounding", &EditingImGuiStyle.ChildRounding, 0.0f, 12.0f, "%.0f");
	
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString ChildBorderSizeText = "ChildBorderSize";
			if (!bSearchFilterActive || ChildBorderSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*ChildBorderSizeText));
				ImGui::HoveredTooltip("Thickness of border around child windows.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##ChildBorderSize", &EditingImGuiStyle.ChildBorderSize, 0.0f, 1.0f, "%.2f");
				
				ImGui::TableNextRowFirstColumn();
			}
		
			const FString PopupRoundingText = "PopupRounding";
			if (!bSearchFilterActive || PopupRoundingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*PopupRoundingText));
				ImGui::HoveredTooltip("Radius of popup window corners rounding. (Tooltip windows use WindowRounding)");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##PopupRounding", &EditingImGuiStyle.PopupRounding, 0.0f, 12.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString PopupBorderSizeText = "PopupBorderSize";
			if (!bSearchFilterActive || PopupBorderSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*PopupBorderSizeText));
				ImGui::HoveredTooltip("Thickness of border around popup/tooltip windows.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##PopupBorderSize", &EditingImGuiStyle.PopupBorderSize, 0.0f, 1.0f, "%.2f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString FramePaddingText = "FramePadding";
			if (!bSearchFilterActive || FramePaddingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*FramePaddingText));
				ImGui::HoveredTooltip("Padding within a framed rectangle across most widgets.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##FramePadding", (float*)&EditingImGuiStyle.FramePadding, 0.0f, 20.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
		
			const FString FrameRoundingText = "FrameRounding";
			if (!bSearchFilterActive || FrameRoundingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*FrameRoundingText));
				ImGui::HoveredTooltip("Radius of frame corners rounding across most widgets.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##FrameRounding", &EditingImGuiStyle.FrameRounding, 0.0f, 12.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString FrameBorderSizeText = "FrameBorderSize";
			if (!bSearchFilterActive || FrameBorderSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*FrameBorderSizeText));
				ImGui::HoveredTooltip("Thickness of border around frames.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##FrameBorderSize", &EditingImGuiStyle.FrameBorderSize, 0.0f, 1.0f, "%.2f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString ItemSpacingText = "ItemSpacing";
			if (!bSearchFilterActive || ItemSpacingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*ItemSpacingText));
				ImGui::HoveredTooltip("Horizontal and vertical spacing between widgets/lines.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##ItemSpacing", (float*)&EditingImGuiStyle.ItemSpacing, 0.0f, 20.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString ItemInnerSpacingText = "ItemInnerSpacing";
			if (!bSearchFilterActive || ItemInnerSpacingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*ItemInnerSpacingText));
				ImGui::HoveredTooltip("Horizontal and vertical spacing between within elements of a composed widget. (Like a slider and its label)");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##ItemInnerSpacing", (float*)&EditingImGuiStyle.ItemInnerSpacing, 0.0f, 20.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString CellPaddingText = "CellPadding";
			if (!bSearchFilterActive || CellPaddingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*CellPaddingText));
				ImGui::HoveredTooltip("Padding within a table cell.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##CellPadding", (float*)&EditingImGuiStyle.CellPadding, 0.0f, 20.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString TouchExtraPaddingText = "TouchExtraPadding";
			if (!bSearchFilterActive || TouchExtraPaddingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*TouchExtraPaddingText));
				ImGui::HoveredTooltip("Expand reactive bounding box for touch-based system where touch position is not accurate enough.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##TouchExtraPadding", (float*)&EditingImGuiStyle.TouchExtraPadding, 0.0f, 10.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString IndentSpacingText = "IndentSpacing";
			if (!bSearchFilterActive || IndentSpacingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*IndentSpacingText));
				ImGui::HoveredTooltip("Horizontal indentation when e.g. entering a tree node.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##IndentSpacing", &EditingImGuiStyle.IndentSpacing, 0.0f, 30.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString ColumnsMinSpacingText = "ColumnsMinSpacing";
			if (!bSearchFilterActive || ColumnsMinSpacingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*ColumnsMinSpacingText));
				ImGui::HoveredTooltip("Minimum horizontal spacing between two columns.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##ColumnsMinSpacing", &EditingImGuiStyle.ColumnsMinSpacing, 0.0f, 30.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString ScrollbarSizeText = "ScrollbarSize";
			if (!bSearchFilterActive || ScrollbarSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*ScrollbarSizeText));
				ImGui::HoveredTooltip("Width of the vertical scrollbar, Height of the horizontal scrollbar.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##ScrollbarSize", &EditingImGuiStyle.ScrollbarSize, 1.0f, 20.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString ScrollbarRoundingText = "ScrollbarRounding";
			if (!bSearchFilterActive || ScrollbarRoundingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*ScrollbarRoundingText));
				ImGui::HoveredTooltip("Radius of grab corners for scrollbar.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##ScrollbarRounding", &EditingImGuiStyle.ScrollbarRounding, 0.0f, 12.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString ScrollbarPaddingText = "ScrollbarPadding";
			if (!bSearchFilterActive || ScrollbarPaddingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*ScrollbarPaddingText));
				ImGui::HoveredTooltip("Padding of scrollbar grab within its frame (same for both axes).");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##ScrollbarPadding", &EditingImGuiStyle.ScrollbarPadding, 0.0f, 10.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString GrabMinSizeText = "GrabMinSize";
			if (!bSearchFilterActive || GrabMinSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*GrabMinSizeText));
				ImGui::HoveredTooltip("Minimum width/height of a grab box for slider/scrollbar.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##GrabMinSize", &EditingImGuiStyle.GrabMinSize, 1.0f, 20.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString GrabRoundingText = "GrabRounding";
			if (!bSearchFilterActive || GrabRoundingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*GrabRoundingText));
				ImGui::HoveredTooltip("Radius of grabs corners rounding.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##GrabRounding", &EditingImGuiStyle.GrabRounding, 0.0f, 12.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString  LogSliderDeadzoneText = "LogSliderDeadzone";
			if (!bSearchFilterActive || LogSliderDeadzoneText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*LogSliderDeadzoneText));
				ImGui::HoveredTooltip("The size in pixels of the dead-zone around zero on logarithmic sliders that cross zero.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##LogSliderDeadzone", &EditingImGuiStyle.LogSliderDeadzone, 0.0f, 12.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString ImageRoundingText = "ImageRounding";
			if (!bSearchFilterActive || ImageRoundingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*ImageRoundingText));
				ImGui::HoveredTooltip("Rounding of images drawn with Image().");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##ImageRounding", &EditingImGuiStyle.ImageRounding, 0.0f, 12.0f, "%.0f");

				ImGui::TableNextRowFirstColumn();
			}

			const FString  ImageBorderSizeText = "ImageBorderSize";
			if (!bSearchFilterActive || ImageBorderSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*ImageBorderSizeText));
				ImGui::HoveredTooltip("Thickness of border around Image() calls.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##ImageBorderSize", &EditingImGuiStyle.ImageBorderSize, 0.0f, 12.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString TabRoundingText = "TabRounding";
			if (!bSearchFilterActive || TabRoundingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*TabRoundingText));
				ImGui::HoveredTooltip("Radius of upper corners of a tab.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##TabRounding", &EditingImGuiStyle.TabRounding, 0.0f, 12.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString TabBorderSizeText = "TabBorderSize";
			if (!bSearchFilterActive || TabBorderSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*TabBorderSizeText));
				ImGui::HoveredTooltip("Thickness of border around tabs.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##TabBorderSize", &EditingImGuiStyle.TabBorderSize, 0.0f, 1.0f, "%.2f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString TabMinWidthBaseText = "TabMinWidthBase";
			if (!bSearchFilterActive || TabMinWidthBaseText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*TabMinWidthBaseText));
				ImGui::HoveredTooltip("Minimum tab width, to make tabs larger than their contents. TabBar buttons are not affected.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##TabMinWidthBase", &EditingImGuiStyle.TabMinWidthBase, 1.0f, 500.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString TabMinWidthShrinkText = "TabMinWidthShrink";
			if (!bSearchFilterActive || TabMinWidthShrinkText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*TabMinWidthShrinkText));
				ImGui::HoveredTooltip("Minimum tab width after shrinking, when using ImGuiTabBarFlags_FittingPolicyMixed policy.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##TabMinWidthShrink", &EditingImGuiStyle.TabMinWidthShrink, 1.0f, 500.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString TabCloseButtonMinWidthSelectedText = "TabCloseButtonMinWidthSelected";
			if (!bSearchFilterActive || TabCloseButtonMinWidthSelectedText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*TabCloseButtonMinWidthSelectedText));
				ImGui::HoveredTooltip("-1: always visible. 0.0f: visible when hovered. >0.0f: visible when hovered if minimum width.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##TabCloseButtonMinWidthSelected", &EditingImGuiStyle.TabCloseButtonMinWidthSelected, 
					-1.0f, 100.0f, (EditingImGuiStyle.TabCloseButtonMinWidthSelected < 0.0f) ? "%.0f (Always)" : "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString TabCloseButtonMinWidthUnselectedText = "TabCloseButtonMinWidthUnselected";
			if (!bSearchFilterActive || TabCloseButtonMinWidthUnselectedText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*TabCloseButtonMinWidthUnselectedText));
				ImGui::HoveredTooltip("-1: always visible. 0.0f: visible when hovered. >0.0f: visible when hovered if minimum width.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##TabCloseButtonMinWidthUnselected", &EditingImGuiStyle.TabCloseButtonMinWidthUnselected, 
					-1.0f, 100.0f, (EditingImGuiStyle.TabCloseButtonMinWidthUnselected < 0.0f) ? "%.0f (Always)" : "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString TabBarBorderSizeText = "TabBarBorderSize";
			if (!bSearchFilterActive || TabBarBorderSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*TabBarBorderSizeText));
				ImGui::HoveredTooltip("Thickness of tab-bar separator, which takes on the tab active color to denote focus.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##TabBarBorderSize", &EditingImGuiStyle.TabBarBorderSize,0.0f, 2.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString TabBarOverlineSizeText = "TabBarOverlineSize";
			if (!bSearchFilterActive || TabBarOverlineSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*TabBarOverlineSizeText));
				ImGui::HoveredTooltip("Thickness of tab-bar overline, which highlights the selected tab-bar.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##TabBarOverlineSize", &EditingImGuiStyle.TabBarOverlineSize,0.0f, 3.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString TableAngledHeadersAngleText = "TableAngledHeadersAngle";
			if (!bSearchFilterActive || TableAngledHeadersAngleText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*TableAngledHeadersAngleText));
				ImGui::HoveredTooltip("Angle of angled headers.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderAngle("##TableAngledHeadersAngle", &EditingImGuiStyle.TableAngledHeadersAngle,-50.0f, 50.0f);
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString TableAngledHeadersTextAlignText = "TableAngledHeadersTextAlign";
			if (!bSearchFilterActive || TableAngledHeadersTextAlignText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*TableAngledHeadersTextAlignText));
				ImGui::HoveredTooltip("Alignment of angled headers within the cell.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##TableAngledHeadersTextAlign", (float*)&EditingImGuiStyle.TableAngledHeadersTextAlign, 0.0f, 1.0f, "%.2f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString TreeLinesFlagsText = "TreeLinesFlags";
			if (!bSearchFilterActive || TreeLinesFlagsText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*TreeLinesFlagsText));
				ImGui::HoveredTooltip("Default way to draw lines connecting TreeNode hierarchy.\n[Experimental] Tree lines may not work in all situations (e.g. using a clipper) and may incurs slight traversal overhead.\nImGuiTreeNodeFlags_DrawLinesFull is faster than ImGuiTreeNodeFlags_DrawLinesToNode.");
				
				auto GetTreeLinesFlagsName = [] (ImGuiTreeNodeFlags InFlags)
				{
					switch (InFlags)
					{
						case ImGuiTreeNodeFlags_DrawLinesNone: return "DrawLinesNone";
						case ImGuiTreeNodeFlags_DrawLinesFull: return "DrawLinesFull";
						case ImGuiTreeNodeFlags_DrawLinesToNodes: return "DrawLinesToNodes";
						default: return "";
					}
				};
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				if (ImGui::BeginCombo("##TreeLinesFlags", GetTreeLinesFlagsName(EditingImGuiStyle.TreeLinesFlags)))
				{
					const ImGuiTreeNodeFlags TreeLineOptions[] = 
					{ 
						ImGuiTreeNodeFlags_DrawLinesNone, 
						ImGuiTreeNodeFlags_DrawLinesFull, 
						ImGuiTreeNodeFlags_DrawLinesToNodes 
					};
				
					for (ImGuiTreeNodeFlags TreeLineOption : TreeLineOptions)
					{
						if (ImGui::Selectable(GetTreeLinesFlagsName(TreeLineOption), EditingImGuiStyle.TreeLinesFlags == TreeLineOption))
						{
							EditingImGuiStyle.TreeLinesFlags = TreeLineOption;
						}
					}
		
					ImGui::EndCombo();
				}
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString TreeLinesSizeText = "TreeLinesSize";
			if (!bSearchFilterActive || TreeLinesSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*TreeLinesSizeText));
				ImGui::HoveredTooltip("Thickness of outlines when using ImGuiTreeNodeFlags_DrawLines.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##TreeLinesSize", &EditingImGuiStyle.TreeLinesSize,0.0f, 2.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString TreeLinesRoundingText = "TreeLinesRounding";
			if (!bSearchFilterActive || TreeLinesRoundingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*TreeLinesRoundingText));
				ImGui::HoveredTooltip("Radius of lines connecting child nodes to the vertical line.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##TreeLinesRounding", &EditingImGuiStyle.TreeLinesRounding,0.0f, 12.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}

			const FString MenuItemRoundingText = "MenuItemRounding";
			if (!bSearchFilterActive || MenuItemRoundingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*MenuItemRoundingText));
				ImGui::HoveredTooltip("Radius of menu item rounding.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##MenuItemRounding", &EditingImGuiStyle.MenuItemRounding, 0.0f, 12.0f, "%.0f");

				ImGui::TableNextRowFirstColumn();
			}

			const FString SelectableRoundingText = "SelectableRounding";
			if (!bSearchFilterActive || SelectableRoundingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*SelectableRoundingText));
				ImGui::HoveredTooltip("Radius of selectable rounding. ImGui advises against changing it.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##SelectableRounding", &EditingImGuiStyle.SelectableRounding, 0.0f, 12.0f, "%.0f");

				ImGui::TableNextRowFirstColumn();
			}

			const FString DragDropTargetRoundingText = "DragDropTargetRounding";
			if (!bSearchFilterActive || DragDropTargetRoundingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*DragDropTargetRoundingText));
				ImGui::HoveredTooltip("Radius of the drag and drop target frame.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##DragDropTargetRounding", &EditingImGuiStyle.DragDropTargetRounding,0.0f, 12.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString DragDropTargetBorderSizeText = "DragDropTargetBorderSize";
			if (!bSearchFilterActive || DragDropTargetBorderSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*DragDropTargetBorderSizeText));
				ImGui::HoveredTooltip("Thickness of the drag and drop target border.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##DragDropTargetBorderSize", &EditingImGuiStyle.DragDropTargetBorderSize,0.0f, 2.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString DragDropTargetPaddingText = "DragDropTargetPadding";
			if (!bSearchFilterActive || DragDropTargetPaddingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*DragDropTargetPaddingText));
				ImGui::HoveredTooltip("Size to expand the drag and drop target from actual target item size.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##DragDropTargetPadding", &EditingImGuiStyle.DragDropTargetPadding,0.0f, 10.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString ColorMarkerSizeText = "ColorMarkerSize";
			if (!bSearchFilterActive || ColorMarkerSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*ColorMarkerSizeText));
				ImGui::HoveredTooltip("Size of the R/G/B/A color markers on color edits, drags and sliders.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##ColorMarkerSize", &EditingImGuiStyle.ColorMarkerSize, 0.0f, 8.0f, "%.0f");

				ImGui::TableNextRowFirstColumn();
			}

			const FString ColorButtonPositionText = "ColorButtonPosition";
			if (!bSearchFilterActive || ColorButtonPositionText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*ColorButtonPositionText));
				ImGui::HoveredTooltip("Side of the color button in the ColorEdit4 widget.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::Combo("##ColorButtonPosition", (int*)&EditingImGuiStyle.ColorButtonPosition, "Left\0Right\0");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString ButtonTextAlignText = "ButtonTextAlign";
			if (!bSearchFilterActive || ButtonTextAlignText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*ButtonTextAlignText));
				ImGui::HoveredTooltip("Alignment of button text when button is larger than text.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##ButtonTextAlign", (float*)&EditingImGuiStyle.ButtonTextAlign, 0.0f, 1.0f, "%.2f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString SelectableTextAlignText = "SelectableTextAlign";
			if (!bSearchFilterActive || SelectableTextAlignText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*SelectableTextAlignText));
				ImGui::HoveredTooltip("Alignment of selectable text.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##SelectableTextAlign", (float*)&EditingImGuiStyle.SelectableTextAlign, 0.0f, 1.0f, "%.2f");
			
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString InputTextCursorSizeText = "InputTextCursorSize";
			if (!bSearchFilterActive || InputTextCursorSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*InputTextCursorSizeText));
				ImGui::HoveredTooltip("Thickness of the text cursor in text inputs.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##InputTextCursorSize", &EditingImGuiStyle.InputTextCursorSize,
						1.0f, 8.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp);

				ImGui::TableNextRowFirstColumn();
			}

			const FString SeparatorSizeText = "SeparatorSize";
			if (!bSearchFilterActive || SeparatorSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*SeparatorSizeText));
				ImGui::HoveredTooltip("Thickness of separators.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##SeparatorSize", &EditingImGuiStyle.SeparatorSize,
						1.0f, 10.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp);

				ImGui::TableNextRowFirstColumn();
			}

			const FString SeparatorTextBorderSizeText = "SeparatorTextBorderSize";
			if (!bSearchFilterActive || SeparatorTextBorderSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*SeparatorTextBorderSizeText));
				ImGui::HoveredTooltip("Thickness of border in SeparatorText().");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##SeparatorTextBorderSize", &EditingImGuiStyle.SeparatorTextBorderSize, 0.0f, 10.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString SeparatorTextAlignText = "SeparatorTextAlign";
			if (!bSearchFilterActive || SeparatorTextAlignText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*SeparatorTextAlignText));
				ImGui::HoveredTooltip("Alignment of text within the separator.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##SeparatorTextAlign", (float*)&EditingImGuiStyle.SeparatorTextAlign, 0.0f, 1.0f, "%.2f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString SeparatorTextPaddingText = "SeparatorTextPadding";
			if (!bSearchFilterActive || SeparatorTextPaddingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*SeparatorTextPaddingText));
				ImGui::HoveredTooltip("Horizontal offset of text from each edge of the separator + spacing on other axis.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##SeparatorTextPadding", (float*)&EditingImGuiStyle.SeparatorTextPadding, 0.0f, 40.0f, "%.2f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString DisplayWindowPaddingText = "DisplayWindowPadding";
			if (!bSearchFilterActive || DisplayWindowPaddingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*DisplayWindowPaddingText));
				ImGui::HoveredTooltip("Apply to regular windows: amount which we enforce to keep visible when moving near edges of your screen.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##DisplayWindowPadding", (float*)&EditingImGuiStyle.DisplayWindowPadding, 0.0f, 30.0f, "%.2f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString DisplaySafeAreaPaddingText = "DisplaySafeAreaPadding";
			if (!bSearchFilterActive || DisplaySafeAreaPaddingText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*DisplaySafeAreaPaddingText));
				ImGui::HoveredTooltip("Apply to every windows, menus, popups, tooltips: amount where we avoid displaying contents.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##DisplaySafeAreaPadding", (float*)&EditingImGuiStyle.DisplaySafeAreaPadding, 0.0f, 30.0f, "%.2f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString DockingNodeHasCloseButtonText = "DockingNodeHasCloseButton";
			if (!bSearchFilterActive || DockingNodeHasCloseButtonText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*DockingNodeHasCloseButtonText));
				ImGui::HoveredTooltip("Docking node has their own CloseButton() to close all docked windows.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::Checkbox("##DockingNodeHasCloseButton", &EditingImGuiStyle.DockingNodeHasCloseButton);
				
				ImGui::TableNextRowFirstColumn();
			}
			
			const FString DockingSeparatorSizeText = "DockingSeparatorSize";
			if (!bSearchFilterActive || DockingSeparatorSizeText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*DockingSeparatorSizeText));
				ImGui::HoveredTooltip("Thickness of resizing border between docked windows.");
				
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##DockingSeparatorSize", &EditingImGuiStyle.DockingSeparatorSize, 0.0f, 12.0f, "%.0f");
				
				ImGui::TableNextRowFirstColumn();
			}
			
			ImGuiIO& IO = ImGui::GetIO();
			if (IO.MouseDrawCursor)
			{
				const FString MouseCursorScaleText = "MouseCursorScale";
				if (!bSearchFilterActive || MouseCursorScaleText.Contains(SearchString))
				{
					ImGui::Text(TCHAR_TO_UTF8(*MouseCursorScaleText));
					ImGui::HoveredTooltip("Scale software rendered mouse cursor (when io.MouseDrawCursor is enabled).");
				
					ImGui::TableNextColumn();
					ImGui::SetNextItemSpan();
					ImGui::SliderFloat("##MouseCursorScale", &EditingImGuiStyle.MouseCursorScale, 0.1f, 10.0f, "%.2f");
				
					ImGui::TableNextRowFirstColumn();
				}
			}

			const FString SymbolArrowSizeFactorText = "SymbolArrowSizeFactor";
			if (!bSearchFilterActive || SymbolArrowSizeFactorText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*SymbolArrowSizeFactorText));
				ImGui::HoveredTooltip("Width and height factor of arrows.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat2("##SymbolArrowSizeFactor", (float*)&EditingImGuiStyle.SymbolArrowSizeFactor,
						0.0f, 1.0f, "%.2f");

				ImGui::TableNextRowFirstColumn();
			}

			const FString SymbolArrowThicknessFactorText = "SymbolArrowThicknessFactor";
			if (!bSearchFilterActive || SymbolArrowThicknessFactorText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*SymbolArrowThicknessFactorText));
				ImGui::HoveredTooltip("Thickness factor of arrows. Zero fills the arrow, above zero draws it as lines.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##SymbolArrowThicknessFactor", &EditingImGuiStyle.SymbolArrowThicknessFactor,
						0.0f, 0.5f, "%.2f");

				ImGui::TableNextRowFirstColumn();
			}

			const FString AntiAliasedLinesText = "AntiAliasedLines";
			if (!bSearchFilterActive || AntiAliasedLinesText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*AntiAliasedLinesText));
				ImGui::HoveredTooltip("Smooth the edges of lines and borders.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::Checkbox("##AntiAliasedLines", &EditingImGuiStyle.AntiAliasedLines);

				ImGui::TableNextRowFirstColumn();
			}

			const FString AntiAliasedLineEndsText = "AntiAliasedLineEnds";
			if (!bSearchFilterActive || AntiAliasedLineEndsText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*AntiAliasedLineEndsText));
				ImGui::HoveredTooltip("Smooth the ends of lines and borders. Nicer for thick lines but costs more.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::Checkbox("##AntiAliasedLineEnds", &EditingImGuiStyle.AntiAliasedLineEnds);

				ImGui::TableNextRowFirstColumn();
			}

			const FString AntiAliasedFillText = "AntiAliasedFill";
			if (!bSearchFilterActive || AntiAliasedFillText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*AntiAliasedFillText));
				ImGui::HoveredTooltip("Smooth the edges of filled shapes.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::Checkbox("##AntiAliasedFill", &EditingImGuiStyle.AntiAliasedFill);

				ImGui::TableNextRowFirstColumn();
			}

			const FString CurveTessellationMaxErrorText = "CurveTessellationMaxError";
			if (!bSearchFilterActive || CurveTessellationMaxErrorText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*CurveTessellationMaxErrorText));
				ImGui::HoveredTooltip("Most a drawn curve may be off by, in pixels. Lower is smoother.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##CurveTessellationMaxError", &EditingImGuiStyle.CurveTessellationMaxError,
						0.1f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);

				ImGui::TableNextRowFirstColumn();
			}

			const FString CircleTessellationMaxErrorText = "CircleTessellationMaxError";
			if (!bSearchFilterActive || CircleTessellationMaxErrorText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*CircleTessellationMaxErrorText));
				ImGui::HoveredTooltip("Most a drawn circle or rounded corner may be off by, in pixels. Lower is smoother.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##CircleTessellationMaxError", &EditingImGuiStyle.CircleTessellationMaxError,
						0.1f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);

				ImGui::TableNextRowFirstColumn();
			}

			const FString HoverStationaryDelayText = "HoverStationaryDelay";
			if (!bSearchFilterActive || HoverStationaryDelayText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*HoverStationaryDelayText));
				ImGui::HoveredTooltip("Seconds the mouse must stay still to count as stationary.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##HoverStationaryDelay", &EditingImGuiStyle.HoverStationaryDelay, 0.0f, 2.0f, "%.2f");

				ImGui::TableNextRowFirstColumn();
			}

			const FString HoverDelayShortText = "HoverDelayShort";
			if (!bSearchFilterActive || HoverDelayShortText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*HoverDelayShortText));
				ImGui::HoveredTooltip("Seconds of the short hover delay, which tooltips use by default.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##HoverDelayShort", &EditingImGuiStyle.HoverDelayShort, 0.0f, 2.0f, "%.2f");

				ImGui::TableNextRowFirstColumn();
			}

			const FString HoverDelayNormalText = "HoverDelayNormal";
			if (!bSearchFilterActive || HoverDelayNormalText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*HoverDelayNormalText));
				ImGui::HoveredTooltip("Seconds of the normal hover delay.");

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::SliderFloat("##HoverDelayNormal", &EditingImGuiStyle.HoverDelayNormal, 0.0f, 2.0f, "%.2f");

				ImGui::TableNextRowFirstColumn();
			}

			auto DrawHoverFlags = [] (const char* InID, ImGuiHoveredFlags& OutFlags)
			{
				IMGUI_ID_SCOPE(InID);

				ImGui::CheckboxFlags("DelayNone", &OutFlags, ImGuiHoveredFlags_DelayNone);
				ImGui::CheckboxFlags("DelayShort", &OutFlags, ImGuiHoveredFlags_DelayShort);
				ImGui::CheckboxFlags("DelayNormal", &OutFlags, ImGuiHoveredFlags_DelayNormal);
				ImGui::CheckboxFlags("Stationary", &OutFlags, ImGuiHoveredFlags_Stationary);
				ImGui::CheckboxFlags("NoSharedDelay", &OutFlags, ImGuiHoveredFlags_NoSharedDelay);
			};

			const FString HoverFlagsForTooltipMouseText = "HoverFlagsForTooltipMouse";
			if (!bSearchFilterActive || HoverFlagsForTooltipMouseText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*HoverFlagsForTooltipMouseText));
				ImGui::HoveredTooltip("When a tooltip shows for an item hovered with the mouse.");

				ImGui::TableNextColumn();
				DrawHoverFlags("##HoverFlagsForTooltipMouse", EditingImGuiStyle.HoverFlagsForTooltipMouse);

				ImGui::TableNextRowFirstColumn();
			}

			const FString HoverFlagsForTooltipNavText = "HoverFlagsForTooltipNav";
			if (!bSearchFilterActive || HoverFlagsForTooltipNavText.Contains(SearchString))
			{
				ImGui::Text(TCHAR_TO_UTF8(*HoverFlagsForTooltipNavText));
				ImGui::HoveredTooltip("When a tooltip shows for an item focused with keyboard or gamepad.");

				ImGui::TableNextColumn();
				DrawHoverFlags("##HoverFlagsForTooltipNav", EditingImGuiStyle.HoverFlagsForTooltipNav);

				ImGui::TableNextRowFirstColumn();
			}

			ImGui::EndTable();
		}
	}

	ImGui::EndChild();
}

void UTBDebugWindow_Theme::DrawColorsTab()
{
	const FString SearchString = SearchFilter.ToString();
	const bool bSearchFilterActive = SearchFilter.IsSearchActive();

	if (ImGui::BeginChild("##ColorsTabContents"))
	{
		if (ImGui::BeginTable("##CameraOptionsTable", 2, FTBDebugUtils::DebugTableFlags))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);
		
			ImGuiStyle& EditingImGuiStyle = ImGui::GetStyle();

			for (int i = 0; i < ImGuiCol_COUNT; i++)
			{
				IMGUI_ID_SCOPE(i);
			
				const char* ColorText = ImGui::GetStyleColorName(i);
				const FString ColorString = ANSI_TO_TCHAR(ColorText);
				if (bSearchFilterActive && !ColorString.Contains(SearchString))
				{
					continue;
				}

				ImGui::TableNextRowFirstColumn();

				ImGui::Text(ColorText);
				ImGui::TableNextColumn();
			
				ImGui::SetNextItemSpan();
				ImGui::ColorEdit4("##Color", (float*)&EditingImGuiStyle.Colors[i], ImGuiColorEditFlags_AlphaBar);
			}
		
			ImGui::EndTable();
		}
	}

	ImGui::EndChild();
}
