// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Engine/EngineBaseTypes.h>
#include <Input/Events.h>
#include <InputCoreTypes.h>
#include <Layout/SlateRect.h>

#include "Widgets/TBDebugWidget_SearchBar.h"
#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_UI.generated.h"

class SWidget;
class UWidget;

class FTBDebugUIInputRecorder;

/// @brief A widget listed in the widgets tab.
struct FTBDebugWidgetEntry
{
	FString ItemName = "";
	FString ClassName = "";

	TWeakPtr<SWidget> SlateWeak = nullptr;

	/// Null for a widget that was made in Slate.
	TWeakObjectPtr<UWidget> WidgetWeak = nullptr;

	int32 ParentIdx = INDEX_NONE;
	TArray<int32> Children;

	FVector2D Size = FVector2D::ZeroVector;

	/// Area of the screen the widget can be seen in, as its parents may cut it off.
	FSlateRect ClipRect = FSlateRect();

	/// Order the widget is drawn in, higher is on top.
	int32 LayerID = 0;

	/// True if the widget and all of its parents are visible.
	bool bShown = false;

	/// True if the widget stops clicks from reaching what is below it.
	bool bTakesClicks = false;

	/// True if the widget is drawn on a component in the world, and not on the screen.
	bool bInWorld = false;

	/// True if the widget or one of its children passes the search.
	bool bPassesSearch = false;
};

/// @brief The state of the player's input as the game set it up, without the changes the debugger makes to it.
struct FTBDebugUIInputState
{
	TWeakPtr<SWidget> FocusedWidgetWeak = nullptr;
	TWeakPtr<SWidget> MouseCaptorWeak = nullptr;

	FString InputModeName = "";
	EMouseCaptureMode MouseCaptureMode = EMouseCaptureMode::NoCapture;
	EMouseLockMode MouseLockMode = EMouseLockMode::DoNotLock;

	bool bShowMouseCursor = false;
	bool bIgnoreInput = false;
};

/// @brief The types of event in the history of the input tab.
UENUM()
enum class ETBDebugUIEventType : uint8
{
	KeyDown, 		/// A key or gamepad button was pressed.
	KeyUp, 			/// A key or gamepad button was released.
	MouseDown, 		/// A mouse button was pressed.
	MouseUp, 		/// A mouse button was released.
	DoubleClick, 	/// A mouse button was pressed twice.
	Scroll, 		/// The mouse wheel was turned.
	Focus, 			/// A widget got the focus.
	CaptureMouse, 	/// A widget started taking all mouse input.
	ReleaseMouse 	/// A widget stopped taking all mouse input.
};

/// @brief An input or focus change that reached the game's UI.
struct FTBDebugUIEvent
{
	ETBDebugUIEventType Type = ETBDebugUIEventType::KeyDown;
	FKey Key;

	/// The widget that used the event, or that the focus or mouse went to. Empty if nothing used it.
	FString HandlerName = "";
	TWeakPtr<const SWidget> HandlerWeak = nullptr;

	/// Code that used the event before any widget could, empty if there was none.
	FString InputProcessorName = "";

	/// Widgets that were offered the event first and did not use it.
	TArray<FString> IgnoredByNames;

	/// The widget that had the focus before.
	FString PreviousFocusName = "";

	/// Why the focus changed.
	EFocusCause FocusCause = EFocusCause::Mouse;

	/// Unique to each event, higher for newer ones.
	uint32 ID = 0;

	uint64 FrameNumber = 0;

	/// Seconds since the engine started.
	double Time = 0.0;
};

/// @brief Lists the widgets on screen, finds them with the mouse, and shows which widgets use the player's input.
UCLASS()
class TBDEBUG_API UTBDebugWindow_UI : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_UI();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void OnWindowRemoved() override;
	virtual void TickWindow(float DeltaSeconds) override;
	virtual void OnDebugStateChanged(bool bEnabled) override;
	/// End UTBDebugWindow Override

	/// @brief Draw the tree of widgets.
	void DrawWidgetsTab();

	/// @brief Draw the widget picker's button, the options and the search of the widgets tab.
	void DrawWidgetsMenuBar();

	/// @brief Draw the row of a widget, followed by the rows of its children if it is open.
	void DrawWidgetRow_Recursive(int32 InEntryIdx);

	/// @brief Will clear then populate the widget entries with the widgets on the screen and in the world.
	void BuildWidgetTree();

	/// @brief Add a widget and everything below it to the widget entries.
	/// @param InParentIdx Entry the widget belongs to, INDEX_NONE for none.
	/// @param InClipRect Area of the screen that the parents of the widget can be seen in.
	/// @param bParentShown True if all the parents of the widget are visible.
	/// @param bParentTakesClicks True if the parents of the widget let it take clicks.
	/// @param bInWorld True if the widget is drawn on a component in the world.
	void AddWidget_Recursive(const TSharedRef<SWidget>& InWidget, int32 InParentIdx, const FSlateRect& InClipRect, bool bParentShown, bool bParentTakesClicks, bool bInWorld);

	/// @brief Find which widgets pass the search, and the parents that lead to them.
	void FilterWidgetTree();

	/// @brief Hide the debugger and pick a widget on screen with the mouse.
	void StartPicking();

	/// @brief Go back to the debugger.
	void StopPicking();

	/// @brief Show the widgets under the mouse, and select the picked one when it is clicked.
	void UpdatePicking();

	/// @brief Draw the state of the player's input and the history of events.
	void DrawInputTab();

	/// @brief Draw what has the focus and the mouse, and the input mode.
	void DrawInputState();

	/// @brief Draw the table of events and the details of the selected one.
	void DrawInputHistory();

	/// @brief Draw everything known about an event.
	void DrawEventDetails(const FTBDebugUIEvent& InEvent) const;

	/// @brief Remember the state of the player's input while the debugger is not changing it.
	void UpdateInputState();

	TArray<FTBDebugWidgetEntry> WidgetEntries;
	double LastTreeUpdateTime = 0.0;

	FTBDebugWidget_SearchBar WidgetSearchFilter;
	bool bShowHiddenWidgets = true;
	bool bShowSlateWidgets = false;

	/// The selected widget stays outlined, and is scrolled to when it is picked on screen.
	TWeakPtr<SWidget> SelectedWidgetWeak = nullptr;
	bool bScrollToSelected = false;

	/// Entries that are opened to get to the selected widget.
	TSet<int32> SelectedParents;

	bool bPicking = false;

	/// How many widgets down from the top one to pick, changed with the mouse wheel.
	int32 PickDepth = 0;

	/// Unset until the debugger has been closed once while this window is open.
	TOptional<FTBDebugUIInputState> InputState = TOptional<FTBDebugUIInputState>();

	/// Records the history, null in builds where Slate does not report its events.
	TSharedPtr<FTBDebugUIInputRecorder> InputRecorder = nullptr;

	FTBDebugWidget_SearchBar EventSearchFilter;

	/// Types of event that are left out of the history.
	TSet<ETBDebugUIEventType> HiddenEventTypes;

	/// ID of the event whose details are shown.
	TOptional<uint32> SelectedEventID = TOptional<uint32>();

	/// Share of the height given to the history, and to the details of the selected event in it.
	float HistoryHeightRatio = 0.65f;
	float EventDetailsHeightRatio = 0.4f;
};
