// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_UI.h"

#include <Blueprint/UserWidget.h>
#include <Components/PanelSlot.h>
#include <Components/Widget.h>
#include <Components/WidgetComponent.h>
#include <Debugging/SlateDebugging.h>
#include <Engine/GameViewportClient.h>
#include <Engine/LocalPlayer.h>
#include <Engine/World.h>
#include <Framework/Application/SlateApplication.h>
#include <Framework/Application/SlateUser.h>
#include <GameFramework/PlayerController.h>
#include <Layout/ArrangedChildren.h>
#include <Layout/Children.h>
#include <Slate/SObjectWidget.h>
#include <Types/ReflectionMetadata.h>
#include <UObject/UObjectIterator.h>
#include <Widgets/SNullWidget.h>
#include <Widgets/SViewport.h>

#include <TBImGuiUtils.h>

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugViewportLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Subsystems/TBDebugSubsystem.h"
#include "Utils/TBDebugUtils.h"

static const FColor HoveredWidgetColor(255, 210, 60);
static const FColor SelectedWidgetColor(80, 200, 255);

/// @brief Get the UMG widget that made a Slate widget.
/// @returns Null if it was made in Slate.
static UWidget* FindUMGWidget(const SWidget& InWidget)
{
	UWidget* const Widget = Cast<UWidget>(FReflectionMetaData::GetWidgetSourceObject(InWidget));
	if (IsValid(Widget))
	{
		return Widget;
	}

	// User widgets get a new wrapper with no meta data when they're added to the screen again, so get the widget from the wrapper.
	static const FName ObjectWidgetType(TEXT("SObjectWidget"));
	return InWidget.GetType() == ObjectWidgetType ? GetValid(static_cast<const SObjectWidget&>(InWidget).GetWidgetObject()) : nullptr;
}

/// @brief Returns true if a widget is the game's viewport, which passes input on to the player controller.
static bool IsGameViewport(const SWidget& InWidget)
{
	static const FName ViewportType(TEXT("SViewport"));
	return InWidget.GetType() == ViewportType;
}

/// @brief Returns true if a widget is the debugger, which covers the game's viewport.
static bool IsDebuggerOverlay(const SWidget& InWidget)
{
	static const FName OverlayType(TEXT("SImGuiViewportWidget"));
	return InWidget.GetType() == OverlayType;
}

/// @brief Get the name of a widget, after the user widget it is in.
static FString GetWidgetName(const SWidget& InWidget)
{
	const UWidget* const Widget = FindUMGWidget(InWidget);
	if (!IsValid(Widget))
	{
		return IsGameViewport(InWidget) ? FString("Game Viewport") : InWidget.GetTypeAsString();
	}

	const UUserWidget* const UserWidget = Widget->GetTypedOuter<UUserWidget>();
	return IsValid(UserWidget) ? FString::Printf(TEXT("%s.%s"), *UserWidget->GetName(), *Widget->GetName()) : Widget->GetName();
}

/// @brief Get the position in ImGui of a position on the desktop, which is what Slate uses.
static ImVec2 GetImGuiPosition(const FVector2f& InDesktopPosition)
{
	return InDesktopPosition - ImGui::GetScreenSpaceAbsolutePosition() + FVector2f(ImGui::GetMainViewport()->Pos);
}

/// @brief Outline a widget on the screen, behind the debugger's windows.
static void DrawWidgetOutline(const SWidget& InWidget, const FColor& InColor)
{
	const FSlateRect Bounds = InWidget.GetTickSpaceGeometry().GetRenderBoundingRect();
	const ImVec2 Min = GetImGuiPosition(FVector2f(Bounds.Left, Bounds.Top));
	const ImVec2 Max = GetImGuiPosition(FVector2f(Bounds.Right, Bounds.Bottom));

	ImDrawList* const DrawList = ImGui::GetBackgroundDrawList(ImGui::GetMainViewport());
	DrawList->AddRectFilled(Min, Max, ImGui::ToImU32(InColor.WithAlpha(30)));
	DrawList->AddRect(Min, Max, ImGui::ToImU32(InColor), 0.0f, 2.0f);
}

/// @brief Draw a widget as a button that opens it, or as text if it was made in Slate.
static void DrawWidgetButton(const SWidget* InWidget)
{
	if (!InWidget)
	{
		ImGui::TextDisabled("None");
		return;
	}

	UWidget* const Widget = FindUMGWidget(*InWidget);
	if (IsValid(Widget))
	{
		FTBDebugWidgetLibrary::DrawObjectButton(Widget);
	}
	else
	{
		ImGui::TextAligned("%s", TCHAR_TO_UTF8(*GetWidgetName(*InWidget)));
	}
}

/// @brief Get what used an event, for the history.
static FString GetHandlerText(const FTBDebugUIEvent& InEvent)
{
	if (!InEvent.InputProcessorName.IsEmpty())
	{
		return FString::Printf(TEXT("%s (Input Processor)"), *InEvent.InputProcessorName);
	}

	return InEvent.HandlerName.IsEmpty() ? FString("Nothing") : InEvent.HandlerName;
}

#if WITH_SLATE_DEBUGGING
/// @brief Get the color of what used an event.
static FColor GetHandlerColor(const FTBDebugUIEvent& InEvent)
{
	if (!InEvent.InputProcessorName.IsEmpty())
	{
		return FColor(255, 190, 60);
	}

	if (InEvent.HandlerName.IsEmpty())
	{
		return FColor(150, 150, 150);
	}

	return InEvent.HandlerName == TEXT("Game Viewport") ? FColor(110, 170, 255) : FColor(90, 210, 110);
}

/// @brief Records the input and focus changes that reach the UI of a game viewport.
class FTBDebugUIInputRecorder : public FSlateDebugging::IWidgetInputRoutingEvent
{

public:

	FTBDebugUIInputRecorder();
	virtual ~FTBDebugUIInputRecorder();

