// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Managers/TBDebugThemeManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogTBDebugThemes, Log, All);

static const FString DefaultThemeName = "Default";
static const FString UnrealThemeName = "Unreal";

UTBDebugThemeManager::UTBDebugThemeManager()
	: ActiveThemeName(UnrealThemeName)
{
}

void UTBDebugThemeManager::Initialize()
{
	DefaultTheme = ImGui::GetStyle();
	LoadConfig();

	if (ActiveThemeName != DefaultThemeName)
	{
		ApplyTheme(ActiveThemeName);
	}
}

TArray<FString> UTBDebugThemeManager::GetThemeNames() const
{
	TArray<FString> ThemeNames =
	{
		DefaultThemeName,
		UnrealThemeName
	};

	if (!DebugThemeData.Themes.IsEmpty())
	{
		TArray<FString> CustomThemes;
		DebugThemeData.Themes.GetKeys(CustomThemes);
		ThemeNames.Append(CustomThemes);
	}

	return ThemeNames;
}

FString UTBDebugThemeManager::GetActiveThemeName() const
{
	return ActiveThemeName;
}

bool UTBDebugThemeManager::CreateOrOverwriteTheme(const FString& InThemeName, const ImGuiStyle& InStyle)
{
	if (InThemeName.IsEmpty() || InThemeName == DefaultThemeName || InThemeName == UnrealThemeName)
	{
		UE_LOG(LogTBDebugThemes, Warning, TEXT("Cannot overwrite default themes!"));
		return false;
	}
	
	FImGuiStyleData& NewStyle = DebugThemeData.Themes.FindOrAdd(InThemeName);
	NewStyle.InitializeFromImGui(InStyle);
	
	SaveConfig();
	return true;
}

void UTBDebugThemeManager::TryDeleteTheme(const FString& InThemeName)
{
	if (!DebugThemeData.Themes.Contains(InThemeName))
	{
		UE_LOG(LogTBDebugThemes, Warning, TEXT("Cannot find theme %s to delete!"), *InThemeName);
		return;
	}
	
	if (InThemeName == DefaultThemeName || InThemeName == UnrealThemeName)
	{
		UE_LOG(LogTBDebugThemes, Warning, TEXT("Cannot delete default themes!"));
		return;
	}

	DebugThemeData.Themes.Remove(InThemeName);
	SaveConfig();
}

void UTBDebugThemeManager::ApplyTheme(const FString& InThemeName)
{
	if (InThemeName == DefaultThemeName)
	{
		ImGuiStyle& ImGuiStyle = ImGui::GetStyle();
		ImGuiStyle = DefaultTheme;
	}
	else if (InThemeName ==UnrealThemeName)
	{
		ApplyUnrealTheme();
	}
	else if (DebugThemeData.Themes.Contains(InThemeName))
	{
		ImGuiStyle& ImGuiStyle = ImGui::GetStyle();
		ImGuiStyle = DebugThemeData.Themes.FindRef(InThemeName).ToImGuiStyle();
	}
	else
	{
		return;
	}
	
	ActiveThemeName = InThemeName;
	SaveConfig();
	ThemeChangedEvent.Broadcast();
}

// TODO: Add way to register custom default themes here from elsewhere...

