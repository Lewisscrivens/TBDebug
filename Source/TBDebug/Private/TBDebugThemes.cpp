// Copyright Lewis Scrivens. All Rights Reserved.

#include "TBDebugThemes.h"

#include <Styling/StyleColors.h>

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
THIRD_PARTY_INCLUDES_END

namespace TBDebugThemes
{
	const FString Theme_Default = "Default";
	const FString Theme_Unreal = "Unreal";
	const FString Theme_Amber = "Amber";
	const FString Theme_Amethyst = "Amethyst";
	const FString Theme_Charcoal = "Charcoal";
	const FString Theme_Crimson = "Crimson";
	const FString Theme_Cyberpunk = "Cyberpunk";
	const FString Theme_DarkForest = "Dark Forest";
	const FString Theme_DeepOcean = "Deep Ocean";
	const FString Theme_Dracula = "Dracula";
	const FString Theme_Forest = "Forest";
	const FString Theme_HalfLife = "Half Life";
	const FString Theme_HotDog = "Hot Dog";
	const FString Theme_Mist = "Mist";
	const FString Theme_Mocha = "Mocha";
	const FString Theme_Neon = "Neon";
	const FString Theme_Paper = "Paper";
	const FString Theme_Purple = "Purple";
	const FString Theme_Rose = "Rose";
	const FString Theme_Ruby = "Ruby";
	const FString Theme_Sapphire = "Sapphire";
	const FString Theme_Steel = "Steel";
	const FString Theme_WindowsTerminal = "Windows Terminal";
	const FString Theme_WindowsXP = "Windows XP";