	/// Begin IWidgetInputRoutingEvent Override
	virtual void OnProcessInput(ESlateDebuggingInputEvent InputEventType, const FInputEvent& Event) override;
	virtual void OnPreProcessInput(ESlateDebuggingInputEvent InputEventType, const TCHAR* InputPrecessorName, bool bHandled) override;
	virtual void OnRouteInput(ESlateDebuggingInputEvent InputEventType, const FName& RoutedType) override;
	virtual void OnInputEvent(ESlateDebuggingInputEvent InputEventType, const FReply& InReply, const TSharedPtr<SWidget>& HandlerWidget) override;
	virtual void OnInputRouted(ESlateDebuggingInputEvent InputEventType) override;
	virtual void OnInputProcessed(ESlateDebuggingInputEvent InputEventType) override;
	/// End IWidgetInputRoutingEvent Override

	/// @brief Set the viewport to record the input of.
	void SetViewport(const TSharedPtr<SWidget>& InViewport);

	/// Recorded events, oldest first.
	TArray<FTBDebugUIEvent> Events;

	bool bPaused = false;

private:

	/// @brief An input that Slate is still handing out.
	struct FPendingInput
	{
		FTBDebugUIEvent Event;

		/// False for input that is not recorded, like mouse movement.
		bool bRecorded = false;

		/// True once a widget of the game was offered the input.
		bool bReachedGame = false;

		/// True if the debugger used the input.
		bool bUsedByDebugger = false;
	};

	/// @brief Returns the type an input is recorded as, unset if it is not recorded.
	static TOptional<ETBDebugUIEventType> GetRecordedType(ESlateDebuggingInputEvent InType);

	void HandleFocusChanged(const FSlateDebuggingFocusEventArgs& InArgs);
	void HandleMouseCaptureChanged(const FSlateDebuggingMouseCaptureEventArgs& InArgs);

	/// @brief Returns true if a widget is in the game's viewport, and is not the debugger.
	bool IsGameWidget(const TSharedPtr<const SWidget>& InWidget) const;

	void AddEvent(FTBDebugUIEvent& InEvent);

	/// Inputs that are being handed out, as one can lead to another.
	TArray<FPendingInput> PendingInputs;

	TWeakPtr<SWidget> ViewportWeak = nullptr;
	uint32 LastEventID = 0;
};

FTBDebugUIInputRecorder::FTBDebugUIInputRecorder()
{
	FSlateDebugging::RegisterWidgetInputRoutingEvent(this);
	FSlateDebugging::FocusEvent.AddRaw(this, &FTBDebugUIInputRecorder::HandleFocusChanged);
	FSlateDebugging::MouseCaptureEvent.AddRaw(this, &FTBDebugUIInputRecorder::HandleMouseCaptureChanged);
}

FTBDebugUIInputRecorder::~FTBDebugUIInputRecorder()
{
	FSlateDebugging::UnregisterWidgetInputRoutingEvent(this);
	FSlateDebugging::FocusEvent.RemoveAll(this);
	FSlateDebugging::MouseCaptureEvent.RemoveAll(this);
}

void FTBDebugUIInputRecorder::OnProcessInput(ESlateDebuggingInputEvent InputEventType, const FInputEvent& Event)
{
	FPendingInput& Input = PendingInputs.AddDefaulted_GetRef();

	// Ignore repeats from held keys, otherwise they would hide everything else.
	const TOptional<ETBDebugUIEventType> Type = GetRecordedType(InputEventType);
	Input.bRecorded = Type.IsSet() && !Event.IsRepeat();
	if (!Input.bRecorded)
	{
		return;
	}

	Input.Event.Type = Type.GetValue();
	if (Event.IsKeyEvent())
	{
		Input.Event.Key = static_cast<const FKeyEvent&>(Event).GetKey();
	}
	else if (Event.IsPointerEvent())
	{
		const FPointerEvent& PointerEvent = static_cast<const FPointerEvent&>(Event);
		const FKey WheelKey = PointerEvent.GetWheelDelta() < 0.0f ? EKeys::MouseScrollDown : EKeys::MouseScrollUp;
		Input.Event.Key = Input.Event.Type == ETBDebugUIEventType::Scroll ? WheelKey : PointerEvent.GetEffectingButton();
	}
}

void FTBDebugUIInputRecorder::OnPreProcessInput(ESlateDebuggingInputEvent InputEventType, const TCHAR* InputPrecessorName, bool bHandled)
{
	if (!bHandled || PendingInputs.IsEmpty() || !PendingInputs.Last().bRecorded)
	{
		return;
	}

	const FString ProcessorName = InputPrecessorName;
	PendingInputs.Last().Event.InputProcessorName = ProcessorName.IsEmpty() ? FString("Unnamed") : ProcessorName;
}

void FTBDebugUIInputRecorder::OnRouteInput(ESlateDebuggingInputEvent InputEventType, const FName& RoutedType)
{
	//...
}

void FTBDebugUIInputRecorder::OnInputEvent(ESlateDebuggingInputEvent InputEventType, const FReply& InReply, const TSharedPtr<SWidget>& HandlerWidget)
{
	if (PendingInputs.IsEmpty() || !PendingInputs.Last().bRecorded || !HandlerWidget.IsValid())
	{
		return;
	}

	// Skip events that are caused by the input, as they aren't a widget using it.
	if (InputEventType == ESlateDebuggingInputEvent::MouseEnter || InputEventType == ESlateDebuggingInputEvent::MouseLeave
		|| InputEventType == ESlateDebuggingInputEvent::DragDetected || InputEventType == ESlateDebuggingInputEvent::DragLeave)
	{
		return;
	}

	FPendingInput& Input = PendingInputs.Last();
	const bool bHandled = InReply.IsEventHandled();
	if (IsDebuggerOverlay(*HandlerWidget))
	{
		Input.bUsedByDebugger |= bHandled;
		return;
	}

	Input.bReachedGame |= IsGameWidget(HandlerWidget);
	if (bHandled)
	{
		Input.Event.HandlerName = GetWidgetName(*HandlerWidget);
		Input.Event.HandlerWeak = HandlerWidget;
		return;
	}

	// Every parent gets a preview of the input before the widget it's for, so ignore those or we would list all of them.
	const bool bPreview = InputEventType == ESlateDebuggingInputEvent::PreviewKeyDown || InputEventType == ESlateDebuggingInputEvent::PreviewMouseButtonDown;
	if (!bPreview && IsGameWidget(HandlerWidget))
	{
		Input.Event.IgnoredByNames.AddUnique(GetWidgetName(*HandlerWidget));
	}
}

