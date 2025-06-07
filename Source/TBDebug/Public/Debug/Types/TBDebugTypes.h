// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <imgui.h>

#include "TBDebugTypes.generated.h"

DECLARE_DELEGATE(FTBDebugWindowEvent);

DEFINE_LOG_CATEGORY_STATIC(LogTBDebug, Log, All);

USTRUCT()
struct FTBDebugWindowSettings
{
	GENERATED_BODY()
	
	/// Initial screen-space size of the window.
	FVector2D WindowSize = FVector2D(350.0f, 500.0f);

	/// The name that will show up along the top of the ImGui window.
	FString WindowTitle = "Placeholder Title";

	/// The name that will show up in the ImGui menu.
	FString MenuTitle = "Placeholder Title";

	/// Category placement within the debug menu.
	/// @note Submenus are done via . like so Tools.SomeSubCategory
	FString MenuCategory = "Uncategorized";

	/// The windows menu item's priority for ordering where higher priority means higher to the top of the list in its category.
	/// @note By default, its 100.
	int32 MenuPriority = 100;

	/// Menu bar tooltip shown when you hover over this option.
	TOptional<FString> MenuTooltip = TOptional<FString>();
	
	/// Initial screen-space location of the window.
	TOptional<FVector2D> WindowLocation = TOptional<FVector2D>();

	/// Opacity of the window.
	TOptional<float> WindowBackgroundAlpha = TOptional<float>();

	/// Should the window be automatically added to the menu bar on startup?
	bool bRegisterInMenuBar = true;

	/// Should allow multiple instances of the owning window to be open at any given time.
	bool bAllowMultipleInstances = true;
	
	/// Additional window flags to push before drawing this window.
	int32 WindowFlags = ImGuiWindowFlags_NoFocusOnAppearing;
};

UENUM()
enum class ETBNameContextLevel : uint8
{
	Minimal,	// Show object name
	Partial,	// Show object name with owner in brackets.
	Full		// Show object name at the end of its relative object path.
};

UENUM()
enum class ETBObjectFilter : uint8
{
	All,		// Show objects in any valid game world. In the case of PIE and run under one process you can filter for server owned objects from the client.
	Current,	// Show objects only in the current game world. (This will always be the client world)
};

/// @brief Unreal representation of an ImGui style, so it can be
/// correctly saved via the unreal engine reflection system.
USTRUCT()
struct FImGuiStyleData
{
    GENERATED_BODY()

