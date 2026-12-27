// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
#include <imgui_internal.h>
THIRD_PARTY_INCLUDES_END

#include <TBImGuiContext.h>
#include <Fonts/IconsFontAwesome.h>

#include "Types/TBDebugTypes.h"

#include "TBDebugWindow_Base.generated.h"

class UTBDebugComponent_Base;

DECLARE_MULTICAST_DELEGATE(FTBDebugWindowMulticastEvent);

UCLASS(Abstract)
class TBDEBUG_API UTBDebugWindow_Base : public UObject
{
	GENERATED_BODY()

	friend class UTBDebugWindowManager;

protected:

	void WindowCreated();
	void WindowRemoved();

	/// @brief Ran when this window type is registered into the debug window manager.
	/// @note Only ran on the CDO context once, use Initialize for instance specific functionality.
	virtual void Registered() {}
	
	/// @brief Ran when a new window of this type is instanced.
	virtual void WindowInitialize(int32 InInstanceID, const TOptional<FTBDebugWindowSettings> InWindowParams = {});
	
	/// @brief Ran when the window is first created.
	virtual void OnWindowCreated() {}

	/// @brief Ran right before the window is removed.
	virtual void OnWindowRemoved() {}

	/// @brief Ran when the world has finished initializing actors.
	virtual void OnWorldInitialized(UWorld* InWorld) {}

	/// @brief Ran as the world is finishing being destroyed.
	virtual void OnWorldDestroy(UWorld* InWorld) {}

	/// @brief Called every frame while the window is open, even if the debugger is hidden.
	virtual void TickWindow(float DeltaSeconds) {}
	
	/// @brief Called from Debug subsystems tick function when DebugMode is enabled.
	/// @note Is not called if the window is hidden.
	void Draw();

	/// @brief Get the first location of the window, stepped down and right for each window already open.
	/// @note This is similar to the way windows functions when opening new windows and avoids them stacking ontop of each other.
	FVector2D GetCascadeLocation(const FVector2D& InWindowSize) const;
	
	/// @brief Called when the debugger is enabled / disabled.
	virtual void OnDebugStateChanged(bool bEnabled) {}
	
public:
	
	/// @brief Draws the window ImGui widget.
	virtual void DrawWindow();

	/// @brief Draws the window's contents. By default, it is advised to override this completely.
	virtual void DrawWindowContents() {}
	
	/// @brief Rerun true to register the window should be drawn as an option in the debug menu.
	virtual bool IsWindowEnabled() const; 

	/// @brief Queue this window to be focussed next ImGui draw frame.
	void FocusWindow();
	
	/// @brief Get the window settings.
	const FTBDebugWindowSettings& GetWindowSettings() const;

	/// @brief Close the window next draw frame.
	void CloseWindow();
	
	/// @brief Get the window unique name assigned to the ImGui window.
	FString GetWindowName() const;

	/// @brief Get the window unique ID assigned to the ImGui window.
	int32 GetWindowID() const;
	
	/// @brief Ran when this window is initialized.
	FTBDebugWindowMulticastEvent OnWindowCreatedEvent;

	/// @brief Ran when this window is closed/removed.
	FTBDebugWindowMulticastEvent OnWindowRemovedEvent;

protected:
	
	FTBDebugWindowSettings WindowSettings;
	
	bool bWindowOpen = true;
	bool bWantsFocus = false;

private:

	int32 WindowID = INDEX_NONE;

	/// How many steps the window is offset by when it first opens.
	int32 CascadeIndex = 0;
};