void FTBDebugUIInputRecorder::OnInputRouted(ESlateDebuggingInputEvent InputEventType)
{
	//...
}

void FTBDebugUIInputRecorder::OnInputProcessed(ESlateDebuggingInputEvent InputEventType)
{
	if (PendingInputs.IsEmpty())
	{
		return;
	}

	FPendingInput Input = PendingInputs.Pop();
	if (!Input.bRecorded || Input.bUsedByDebugger)
	{
		return;
	}

	// If an input processor used the input then no widget was offered it. In that case, it was for the game if the game has focus.
	if (!Input.Event.InputProcessorName.IsEmpty())
	{
		Input.bReachedGame = IsGameWidget(FSlateApplication::Get().GetUserFocusedWidget(0));
	}

	if (Input.bReachedGame)
	{
		AddEvent(Input.Event);
	}
}

void FTBDebugUIInputRecorder::SetViewport(const TSharedPtr<SWidget>& InViewport)
{
	ViewportWeak = InViewport;
}

TOptional<ETBDebugUIEventType> FTBDebugUIInputRecorder::GetRecordedType(ESlateDebuggingInputEvent InType)
{
	switch (InType)
	{
		case ESlateDebuggingInputEvent::KeyDown: return ETBDebugUIEventType::KeyDown;
		case ESlateDebuggingInputEvent::KeyUp: return ETBDebugUIEventType::KeyUp;
		case ESlateDebuggingInputEvent::MouseButtonDown: return ETBDebugUIEventType::MouseDown;
		case ESlateDebuggingInputEvent::MouseButtonUp: return ETBDebugUIEventType::MouseUp;
		case ESlateDebuggingInputEvent::MouseButtonDoubleClick: return ETBDebugUIEventType::DoubleClick;
		case ESlateDebuggingInputEvent::MouseWheel: return ETBDebugUIEventType::Scroll;
		default: return TOptional<ETBDebugUIEventType>();
	}
}

void FTBDebugUIInputRecorder::HandleFocusChanged(const FSlateDebuggingFocusEventArgs& InArgs)
{
	if (InArgs.FocusEventType != ESlateDebuggingFocusEvent::FocusReceived || !IsGameWidget(InArgs.NewFocusedWidget))
	{
		return;
	}

	FTBDebugUIEvent Event;
	Event.Type = ETBDebugUIEventType::Focus;
	Event.HandlerName = GetWidgetName(*InArgs.NewFocusedWidget);
	Event.HandlerWeak = InArgs.NewFocusedWidget;
	Event.FocusCause = InArgs.FocusEvent.GetCause();
	if (InArgs.OldFocusedWidget.IsValid())
	{
		Event.PreviousFocusName = IsDebuggerOverlay(*InArgs.OldFocusedWidget) ? FString("Debugger") : GetWidgetName(*InArgs.OldFocusedWidget);
	}

	AddEvent(Event);
}

void FTBDebugUIInputRecorder::HandleMouseCaptureChanged(const FSlateDebuggingMouseCaptureEventArgs& InArgs)
{
	if (!IsGameWidget(InArgs.CaptureWidget))
	{
		return;
	}

	FTBDebugUIEvent Event;
	Event.Type = InArgs.Captured ? ETBDebugUIEventType::CaptureMouse : ETBDebugUIEventType::ReleaseMouse;
	Event.HandlerName = GetWidgetName(*InArgs.CaptureWidget);
	Event.HandlerWeak = InArgs.CaptureWidget;
	AddEvent(Event);
}

bool FTBDebugUIInputRecorder::IsGameWidget(const TSharedPtr<const SWidget>& InWidget) const
{
	const TSharedPtr<SWidget> Viewport = ViewportWeak.Pin();
	if (!Viewport.IsValid() || !InWidget.IsValid() || IsDebuggerOverlay(*InWidget))
	{
		return false;
	}

	TSharedPtr<const SWidget> CurrentWidget = InWidget;
	while (CurrentWidget.IsValid() && CurrentWidget != Viewport)
	{
		CurrentWidget = CurrentWidget->GetParentWidget();
	}

	return CurrentWidget.IsValid();
}

void FTBDebugUIInputRecorder::AddEvent(FTBDebugUIEvent& InEvent)
{
	if (bPaused)
	{
		return;
	}

	constexpr int32 MaxEvents = 1024;
	if (Events.Num() >= MaxEvents)
	{
		Events.RemoveAt(0);
	}

	InEvent.ID = ++LastEventID;
	InEvent.FrameNumber = GFrameCounter;
	InEvent.Time = FPlatformTime::Seconds() - GStartTime;
	Events.Add(InEvent);
}
#endif