	// Convert from ImGuiStyle to FImGuiStyleData
    void InitializeFromImGui(const ImGuiStyle& Style)
    {
        Alpha = Style.Alpha;
        DisabledAlpha = Style.DisabledAlpha;
        WindowPadding = FVector2D(Style.WindowPadding.x, Style.WindowPadding.y);
        WindowRounding = Style.WindowRounding;
        WindowBorderSize = Style.WindowBorderSize;
        WindowMinSize = FVector2D(Style.WindowMinSize.x, Style.WindowMinSize.y);
        WindowTitleAlign = FVector2D(Style.WindowTitleAlign.x, Style.WindowTitleAlign.y);
        WindowMenuButtonPosition = (int32)Style.WindowMenuButtonPosition;
        ChildRounding = Style.ChildRounding;
        ChildBorderSize = Style.ChildBorderSize;
        PopupRounding = Style.PopupRounding;
        PopupBorderSize = Style.PopupBorderSize;
        FramePadding = FVector2D(Style.FramePadding.x, Style.FramePadding.y);
        FrameRounding = Style.FrameRounding;
        FrameBorderSize = Style.FrameBorderSize;
        ItemSpacing = FVector2D(Style.ItemSpacing.x, Style.ItemSpacing.y);
        ItemInnerSpacing = FVector2D(Style.ItemInnerSpacing.x, Style.ItemInnerSpacing.y);
        CellPadding = FVector2D(Style.CellPadding.x, Style.CellPadding.y);
        TouchExtraPadding = FVector2D(Style.TouchExtraPadding.x, Style.TouchExtraPadding.y);
        IndentSpacing = Style.IndentSpacing;
        ColumnsMinSpacing = Style.ColumnsMinSpacing;
        ScrollbarSize = Style.ScrollbarSize;
        ScrollbarRounding = Style.ScrollbarRounding;
        GrabMinSize = Style.GrabMinSize;
        GrabRounding = Style.GrabRounding;
        LogSliderDeadzone = Style.LogSliderDeadzone;
        TabRounding = Style.TabRounding;
        TabBorderSize = Style.TabBorderSize;
        TabMinWidthForCloseButton = Style.TabMinWidthForCloseButton;
        TabBarBorderSize = Style.TabBarBorderSize;
        TabBarOverlineSize = Style.TabBarOverlineSize;
        TableAngledHeadersAngle = Style.TableAngledHeadersAngle;
        TableAngledHeadersTextAlign = FVector2D(Style.TableAngledHeadersTextAlign.x, Style.TableAngledHeadersTextAlign.y);
        ColorButtonPosition = (int32)Style.ColorButtonPosition;
        ButtonTextAlign = FVector2D(Style.ButtonTextAlign.x, Style.ButtonTextAlign.y);
        SelectableTextAlign = FVector2D(Style.SelectableTextAlign.x, Style.SelectableTextAlign.y);
        SeparatorTextBorderSize = Style.SeparatorTextBorderSize;
        SeparatorTextAlign = FVector2D(Style.SeparatorTextAlign.x, Style.SeparatorTextAlign.y);
        SeparatorTextPadding = FVector2D(Style.SeparatorTextPadding.x, Style.SeparatorTextPadding.y);
        DisplayWindowPadding = FVector2D(Style.DisplayWindowPadding.x, Style.DisplayWindowPadding.y);
        DisplaySafeAreaPadding = FVector2D(Style.DisplaySafeAreaPadding.x, Style.DisplaySafeAreaPadding.y);
        DockingSeparatorSize = Style.DockingSeparatorSize;
        MouseCursorScale = Style.MouseCursorScale;
        AntiAliasedLines = Style.AntiAliasedLines;
        AntiAliasedLinesUseTex = Style.AntiAliasedLinesUseTex;
        AntiAliasedFill = Style.AntiAliasedFill;
        CurveTessellationTol = Style.CurveTessellationTol;
        CircleTessellationMaxError = Style.CircleTessellationMaxError;
        HoverStationaryDelay = Style.HoverStationaryDelay;
        HoverDelayShort = Style.HoverDelayShort;
        HoverDelayNormal = Style.HoverDelayNormal;
        HoverFlagsForTooltipMouse = (int32)Style.HoverFlagsForTooltipMouse;
        HoverFlagsForTooltipNav = (int32)Style.HoverFlagsForTooltipNav;

    	Colors.Empty();
    	for (int i = 0; i < IM_ARRAYSIZE(Style.Colors); ++i)
    	{
    		Colors.Add(FLinearColor(Style.Colors[i].x, Style.Colors[i].y, Style.Colors[i].z, Style.Colors[i].w));
    	}
    }

