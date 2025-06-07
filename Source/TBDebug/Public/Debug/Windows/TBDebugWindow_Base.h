// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include <imgui.h>
#include <imgui_internal.h>
#include <ImGuiContext.h>
#include <Fonts/FontAwesomeHelpers.h>

#include "Debug/Types/TBDebugTypes.h"

#include "TBDebugWindow_Base.generated.h"

class UTBDebugComponent_Base;

DECLARE_MULTICAST_DELEGATE(FTBDebugWindowMulticastEvent);

UCLASS(Abstract)
class TBDEBUG_API UTBDebugWindow_Base : public UObject
{
	GENERATED_BODY()

	friend class UTBDebugWindowManager;

protected:

	/// @brief Ran when this window type is registered into the debug window manager.
	/// @note Only ran on the CDO context once, use Initialize for instance specific functionality.
	virtual void Registered() {}
	
	void WindowCreated();
	void WindowRemoved();
	
public:

	/// @brief Ran when a new window of this type is instanced.
	virtual void WindowInitialize(int32 InInstanceID, const TOptional<FTBDebugWindowSettings> InWindowParams = {});
	
	/// @brief Ran when the window is first created.
	virtual void OnWindowCreated() {}

	/// @brief Ran right before the window is removed.
	virtual void OnWindowRemoved() {}

	/// @brief Called from Debug subsystems tick function when DebugMode is enabled.
	virtual void TickWindow();
	
	/// @brief Called from Debug subsystems tick function when DebugMode is enabled.
	/// @note Is not called if the window is hidden.
	void Draw();

	/// @brief Draws the window ImGui widget.
	virtual void DrawWindow();

	/// @brief Draws the window's contents. By default, it is advised to override this completely.
	virtual void DrawWindowContents();

	/// @brief Called when the debugger is enabled / disabled.
	virtual void OnDebugStateChanged(bool bEnabled);

	/// @brief Rerun true to register the window should be drawn as an option in the debug menu.
	virtual bool IsWindowEnabled() const; 

	/// TODO: Going to remove these and have them register from the component side to the window.
	/// @brief Register a debug component of type UTBDebugComponent_Base, so it is ticked and drawn by default.
	void RegisterDebugComponent(UTBDebugComponent_Base* InDebugComponent);

	/// TODO: Going to remove these and have them register from the component side to the window.
	/// @brief Remove and unregister a debug component of type UTBDebugComponent_Base.
	void RemoveDebugComponent(UTBDebugComponent_Base* InDebugComponent);

	/// @brief Queue this window to be focussed next ImGui draw frame.
	void FocusWindow();
	
	/// @brief Get the windows settings.
	const FTBDebugWindowSettings& GetWindowSettings() const;

	/// @breif Close the window next draw frame.
	void CloseWindow();
	
	/// @breif Get the windows unique name ID assigned to the ImGui window.
	FString GetWindowID() const;
	
	/// @brief Ran when this window is initialized.
	FTBDebugWindowMulticastEvent OnWindowCreatedEvent;

	/// @brief Ran when this window is closed/removed.
	FTBDebugWindowMulticastEvent OnWindowRemovedEvent;

protected:
	
	/// List of debug components registered to this window.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTBDebugComponent_Base>> DebugComponents;
	
	FTBDebugWindowSettings WindowSettings;
	
	bool bWindowOpen = true;
	bool bWantsFocus = false;

private:

	int32 WindowID = INDEX_NONE;
};