UTBDebugWindow_UI::UTBDebugWindow_UI()
{
	WindowSettings.WindowTitle = "UI";
	WindowSettings.MenuTitle = "UI";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Widgets on the screen, and which of them use the player's input";
	WindowSettings.WindowSize = FVector2D(800.0, 600.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_UI::OnWindowCreated()
{
	Super::OnWindowCreated();

#if WITH_SLATE_DEBUGGING
	InputRecorder = MakeShared<FTBDebugUIInputRecorder>();
#endif
}

void UTBDebugWindow_UI::OnWindowRemoved()
{
	StopPicking();

#if WITH_SLATE_DEBUGGING
	InputRecorder.Reset();
#endif

	Super::OnWindowRemoved();
}

void UTBDebugWindow_UI::TickWindow(float DeltaSeconds)
{
	Super::TickWindow(DeltaSeconds);

#if WITH_SLATE_DEBUGGING
	if (InputRecorder.IsValid())
	{
		const UWorld* const CurrentWorld = GetWorld();
		const UGameViewportClient* const ViewportClient = IsValid(CurrentWorld) ? CurrentWorld->GetGameViewport() : nullptr;
		InputRecorder->SetViewport(IsValid(ViewportClient) ? ViewportClient->GetGameViewportWidget() : nullptr);
	}
#endif

	UpdateInputState();

	if (bPicking)
	{
		UpdatePicking();
	}
}

void UTBDebugWindow_UI::OnDebugStateChanged(bool bEnabled)
{
	Super::OnDebugStateChanged(bEnabled);

	if (!bEnabled)
	{
		StopPicking();
	}
}

void UTBDebugWindow_UI::DrawWindowContents()
{
	if (!ImGui::BeginTabBar("##UITabs"))
	{
		return;
	}

	if (ImGui::BeginTabItem("Widgets"))
	{
		if (ImGui::BeginChild("##WidgetsChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
		{
			DrawWidgetsTab();
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Input"))
	{
		DrawInputTab();
		ImGui::EndTabItem();
	}

	ImGui::EndTabBar();
}

void UTBDebugWindow_UI::DrawWidgetsTab()
{
	constexpr double UpdateInterval = 0.25;
	if (FPlatformTime::Seconds() - GStartTime - LastTreeUpdateTime > UpdateInterval)
	{
		BuildWidgetTree();
	}

	DrawWidgetsMenuBar();
	FilterWidgetTree();

	int32 NumShown = 0;
	SelectedParents.Empty();
	const TSharedPtr<SWidget> SelectedWidget = SelectedWidgetWeak.Pin();
	for (const FTBDebugWidgetEntry& Entry : WidgetEntries)
	{
		NumShown += Entry.bShown ? 1 : 0;
		if (!SelectedWidget.IsValid() || Entry.SlateWeak.Pin() != SelectedWidget)
		{
			continue;
		}

		for (int32 ParentIdx = Entry.ParentIdx; ParentIdx != INDEX_NONE; ParentIdx = WidgetEntries[ParentIdx].ParentIdx)
		{
			SelectedParents.Add(ParentIdx);
		}

		if (Entry.bShown && !Entry.bInWorld)
		{
			DrawWidgetOutline(*SelectedWidget, SelectedWidgetColor);
		}
	}

	ImGui::Text("%d widgets, %d shown", WidgetEntries.Num(), NumShown);

	if (!ImGui::BeginTable("##WidgetsTable", 5, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("Widget", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.42f);
	ImGui::TableSetupColumn("Class", ImGuiTableColumnFlags_WidthStretch, 0.18f);
	ImGui::TableSetupColumn("Visibility", ImGuiTableColumnFlags_WidthStretch, 0.18f);
	ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthStretch, 0.12f);
	ImGui::TableSetupColumn("Takes Clicks", ImGuiTableColumnFlags_WidthStretch, 0.1f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	for (int32 EntryIdx = 0; EntryIdx < WidgetEntries.Num(); ++EntryIdx)
	{
		if (WidgetEntries[EntryIdx].ParentIdx == INDEX_NONE)
		{
			DrawWidgetRow_Recursive(EntryIdx);
		}
	}

	bScrollToSelected = false;
	ImGui::EndTable();
}

void UTBDebugWindow_UI::DrawWidgetsMenuBar()
{
	if (!ImGui::BeginMenuBar())
	{
		return;
	}

	if (ImGui::MenuItem(ICON_FA_CROSSHAIRS "###PickWidget"))
	{
		StartPicking();
	}
	ImGui::HoveredTooltip("Pick a widget on screen.");

	if (ImGui::BeginMenu("Options"))
	{
		ImGui::MenuItem("Show Hidden Widgets", nullptr, &bShowHiddenWidgets);
		if (ImGui::MenuItem("Show Slate Widgets", nullptr, &bShowSlateWidgets))
		{
			BuildWidgetTree();
		}
		ImGui::HoveredTooltip("Also list the widgets that were made in Slate, like the ones that UMG widgets are made of.");

		ImGui::EndMenu();
	}

	ImGui::SetNextItemSpan();
	WidgetSearchFilter.Draw();

	ImGui::EndMenuBar();
}

void UTBDebugWindow_UI::DrawWidgetRow_Recursive(int32 InEntryIdx)
{
	const FTBDebugWidgetEntry& Entry = WidgetEntries[InEntryIdx];
	const TSharedPtr<SWidget> SlateWidget = Entry.SlateWeak.Pin();
	if (!Entry.bPassesSearch || !SlateWidget.IsValid())
	{
		return;
	}

	IMGUI_ID_SCOPE(SlateWidget.Get());

	const bool bSelected = SelectedWidgetWeak.Pin() == SlateWidget;
	const bool bHasChildren = Entry.Children.ContainsByPredicate([this] (int32 ChildIdx)
	{
		return WidgetEntries[ChildIdx].bPassesSearch;
	});

	ImGui::TableNextRowFirstColumn();
	if ((bScrollToSelected && SelectedParents.Contains(InEntryIdx)) || !WidgetSearchFilter.ToString().IsEmpty())
	{
		ImGui::SetNextItemOpen(true);
	}

	ImGuiTreeNodeFlags NodeFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAllColumns | ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_FramePadding;
	NodeFlags |= bSelected ? ImGuiTreeNodeFlags_Selected : ImGuiTreeNodeFlags_None;
	NodeFlags |= bHasChildren ? ImGuiTreeNodeFlags_None : ImGuiTreeNodeFlags_Leaf;
	const bool bOpen = ImGui::TreeNodeEx("##WidgetNode", NodeFlags);
	if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
	{
		SelectedWidgetWeak = bSelected ? nullptr : SlateWidget;
	}

	ImGui::OpenPopupOnItemClick("##WidgetMenu", ImGuiPopupFlags_MouseButtonRight);
	if (bSelected && bScrollToSelected)
	{
		ImGui::SetScrollHereY();
	}

	const bool bRowHovered = ImGui::TableGetHoveredRow() == ImGui::TableGetRowIndex();
	if (bRowHovered && Entry.bShown && !Entry.bInWorld)
	{
		DrawWidgetOutline(*SlateWidget, HoveredWidgetColor);
	}

	UWidget* const Widget = Entry.WidgetWeak.Get();

	ImGui::SameLine();
	ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(Entry.bShown ? ImGuiCol_Text : ImGuiCol_TextDisabled));
	if (IsValid(Widget))
	{
		if (ImGui::TextButton(TCHAR_TO_UTF8(*Entry.ItemName)))
		{
			FTBDebugLibrary::OpenObjectWindow(Widget);
		}

		ImGui::OpenPopupOnItemClick("##WidgetMenu", ImGuiPopupFlags_MouseButtonRight);
	}
	else
	{
		ImGui::TextAligned("%s", TCHAR_TO_UTF8(*Entry.ItemName));
	}

	ImGui::PopStyleColor();

	if (ImGui::BeginPopup("##WidgetMenu"))
	{
		if (IsValid(Widget))
		{
			if (ImGui::Selectable("Open"))
			{
				FTBDebugLibrary::OpenObjectWindow(Widget);
			}
			ImGui::HoveredTooltip("Open this object in a new window.");

			if (ImGui::Selectable("Apply Properties"))
			{
				Widget->SynchronizeProperties();
				if (IsValid(Widget->Slot))
				{
					Widget->Slot->SynchronizeProperties();
				}
			}
			ImGui::HoveredTooltip("Show the changes made to its properties in another window.");
		}

		if (ImGui::Selectable("Copy Path"))
		{
			const FString WidgetPath = IsValid(Widget) ? Widget->GetPathName() : Entry.ItemName;
			ImGui::SetClipboardText(TCHAR_TO_UTF8(*WidgetPath));
		}

		ImGui::EndPopup();
	}

	if (ImGui::TableNextColumn())
	{
		ImGui::TextAligned("%s", TCHAR_TO_UTF8(*Entry.ClassName));
	}

	if (ImGui::TableNextColumn())
	{
		if (IsValid(Widget))
		{
			ESlateVisibility Visibility = Widget->GetVisibility();
			ImGui::SetNextItemSpan();
			if (FTBDebugWidgetLibrary::DrawEnumComboBox(Visibility))
			{
				Widget->SetVisibility(Visibility);
			}
		}
		else
		{
			ImGui::TextAligned("%s", TCHAR_TO_UTF8(*SlateWidget->GetVisibility().ToString()));
		}
	}

	if (ImGui::TableNextColumn())
	{
		ImGui::TextAligned("%.0f x %.0f", Entry.Size.X, Entry.Size.Y);
	}

	if (ImGui::TableNextColumn())
	{
		ImGui::TextAligned("%s", Entry.bTakesClicks ? "Yes" : "No");
	}

	if (bOpen)
	{
		for (const int32 ChildIdx : Entry.Children)
		{
			DrawWidgetRow_Recursive(ChildIdx);
		}

		ImGui::TreePop();
	}
}

void UTBDebugWindow_UI::BuildWidgetTree()
{
	WidgetEntries.Empty();
	LastTreeUpdateTime = FPlatformTime::Seconds() - GStartTime;

	const UWorld* const CurrentWorld = GetWorld();
	const UGameViewportClient* const ViewportClient = IsValid(CurrentWorld) ? CurrentWorld->GetGameViewport() : nullptr;
	const TSharedPtr<SWidget> Viewport = IsValid(ViewportClient) ? ViewportClient->GetGameViewportWidget() : nullptr;
	if (Viewport.IsValid())
	{
		AddWidget_Recursive(Viewport.ToSharedRef(), INDEX_NONE, Viewport->GetTickSpaceGeometry().GetRenderBoundingRect(), true, true, false);
	}

	for (TObjectIterator<UWidgetComponent> ComponentIt; ComponentIt; ++ComponentIt)
	{
		// Skip screen space widgets, as they're already in the viewport.
		const UUserWidget* const UserWidget = ComponentIt->GetUserWidgetObject();
		if (ComponentIt->GetWorld() != CurrentWorld || ComponentIt->GetWidgetSpace() != EWidgetSpace::World || !IsValid(UserWidget))
		{
			continue;
		}

		const TSharedPtr<SWidget> SlateWidget = UserWidget->GetCachedWidget();
		if (SlateWidget.IsValid())
		{
			AddWidget_Recursive(SlateWidget.ToSharedRef(), INDEX_NONE, FSlateRect(), ComponentIt->IsVisible(), true, true);
		}
	}
}

void UTBDebugWindow_UI::AddWidget_Recursive(const TSharedRef<SWidget>& InWidget, int32 InParentIdx, const FSlateRect& InClipRect, bool bParentShown, bool bParentTakesClicks, bool bInWorld)
{
	if (InWidget == SNullWidget::NullWidget || IsDebuggerOverlay(*InWidget))
	{
		return;
	}

	const EVisibility Visibility = InWidget->GetVisibility();
	const bool bShown = bParentShown && Visibility.IsVisible();
	const bool bTakesClicks = bShown && bParentTakesClicks && Visibility.IsHitTestVisible();
	const FGeometry& Geometry = InWidget->GetTickSpaceGeometry();

	UWidget* const Widget = FindUMGWidget(*InWidget);
	int32 EntryIdx = InParentIdx;
	if (IsValid(Widget) || bShowSlateWidgets)
	{
		EntryIdx = WidgetEntries.AddDefaulted();
		if (InParentIdx != INDEX_NONE)
		{
			WidgetEntries[InParentIdx].Children.Add(EntryIdx);
		}

		FTBDebugWidgetEntry& Entry = WidgetEntries[EntryIdx];
		Entry.ItemName = IsValid(Widget) ? Widget->GetName() : InWidget->GetTypeAsString();
		Entry.ClassName = IsValid(Widget) ? Widget->GetClass()->GetName() : FString("Slate");
		Entry.SlateWeak = InWidget;
		Entry.WidgetWeak = Widget;
		Entry.ParentIdx = InParentIdx;
		Entry.Size = FVector2D(FVector2f(Geometry.GetLocalSize()));
		Entry.ClipRect = InClipRect;
		Entry.LayerID = InWidget->GetPersistentState().LayerId;
		Entry.bShown = bShown;
		Entry.bTakesClicks = bTakesClicks;
		Entry.bInWorld = bInWorld;
	}
	else if (InParentIdx != INDEX_NONE)
	{
		// We don't list every Slate widget, so count those as part of the UMG widget they belong to.
		WidgetEntries[InParentIdx].bTakesClicks |= bTakesClicks;
	}

	FSlateRect ClipRect = InClipRect;
	const EWidgetClipping Clipping = InWidget->GetClipping();
	if (Clipping == EWidgetClipping::ClipToBounds || Clipping == EWidgetClipping::ClipToBoundsAlways)
	{
		ClipRect = ClipRect.IntersectionWith(Geometry.GetRenderBoundingRect());
	}

	// Get the children that are being shown, as some panels only show one at a time. (e.g. a widget switcher)
	FArrangedChildren ArrangedChildren(EVisibility::Visible);
	InWidget->ArrangeChildren(Geometry, ArrangedChildren);

	TSet<const SWidget*> ShownChildren;
	for (int32 ChildIdx = 0; ChildIdx < ArrangedChildren.Num(); ++ChildIdx)
	{
		ShownChildren.Add(&ArrangedChildren[ChildIdx].Widget.Get());
	}

	FChildren* const Children = InWidget->GetChildren();
	const bool bChildrenTakeClicks = bParentTakesClicks && Visibility.AreChildrenHitTestVisible();
	for (int32 ChildIdx = 0; ChildIdx < Children->Num(); ++ChildIdx)
	{
		const TSharedRef<SWidget> Child = Children->GetChildAt(ChildIdx);
		AddWidget_Recursive(Child, EntryIdx, ClipRect, bShown && ShownChildren.Contains(&Child.Get()), bChildrenTakeClicks, bInWorld);
	}
}

void UTBDebugWindow_UI::FilterWidgetTree()
{
	const FString SearchString = WidgetSearchFilter.ToString();
	for (FTBDebugWidgetEntry& Entry : WidgetEntries)
	{
		Entry.bPassesSearch = (bShowHiddenWidgets || Entry.bShown)
			&& (SearchString.IsEmpty() || Entry.ItemName.Contains(SearchString) || Entry.ClassName.Contains(SearchString));
	}

	// Children are always after their parent, so go backwards to pass this all the way up.
	for (int32 EntryIdx = WidgetEntries.Num() - 1; EntryIdx >= 0; --EntryIdx)
	{
		const FTBDebugWidgetEntry& Entry = WidgetEntries[EntryIdx];
		if (Entry.bPassesSearch && Entry.ParentIdx != INDEX_NONE)
		{
			WidgetEntries[Entry.ParentIdx].bPassesSearch = true;
		}
	}
}

void UTBDebugWindow_UI::StartPicking()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (bPicking || !IsValid(DebugSubsystem) || !DebugSubsystem->IsDebugEnabled())
	{
		return;
	}

	bPicking = true;
	PickDepth = 0;
	DebugSubsystem->SetHideDebugger(true);

	// Give all of the input to the picker, so that picking a button doesn't press it.
	ImGui::FlushInput();
	FTBImGuiUtils::DisableGameViewportInputPassthrough();
}

void UTBDebugWindow_UI::StopPicking()
{
	if (!bPicking)
	{
		return;
	}

	bPicking = false;

	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (IsValid(DebugSubsystem))
	{
		DebugSubsystem->SetHideDebugger(false);
	}

	const FTBImGuiContextScope ContextScope;
	if (ContextScope.IsValid())
	{
		// Flush the input, otherwise ImGui never sees the release of the click that picked the widget.
		ImGui::FlushInput();
		FTBImGuiUtils::EnableGameViewportInputPassthrough();
	}
}

void UTBDebugWindow_UI::UpdatePicking()
{
	if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) || ImGui::IsKeyPressed(ImGuiKey_Escape))
	{
		StopPicking();
		return;
	}

	FTBDebugViewportLibrary::DrawScreenSpaceText("Pick a widget. [LMB] Select [Scroll] Go through the widgets under the mouse [RMB] Cancel", EImGuiPositionOffset::TopMiddle);

	constexpr double UpdateInterval = 0.1;
	if (FPlatformTime::Seconds() - GStartTime - LastTreeUpdateTime > UpdateInterval)
	{
		BuildWidgetTree();
	}

	const ImGuiIO& IO = ImGui::GetIO();
	const FVector2f MousePosition = FVector2f(IO.MousePos) - FVector2f(ImGui::GetMainViewport()->Pos) + ImGui::GetScreenSpaceAbsolutePosition();

	TArray<int32> WidgetsUnderMouse;
	for (int32 EntryIdx = 0; EntryIdx < WidgetEntries.Num(); ++EntryIdx)
	{
		const FTBDebugWidgetEntry& Entry = WidgetEntries[EntryIdx];
		const TSharedPtr<SWidget> SlateWidget = Entry.SlateWeak.Pin();
		if (Entry.bShown && !Entry.bInWorld && SlateWidget.IsValid() && Entry.ClipRect.ContainsPoint(MousePosition)
			&& SlateWidget->GetTickSpaceGeometry().IsUnderLocation(MousePosition))
		{
			WidgetsUnderMouse.Add(EntryIdx);
		}
	}

	if (WidgetsUnderMouse.IsEmpty())
	{
		PickDepth = 0;
		return;
	}

	// Sort them with the top one first. If they're on the same layer, children are on top of their parent.
	WidgetsUnderMouse.Sort([this] (int32 First, int32 Second)
	{
		const int32 FirstLayer = WidgetEntries[First].LayerID;
		const int32 SecondLayer = WidgetEntries[Second].LayerID;
		return FirstLayer != SecondLayer ? FirstLayer > SecondLayer : First > Second;
	});

	PickDepth = FMath::Clamp(PickDepth - FMath::RoundToInt32(IO.MouseWheel), 0, WidgetsUnderMouse.Num() - 1);

	const TSharedPtr<SWidget> PickedWidget = WidgetEntries[WidgetsUnderMouse[PickDepth]].SlateWeak.Pin();
	DrawWidgetOutline(*PickedWidget, HoveredWidgetColor);

	const int32* const ClickedIdx = WidgetsUnderMouse.FindByPredicate([this] (int32 EntryIdx)
	{
		return WidgetEntries[EntryIdx].bTakesClicks;
	});

	if (ImGui::BeginTooltip())
	{
		for (int32 WidgetIdx = 0; WidgetIdx < WidgetsUnderMouse.Num(); ++WidgetIdx)
		{
			const FTBDebugWidgetEntry& Entry = WidgetEntries[WidgetsUnderMouse[WidgetIdx]];
			const bool bGetsClick = ClickedIdx && *ClickedIdx == WidgetsUnderMouse[WidgetIdx];
			const ImVec4 TextColor = WidgetIdx == PickDepth ? ImGui::ToImVec4(HoveredWidgetColor) : ImGui::GetStyleColorVec4(ImGuiCol_Text);
			ImGui::TextColored(TextColor, "%s (%s)%s", TCHAR_TO_UTF8(*Entry.ItemName), TCHAR_TO_UTF8(*Entry.ClassName), bGetsClick ? " - Gets the click" : "");
		}

		ImGui::EndTooltip();
	}

	if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
	{
		SelectedWidgetWeak = PickedWidget;
		bScrollToSelected = true;
		StopPicking();
	}
}

void UTBDebugWindow_UI::DrawInputTab()
{
	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	const float HistoryHeight = AvailableHeight * HistoryHeightRatio;
	if (ImGui::BeginChild("##InputState", ImVec2(0.0f, AvailableHeight - HistoryHeight - ImGui::GetStyle().ItemSpacing.y)))
	{
		DrawInputState();
	}

	ImGui::EndChild();

	ImGui::VerticalSplitter("##HistorySplitter", AvailableHeight, HistoryHeightRatio);

	if (ImGui::BeginChild("##InputHistory", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
	{
		DrawInputHistory();
	}

	ImGui::EndChild();
}

void UTBDebugWindow_UI::DrawInputState()
{
	if (!InputState.IsSet())
	{
		ImGui::TextDisabled("The debugger changes the input mode, so turn it off and on again to see what the game uses.");
		return;
	}

	if (!ImGui::BeginTable("##InputStateTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return;
	}

	{
		IMGUI_ID_SCOPE("Focus");
		FTBDebugWidgetLibrary::BeginDetailsRow("Focused Widget");
		DrawWidgetButton(InputState->FocusedWidgetWeak.Pin().Get());
	}

	{
		IMGUI_ID_SCOPE("Captor");
		FTBDebugWidgetLibrary::BeginDetailsRow("Mouse Captured By");
		DrawWidgetButton(InputState->MouseCaptorWeak.Pin().Get());
	}

	FTBDebugWidgetLibrary::BeginDetailsRow("Input Mode");
	ImGui::TextUnformatted(TCHAR_TO_UTF8(*InputState->InputModeName));

	FTBDebugWidgetLibrary::BeginDetailsRow("Mouse Capture Mode");
	FTBDebugWidgetLibrary::DrawEnumText(InputState->MouseCaptureMode);

	FTBDebugWidgetLibrary::BeginDetailsRow("Mouse Lock Mode");
	FTBDebugWidgetLibrary::DrawEnumText(InputState->MouseLockMode);

	FTBDebugWidgetLibrary::BeginDetailsRow("Mouse Cursor");
	ImGui::TextUnformatted(InputState->bShowMouseCursor ? "Shown" : "Hidden");

	FTBDebugWidgetLibrary::BeginDetailsRow("Game Input");
	ImGui::TextUnformatted(InputState->bIgnoreInput ? "Ignored" : "Used");

	ImGui::EndTable();
}

void UTBDebugWindow_UI::DrawInputHistory()
{
#if WITH_SLATE_DEBUGGING
	if (!InputRecorder.IsValid())
	{
		return;
	}

	if (ImGui::BeginMenuBar())
	{
		if (ImGui::MenuItem(InputRecorder->bPaused ? ICON_FA_PLAY "###PauseEvents" : ICON_FA_PAUSE "###PauseEvents"))
		{
			InputRecorder->bPaused = !InputRecorder->bPaused;
		}
		ImGui::HoveredTooltip("%s", InputRecorder->bPaused ? "Record" : "Pause recording");

		if (ImGui::MenuItem(ICON_FA_TRASH_CAN "###ClearEvents"))
		{
			InputRecorder->Events.Empty();
		}
		ImGui::HoveredTooltip("Clear");

		if (ImGui::BeginMenu("Filter"))
		{
			const UEnum* const TypeEnum = StaticEnum<ETBDebugUIEventType>();
			for (int32 TypeIdx = 0; TypeIdx < TypeEnum->NumEnums() - 1; ++TypeIdx)
			{
				const ETBDebugUIEventType Type = static_cast<ETBDebugUIEventType>(TypeIdx);
				const bool bHidden = HiddenEventTypes.Contains(Type);

				ImGui::PushItemFlag(ImGuiItemFlags_AutoClosePopups, false);
				if (ImGui::MenuItem(TCHAR_TO_UTF8(*TypeEnum->GetAuthoredNameStringByValue(TypeIdx)), nullptr, !bHidden))
				{
					if (bHidden)
					{
						HiddenEventTypes.Remove(Type);
					}
					else
					{
						HiddenEventTypes.Add(Type);
					}
				}

				ImGui::PopItemFlag();
			}

			ImGui::EndMenu();
		}

		ImGui::SetNextItemSpan();
		EventSearchFilter.Draw();

		ImGui::EndMenuBar();
	}

	const FString SearchString = EventSearchFilter.ToString();
	const FTBDebugUIEvent* SelectedEvent = nullptr;

	// Show the newest events first.
	TArray<const FTBDebugUIEvent*> VisibleEvents;
	for (int32 EventIdx = InputRecorder->Events.Num() - 1; EventIdx >= 0; --EventIdx)
	{
		const FTBDebugUIEvent& Event = InputRecorder->Events[EventIdx];
		if (SelectedEventID.IsSet() && SelectedEventID.GetValue() == Event.ID)
		{
			SelectedEvent = &Event;
		}

		if (HiddenEventTypes.Contains(Event.Type))
		{
			continue;
		}

		if (SearchString.IsEmpty() || GetHandlerText(Event).Contains(SearchString) || Event.Key.GetDisplayName().ToString().Contains(SearchString))
		{
			VisibleEvents.Add(&Event);
		}
	}

	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	const float DetailsHeight = SelectedEvent ? AvailableHeight * EventDetailsHeightRatio + ImGui::GetStyle().ItemSpacing.y : 0.0f;
	if (ImGui::BeginTable("##EventsTable", 5, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY, ImVec2(0.0f, AvailableHeight - DetailsHeight)))
	{
		ImGui::TableSetupColumn("Event", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.15f);
		ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_WidthStretch, 0.18f);
		ImGui::TableSetupColumn("Used By", ImGuiTableColumnFlags_WidthStretch, 0.43f);
		ImGui::TableSetupColumn("Frame", ImGuiTableColumnFlags_WidthStretch, 0.1f);
		ImGui::TableSetupColumn("Time", ImGuiTableColumnFlags_WidthStretch, 0.14f);

		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableHeadersRow();

		const double CurrentTime = FPlatformTime::Seconds() - GStartTime;

		ImGuiListClipper Clipper;
		Clipper.Begin(VisibleEvents.Num());
		while (Clipper.Step())
		{
			for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
			{
				const FTBDebugUIEvent& Event = *VisibleEvents[RowIdx];
				IMGUI_ID_SCOPE(static_cast<int32>(Event.ID));

				ImGui::TableNextRowFirstColumn();

				const bool bSelected = SelectedEvent == &Event;
				if (ImGui::Selectable("##EventSelectable", bSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap))
				{
					SelectedEventID = bSelected ? TOptional<uint32>() : Event.ID;
				}

				ImGui::SameLine();
				FTBDebugWidgetLibrary::DrawEnumText(Event.Type);

				if (ImGui::TableNextColumn() && Event.Key.IsValid())
				{
					ImGui::TextUnformatted(TCHAR_TO_UTF8(*Event.Key.GetDisplayName().ToString()));
				}

				if (ImGui::TableNextColumn())
				{
					ImGui::TextColored(ImGui::ToImVec4(GetHandlerColor(Event)), "%s", TCHAR_TO_UTF8(*GetHandlerText(Event)));
				}

				if (ImGui::TableNextColumn())
				{
					ImGui::Text("%llu", Event.FrameNumber);
				}

				if (ImGui::TableNextColumn())
				{
					ImGui::Text("%.1f (s) ago", CurrentTime - Event.Time);
				}
			}
		}

		ImGui::EndTable();
	}

	if (SelectedEvent)
	{
		ImGui::VerticalSplitter("##EventDetailsSplitter", AvailableHeight, EventDetailsHeightRatio);

		if (ImGui::BeginChild("##EventDetails"))
		{
			DrawEventDetails(*SelectedEvent);
		}

		ImGui::EndChild();
	}
#else
	ImGui::TextDisabled("Slate does not report its input in this build configuration.");
#endif
}

void UTBDebugWindow_UI::DrawEventDetails(const FTBDebugUIEvent& InEvent) const
{
	if (!ImGui::BeginTable("##EventDetailsTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return;
	}

	FTBDebugWidgetLibrary::BeginDetailsRow("Used By");
	const TSharedPtr<const SWidget> Handler = InEvent.HandlerWeak.Pin();
	if (Handler.IsValid())
	{
		DrawWidgetButton(Handler.Get());
	}
	else
	{
		ImGui::TextUnformatted(TCHAR_TO_UTF8(*GetHandlerText(InEvent)));
	}

	if (InEvent.Type == ETBDebugUIEventType::Focus)
	{
		FTBDebugWidgetLibrary::BeginDetailsRow("Focused Before");
		ImGui::TextUnformatted(InEvent.PreviousFocusName.IsEmpty() ? "None" : TCHAR_TO_UTF8(*InEvent.PreviousFocusName));

		FTBDebugWidgetLibrary::BeginDetailsRow("Focus Cause");
		FTBDebugWidgetLibrary::DrawEnumText(InEvent.FocusCause);
	}

	if (!InEvent.IgnoredByNames.IsEmpty())
	{
		FTBDebugWidgetLibrary::BeginDetailsRow("Ignored By");
		for (const FString& IgnoredByName : InEvent.IgnoredByNames)
		{
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*IgnoredByName));
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_UI::UpdateInputState()
{
	const UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::Get();
	const ULocalPlayer* const LocalPlayer = FTBDebugLibrary::GetLocalPlayer();
	if (!IsValid(DebugSubsystem) || DebugSubsystem->IsDebugEnabled() || !IsValid(LocalPlayer))
	{
		return;
	}

	UGameViewportClient* const ViewportClient = LocalPlayer->ViewportClient;
	const APlayerController* const PlayerController = LocalPlayer->GetPlayerController(GetWorld());
	const TSharedPtr<const FSlateUser> SlateUser = LocalPlayer->GetSlateUser();
	if (!IsValid(ViewportClient) || !IsValid(PlayerController) || !SlateUser.IsValid())
	{
		return;
	}

	FTBDebugUIInputState NewState;
	NewState.FocusedWidgetWeak = SlateUser->GetFocusedWidget();
	NewState.MouseCaptorWeak = SlateUser->GetCursorCaptor();
	NewState.MouseCaptureMode = ViewportClient->GetMouseCaptureMode();
	NewState.MouseLockMode = ViewportClient->GetMouseLockMode();
	NewState.bShowMouseCursor = PlayerController->ShouldShowMouseCursor();
	NewState.bIgnoreInput = ViewportClient->IgnoreInput();

#if UE_ENABLE_DEBUG_DRAWING
	NewState.InputModeName = PlayerController->GetCurrentInputModeDebugString();
#endif
	if (NewState.InputModeName.IsEmpty())
	{
		NewState.InputModeName = "Unknown";
	}

	InputState = NewState;
}