    // Convert from FImGuiStyleData to ImGuiStyle
    ImGuiStyle ToImGuiStyle() const
    {
    	ImGuiStyle Style;
    	
        Style.Alpha = Alpha;
        Style.DisabledAlpha = DisabledAlpha;
        Style.WindowPadding = ImVec2(WindowPadding.X, WindowPadding.Y);
        Style.WindowRounding = WindowRounding;
        Style.WindowBorderSize = WindowBorderSize;
        Style.WindowMinSize = ImVec2(WindowMinSize.X, WindowMinSize.Y);
        Style.WindowTitleAlign = ImVec2(WindowTitleAlign.X, WindowTitleAlign.Y);
        Style.WindowMenuButtonPosition = (ImGuiDir)WindowMenuButtonPosition;
        Style.ChildRounding = ChildRounding;
        Style.ChildBorderSize = ChildBorderSize;
        Style.PopupRounding = PopupRounding;
        Style.PopupBorderSize = PopupBorderSize;
        Style.FramePadding = ImVec2(FramePadding.X, FramePadding.Y);
        Style.FrameRounding = FrameRounding;
        Style.FrameBorderSize = FrameBorderSize;
        Style.ItemSpacing = ImVec2(ItemSpacing.X, ItemSpacing.Y);
        Style.ItemInnerSpacing = ImVec2(ItemInnerSpacing.X, ItemInnerSpacing.Y);
        Style.CellPadding = ImVec2(CellPadding.X, CellPadding.Y);
        Style.TouchExtraPadding = ImVec2(TouchExtraPadding.X, TouchExtraPadding.Y);
        Style.IndentSpacing = IndentSpacing;
        Style.ColumnsMinSpacing = ColumnsMinSpacing;
        Style.ScrollbarSize = ScrollbarSize;
        Style.ScrollbarRounding = ScrollbarRounding;
        Style.GrabMinSize = GrabMinSize;
        Style.GrabRounding = GrabRounding;
        Style.LogSliderDeadzone = LogSliderDeadzone;
        Style.TabRounding = TabRounding;
        Style.TabBorderSize = TabBorderSize;
        Style.TabMinWidthForCloseButton = TabMinWidthForCloseButton;
        Style.TabBarBorderSize = TabBarBorderSize;
        Style.TabBarOverlineSize = TabBarOverlineSize;
        Style.TableAngledHeadersAngle = TableAngledHeadersAngle;
        Style.TableAngledHeadersTextAlign = ImVec2(TableAngledHeadersTextAlign.X, TableAngledHeadersTextAlign.Y);
        Style.ColorButtonPosition = (ImGuiDir)ColorButtonPosition;
        Style.ButtonTextAlign = ImVec2(ButtonTextAlign.X, ButtonTextAlign.Y);
        Style.SelectableTextAlign = ImVec2(SelectableTextAlign.X, SelectableTextAlign.Y);
        Style.SeparatorTextBorderSize = SeparatorTextBorderSize;
        Style.SeparatorTextAlign = ImVec2(SeparatorTextAlign.X, SeparatorTextAlign.Y);
        Style.SeparatorTextPadding = ImVec2(SeparatorTextPadding.X, SeparatorTextPadding.Y);
        Style.DisplayWindowPadding = ImVec2(DisplayWindowPadding.X, DisplayWindowPadding.Y);
        Style.DisplaySafeAreaPadding = ImVec2(DisplaySafeAreaPadding.X, DisplaySafeAreaPadding.Y);
        Style.DockingSeparatorSize = DockingSeparatorSize;
        Style.MouseCursorScale = MouseCursorScale;
        Style.AntiAliasedLines = AntiAliasedLines;
        Style.AntiAliasedLinesUseTex = AntiAliasedLinesUseTex;
        Style.AntiAliasedFill = AntiAliasedFill;
        Style.CurveTessellationTol = CurveTessellationTol;
        Style.CircleTessellationMaxError = CircleTessellationMaxError;
        Style.HoverStationaryDelay = HoverStationaryDelay;
        Style.HoverDelayShort = HoverDelayShort;
        Style.HoverDelayNormal = HoverDelayNormal;
        Style.HoverFlagsForTooltipMouse = (ImGuiHoveredFlags)HoverFlagsForTooltipMouse;
        Style.HoverFlagsForTooltipNav = (ImGuiHoveredFlags)HoverFlagsForTooltipNav;

    	for (int i = 0; i < IM_ARRAYSIZE(Style.Colors) && i < Colors.Num(); ++i)
    	{
    		const FLinearColor& C = Colors[i];
    		Style.Colors[i] = ImVec4(C.R, C.G, C.B, C.A);
    	}

    	return Style;
    }

    UPROPERTY(Config) 
    float Alpha = 1.0f;
    
    UPROPERTY(Config) 
    float DisabledAlpha = 0.6f;
    
    UPROPERTY(Config) 
    FVector2D WindowPadding = FVector2D(8,8);
    
    UPROPERTY(Config) 
    float WindowRounding = 7.0f;
    
    UPROPERTY(Config) 
    float WindowBorderSize = 1.0f;
    
    UPROPERTY(Config) 
    FVector2D WindowMinSize = FVector2D(32,32);
    
    UPROPERTY(Config) 
    FVector2D WindowTitleAlign = FVector2D(0.0f, 0.5f);
    
    UPROPERTY(Config) 
    int32 WindowMenuButtonPosition = 0;
    
    UPROPERTY(Config) 
    float ChildRounding = 0.0f;
    
    UPROPERTY(Config) 
    float ChildBorderSize = 1.0f;
    
