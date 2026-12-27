// Copyright Lewis Scrivens. All Rights Reserved.

#include "Types/TBDebugInputTypes.h"

#include <Input/Reply.h>
#include <Engine/GameViewportClient.h>
#include <Framework/Application/SlateApplication.h>
#include <Framework/Application/SlateUser.h>

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
THIRD_PARTY_INCLUDES_END

#include <TBImGuiUtils.h>
#include <TBImGuiTypes.h>

#if UE_ENABLE_DEBUG_DRAWING
const FString& FInputModeImGui::GetDebugDisplayName() const
{
	static const FString DebugName = "ImGui (Input will only be consumed by ImGui, not the player!)";
	return DebugName;
}
#endif

void FInputModeImGui::ApplyInputMode(FReply& SlateOperations, UGameViewportClient& GameViewportClient) const
{
	FTBImGuiContextScope ContextScope;
	if (!ContextScope.IsValid())
	{
		UE_LOG(LogTBImGui, Warning, TEXT("Failed to find runtime ImGui viewport context! Cannot apply ImGui input mode correctly!"));
		return;
	}
	
	SlateOperations.ReleaseMouseLock();
	SlateOperations.ReleaseMouseCapture();
	GameViewportClient.SetMouseLockMode(EMouseLockMode::DoNotLock);
	GameViewportClient.SetMouseCaptureMode(EMouseCaptureMode::CaptureDuringMouseDown);
	
	TSharedPtr<SWidget> ImGuiMainViewportWidget = FTBImGuiUtils::GetViewportWidget(ImGui::GetMainViewport());
	if (ImGuiMainViewportWidget.IsValid())
	{
		SlateOperations.SetUserFocus(ImGuiMainViewportWidget.ToSharedRef());
	}
}

void FTBDebugMouseCapture::Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor)
{
	UpdateCursorVisibility();
}

bool FTBDebugMouseCapture::HandleMouseMoveEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent)
{
	// Update the cursor here too, as Tick isn't called while the game is paused at a breakpoint.
	UpdateCursorVisibility();
	return IsCapturing();
}

bool FTBDebugMouseCapture::HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent)
{
	if (!IsCapturing())
	{
		return false;
	}

	// We don't capture button releases, so that a button held from before the capture can still be released.
	bLeftClicked |= MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton;
	bRightClicked |= MouseEvent.GetEffectingButton() == EKeys::RightMouseButton;
	return true;
}

bool FTBDebugMouseCapture::HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent)
{
	return HandleMouseButtonDownEvent(SlateApp, MouseEvent);
}

bool FTBDebugMouseCapture::HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& InWheelEvent, const FPointerEvent* InGestureEvent)
{
	if (!IsCapturing())
	{
		return false;
	}

	WheelDelta += InWheelEvent.GetWheelDelta();
	return true;
}

const TCHAR* FTBDebugMouseCapture::GetDebugName() const
{
	return TEXT("TBDebugMouseCapture");
}

void FTBDebugMouseCapture::KeepAlive()
{
	LastKeepAliveTime = FPlatformTime::Seconds();
}

void FTBDebugMouseCapture::Release()
{
	LastKeepAliveTime = 0.0;
	UpdateCursorVisibility();
}

bool FTBDebugMouseCapture::ConsumeLeftClick()
{
	const bool bWasClicked = bLeftClicked;
	bLeftClicked = false;
	return bWasClicked;
}

bool FTBDebugMouseCapture::ConsumeRightClick()
{
	const bool bWasClicked = bRightClicked;
	bRightClicked = false;
	return bWasClicked;
}

float FTBDebugMouseCapture::ConsumeWheelDelta()
{
	const float Delta = WheelDelta;
	WheelDelta = 0.0f;
	return Delta;
}

bool FTBDebugMouseCapture::IsCapturing() const
{
	constexpr double KeepAliveDuration = 0.25;
	return FPlatformTime::Seconds() - LastKeepAliveTime < KeepAliveDuration;
}

void FTBDebugMouseCapture::UpdateCursorVisibility()
{
	const bool bHideCursor = IsCapturing();
	if (bCursorHidden == bHideCursor)
	{
		return;
	}

	bCursorHidden = bHideCursor;
	FSlateApplication::Get().GetCursorUser()->SetCursorVisibility(!bHideCursor);
}
