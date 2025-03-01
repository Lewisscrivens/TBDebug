// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include "TBDebugWindow_Base.generated.h"

class UTBDebugComponent_Base;

struct FTBDebugWindowSettings
{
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
	
	/// Can the window render a menu bar?
	bool bEnableMenuBar = false;

	/// Can there be multiple instances of this window?
	bool bAllowMultipleInstances = false;
};

UCLASS(Abstract)
class TBDEBUG_API UTBDebugWindow_Base : public UObject
{
	GENERATED_BODY()

public:

	void Initialise(int32 InstanceID, const TOptional<FTBDebugWindowSettings> WindowParams = {});
	
	/// @brief Ran when the window is first created.
	virtual void OnWindowCreated() {}

	/// @brief Ran right before the window is removed.
	virtual void OnWindowRemoved() {}

	/// @brief Called from Debug subsystems tick function when DebugMode is enabled.
	virtual void TickWindow();
	
	/// @brief Called from Debug subsystems tick function when DebugMode is enabled. Will keep track of active window and calls DrawWindow.
	/// @note Is not called if the window is hidden.
	void Draw();

	/// @brief Draws the window ImGui widget.
	virtual void DrawWindow();

	/// @brief Draws the windows contents, by default it is advised to override this completely.
	virtual void DrawWindowContents();

	/// @brief Draws the windows menu bar.
	/// @note You don't need to call BeginMenu and EndMenu!
	/// @note This will not be called unless the window settings have bEnableMenuBar set to true!
	virtual void DrawMenuBar() {}

	/// @brief Called when the debugger is enabled / disabled.
	virtual void OnDebugStateChanged(bool bEnabled);

	/// @brief Rerun true to register the window should be drawn as an option in the debug menu.
	virtual bool IsWindowEnabled() const; 

	/// @brief Register a debug component of type UTBDebugComponent_Base, so it is ticked and drawn by default.
	void RegisterDebugComponent(UTBDebugComponent_Base* DebugComponent);

	/// @brief Remove and unregister a debug component of type UTBDebugComponent_Base.
	void RemoveDebugComponent(UTBDebugComponent_Base* DebugComponent);

	/// @brief Queue this window to be focussed next ImGui draw frame.
	void FocusWindow();
	
	/// @brief Get the windows settings.
	const FTBDebugWindowSettings& GetWindowSettings() const;

	/// @breif Close the window next draw frame.
	void CloseWindow();
	
	/// @breif Get the windows unique name ID assigned to the ImGui window.
	FString GetWindowID() const;

protected:
	
	/// List of debug components registered to this window.
	TArray<UTBDebugComponent_Base*> DebugComponents;
	
	FTBDebugWindowSettings WindowSettings = {};
	
	bool bWindowOpen = true;
	bool bWantsFocus = false;

private:

	int32 WindowID = INDEX_NONE;
};