    UPROPERTY(Config) 
    float PopupRounding = 0.0f;
    
    UPROPERTY(Config) 
    float PopupBorderSize = 1.0f;
    
    UPROPERTY(Config) 
    FVector2D FramePadding = FVector2D(4,3);
    
    UPROPERTY(Config) 
    float FrameRounding = 0.0f;
    
    UPROPERTY(Config) 
    float FrameBorderSize = 0.0f;
    
    UPROPERTY(Config) 
    FVector2D ItemSpacing = FVector2D(8,4);
    
    UPROPERTY(Config) 
    FVector2D ItemInnerSpacing = FVector2D(4,4);
    
    UPROPERTY(Config) 
    FVector2D CellPadding = FVector2D(4,2);
    
    UPROPERTY(Config) 
    FVector2D TouchExtraPadding = FVector2D(0,0);
    
    UPROPERTY(Config) 
    float IndentSpacing = 21.0f;
    
    UPROPERTY(Config) 
    float ColumnsMinSpacing = 6.0f;
    
    UPROPERTY(Config) 
    float ScrollbarSize = 14.0f;
    
    UPROPERTY(Config) 
    float ScrollbarRounding = 9.0f;
    
    UPROPERTY(Config) 
    float GrabMinSize = 10.0f;
    
    UPROPERTY(Config) 
    float GrabRounding = 0.0f;
    
    UPROPERTY(Config) 
    float LogSliderDeadzone = 4.0f;
    
    UPROPERTY(Config) 
    float TabRounding = 4.0f;
    
    UPROPERTY(Config) 
    float TabBorderSize = 0.0f;
    
    UPROPERTY(Config) 
    float TabMinWidthForCloseButton = 0.0f;
    
    UPROPERTY(Config) 
    float TabBarBorderSize = 1.0f;
    
    UPROPERTY(Config) 
    float TabBarOverlineSize = 0.0f;
    
    UPROPERTY(Config) 
    float TableAngledHeadersAngle = 0.0f;
    
    UPROPERTY(Config) 
    FVector2D TableAngledHeadersTextAlign = FVector2D(0.0f, 0.5f);
    
    UPROPERTY(Config) 
    int32 ColorButtonPosition = 1;
    
    UPROPERTY(Config) 
    FVector2D ButtonTextAlign = FVector2D(0.5f, 0.5f);
    
    UPROPERTY(Config) 
    FVector2D SelectableTextAlign = FVector2D(0.0f, 0.0f);
    
    UPROPERTY(Config) 
    float SeparatorTextBorderSize = 1.0f;
    
    UPROPERTY(Config) 
    FVector2D SeparatorTextAlign = FVector2D(0.0f, 0.5f);
    
    UPROPERTY(Config) 
    FVector2D SeparatorTextPadding = FVector2D(20.0f, 3.0f);
    
    UPROPERTY(Config) 
    FVector2D DisplayWindowPadding = FVector2D(19,19);
    
    UPROPERTY(Config) 
    FVector2D DisplaySafeAreaPadding = FVector2D(3,3);
    
    UPROPERTY(Config) 
    float DockingSeparatorSize = 4.0f;
    
    UPROPERTY(Config) 
    float MouseCursorScale = 1.0f;
    
    UPROPERTY(Config) 
    bool AntiAliasedLines = true;
    
    UPROPERTY(Config) 
    bool AntiAliasedLinesUseTex = true;
    
    UPROPERTY(Config) 
    bool AntiAliasedFill = true;
    
    UPROPERTY(Config) 
    float CurveTessellationTol = 1.25f;
    
    UPROPERTY(Config) 
    float CircleTessellationMaxError = 0.30f;
    
    UPROPERTY(Config) 
    TArray<FLinearColor> Colors;
    
    UPROPERTY(Config) 
    float HoverStationaryDelay = 0.15f;
    
    UPROPERTY(Config) 
    float HoverDelayShort = 0.15f;
    
    UPROPERTY(Config) 
    float HoverDelayNormal = 0.4f;
    
    UPROPERTY(Config) 
    int32 HoverFlagsForTooltipMouse = 0;
    
    UPROPERTY(Config) 
    int32 HoverFlagsForTooltipNav = 0;
};