	/// @brief Set a style to ImGui's own look with the debugger's additions.
	static void ApplyDefaultTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.TreeLinesFlags = ImGuiTreeNodeFlags_DrawLinesToNodes;
	}

	/// @brief Set a style to match the Unreal editor.
	static void ApplyUnrealTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.FontSizeBase = 0.0f;
		OutStyle.FontScaleMain = 1.0f;
		OutStyle.FontScaleDpi = 1.0f;
		OutStyle.Alpha = 1.0f;
		OutStyle.DisabledAlpha = 0.4f;
		OutStyle.WindowPadding = ImVec2(6.0f, 6.0f);
		OutStyle.WindowRounding = 0.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.WindowBorderHoverPadding = 4.0f;
		OutStyle.WindowMinSize = ImVec2(32.0f, 32.0f);
		OutStyle.WindowTitleAlign = ImVec2(0.0f, 0.5f);
		OutStyle.WindowMenuButtonPosition = ImGuiDir_Left;
		OutStyle.ChildRounding = 0.0f;
		OutStyle.ChildBorderSize = 1.0f;
		OutStyle.PopupRounding = 0.0f;
		OutStyle.PopupBorderSize = 1.0f;
		OutStyle.FramePadding = ImVec2(4.0f, 2.0f);
		OutStyle.FrameRounding = 4.0f;
		OutStyle.FrameBorderSize = 0.0f;
		OutStyle.ItemSpacing = ImVec2(8.0f, 4.0f);
		OutStyle.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
		OutStyle.CellPadding = ImVec2(4.0f, 3.0f);
		OutStyle.IndentSpacing = 21.0f;
		OutStyle.ColumnsMinSpacing = 6.0f;
		OutStyle.ScrollbarSize = 12.0f;
		OutStyle.ScrollbarRounding = 4.0f;
		OutStyle.ScrollbarPadding = 2.0f;
		OutStyle.GrabMinSize = 6.0f;
		OutStyle.GrabRounding = 1.0f;
		OutStyle.TabRounding = 2.0f;
		OutStyle.TabBorderSize = 0.0f;
		OutStyle.ImageBorderSize = 0.0f;
		OutStyle.TabMinWidthBase = 1.0f;
		OutStyle.TabMinWidthShrink = 80.0f;
		OutStyle.TabCloseButtonMinWidthSelected = -1.0f;
		OutStyle.TabCloseButtonMinWidthUnselected = 0.0f;
		OutStyle.ColorButtonPosition = ImGuiDir_Right;
		OutStyle.ButtonTextAlign = ImVec2(0.5f, 0.5f);
		OutStyle.SelectableTextAlign = ImVec2(0.0f, 0.0f);
		OutStyle.TreeLinesFlags = ImGuiTreeNodeFlags_DrawLinesToNodes;
	
		auto GetEditorColor = [] (EStyleColor InColor, float InAlpha = 1.0f)
		{
			// ImGui doesn't convert colors, so convert the editor's linear color back to sRGB.
			ImVec4 Color = ImGui::ToImVec4(USlateThemeManager::Get().GetColor(InColor).ToFColor(true));
			Color.w *= InAlpha;
			return Color;
		};
	
		constexpr ImVec4 Transparent = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
		const ImVec4 Background = GetEditorColor(EStyleColor::Background);
		const ImVec4 Input = GetEditorColor(EStyleColor::Input);
		const ImVec4 Recessed = GetEditorColor(EStyleColor::Recessed);
		const ImVec4 Panel = GetEditorColor(EStyleColor::Panel);
		const ImVec4 WindowBorder = GetEditorColor(EStyleColor::WindowBorder);
		const ImVec4 Hover = GetEditorColor(EStyleColor::Hover);
		const ImVec4 Hover2 = GetEditorColor(EStyleColor::Hover2);
		const ImVec4 Primary = GetEditorColor(EStyleColor::Primary);
		const ImVec4 PrimaryHover = GetEditorColor(EStyleColor::PrimaryHover);
		const ImVec4 Select = GetEditorColor(EStyleColor::Select);
		const ImVec4 Highlight = GetEditorColor(EStyleColor::Highlight);
		const ImVec4 Foreground = GetEditorColor(EStyleColor::Foreground);
		const ImVec4 ForegroundHover = GetEditorColor(EStyleColor::ForegroundHover);
		const ImVec4 AccentBlue = GetEditorColor(EStyleColor::AccentBlue);
	
		OutStyle.Colors[ImGuiCol_Text] = Foreground;
		OutStyle.Colors[ImGuiCol_TextDisabled] = Foreground * 0.6f;
		OutStyle.Colors[ImGuiCol_WindowBg] = Panel;
		OutStyle.Colors[ImGuiCol_ChildBg] = Panel;
		OutStyle.Colors[ImGuiCol_PopupBg] = Panel * 1.1f;
		OutStyle.Colors[ImGuiCol_Border] = WindowBorder;
		OutStyle.Colors[ImGuiCol_BorderShadow] = Transparent;
		OutStyle.Colors[ImGuiCol_FrameBg] = Input;
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = Hover;
		OutStyle.Colors[ImGuiCol_FrameBgActive] = Recessed;
		OutStyle.Colors[ImGuiCol_TitleBg] = Background;
		OutStyle.Colors[ImGuiCol_TitleBgActive] = Background;
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = Background;
		OutStyle.Colors[ImGuiCol_MenuBarBg] = Background;
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = Transparent;
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = Hover;
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = Hover2;
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = Hover2;
		OutStyle.Colors[ImGuiCol_CheckMark] = Primary;
		OutStyle.Colors[ImGuiCol_CheckboxSelectedBg] = Input;
		OutStyle.Colors[ImGuiCol_SliderGrab] = Hover;
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = Hover2;
		OutStyle.Colors[ImGuiCol_Button] = Hover;
		OutStyle.Colors[ImGuiCol_ButtonHovered] = Hover2;
		OutStyle.Colors[ImGuiCol_ButtonActive] = Hover * 0.6f;
		OutStyle.Colors[ImGuiCol_Header] = Hover;
		OutStyle.Colors[ImGuiCol_HeaderHovered] = Hover2;
		OutStyle.Colors[ImGuiCol_HeaderActive] = Hover * 0.6f;
		OutStyle.Colors[ImGuiCol_Separator] = Hover;
		OutStyle.Colors[ImGuiCol_SeparatorHovered] = Hover2;
		OutStyle.Colors[ImGuiCol_SeparatorActive] = Hover * 0.6f;
		OutStyle.Colors[ImGuiCol_ResizeGrip] = Transparent;
		OutStyle.Colors[ImGuiCol_ResizeGripHovered] = Hover2;
		OutStyle.Colors[ImGuiCol_ResizeGripActive] = Hover * 0.5f;
		OutStyle.Colors[ImGuiCol_InputTextCursor] = ForegroundHover;
		OutStyle.Colors[ImGuiCol_Tab] = Transparent;
		OutStyle.Colors[ImGuiCol_TabHovered] = Hover2;
		OutStyle.Colors[ImGuiCol_TabSelected] = Hover;
		OutStyle.Colors[ImGuiCol_TabSelectedOverline] = Primary;
		OutStyle.Colors[ImGuiCol_TabDimmed] = Transparent;
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = Panel;
		OutStyle.Colors[ImGuiCol_TabDimmedSelectedOverline] = Transparent;
		OutStyle.Colors[ImGuiCol_DockingPreview] = GetEditorColor(EStyleColor::Primary, 0.7f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = Background;
		OutStyle.Colors[ImGuiCol_PlotLines] = Foreground;
		OutStyle.Colors[ImGuiCol_PlotLinesHovered] = ForegroundHover;
		OutStyle.Colors[ImGuiCol_PlotHistogram] = PrimaryHover;
		OutStyle.Colors[ImGuiCol_PlotHistogramHovered] = AccentBlue;
		OutStyle.Colors[ImGuiCol_TableHeaderBg] = Hover * 0.8f;
		OutStyle.Colors[ImGuiCol_TableBorderStrong] = Recessed;
		OutStyle.Colors[ImGuiCol_TableBorderLight] = Recessed;
		OutStyle.Colors[ImGuiCol_TableRowBg] = Panel;
		OutStyle.Colors[ImGuiCol_TableRowBgAlt] = Panel * 0.75f;
		OutStyle.Colors[ImGuiCol_TextLink] = AccentBlue;
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = Highlight;
		OutStyle.Colors[ImGuiCol_TreeLines] = Foreground;
		OutStyle.Colors[ImGuiCol_DragDropTarget] = Select;
		OutStyle.Colors[ImGuiCol_DragDropTargetBg] = Transparent;
		OutStyle.Colors[ImGuiCol_UnsavedMarker] = Foreground;
		OutStyle.Colors[ImGuiCol_NavCursor] = Primary;
		OutStyle.Colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.0f, 1.0f, 1.0f, 0.6f);
		OutStyle.Colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.8f, 0.8f, 0.8f, 0.2f);
		OutStyle.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.8f, 0.8f, 0.8f, 0.34f);
	}

	/// @brief Set a style to the Amber theme.
	static void ApplyAmberTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowPadding = ImVec2(8.0f, 8.0f);
		OutStyle.FramePadding = ImVec2(5.0f, 3.0f);
		OutStyle.CellPadding = ImVec2(6.0f, 4.0f);
		OutStyle.ItemSpacing = ImVec2(6.0f, 4.0f);
		OutStyle.ScrollbarSize = 12.0f;
		OutStyle.GrabMinSize = 10.0f;
		OutStyle.WindowRounding = 2.0f;
		OutStyle.ChildRounding = 2.0f;
		OutStyle.FrameRounding = 2.0f;
		OutStyle.PopupRounding = 2.0f;
		OutStyle.ScrollbarRounding = 2.0f;
		OutStyle.GrabRounding = 2.0f;
		OutStyle.TabRounding = 2.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(1.00f, 0.95f, 0.80f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.50f, 0.45f, 0.30f, 1.00f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.07f, 0.07f, 0.06f, 1.00f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.09f, 0.09f, 0.08f, 1.00f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.07f, 0.06f, 0.96f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.30f, 0.25f, 0.10f, 0.80f);
		OutStyle.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.15f, 0.14f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.25f, 0.22f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.35f, 0.30f, 0.15f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.12f, 0.11f, 0.08f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.20f, 0.18f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.05f, 0.05f, 0.04f, 1.00f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.12f, 0.11f, 0.08f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.05f, 0.05f, 0.04f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.35f, 0.30f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.45f, 0.40f, 0.15f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.55f, 0.50f, 0.20f, 1.00f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.95f, 0.80f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.70f, 0.60f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.95f, 0.80f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.30f, 0.25f, 0.05f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.45f, 0.38f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.60f, 0.50f, 0.15f, 1.00f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.30f, 0.25f, 0.05f, 1.00f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.45f, 0.38f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.60f, 0.50f, 0.15f, 1.00f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.15f, 0.14f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.45f, 0.38f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.35f, 0.30f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmed] = ImVec4(0.08f, 0.08f, 0.07f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.15f, 0.14f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableHeaderBg] = ImVec4(0.18f, 0.16f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.35f, 0.30f, 0.15f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.25f, 0.20f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.00f, 1.00f, 1.00f, 0.03f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.95f, 0.80f, 0.10f, 0.25f);
		OutStyle.Colors[ImGuiCol_DragDropTarget] = ImVec4(1.00f, 0.85f, 0.00f, 0.90f);
		OutStyle.Colors[ImGuiCol_NavCursor] = ImVec4(0.95f, 0.80f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = ImVec4(0.95f, 0.80f, 0.10f, 0.40f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.07f, 0.07f, 0.06f, 1.00f);
	}

	/// @brief Set a style to the Amethyst theme.
	static void ApplyAmethystTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowPadding = ImVec2(8.0f, 8.0f);
		OutStyle.FramePadding = ImVec2(5.0f, 3.0f);
		OutStyle.CellPadding = ImVec2(6.0f, 4.0f);
		OutStyle.ItemSpacing = ImVec2(6.0f, 4.0f);
		OutStyle.ItemInnerSpacing = ImVec2(6.0f, 4.0f);
		OutStyle.ScrollbarSize = 13.0f;
		OutStyle.GrabMinSize = 10.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.ChildBorderSize = 1.0f;
		OutStyle.PopupBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;
		OutStyle.WindowRounding = 4.0f;
		OutStyle.ChildRounding = 3.0f;
		OutStyle.FrameRounding = 3.0f;
		OutStyle.PopupRounding = 3.0f;
		OutStyle.ScrollbarRounding = 9.0f;
		OutStyle.GrabRounding = 3.0f;
		OutStyle.TabRounding = 3.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.92f, 0.90f, 0.95f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.55f, 0.50f, 0.60f, 1.00f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.09f, 0.07f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.11f, 0.09f, 0.14f, 1.00f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.09f, 0.07f, 0.12f, 0.96f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.25f, 0.20f, 0.35f, 0.80f);
		OutStyle.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.15f, 0.12f, 0.22f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.25f, 0.20f, 0.38f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.35f, 0.25f, 0.55f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.12f, 0.09f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.20f, 0.14f, 0.32f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.07f, 0.05f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.12f, 0.09f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.07f, 0.05f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.25f, 0.20f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.35f, 0.30f, 0.50f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.45f, 0.40f, 0.65f, 1.00f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.65f, 0.45f, 0.95f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.50f, 0.35f, 0.75f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.65f, 0.45f, 0.95f, 1.00f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.25f, 0.20f, 0.40f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.38f, 0.28f, 0.62f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.50f, 0.35f, 0.80f, 1.00f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.25f, 0.20f, 0.40f, 1.00f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.38f, 0.28f, 0.62f, 1.00f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.50f, 0.35f, 0.80f, 1.00f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.15f, 0.12f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.38f, 0.28f, 0.62f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.28f, 0.20f, 0.45f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmed] = ImVec4(0.10f, 0.08f, 0.15f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.15f, 0.12f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableHeaderBg] = ImVec4(0.18f, 0.15f, 0.28f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.25f, 0.20f, 0.40f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.20f, 0.15f, 0.30f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.00f, 1.00f, 1.00f, 0.04f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.50f, 0.35f, 0.80f, 0.35f);
		OutStyle.Colors[ImGuiCol_DragDropTarget] = ImVec4(0.80f, 0.65f, 1.00f, 0.95f);
		OutStyle.Colors[ImGuiCol_NavCursor] = ImVec4(0.60f, 0.45f, 0.90f, 1.00f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = ImVec4(0.50f, 0.35f, 0.80f, 0.50f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.09f, 0.07f, 0.12f, 1.00f);
	}

	/// @brief Set a style to the Charcoal theme.
	static void ApplyCharcoalTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.FrameBorderSize = 1.0f;
		OutStyle.FrameRounding = 2.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.PopupBorderSize = 1.0f;
		OutStyle.ScrollbarSize = 12.0f;
		OutStyle.ScrollbarRounding = 2.0f;
		OutStyle.GrabMinSize = 7.0f;
		OutStyle.GrabRounding = 2.0f;
		OutStyle.TabBorderSize = 1.0f;
		OutStyle.TabRounding = 2.0f;
		OutStyle.WindowPadding = ImVec2(5.0f, 5.0f);
		OutStyle.FramePadding = ImVec2(4.0f, 3.0f);
		OutStyle.ItemSpacing = ImVec2(6.0f, 4.0f);
		OutStyle.ItemInnerSpacing = ImVec2(4.0f, 4.0f);

		constexpr ImVec4 Background = ImVec4(0.10f, 0.105f, 0.11f, 1.00f);
		constexpr ImVec4 LightBackground = ImVec4(0.15f, 0.16f, 0.17f, 1.00f);
		constexpr ImVec4 Panel = ImVec4(0.17f, 0.18f, 0.19f, 1.00f);
		constexpr ImVec4 PanelHover = ImVec4(0.20f, 0.22f, 0.24f, 1.00f);
		constexpr ImVec4 PanelActive = ImVec4(0.23f, 0.26f, 0.29f, 1.00f);
		constexpr ImVec4 Text = ImVec4(0.86f, 0.87f, 0.88f, 1.00f);
		constexpr ImVec4 TextDisabled = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
		constexpr ImVec4 Border = ImVec4(0.14f, 0.16f, 0.18f, 1.00f);

		OutStyle.Colors[ImGuiCol_Text] = Text;
		OutStyle.Colors[ImGuiCol_TextDisabled] = TextDisabled;
		OutStyle.Colors[ImGuiCol_WindowBg] = Background;
		OutStyle.Colors[ImGuiCol_ChildBg] = Background;
		OutStyle.Colors[ImGuiCol_PopupBg] = Background;
		OutStyle.Colors[ImGuiCol_Border] = Border;
		OutStyle.Colors[ImGuiCol_BorderShadow] = Border;
		OutStyle.Colors[ImGuiCol_Header] = Panel;
		OutStyle.Colors[ImGuiCol_HeaderHovered] = PanelHover;
		OutStyle.Colors[ImGuiCol_HeaderActive] = PanelActive;
		OutStyle.Colors[ImGuiCol_Button] = Panel;
		OutStyle.Colors[ImGuiCol_ButtonHovered] = PanelHover;
		OutStyle.Colors[ImGuiCol_ButtonActive] = PanelActive;
		OutStyle.Colors[ImGuiCol_FrameBg] = LightBackground;
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = PanelHover;
		OutStyle.Colors[ImGuiCol_FrameBgActive] = PanelActive;
		OutStyle.Colors[ImGuiCol_Tab] = Panel;
		OutStyle.Colors[ImGuiCol_TabHovered] = PanelHover;
		OutStyle.Colors[ImGuiCol_TabSelected] = PanelActive;
		OutStyle.Colors[ImGuiCol_TabDimmed] = Panel;
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = PanelHover;
		OutStyle.Colors[ImGuiCol_TitleBg] = Background;
		OutStyle.Colors[ImGuiCol_TitleBgActive] = Background;
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = Background;
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = Background;
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = Panel;
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = PanelHover;
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = PanelActive;
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = PanelHover;
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = PanelActive;
		OutStyle.Colors[ImGuiCol_ResizeGrip] = Panel;
		OutStyle.Colors[ImGuiCol_ResizeGripHovered] = PanelHover;
		OutStyle.Colors[ImGuiCol_ResizeGripActive] = PanelActive;
		OutStyle.Colors[ImGuiCol_Separator] = Border;
		OutStyle.Colors[ImGuiCol_SeparatorHovered] = PanelHover;
		OutStyle.Colors[ImGuiCol_SeparatorActive] = PanelActive;
		OutStyle.Colors[ImGuiCol_PlotLines] = Text;
		OutStyle.Colors[ImGuiCol_PlotLinesHovered] = PanelActive;
		OutStyle.Colors[ImGuiCol_PlotHistogram] = Text;
		OutStyle.Colors[ImGuiCol_PlotHistogramHovered] = PanelActive;
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = PanelActive;
		OutStyle.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.10f, 0.105f, 0.11f, 0.5f);
		OutStyle.Colors[ImGuiCol_TableHeaderBg] = Panel;
		OutStyle.Colors[ImGuiCol_TableBorderStrong] = Border;
		OutStyle.Colors[ImGuiCol_TableBorderLight] = Border;
		OutStyle.Colors[ImGuiCol_TableRowBg] = Background;
		OutStyle.Colors[ImGuiCol_TableRowBgAlt] = LightBackground;
	}

	/// @brief Set a style to the Crimson theme.
	static void ApplyCrimsonTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowPadding = ImVec2(10.0f, 10.0f);
		OutStyle.FramePadding = ImVec2(5.0f, 3.0f);
		OutStyle.ItemSpacing = ImVec2(8.0f, 4.0f);
		OutStyle.ScrollbarSize = 13.0f;
		OutStyle.GrabMinSize = 10.0f;
		OutStyle.WindowRounding = 3.0f;
		OutStyle.FrameRounding = 2.0f;
		OutStyle.PopupRounding = 2.0f;
		OutStyle.ScrollbarRounding = 12.0f;
		OutStyle.GrabRounding = 2.0f;
		OutStyle.TabRounding = 3.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(1.00f, 0.90f, 0.90f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.50f, 0.40f, 0.40f, 1.00f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.08f, 0.07f, 0.07f, 1.00f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.10f, 0.09f, 0.09f, 1.00f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.08f, 0.07f, 0.07f, 0.96f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.25f, 0.15f, 0.15f, 0.80f);
		OutStyle.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.15f, 0.10f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.25f, 0.15f, 0.15f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.35f, 0.20f, 0.20f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.12f, 0.08f, 0.08f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.25f, 0.10f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.05f, 0.05f, 0.05f, 1.00f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.12f, 0.08f, 0.08f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.05f, 0.05f, 0.05f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.25f, 0.12f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.35f, 0.15f, 0.15f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.45f, 0.20f, 0.20f, 1.00f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.85f, 0.15f, 0.15f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.60f, 0.12f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.85f, 0.15f, 0.15f, 1.00f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.30f, 0.12f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.50f, 0.18f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.70f, 0.25f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.30f, 0.12f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.50f, 0.18f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.70f, 0.25f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.15f, 0.10f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.50f, 0.18f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.35f, 0.12f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotLines] = ImVec4(0.85f, 0.20f, 0.20f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.85f, 0.15f, 0.15f, 0.35f);
		OutStyle.Colors[ImGuiCol_NavCursor] = ImVec4(0.85f, 0.15f, 0.15f, 1.00f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = ImVec4(0.85f, 0.15f, 0.15f, 0.40f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.08f, 0.07f, 0.07f, 1.00f);
	}

	/// @brief Set a style to the Cyberpunk theme.
	static void ApplyCyberpunkTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowPadding = ImVec2(10.0f, 10.0f);
		OutStyle.FramePadding = ImVec2(6.0f, 4.0f);
		OutStyle.ItemSpacing = ImVec2(8.0f, 4.0f);
		OutStyle.ScrollbarSize = 13.0f;
		OutStyle.GrabMinSize = 10.0f;
		OutStyle.WindowRounding = 0.0f;
		OutStyle.FrameRounding = 0.0f;
		OutStyle.PopupRounding = 0.0f;
		OutStyle.ScrollbarRounding = 0.0f;
		OutStyle.GrabRounding = 0.0f;
		OutStyle.TabRounding = 0.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;
		OutStyle.PopupBorderSize = 1.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.00f, 1.00f, 0.62f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.20f, 0.40f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.02f, 0.02f, 0.04f, 1.00f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.02f, 0.02f, 0.04f, 0.00f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.02f, 0.02f, 0.04f, 0.98f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(1.00f, 0.00f, 0.25f, 0.60f);
		OutStyle.Colors[ImGuiCol_BorderShadow] = ImVec4(1.00f, 0.00f, 0.25f, 0.20f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.05f, 0.05f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(1.00f, 0.00f, 0.25f, 0.20f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(1.00f, 0.00f, 0.25f, 0.40f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.02f, 0.02f, 0.04f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.05f, 0.05f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.02f, 0.02f, 0.04f, 1.00f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.05f, 0.05f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.02f, 0.02f, 0.04f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(1.00f, 0.93f, 0.04f, 0.60f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(1.00f, 0.93f, 0.04f, 0.80f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(1.00f, 0.93f, 0.04f, 1.00f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(1.00f, 0.93f, 0.04f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(1.00f, 0.00f, 0.25f, 0.80f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(1.00f, 0.00f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.00f, 1.00f, 0.62f, 0.20f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.00f, 1.00f, 0.62f, 0.50f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.00f, 1.00f, 0.62f, 1.00f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(1.00f, 0.00f, 0.25f, 0.30f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(1.00f, 0.00f, 0.25f, 0.50f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(1.00f, 0.00f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.05f, 0.05f, 0.10f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(1.00f, 0.00f, 0.25f, 0.80f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.80f, 0.00f, 0.20f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(1.00f, 0.93f, 0.04f, 0.30f);
		OutStyle.Colors[ImGuiCol_NavCursor] = ImVec4(1.00f, 0.00f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = ImVec4(0.00f, 1.00f, 0.62f, 0.40f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.02f, 0.02f, 0.04f, 1.00f);
	}

	/// @brief Set a style to the Dark Forest theme.
	static void ApplyDarkForestTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowPadding = ImVec2(10.0f, 10.0f);
		OutStyle.FramePadding = ImVec2(8.0f, 5.0f);
		OutStyle.ItemSpacing = ImVec2(8.0f, 6.0f);
		OutStyle.ItemInnerSpacing = ImVec2(7.0f, 5.0f);
		OutStyle.ScrollbarSize = 14.0f;
		OutStyle.GrabMinSize = 10.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;
		OutStyle.TabBorderSize = 0.0f;
		OutStyle.WindowRounding = 4.0f;
		OutStyle.ChildRounding = 4.0f;
		OutStyle.FrameRounding = 3.0f;
		OutStyle.PopupRounding = 3.0f;
		OutStyle.ScrollbarRounding = 4.0f;
		OutStyle.GrabRounding = 3.0f;
		OutStyle.TabRounding = 3.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.812f, 0.941f, 0.686f, 1.000f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.420f, 0.522f, 0.357f, 1.000f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.051f, 0.078f, 0.063f, 1.000f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.078f, 0.118f, 0.094f, 0.900f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.051f, 0.078f, 0.063f, 0.980f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.180f, 0.247f, 0.204f, 1.000f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.078f, 0.118f, 0.094f, 1.000f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.259f, 0.706f, 0.463f, 0.220f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.259f, 0.706f, 0.463f, 0.360f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.078f, 0.118f, 0.094f, 1.000f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.180f, 0.247f, 0.204f, 1.000f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.078f, 0.118f, 0.094f, 1.000f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.051f, 0.078f, 0.063f, 0.800f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.180f, 0.247f, 0.204f, 0.900f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.259f, 0.706f, 0.463f, 0.600f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.259f, 0.706f, 0.463f, 0.850f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.259f, 0.706f, 0.463f, 1.000f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.259f, 0.706f, 0.463f, 0.850f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.259f, 0.706f, 0.463f, 1.000f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.259f, 0.706f, 0.463f, 0.230f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.259f, 0.706f, 0.463f, 0.420f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.259f, 0.706f, 0.463f, 0.650f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.259f, 0.706f, 0.463f, 0.220f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.259f, 0.706f, 0.463f, 0.420f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.259f, 0.706f, 0.463f, 0.650f);
		OutStyle.Colors[ImGuiCol_Separator] = ImVec4(0.180f, 0.247f, 0.204f, 1.000f);
		OutStyle.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.259f, 0.706f, 0.463f, 0.550f);
		OutStyle.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.259f, 0.706f, 0.463f, 0.750f);
		OutStyle.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.259f, 0.706f, 0.463f, 0.250f);
		OutStyle.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.259f, 0.706f, 0.463f, 0.500f);
		OutStyle.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.259f, 0.706f, 0.463f, 0.700f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.078f, 0.118f, 0.094f, 1.000f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.259f, 0.706f, 0.463f, 0.320f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.259f, 0.706f, 0.463f, 0.240f);
		OutStyle.Colors[ImGuiCol_TabDimmed] = ImVec4(0.078f, 0.118f, 0.094f, 1.000f);
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.259f, 0.706f, 0.463f, 0.180f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = ImVec4(0.259f, 0.706f, 0.463f, 0.320f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.051f, 0.078f, 0.063f, 1.000f);
		OutStyle.Colors[ImGuiCol_TableHeaderBg] = ImVec4(0.078f, 0.118f, 0.094f, 1.000f);
		OutStyle.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.180f, 0.247f, 0.204f, 1.000f);
		OutStyle.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.180f, 0.247f, 0.204f, 0.450f);
		OutStyle.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(0.078f, 0.118f, 0.094f, 0.450f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.259f, 0.706f, 0.463f, 0.280f);
	}

	/// @brief Set a style to the Deep Ocean theme.
	static void ApplyDeepOceanTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowPadding = ImVec2(10.0f, 10.0f);
		OutStyle.FramePadding = ImVec2(8.0f, 5.0f);
		OutStyle.ItemSpacing = ImVec2(8.0f, 6.0f);
		OutStyle.ItemInnerSpacing = ImVec2(7.0f, 5.0f);
		OutStyle.ScrollbarSize = 14.0f;
		OutStyle.GrabMinSize = 10.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;
		OutStyle.TabBorderSize = 0.0f;
		OutStyle.WindowRounding = 7.0f;
		OutStyle.ChildRounding = 7.0f;
		OutStyle.FrameRounding = 6.0f;
		OutStyle.PopupRounding = 6.0f;
		OutStyle.ScrollbarRounding = 7.0f;
		OutStyle.GrabRounding = 5.0f;
		OutStyle.TabRounding = 6.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.863f, 0.933f, 0.961f, 1.000f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.478f, 0.576f, 0.631f, 1.000f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.024f, 0.063f, 0.102f, 1.000f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.043f, 0.102f, 0.157f, 0.900f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.024f, 0.063f, 0.102f, 0.980f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.090f, 0.184f, 0.259f, 1.000f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.043f, 0.102f, 0.157f, 1.000f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.075f, 0.647f, 0.784f, 0.220f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.075f, 0.647f, 0.784f, 0.350f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.043f, 0.102f, 0.157f, 1.000f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.090f, 0.184f, 0.259f, 1.000f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.043f, 0.102f, 0.157f, 1.000f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.024f, 0.063f, 0.102f, 0.800f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.090f, 0.184f, 0.259f, 0.900f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.075f, 0.647f, 0.784f, 0.650f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.075f, 0.647f, 0.784f, 0.850f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.075f, 0.647f, 0.784f, 1.000f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.075f, 0.647f, 0.784f, 0.850f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.075f, 0.647f, 0.784f, 1.000f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.075f, 0.647f, 0.784f, 0.230f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.075f, 0.647f, 0.784f, 0.420f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.075f, 0.647f, 0.784f, 0.650f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.075f, 0.647f, 0.784f, 0.220f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.075f, 0.647f, 0.784f, 0.420f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.075f, 0.647f, 0.784f, 0.650f);
		OutStyle.Colors[ImGuiCol_Separator] = ImVec4(0.090f, 0.184f, 0.259f, 1.000f);
		OutStyle.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.075f, 0.647f, 0.784f, 0.550f);
		OutStyle.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.075f, 0.647f, 0.784f, 0.750f);
		OutStyle.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.075f, 0.647f, 0.784f, 0.260f);
		OutStyle.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.075f, 0.647f, 0.784f, 0.500f);
		OutStyle.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.075f, 0.647f, 0.784f, 0.700f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.043f, 0.102f, 0.157f, 1.000f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.075f, 0.647f, 0.784f, 0.320f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.075f, 0.647f, 0.784f, 0.240f);
		OutStyle.Colors[ImGuiCol_TabDimmed] = ImVec4(0.043f, 0.102f, 0.157f, 1.000f);
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.075f, 0.647f, 0.784f, 0.180f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = ImVec4(0.075f, 0.647f, 0.784f, 0.320f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.024f, 0.063f, 0.102f, 1.000f);
		OutStyle.Colors[ImGuiCol_TableHeaderBg] = ImVec4(0.043f, 0.102f, 0.157f, 1.000f);
		OutStyle.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.090f, 0.184f, 0.259f, 1.000f);
		OutStyle.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.090f, 0.184f, 0.259f, 0.450f);
		OutStyle.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(0.043f, 0.102f, 0.157f, 0.450f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.075f, 0.647f, 0.784f, 0.270f);
	}

	/// @brief Set a style to the Dracula theme.
	static void ApplyDraculaTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowPadding = ImVec2(10.0f, 10.0f);
		OutStyle.FramePadding = ImVec2(6.0f, 4.0f);
		OutStyle.ItemSpacing = ImVec2(8.0f, 6.0f);
		OutStyle.ScrollbarSize = 14.0f;
		OutStyle.GrabMinSize = 12.0f;
		OutStyle.WindowRounding = 6.0f;
		OutStyle.FrameRounding = 4.0f;
		OutStyle.PopupRounding = 4.0f;
		OutStyle.ScrollbarRounding = 12.0f;
		OutStyle.GrabRounding = 4.0f;
		OutStyle.TabRounding = 4.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.97f, 0.97f, 0.95f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.16f, 0.16f, 0.21f, 0.00f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.16f, 0.16f, 0.21f, 0.96f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.48f, 0.55f, 0.74f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.13f, 0.14f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.13f, 0.14f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.13f, 0.14f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.48f, 0.55f, 0.74f, 1.00f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.31f, 0.98f, 0.48f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.74f, 0.58f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.84f, 0.68f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(1.00f, 0.47f, 0.78f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.80f, 0.37f, 0.62f, 1.00f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.48f, 0.55f, 0.74f, 1.00f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmed] = ImVec4(0.13f, 0.14f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableHeaderBg] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotLines] = ImVec4(0.55f, 0.91f, 0.99f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_NavCursor] = ImVec4(0.74f, 0.58f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = ImVec4(0.74f, 0.58f, 0.98f, 0.50f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
	}

	/// @brief Set a style to the Forest theme.
	static void ApplyForestTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowPadding = ImVec2(10.0f, 10.0f);
		OutStyle.FramePadding = ImVec2(6.0f, 4.0f);
		OutStyle.CellPadding = ImVec2(6.0f, 4.0f);
		OutStyle.ItemSpacing = ImVec2(8.0f, 6.0f);
		OutStyle.ItemInnerSpacing = ImVec2(6.0f, 4.0f);
		OutStyle.TouchExtraPadding = ImVec2(0.0f, 0.0f);
		OutStyle.IndentSpacing = 20.0f;
		OutStyle.ScrollbarSize = 14.0f;
		OutStyle.GrabMinSize = 12.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.ChildBorderSize = 1.0f;
		OutStyle.PopupBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;
		OutStyle.TabBorderSize = 0.0f;
		OutStyle.WindowRounding = 6.0f;
		OutStyle.ChildRounding = 4.0f;
		OutStyle.FrameRounding = 4.0f;
		OutStyle.PopupRounding = 4.0f;
		OutStyle.ScrollbarRounding = 4.0f;
		OutStyle.GrabRounding = 4.0f;
		OutStyle.LogSliderDeadzone = 4.0f;
		OutStyle.TabRounding = 4.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.85f, 0.90f, 0.85f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.50f, 0.55f, 0.50f, 1.00f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.09f, 0.06f, 1.00f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.08f, 0.11f, 0.08f, 1.00f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.10f, 0.07f, 0.96f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.18f, 0.28f, 0.18f, 0.80f);
		OutStyle.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.18f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.18f, 0.30f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.24f, 0.42f, 0.24f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.09f, 0.14f, 0.09f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.14f, 0.26f, 0.14f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.05f, 0.08f, 0.05f, 1.00f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.09f, 0.14f, 0.09f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.05f, 0.08f, 0.05f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.18f, 0.28f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.25f, 0.38f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.32f, 0.48f, 0.32f, 1.00f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.45f, 0.75f, 0.45f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.35f, 0.55f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.45f, 0.70f, 0.45f, 1.00f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.18f, 0.35f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.25f, 0.45f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.32f, 0.55f, 0.32f, 1.00f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.18f, 0.35f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.25f, 0.45f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.32f, 0.55f, 0.32f, 1.00f);
		OutStyle.Colors[ImGuiCol_Separator] = ImVec4(0.18f, 0.28f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.25f, 0.45f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.32f, 0.55f, 0.32f, 1.00f);
		OutStyle.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.18f, 0.35f, 0.18f, 0.80f);
		OutStyle.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.25f, 0.45f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.32f, 0.55f, 0.32f, 1.00f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.12f, 0.22f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.25f, 0.45f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.20f, 0.38f, 0.20f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmed] = ImVec4(0.08f, 0.15f, 0.08f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.12f, 0.22f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotLines] = ImVec4(0.40f, 0.70f, 0.40f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(0.50f, 0.85f, 0.50f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.40f, 0.70f, 0.40f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(0.50f, 0.85f, 0.50f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableHeaderBg] = ImVec4(0.12f, 0.22f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.20f, 0.35f, 0.20f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.15f, 0.25f, 0.15f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableRowBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(0.08f, 0.14f, 0.08f, 0.50f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.25f, 0.55f, 0.25f, 0.50f);
		OutStyle.Colors[ImGuiCol_DragDropTarget] = ImVec4(0.60f, 0.90f, 0.60f, 1.00f);
		OutStyle.Colors[ImGuiCol_NavCursor] = ImVec4(0.40f, 0.80f, 0.40f, 1.00f);
		OutStyle.Colors[ImGuiCol_NavWindowingHighlight] = ImVec4(0.85f, 0.90f, 0.85f, 0.70f);
		OutStyle.Colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.10f, 0.15f, 0.10f, 0.50f);
		OutStyle.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.05f, 0.08f, 0.05f, 0.60f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = ImVec4(0.25f, 0.55f, 0.25f, 0.50f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.06f, 0.09f, 0.06f, 1.00f);
	}

	/// @brief Set a style to the Half Life theme.
	static void ApplyHalfLifeTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowPadding = ImVec2(9.0f, 9.0f);
		OutStyle.FramePadding = ImVec2(7.0f, 4.0f);
		OutStyle.ItemSpacing = ImVec2(8.0f, 6.0f);
		OutStyle.WindowRounding = 2.0f;
		OutStyle.ChildRounding = 2.0f;
		OutStyle.FrameRounding = 2.0f;
		OutStyle.PopupRounding = 2.0f;
		OutStyle.ScrollbarRounding = 2.0f;
		OutStyle.GrabRounding = 2.0f;
		OutStyle.TabRounding = 2.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.867f, 0.820f, 0.635f, 1.000f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.498f, 0.482f, 0.420f, 1.000f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.110f, 0.122f, 0.090f, 1.000f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.145f, 0.157f, 0.122f, 0.920f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.110f, 0.122f, 0.090f, 0.980f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.278f, 0.302f, 0.239f, 1.000f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.145f, 0.157f, 0.122f, 1.000f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.808f, 0.545f, 0.161f, 0.230f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.808f, 0.545f, 0.161f, 0.360f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.145f, 0.157f, 0.122f, 1.000f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.278f, 0.302f, 0.239f, 1.000f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.145f, 0.157f, 0.122f, 1.000f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.808f, 0.545f, 0.161f, 0.240f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.808f, 0.545f, 0.161f, 0.440f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.808f, 0.545f, 0.161f, 0.680f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.808f, 0.545f, 0.161f, 0.220f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.808f, 0.545f, 0.161f, 0.430f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.808f, 0.545f, 0.161f, 0.660f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.890f, 0.624f, 0.216f, 1.000f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.808f, 0.545f, 0.161f, 0.900f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.890f, 0.624f, 0.216f, 1.000f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.145f, 0.157f, 0.122f, 1.000f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.808f, 0.545f, 0.161f, 0.340f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.808f, 0.545f, 0.161f, 0.250f);
	}

	/// @brief Set a style to the Hot Dog theme.
	static void ApplyHotDogTheme(ImGuiStyle& OutStyle)
	{
		ImGui::StyleColorsLight(&OutStyle);

		OutStyle.WindowRounding = 0.0f;
		OutStyle.FrameRounding = 0.0f;
		OutStyle.TabRounding = 0.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.000f, 0.000f, 0.000f, 1.000f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(1.000f, 1.000f, 0.000f, 1.000f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(1.000f, 0.961f, 0.451f, 1.000f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.816f, 0.000f, 0.000f, 1.000f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.667f, 0.000f, 0.000f, 1.000f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.333f, 0.000f, 0.000f, 1.000f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.953f, 0.180f, 0.180f, 0.850f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.875f, 0.100f, 0.100f, 0.950f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.725f, 0.039f, 0.039f, 1.000f);
	}

	/// @brief Set a style to the Mist theme.
	static void ApplyMistTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowPadding = ImVec2(10.0f, 10.0f);
		OutStyle.FramePadding = ImVec2(8.0f, 5.0f);
		OutStyle.ItemSpacing = ImVec2(8.0f, 6.0f);
		OutStyle.ItemInnerSpacing = ImVec2(7.0f, 5.0f);
		OutStyle.ScrollbarSize = 14.0f;
		OutStyle.GrabMinSize = 10.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;
		OutStyle.TabBorderSize = 0.0f;
		OutStyle.WindowRounding = 6.0f;
		OutStyle.ChildRounding = 6.0f;
		OutStyle.FrameRounding = 5.0f;
		OutStyle.PopupRounding = 5.0f;
		OutStyle.ScrollbarRounding = 6.0f;
		OutStyle.GrabRounding = 4.0f;
		OutStyle.TabRounding = 5.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.925f, 0.937f, 0.957f, 1.000f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.576f, 0.631f, 0.710f, 1.000f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.180f, 0.204f, 0.251f, 1.000f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.231f, 0.259f, 0.322f, 0.850f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.180f, 0.204f, 0.251f, 0.980f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.298f, 0.337f, 0.416f, 1.000f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.231f, 0.259f, 0.322f, 1.000f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.533f, 0.753f, 0.816f, 0.250f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.533f, 0.753f, 0.816f, 0.400f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.231f, 0.259f, 0.322f, 1.000f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.298f, 0.337f, 0.416f, 1.000f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.231f, 0.259f, 0.322f, 1.000f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.180f, 0.204f, 0.251f, 0.800f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.298f, 0.337f, 0.416f, 0.850f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.533f, 0.753f, 0.816f, 0.650f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.533f, 0.753f, 0.816f, 0.850f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.533f, 0.753f, 0.816f, 1.000f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.533f, 0.753f, 0.816f, 0.850f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.533f, 0.753f, 0.816f, 1.000f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.533f, 0.753f, 0.816f, 0.250f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.533f, 0.753f, 0.816f, 0.450f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.533f, 0.753f, 0.816f, 0.700f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.533f, 0.753f, 0.816f, 0.220f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.533f, 0.753f, 0.816f, 0.420f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.533f, 0.753f, 0.816f, 0.650f);
		OutStyle.Colors[ImGuiCol_Separator] = ImVec4(0.298f, 0.337f, 0.416f, 1.000f);
		OutStyle.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.533f, 0.753f, 0.816f, 0.550f);
		OutStyle.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.533f, 0.753f, 0.816f, 0.750f);
		OutStyle.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.533f, 0.753f, 0.816f, 0.300f);
		OutStyle.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.533f, 0.753f, 0.816f, 0.550f);
		OutStyle.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.533f, 0.753f, 0.816f, 0.800f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.231f, 0.259f, 0.322f, 1.000f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.533f, 0.753f, 0.816f, 0.350f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.533f, 0.753f, 0.816f, 0.260f);
		OutStyle.Colors[ImGuiCol_TabDimmed] = ImVec4(0.231f, 0.259f, 0.322f, 1.000f);
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.533f, 0.753f, 0.816f, 0.220f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = ImVec4(0.533f, 0.753f, 0.816f, 0.380f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.180f, 0.204f, 0.251f, 1.000f);
		OutStyle.Colors[ImGuiCol_TableHeaderBg] = ImVec4(0.231f, 0.259f, 0.322f, 1.000f);
		OutStyle.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.298f, 0.337f, 0.416f, 1.000f);
		OutStyle.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.298f, 0.337f, 0.416f, 0.450f);
		OutStyle.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(0.231f, 0.259f, 0.322f, 0.400f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.533f, 0.753f, 0.816f, 0.300f);
	}

	/// @brief Set a style to the Mocha theme.
	static void ApplyMochaTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowRounding = 6.0f;
		OutStyle.ChildRounding = 6.0f;
		OutStyle.FrameRounding = 4.0f;
		OutStyle.PopupRounding = 4.0f;
		OutStyle.ScrollbarRounding = 9.0f;
		OutStyle.GrabRounding = 4.0f;
		OutStyle.TabRounding = 4.0f;
		OutStyle.WindowPadding = ImVec2(8.0f, 8.0f);
		OutStyle.FramePadding = ImVec2(5.0f, 3.0f);
		OutStyle.ItemSpacing = ImVec2(8.0f, 4.0f);
		OutStyle.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
		OutStyle.IndentSpacing = 21.0f;
		OutStyle.ScrollbarSize = 14.0f;
		OutStyle.GrabMinSize = 10.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.ChildBorderSize = 1.0f;
		OutStyle.PopupBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 0.0f;
		OutStyle.TabBorderSize = 0.0f;

		constexpr ImVec4 Base = ImVec4(0.117f, 0.117f, 0.172f, 1.0f);
		constexpr ImVec4 Mantle = ImVec4(0.109f, 0.109f, 0.156f, 1.0f);
		constexpr ImVec4 Surface0 = ImVec4(0.200f, 0.207f, 0.286f, 1.0f);
		constexpr ImVec4 Surface1 = ImVec4(0.247f, 0.254f, 0.337f, 1.0f);
		constexpr ImVec4 Surface2 = ImVec4(0.290f, 0.301f, 0.388f, 1.0f);
		constexpr ImVec4 Overlay0 = ImVec4(0.396f, 0.403f, 0.486f, 1.0f);
		constexpr ImVec4 Overlay2 = ImVec4(0.576f, 0.584f, 0.654f, 1.0f);
		constexpr ImVec4 Text = ImVec4(0.803f, 0.815f, 0.878f, 1.0f);
		constexpr ImVec4 Subtext0 = ImVec4(0.639f, 0.658f, 0.764f, 1.0f);
		constexpr ImVec4 Mauve = ImVec4(0.796f, 0.698f, 0.972f, 1.0f);
		constexpr ImVec4 Peach = ImVec4(0.980f, 0.709f, 0.572f, 1.0f);
		constexpr ImVec4 Yellow = ImVec4(0.980f, 0.913f, 0.596f, 1.0f);
		constexpr ImVec4 Green = ImVec4(0.650f, 0.890f, 0.631f, 1.0f);
		constexpr ImVec4 Teal = ImVec4(0.580f, 0.886f, 0.819f, 1.0f);
		constexpr ImVec4 Sapphire = ImVec4(0.458f, 0.784f, 0.878f, 1.0f);
		constexpr ImVec4 Blue = ImVec4(0.533f, 0.698f, 0.976f, 1.0f);
		constexpr ImVec4 Lavender = ImVec4(0.709f, 0.764f, 0.980f, 1.0f);

		OutStyle.Colors[ImGuiCol_WindowBg] = Base;
		OutStyle.Colors[ImGuiCol_ChildBg] = Base;
		OutStyle.Colors[ImGuiCol_PopupBg] = Surface0;
		OutStyle.Colors[ImGuiCol_Border] = Surface1;
		OutStyle.Colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
		OutStyle.Colors[ImGuiCol_FrameBg] = Surface0;
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = Surface1;
		OutStyle.Colors[ImGuiCol_FrameBgActive] = Surface2;
		OutStyle.Colors[ImGuiCol_TitleBg] = Mantle;
		OutStyle.Colors[ImGuiCol_TitleBgActive] = Surface0;
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = Mantle;
		OutStyle.Colors[ImGuiCol_MenuBarBg] = Mantle;
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = Surface0;
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = Surface2;
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = Overlay0;
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = Overlay2;
		OutStyle.Colors[ImGuiCol_CheckMark] = Green;
		OutStyle.Colors[ImGuiCol_SliderGrab] = Sapphire;
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = Blue;
		OutStyle.Colors[ImGuiCol_Button] = Surface0;
		OutStyle.Colors[ImGuiCol_ButtonHovered] = Surface1;
		OutStyle.Colors[ImGuiCol_ButtonActive] = Surface2;
		OutStyle.Colors[ImGuiCol_Header] = Surface0;
		OutStyle.Colors[ImGuiCol_HeaderHovered] = Surface1;
		OutStyle.Colors[ImGuiCol_HeaderActive] = Surface2;
		OutStyle.Colors[ImGuiCol_Separator] = Surface1;
		OutStyle.Colors[ImGuiCol_SeparatorHovered] = Mauve;
		OutStyle.Colors[ImGuiCol_SeparatorActive] = Mauve;
		OutStyle.Colors[ImGuiCol_ResizeGrip] = Surface2;
		OutStyle.Colors[ImGuiCol_ResizeGripHovered] = Mauve;
		OutStyle.Colors[ImGuiCol_ResizeGripActive] = Mauve;
		OutStyle.Colors[ImGuiCol_Tab] = Surface0;
		OutStyle.Colors[ImGuiCol_TabHovered] = Surface2;
		OutStyle.Colors[ImGuiCol_TabSelected] = Surface1;
		OutStyle.Colors[ImGuiCol_TabDimmed] = Surface0;
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = Surface1;
		OutStyle.Colors[ImGuiCol_DockingPreview] = Sapphire;
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = Base;
		OutStyle.Colors[ImGuiCol_PlotLines] = Blue;
		OutStyle.Colors[ImGuiCol_PlotLinesHovered] = Peach;
		OutStyle.Colors[ImGuiCol_PlotHistogram] = Teal;
		OutStyle.Colors[ImGuiCol_PlotHistogramHovered] = Green;
		OutStyle.Colors[ImGuiCol_TableHeaderBg] = Surface0;
		OutStyle.Colors[ImGuiCol_TableBorderStrong] = Surface1;
		OutStyle.Colors[ImGuiCol_TableBorderLight] = Surface0;
		OutStyle.Colors[ImGuiCol_TableRowBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
		OutStyle.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.0f, 1.0f, 1.0f, 0.06f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = Surface2;
		OutStyle.Colors[ImGuiCol_DragDropTarget] = Yellow;
		OutStyle.Colors[ImGuiCol_NavCursor] = Lavender;
		OutStyle.Colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.0f, 1.0f, 1.0f, 0.7f);
		OutStyle.Colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.8f, 0.8f, 0.8f, 0.2f);
		OutStyle.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.35f);
		OutStyle.Colors[ImGuiCol_Text] = Text;
		OutStyle.Colors[ImGuiCol_TextDisabled] = Subtext0;
	}

	/// @brief Set a style to the Neon theme.
	static void ApplyNeonTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.Alpha = 1.0f;
		OutStyle.ChildRounding = 3.0f;
		OutStyle.WindowRounding = 3.0f;
		OutStyle.GrabRounding = 1.0f;
		OutStyle.GrabMinSize = 20.0f;
		OutStyle.FrameRounding = 3.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.00f, 0.40f, 0.41f, 1.00f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.83f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.00f, 1.00f, 1.00f, 0.65f);
		OutStyle.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.44f, 0.80f, 0.80f, 0.18f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.44f, 0.80f, 0.80f, 0.27f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.44f, 0.81f, 0.86f, 0.66f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.14f, 0.18f, 0.21f, 0.73f);
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.00f, 0.00f, 0.00f, 0.54f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.00f, 1.00f, 1.00f, 0.27f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.20f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.22f, 0.29f, 0.30f, 0.71f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.00f, 1.00f, 1.00f, 0.44f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.00f, 1.00f, 1.00f, 0.74f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.00f, 1.00f, 1.00f, 0.68f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.00f, 1.00f, 1.00f, 0.36f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.00f, 1.00f, 1.00f, 0.76f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.00f, 0.65f, 0.65f, 0.46f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.01f, 1.00f, 1.00f, 0.43f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.00f, 1.00f, 1.00f, 0.62f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.00f, 1.00f, 1.00f, 0.33f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.00f, 1.00f, 1.00f, 0.42f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.00f, 1.00f, 1.00f, 0.54f);
		OutStyle.Colors[ImGuiCol_Separator] = ImVec4(0.00f, 0.50f, 0.50f, 0.33f);
		OutStyle.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.00f, 0.50f, 0.50f, 0.47f);
		OutStyle.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.00f, 0.70f, 0.70f, 1.00f);
		OutStyle.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.00f, 1.00f, 1.00f, 0.54f);
		OutStyle.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.00f, 1.00f, 1.00f, 0.74f);
		OutStyle.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotLines] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.00f, 1.00f, 1.00f, 0.22f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.00f, 0.13f, 0.13f, 0.90f);
		OutStyle.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.04f, 0.10f, 0.09f, 0.51f);
	}

	/// @brief Set a style to the Paper theme.
	static void ApplyPaperTheme(ImGuiStyle& OutStyle)
	{
		ImGui::StyleColorsLight(&OutStyle);

		OutStyle.WindowPadding = ImVec2(12.0f, 12.0f);
		OutStyle.FramePadding = ImVec2(6.0f, 4.0f);
		OutStyle.CellPadding = ImVec2(6.0f, 4.0f);
		OutStyle.ItemSpacing = ImVec2(8.0f, 6.0f);
		OutStyle.ItemInnerSpacing = ImVec2(6.0f, 4.0f);
		OutStyle.ScrollbarSize = 14.0f;
		OutStyle.GrabMinSize = 12.0f;
		OutStyle.WindowRounding = 2.0f;
		OutStyle.ChildRounding = 2.0f;
		OutStyle.FrameRounding = 2.0f;
		OutStyle.PopupRounding = 2.0f;
		OutStyle.ScrollbarRounding = 12.0f;
		OutStyle.GrabRounding = 2.0f;
		OutStyle.TabRounding = 2.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.ChildBorderSize = 1.0f;
		OutStyle.PopupBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;
		OutStyle.TabBorderSize = 1.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.12f, 0.12f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.55f, 0.55f, 0.55f, 1.00f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.96f, 0.96f, 0.94f, 1.00f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.03f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.75f, 0.75f, 0.72f, 1.00f);
		OutStyle.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_Separator] = ImVec4(0.80f, 0.80f, 0.78f, 1.00f);
		OutStyle.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.17f, 0.34f, 0.59f, 0.78f);
		OutStyle.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.17f, 0.34f, 0.59f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.90f, 0.92f, 0.95f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.85f, 0.88f, 0.92f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.92f, 0.92f, 0.90f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.88f, 0.88f, 0.86f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.92f, 0.92f, 0.90f, 0.75f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.92f, 0.92f, 0.90f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.96f, 0.96f, 0.94f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.80f, 0.80f, 0.78f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.70f, 0.70f, 0.68f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.60f, 0.60f, 0.58f, 1.00f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.17f, 0.34f, 0.59f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.17f, 0.34f, 0.59f, 0.70f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.17f, 0.34f, 0.59f, 1.00f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.17f, 0.34f, 0.59f, 0.08f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.17f, 0.34f, 0.59f, 0.20f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.17f, 0.34f, 0.59f, 0.35f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.17f, 0.34f, 0.59f, 0.12f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.17f, 0.34f, 0.59f, 0.25f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.17f, 0.34f, 0.59f, 0.40f);
		OutStyle.Colors[ImGuiCol_TableHeaderBg] = ImVec4(0.90f, 0.90f, 0.88f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.75f, 0.75f, 0.72f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.85f, 0.85f, 0.82f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(0.00f, 0.00f, 0.00f, 0.03f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.92f, 0.92f, 0.90f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmed] = ImVec4(0.92f, 0.92f, 0.90f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.96f, 0.96f, 0.94f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotLines] = ImVec4(0.17f, 0.34f, 0.59f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.17f, 0.34f, 0.59f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.17f, 0.34f, 0.59f, 0.25f);
		OutStyle.Colors[ImGuiCol_DragDropTarget] = ImVec4(0.17f, 0.34f, 0.59f, 0.90f);
		OutStyle.Colors[ImGuiCol_NavCursor] = ImVec4(0.17f, 0.34f, 0.59f, 1.00f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = ImVec4(0.17f, 0.34f, 0.59f, 0.40f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.96f, 0.96f, 0.94f, 1.00f);
	}

	/// @brief Set a style to the Purple theme.
	static void ApplyPurpleTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.Colors[ImGuiCol_Text] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.06f, 0.06f, 0.94f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.08f, 0.08f, 0.08f, 0.94f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.43f, 0.43f, 0.50f, 0.50f);
		OutStyle.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.19f, 0.19f, 0.19f, 0.54f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.60f, 0.26f, 0.98f, 0.40f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.60f, 0.26f, 0.98f, 0.67f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.04f, 0.04f, 0.04f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.31f, 0.16f, 0.48f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.00f, 0.00f, 0.00f, 0.51f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.02f, 0.02f, 0.02f, 0.53f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.31f, 0.31f, 0.31f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.41f, 0.41f, 0.41f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.51f, 0.51f, 0.51f, 1.00f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.60f, 0.26f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.54f, 0.24f, 0.88f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.60f, 0.26f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.60f, 0.26f, 0.98f, 0.40f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.60f, 0.26f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.49f, 0.06f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.60f, 0.26f, 0.98f, 0.31f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.60f, 0.26f, 0.98f, 0.80f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.60f, 0.26f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_Separator] = ImVec4(0.43f, 0.43f, 0.50f, 0.50f);
		OutStyle.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.41f, 0.10f, 0.75f, 0.78f);
		OutStyle.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.41f, 0.10f, 0.75f, 1.00f);
		OutStyle.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.60f, 0.26f, 0.98f, 0.20f);
		OutStyle.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.60f, 0.26f, 0.98f, 0.67f);
		OutStyle.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.60f, 0.26f, 0.98f, 0.95f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.60f, 0.26f, 0.98f, 0.80f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.37f, 0.18f, 0.58f, 0.86f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.42f, 0.20f, 0.68f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabSelectedOverline] = ImVec4(0.60f, 0.26f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmed] = ImVec4(0.11f, 0.07f, 0.15f, 0.97f);
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.27f, 0.14f, 0.42f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmedSelectedOverline] = ImVec4(0.50f, 0.50f, 0.50f, 0.00f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = ImVec4(0.60f, 0.26f, 0.98f, 0.70f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotLines] = ImVec4(0.61f, 0.61f, 0.61f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(1.00f, 0.43f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.90f, 0.70f, 0.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(1.00f, 0.60f, 0.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableHeaderBg] = ImVec4(0.19f, 0.19f, 0.20f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.31f, 0.31f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.23f, 0.23f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableRowBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
		OutStyle.Colors[ImGuiCol_TextLink] = ImVec4(0.60f, 0.26f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.53f, 0.53f, 0.53f, 0.45f);
		OutStyle.Colors[ImGuiCol_DragDropTarget] = ImVec4(1.00f, 1.00f, 0.00f, 0.90f);
		OutStyle.Colors[ImGuiCol_NavCursor] = ImVec4(0.60f, 0.26f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
		OutStyle.Colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
		OutStyle.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.35f);
	}

	/// @brief Set a style to the Rose theme.
	static void ApplyRoseTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowPadding = ImVec2(10.0f, 10.0f);
		OutStyle.FramePadding = ImVec2(6.0f, 4.0f);
		OutStyle.ItemSpacing = ImVec2(8.0f, 5.0f);
		OutStyle.ScrollbarSize = 14.0f;
		OutStyle.GrabMinSize = 12.0f;
		OutStyle.WindowRounding = 10.0f;
		OutStyle.ChildRounding = 6.0f;
		OutStyle.FrameRounding = 6.0f;
		OutStyle.PopupRounding = 6.0f;
		OutStyle.ScrollbarRounding = 12.0f;
		OutStyle.GrabRounding = 6.0f;
		OutStyle.TabRounding = 6.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 0.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.95f, 0.90f, 0.95f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.55f, 0.45f, 0.55f, 1.00f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.10f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.14f, 0.12f, 0.14f, 1.00f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.10f, 0.08f, 0.10f, 0.96f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.35f, 0.25f, 0.35f, 0.50f);
		OutStyle.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.20f, 0.15f, 0.20f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.30f, 0.22f, 0.30f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.40f, 0.28f, 0.40f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.15f, 0.10f, 0.15f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.25f, 0.15f, 0.25f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.08f, 0.06f, 0.08f, 1.00f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.15f, 0.10f, 0.15f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.08f, 0.06f, 0.08f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.40f, 0.25f, 0.40f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.55f, 0.35f, 0.55f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.70f, 0.45f, 0.70f, 1.00f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.95f, 0.60f, 0.75f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.85f, 0.50f, 0.65f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.95f, 0.60f, 0.75f, 1.00f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.45f, 0.25f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.65f, 0.35f, 0.50f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.85f, 0.45f, 0.65f, 1.00f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.45f, 0.25f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.55f, 0.30f, 0.45f, 1.00f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.65f, 0.35f, 0.55f, 1.00f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.20f, 0.15f, 0.20f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.65f, 0.35f, 0.50f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.45f, 0.25f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.95f, 0.60f, 0.75f, 0.35f);
		OutStyle.Colors[ImGuiCol_NavCursor] = ImVec4(0.95f, 0.60f, 0.75f, 1.00f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = ImVec4(0.95f, 0.60f, 0.75f, 0.40f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.12f, 0.10f, 0.12f, 1.00f);
	}

	/// @brief Set a style to the Ruby theme.
	static void ApplyRubyTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowPadding = ImVec2(10.0f, 10.0f);
		OutStyle.FramePadding = ImVec2(7.0f, 5.0f);
		OutStyle.ItemSpacing = ImVec2(8.0f, 6.0f);
		OutStyle.ItemInnerSpacing = ImVec2(5.0f, 4.0f);
		OutStyle.ScrollbarSize = 13.0f;
		OutStyle.GrabMinSize = 9.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;
		OutStyle.TabBorderSize = 0.0f;
		OutStyle.WindowRounding = 4.0f;
		OutStyle.ChildRounding = 4.0f;
		OutStyle.FrameRounding = 3.0f;
		OutStyle.PopupRounding = 4.0f;
		OutStyle.ScrollbarRounding = 3.0f;
		OutStyle.GrabRounding = 2.0f;
		OutStyle.TabRounding = 3.0f;

		constexpr ImVec4 Background = ImVec4(0.051f, 0.024f, 0.031f, 1.000f);
		constexpr ImVec4 Surface = ImVec4(0.102f, 0.047f, 0.063f, 1.000f);
		constexpr ImVec4 Frame = ImVec4(0.149f, 0.055f, 0.082f, 1.000f);
		constexpr ImVec4 Raised = ImVec4(0.118f, 0.039f, 0.071f, 1.000f);
		constexpr ImVec4 Border = ImVec4(0.239f, 0.078f, 0.125f, 1.000f);
		constexpr ImVec4 Text = ImVec4(0.961f, 0.784f, 0.816f, 1.000f);
		constexpr ImVec4 Dim = ImVec4(0.541f, 0.353f, 0.384f, 1.000f);
		constexpr ImVec4 Red = ImVec4(0.800f, 0.078f, 0.157f, 1.000f);
		constexpr ImVec4 BrightRed = ImVec4(0.910f, 0.188f, 0.251f, 1.000f);
		constexpr ImVec4 Amber = ImVec4(0.878f, 0.314f, 0.125f, 1.000f);
		constexpr ImVec4 Pink = ImVec4(1.000f, 0.502f, 0.565f, 1.000f);

		auto WithAlpha = [] (const ImVec4& InColor, float InAlpha)
		{
			return ImVec4(InColor.x, InColor.y, InColor.z, InAlpha);
		};

		OutStyle.Colors[ImGuiCol_Text] = Text;
		OutStyle.Colors[ImGuiCol_TextDisabled] = Dim;
		OutStyle.Colors[ImGuiCol_WindowBg] = Background;
		OutStyle.Colors[ImGuiCol_ChildBg] = Surface;
		OutStyle.Colors[ImGuiCol_PopupBg] = Raised;
		OutStyle.Colors[ImGuiCol_Border] = Border;
		OutStyle.Colors[ImGuiCol_BorderShadow] = WithAlpha(Background, 0.000f);
		OutStyle.Colors[ImGuiCol_FrameBg] = Frame;
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = WithAlpha(Red, 0.240f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = WithAlpha(Red, 0.420f);
		OutStyle.Colors[ImGuiCol_TitleBg] = Raised;
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.200f, 0.039f, 0.078f, 1.000f);
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = WithAlpha(Raised, 0.750f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = Surface;
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = Background;
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = Border;
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = WithAlpha(Red, 0.550f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = Red;
		OutStyle.Colors[ImGuiCol_CheckMark] = Pink;
		OutStyle.Colors[ImGuiCol_SliderGrab] = WithAlpha(BrightRed, 0.800f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = BrightRed;
		OutStyle.Colors[ImGuiCol_Button] = WithAlpha(Red, 0.300f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = WithAlpha(Red, 0.550f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = WithAlpha(Red, 0.800f);
		OutStyle.Colors[ImGuiCol_Header] = WithAlpha(Red, 0.240f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = WithAlpha(Red, 0.440f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = WithAlpha(Red, 0.680f);
		OutStyle.Colors[ImGuiCol_Separator] = Border;
		OutStyle.Colors[ImGuiCol_SeparatorHovered] = WithAlpha(BrightRed, 0.520f);
		OutStyle.Colors[ImGuiCol_SeparatorActive] = BrightRed;
		OutStyle.Colors[ImGuiCol_ResizeGrip] = WithAlpha(Red, 0.220f);
		OutStyle.Colors[ImGuiCol_ResizeGripHovered] = WithAlpha(Red, 0.480f);
		OutStyle.Colors[ImGuiCol_ResizeGripActive] = WithAlpha(Red, 0.760f);
		OutStyle.Colors[ImGuiCol_InputTextCursor] = Text;
		OutStyle.Colors[ImGuiCol_TabHovered] = WithAlpha(Red, 0.300f);
		OutStyle.Colors[ImGuiCol_Tab] = Raised;
		OutStyle.Colors[ImGuiCol_TabSelected] = WithAlpha(Red, 0.220f);
		OutStyle.Colors[ImGuiCol_TabSelectedOverline] = BrightRed;
		OutStyle.Colors[ImGuiCol_TabDimmed] = Background;
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = WithAlpha(Red, 0.160f);
		OutStyle.Colors[ImGuiCol_TabDimmedSelectedOverline] = WithAlpha(BrightRed, 0.600f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = WithAlpha(Red, 0.380f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = Background;
		OutStyle.Colors[ImGuiCol_PlotLines] = Dim;
		OutStyle.Colors[ImGuiCol_PlotLinesHovered] = BrightRed;
		OutStyle.Colors[ImGuiCol_PlotHistogram] = Red;
		OutStyle.Colors[ImGuiCol_PlotHistogramHovered] = BrightRed;
		OutStyle.Colors[ImGuiCol_TableHeaderBg] = Frame;
		OutStyle.Colors[ImGuiCol_TableBorderStrong] = Border;
		OutStyle.Colors[ImGuiCol_TableBorderLight] = WithAlpha(Border, 0.500f);
		OutStyle.Colors[ImGuiCol_TableRowBg] = WithAlpha(Background, 0.000f);
		OutStyle.Colors[ImGuiCol_TableRowBgAlt] = WithAlpha(Surface, 0.400f);
		OutStyle.Colors[ImGuiCol_TextLink] = Pink;
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = WithAlpha(Red, 0.340f);
		OutStyle.Colors[ImGuiCol_TreeLines] = WithAlpha(Border, 0.800f);
		OutStyle.Colors[ImGuiCol_DragDropTarget] = Amber;
		OutStyle.Colors[ImGuiCol_DragDropTargetBg] = WithAlpha(Amber, 0.200f);
		OutStyle.Colors[ImGuiCol_UnsavedMarker] = Amber;
		OutStyle.Colors[ImGuiCol_NavCursor] = WithAlpha(BrightRed, 0.850f);
		OutStyle.Colors[ImGuiCol_NavWindowingHighlight] = WithAlpha(Red, 0.700f);
		OutStyle.Colors[ImGuiCol_NavWindowingDimBg] = WithAlpha(Background, 0.650f);
		OutStyle.Colors[ImGuiCol_ModalWindowDimBg] = WithAlpha(Background, 0.750f);
	}

	/// @brief Set a style to the Sapphire theme.
	static void ApplySapphireTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowPadding = ImVec2(10.0f, 10.0f);
		OutStyle.FramePadding = ImVec2(6.0f, 4.0f);
		OutStyle.ItemSpacing = ImVec2(8.0f, 4.0f);
		OutStyle.ScrollbarSize = 15.0f;
		OutStyle.GrabMinSize = 10.0f;
		OutStyle.WindowRounding = 5.0f;
		OutStyle.FrameRounding = 4.0f;
		OutStyle.PopupRounding = 4.0f;
		OutStyle.ScrollbarRounding = 12.0f;
		OutStyle.GrabRounding = 3.0f;
		OutStyle.TabRounding = 4.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.90f, 0.93f, 0.97f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.40f, 0.50f, 0.65f, 1.00f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.07f, 0.09f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.09f, 0.12f, 0.16f, 1.00f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.09f, 0.12f, 0.95f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.15f, 0.25f, 0.35f, 0.70f);
		OutStyle.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.18f, 0.26f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.18f, 0.28f, 0.40f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.25f, 0.38f, 0.55f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.09f, 0.12f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.14f, 0.22f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.05f, 0.08f, 0.12f, 1.00f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.12f, 0.16f, 0.22f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.06f, 0.08f, 0.11f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.20f, 0.32f, 0.48f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.28f, 0.42f, 0.60f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.35f, 0.50f, 0.75f, 1.00f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.40f, 0.70f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.30f, 0.55f, 0.85f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.45f, 0.75f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.18f, 0.35f, 0.55f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.25f, 0.48f, 0.75f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.35f, 0.60f, 0.90f, 1.00f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.18f, 0.35f, 0.55f, 1.00f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.25f, 0.48f, 0.75f, 1.00f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.35f, 0.60f, 0.90f, 1.00f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.12f, 0.20f, 0.32f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.25f, 0.45f, 0.70f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.18f, 0.35f, 0.55f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmed] = ImVec4(0.08f, 0.12f, 0.18f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.12f, 0.20f, 0.32f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableHeaderBg] = ImVec4(0.15f, 0.25f, 0.40f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.20f, 0.35f, 0.55f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.15f, 0.25f, 0.40f, 1.00f);
		OutStyle.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.00f, 1.00f, 1.00f, 0.05f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.30f, 0.55f, 0.85f, 0.40f);
		OutStyle.Colors[ImGuiCol_DragDropTarget] = ImVec4(0.50f, 0.80f, 1.00f, 0.90f);
		OutStyle.Colors[ImGuiCol_NavCursor] = ImVec4(0.40f, 0.70f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = ImVec4(0.25f, 0.50f, 0.80f, 0.50f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.07f, 0.09f, 0.12f, 1.00f);
	}

	/// @brief Set a style to the Steel theme.
	static void ApplySteelTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowRounding = 8.0f;
		OutStyle.ChildRounding = 8.0f;
		OutStyle.FrameRounding = 6.0f;
		OutStyle.PopupRounding = 6.0f;
		OutStyle.ScrollbarRounding = 6.0f;
		OutStyle.GrabRounding = 6.0f;
		OutStyle.TabRounding = 6.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.95f, 0.96f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.36f, 0.42f, 0.47f, 1.00f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.11f, 0.15f, 0.17f, 1.00f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.15f, 0.18f, 0.22f, 1.00f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.08f, 0.08f, 0.08f, 0.94f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.43f, 0.50f, 0.56f, 0.50f);
		OutStyle.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.20f, 0.25f, 0.29f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.12f, 0.20f, 0.28f, 1.00f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.09f, 0.12f, 0.14f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.09f, 0.12f, 0.14f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.12f, 0.20f, 0.28f, 1.00f);
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.00f, 0.00f, 0.00f, 0.51f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.15f, 0.18f, 0.22f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.02f, 0.02f, 0.02f, 0.53f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.31f, 0.31f, 0.31f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.41f, 0.41f, 0.41f, 1.00f);
		OutStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.51f, 0.51f, 0.51f, 1.00f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.28f, 0.56f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.28f, 0.56f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.37f, 0.61f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.20f, 0.25f, 0.29f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.28f, 0.56f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.37f, 0.61f, 1.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.20f, 0.25f, 0.29f, 0.55f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.80f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_Separator] = ImVec4(0.43f, 0.50f, 0.56f, 0.50f);
		OutStyle.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.78f);
		OutStyle.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.26f, 0.59f, 0.98f, 0.25f);
		OutStyle.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.67f);
		OutStyle.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.26f, 0.59f, 0.98f, 0.95f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.11f, 0.15f, 0.17f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.28f, 0.56f, 1.00f, 0.80f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.20f, 0.25f, 0.29f, 1.00f);
		OutStyle.Colors[ImGuiCol_TabDimmed] = ImVec4(0.07f, 0.10f, 0.15f, 0.97f);
		OutStyle.Colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.14f, 0.22f, 0.36f, 1.00f);
		OutStyle.Colors[ImGuiCol_DockingPreview] = ImVec4(0.26f, 0.59f, 0.98f, 0.70f);
		OutStyle.Colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotLines] = ImVec4(0.61f, 0.61f, 0.61f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(1.00f, 0.43f, 0.35f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.90f, 0.70f, 0.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(1.00f, 0.60f, 0.00f, 1.00f);
		OutStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.26f, 0.59f, 0.98f, 0.35f);
		OutStyle.Colors[ImGuiCol_DragDropTarget] = ImVec4(1.00f, 0.00f, 0.00f, 0.90f);
		OutStyle.Colors[ImGuiCol_NavCursor] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
		OutStyle.Colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
		OutStyle.Colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
		OutStyle.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.35f);
	}

	/// @brief Set a style to the Windows Terminal theme.
	static void ApplyWindowsTerminalTheme(ImGuiStyle& OutStyle)
	{
		OutStyle.WindowRounding = 0.0f;
		OutStyle.FrameRounding = 0.0f;
		OutStyle.TabRounding = 0.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;

		constexpr ImVec4 Black = ImVec4(0.000f, 0.000f, 0.000f, 1.000f);
		constexpr ImVec4 Green = ImVec4(0.000f, 0.502f, 0.000f, 1.000f);
		constexpr ImVec4 Lime = ImVec4(0.000f, 1.000f, 0.000f, 1.000f);
		constexpr ImVec4 Gray = ImVec4(0.502f, 0.502f, 0.502f, 1.000f);

		OutStyle.Colors[ImGuiCol_Text] = Lime;
		OutStyle.Colors[ImGuiCol_TextDisabled] = Gray;
		OutStyle.Colors[ImGuiCol_WindowBg] = Black;
		OutStyle.Colors[ImGuiCol_FrameBg] = Black;
		OutStyle.Colors[ImGuiCol_TitleBg] = Green;
		OutStyle.Colors[ImGuiCol_TitleBgActive] = Lime;
		OutStyle.Colors[ImGuiCol_Border] = Green;
		OutStyle.Colors[ImGuiCol_Button] = Green;
		OutStyle.Colors[ImGuiCol_ButtonHovered] = Lime;
		OutStyle.Colors[ImGuiCol_ButtonActive] = Black;
		OutStyle.Colors[ImGuiCol_Header] = OutStyle.Colors[ImGuiCol_Button];
		OutStyle.Colors[ImGuiCol_HeaderHovered] = OutStyle.Colors[ImGuiCol_ButtonHovered];
		OutStyle.Colors[ImGuiCol_HeaderActive] = OutStyle.Colors[ImGuiCol_ButtonActive];
		OutStyle.Colors[ImGuiCol_SliderGrab] = Green;
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = Lime;
		OutStyle.Colors[ImGuiCol_Tab] = Black;
		OutStyle.Colors[ImGuiCol_TabHovered] = Green;
		OutStyle.Colors[ImGuiCol_TabSelected] = Lime;
	}

	/// @brief Set a style to the Windows XP theme.
	static void ApplyWindowsXPTheme(ImGuiStyle& OutStyle)
	{
		ImGui::StyleColorsLight(&OutStyle);

		OutStyle.WindowPadding = ImVec2(9.0f, 9.0f);
		OutStyle.FramePadding = ImVec2(7.0f, 4.0f);
		OutStyle.ItemSpacing = ImVec2(8.0f, 6.0f);
		OutStyle.WindowRounding = 6.0f;
		OutStyle.ChildRounding = 5.0f;
		OutStyle.FrameRounding = 4.0f;
		OutStyle.PopupRounding = 4.0f;
		OutStyle.ScrollbarRounding = 6.0f;
		OutStyle.GrabRounding = 4.0f;
		OutStyle.TabRounding = 5.0f;
		OutStyle.WindowBorderSize = 1.0f;
		OutStyle.FrameBorderSize = 1.0f;

		OutStyle.Colors[ImGuiCol_Text] = ImVec4(0.055f, 0.102f, 0.180f, 1.000f);
		OutStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.933f, 0.957f, 0.992f, 1.000f);
		OutStyle.Colors[ImGuiCol_ChildBg] = ImVec4(0.898f, 0.929f, 0.976f, 0.950f);
		OutStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.933f, 0.957f, 0.992f, 0.980f);
		OutStyle.Colors[ImGuiCol_Border] = ImVec4(0.259f, 0.459f, 0.757f, 0.850f);
		OutStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.980f, 0.988f, 1.000f, 1.000f);
		OutStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.506f, 0.706f, 0.976f, 0.250f);
		OutStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.506f, 0.706f, 0.976f, 0.400f);
		OutStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.204f, 0.420f, 0.800f, 1.000f);
		OutStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.086f, 0.333f, 0.757f, 1.000f);
		OutStyle.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.384f, 0.529f, 0.816f, 1.000f);
		OutStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.784f, 0.863f, 0.980f, 1.000f);
		OutStyle.Colors[ImGuiCol_Button] = ImVec4(0.506f, 0.706f, 0.976f, 0.300f);
		OutStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.365f, 0.612f, 0.965f, 0.520f);
		OutStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.204f, 0.420f, 0.800f, 0.650f);
		OutStyle.Colors[ImGuiCol_Header] = ImVec4(0.506f, 0.706f, 0.976f, 0.280f);
		OutStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.365f, 0.612f, 0.965f, 0.460f);
		OutStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.204f, 0.420f, 0.800f, 0.620f);
		OutStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.055f, 0.302f, 0.690f, 1.000f);
		OutStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.086f, 0.333f, 0.757f, 0.850f);
		OutStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.055f, 0.302f, 0.690f, 1.000f);
		OutStyle.Colors[ImGuiCol_Tab] = ImVec4(0.784f, 0.863f, 0.980f, 1.000f);
		OutStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.506f, 0.706f, 0.976f, 0.420f);
		OutStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.365f, 0.612f, 0.965f, 0.420f);
	}

	TArray<FString> GetThemeNames()
	{
		return
		{
			Theme_Default,
			Theme_Unreal,
			Theme_Amber,
			Theme_Amethyst,
			Theme_Charcoal,
			Theme_Crimson,
			Theme_Cyberpunk,
			Theme_DarkForest,
			Theme_DeepOcean,
			Theme_Dracula,
			Theme_Forest,
			Theme_HalfLife,
			Theme_HotDog,
			Theme_Mist,
			Theme_Mocha,
			Theme_Neon,
			Theme_Paper,
			Theme_Purple,
			Theme_Rose,
			Theme_Ruby,
			Theme_Sapphire,
			Theme_Steel,
			Theme_WindowsTerminal,
			Theme_WindowsXP,
		};
	}

	bool ApplyTheme(const FString& InThemeName, ImGuiStyle& OutStyle)
	{
		// Apply the defaults first, as some themes don't set every option.
		OutStyle = ImGuiStyle();
		ApplyDefaultTheme(OutStyle);
		
		if (InThemeName == Theme_Default)
		{
			return true;
		}
		
		if (InThemeName == Theme_Unreal)
		{
			ApplyUnrealTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Amber)
		{
			ApplyAmberTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Amethyst)
		{
			ApplyAmethystTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Charcoal)
		{
			ApplyCharcoalTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Crimson)
		{
			ApplyCrimsonTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Cyberpunk)
		{
			ApplyCyberpunkTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_DarkForest)
		{
			ApplyDarkForestTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_DeepOcean)
		{
			ApplyDeepOceanTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Dracula)
		{
			ApplyDraculaTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Forest)
		{
			ApplyForestTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_HalfLife)
		{
			ApplyHalfLifeTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_HotDog)
		{
			ApplyHotDogTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Mist)
		{
			ApplyMistTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Mocha)
		{
			ApplyMochaTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Neon)
		{
			ApplyNeonTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Paper)
		{
			ApplyPaperTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Purple)
		{
			ApplyPurpleTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Rose)
		{
			ApplyRoseTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Ruby)
		{
			ApplyRubyTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Sapphire)
		{
			ApplySapphireTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_Steel)
		{
			ApplySteelTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_WindowsTerminal)
		{
			ApplyWindowsTerminalTheme(OutStyle);
			return true;
		}

		if (InThemeName == Theme_WindowsXP)
		{
			ApplyWindowsXPTheme(OutStyle);
			return true;
		}
		
		return false;
	}
}