void UTBDebugThemeManager::ApplyUnrealTheme()
{
	ImGuiStyle& ImGuiStyle = ImGui::GetStyle();
	
	ImGuiStyle.Alpha = 1.0f;
	ImGuiStyle.DisabledAlpha = 0.4f;
	ImGuiStyle.WindowPadding = ImVec2(6.0f, 6.0f);
	ImGuiStyle.WindowRounding = 0.0f;
	ImGuiStyle.WindowBorderSize = 1.0f;
	ImGuiStyle.WindowMinSize = ImVec2(32.0f, 32.0f);
	ImGuiStyle.WindowTitleAlign = ImVec2(0.5f, 0.5f);
	ImGuiStyle.WindowMenuButtonPosition = ImGuiDir_Left;
	ImGuiStyle.ChildRounding = 0.0f;
	ImGuiStyle.ChildBorderSize = 1.0f;
	ImGuiStyle.PopupRounding = 0.0f;
	ImGuiStyle.PopupBorderSize = 1.0f;
	ImGuiStyle.FramePadding = ImVec2(4.0f, 2.0f);
	ImGuiStyle.FrameRounding = 2.0f;
	ImGuiStyle.FrameBorderSize = 0.0f;
	ImGuiStyle.ItemSpacing = ImVec2(8.0f, 4.0f);
	ImGuiStyle.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
	ImGuiStyle.CellPadding = ImVec2(4.0f, 3.0f);
	ImGuiStyle.IndentSpacing = 21.0f;
	ImGuiStyle.ColumnsMinSpacing = 6.0f;
	ImGuiStyle.ScrollbarSize = 12.0f;
	ImGuiStyle.ScrollbarRounding = 9.0f;
	ImGuiStyle.GrabMinSize = 10.0f;
	ImGuiStyle.GrabRounding = 2.0f;
	ImGuiStyle.TabRounding = 2.0f;
	ImGuiStyle.TabBorderSize = 0.0f;
	ImGuiStyle.TabMinWidthForCloseButton = 0.0f;
	ImGuiStyle.ColorButtonPosition = ImGuiDir_Right;
	ImGuiStyle.ButtonTextAlign = ImVec2(0.5f, 0.5f);
	ImGuiStyle.SelectableTextAlign = ImVec2(0.0f, 0.0f);
	
	ImGuiStyle.Colors[ImGuiCol_Text] = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_TextDisabled] = ImVec4(0.49f, 0.49f, 0.49f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.06f, 0.06f, 0.93f);
	ImGuiStyle.Colors[ImGuiCol_ChildBg] = ImVec4(1.0f, 1.0f, 1.0f, 0.0f);
	ImGuiStyle.Colors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.07f, 0.07f, 0.93f);
	ImGuiStyle.Colors[ImGuiCol_Border] = ImVec4(0.42f, 0.42f, 0.49f, 0.5f);
	ImGuiStyle.Colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
	ImGuiStyle.Colors[ImGuiCol_FrameBg] = ImVec4(0.2f, 0.2f, 0.21f, 0.54f);
	ImGuiStyle.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.4f, 0.4f, 0.4f, 0.4f);
	ImGuiStyle.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.17f, 0.17f, 0.17f, 0.67f);
	ImGuiStyle.Colors[ImGuiCol_TitleBg] = ImVec4(0.04f, 0.04f, 0.04f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.28f, 0.28f, 0.28f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.0f, 0.0f, 0.0f, 0.50f);
	ImGuiStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.13f, 0.13f, 0.13f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.02f, 0.02f, 0.02f, 0.52f);
	ImGuiStyle.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.93f, 0.93f, 0.93f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_SliderGrab] = ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.85f, 0.85f, 0.85f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_Button] = ImVec4(0.43f, 0.43f, 0.43f, 0.40f);
	ImGuiStyle.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.45f, 0.46f, 0.46f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_ButtonActive] = ImVec4(0.41f, 0.41f, 0.41f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_Header] = ImVec4(0.22f, 0.22f, 0.22f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.32f, 0.32f, 0.32f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_HeaderActive] = ImVec4(0.28f, 0.28f, 0.28f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_Separator] = ImVec4(0.42f, 0.42f, 0.49f, 0.5f);
	ImGuiStyle.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.71f, 0.71f, 0.71f, 0.77f);
	ImGuiStyle.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.9f, 0.9f, 0.9f, 0.25f);
	ImGuiStyle.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.8f, 0.8f, 0.8f, 0.67f);
	ImGuiStyle.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.45f, 0.45f, 0.45f, 0.9f);
	ImGuiStyle.Colors[ImGuiCol_Tab] = ImVec4(0.69f, 0.69f, 0.69f, 0.31f);
	ImGuiStyle.Colors[ImGuiCol_TabHovered] = ImVec4(0.69f, 0.69f, 0.69f, 0.8f);
	ImGuiStyle.Colors[ImGuiCol_TabSelected] = ImVec4(0.47f, 0.49f, 0.51f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_TabDimmed] = ImVec4(0.47f, 0.49f, 0.51f, 0.25f);
	ImGuiStyle.Colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.47f, 0.49f, 0.51f, 0.67f);
	ImGuiStyle.Colors[ImGuiCol_PlotLines] = ImVec4(0.6f, 0.6f, 0.6f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(1.0f, 0.42f, 0.34f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.7f, 0.6f, 0.14f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(1.0f, 0.6f, 0.0f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_TableHeaderBg] = ImVec4(0.18f, 0.18f, 0.2f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.3f, 0.3f, 0.34f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.22f, 0.22f, 0.24f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_TableRowBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
	ImGuiStyle.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.0f, 1.0f, 1.0f, 0.06f);
	ImGuiStyle.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.86f, 0.86f, 0.86f, 0.34f);
	ImGuiStyle.Colors[ImGuiCol_DragDropTarget] = ImVec4(1.0f, 1.0f, 0.0f, 0.89f);
	ImGuiStyle.Colors[ImGuiCol_NavCursor] = ImVec4(0.6f, 0.6f, 0.6f, 1.0f);
	ImGuiStyle.Colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.0f, 1.0f, 1.0f, 0.6f);
	ImGuiStyle.Colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.8f, 0.8f, 0.8f, 0.2f);
	ImGuiStyle.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.8f, 0.8f, 0.8f, 0.34f);
}