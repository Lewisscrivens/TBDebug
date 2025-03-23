// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <imgui.h>

#include "TBDebugTypes.generated.h"

DECLARE_DELEGATE(FTBDebugWindowEvent);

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