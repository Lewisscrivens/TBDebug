// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/TBDebugWindow_Base.h"

#include "Library/TBDebugViewportLibrary.h"
#include "Managers/TBDebugWindowManager.h"

void UTBDebugWindow_Base::WindowInitialize(int32 InInstanceID, const TOptional<FTBDebugWindowSettings> InWindowParams)
{
	WindowID = InInstanceID;
	
	if (InWindowParams.IsSet())
	{
		WindowSettings = InWindowParams.GetValue();
	}
}

void UTBDebugWindow_Base::WindowCreated()
{
	OnWindowCreated();
	OnWindowCreatedEvent.Broadcast();
}

void UTBDebugWindow_Base::WindowRemoved()
{
	OnWindowRemoved();
	OnWindowRemovedEvent.Broadcast();
}

void UTBDebugWindow_Base::Draw()
{
	const FVector2D WindowSize = WindowSettings.WindowSize * static_cast<double>(FTBDebugViewportLibrary::GetViewportScale());
	ImGui::SetNextWindowSize(WindowSize, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowPos(WindowSettings.WindowLocation.Get(GetCascadeLocation(WindowSize)), ImGuiCond_FirstUseEver);

	if (WindowSettings.WindowBackgroundAlpha.IsSet())
	{
		ImGui::SetNextWindowBgAlpha(WindowSettings.WindowBackgroundAlpha.GetValue());
	}
	
	if (bWantsFocus)
	{
		ImGui::SetNextWindowFocus();
		bWantsFocus = false;
	}
	
	DrawWindow();

	// Window has been closed, remove it from the subsystem.
	if (!bWindowOpen)
	{
		UTBDebugWindowManager* const WindowManager = GetTypedOuter<UTBDebugWindowManager>();
		if (ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot remove window!")))
		{
			WindowManager->RequestCloseWindow(this);
		}
	}
}

FVector2D UTBDebugWindow_Base::GetCascadeLocation(const FVector2D& InWindowSize) const
{
	// This is the default offset ImGui uses for new windows.
	constexpr double StartOffset = 60.0;

	const ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	const double StepSize = ImGui::GetFrameHeight();

	// Wrap each axis separately when the window would leave the viewport, so that they still get their own location.
	const int32 MaxStepsX = FMath::Max(FMath::FloorToInt32((Viewport->Size.x - StartOffset - InWindowSize.X) / StepSize), 0) + 1;
	const int32 MaxStepsY = FMath::Max(FMath::FloorToInt32((Viewport->Size.y - StartOffset - InWindowSize.Y) / StepSize), 0) + 1;

	return FVector2D(
		Viewport->Pos.x + StartOffset + (CascadeIndex % MaxStepsX) * StepSize,
		Viewport->Pos.y + StartOffset + (CascadeIndex % MaxStepsY) * StepSize);
}

void UTBDebugWindow_Base::DrawWindow()
{
	if (ImGui::Begin(TCHAR_TO_UTF8(*GetWindowName()), &bWindowOpen, WindowSettings.WindowFlags))
	{
		DrawWindowContents();
	}

	ImGui::End();
}

bool UTBDebugWindow_Base::IsWindowEnabled() const
{
	return true;
}

void UTBDebugWindow_Base::FocusWindow()
{
	bWantsFocus = true;
}

const FTBDebugWindowSettings& UTBDebugWindow_Base::GetWindowSettings() const
{
	return WindowSettings;
}

void UTBDebugWindow_Base::CloseWindow()
{
	bWindowOpen = false;
}

FString UTBDebugWindow_Base::GetWindowName() const
{
	// This is quite important...
	// The ### basically means that ImGui will not treat anything previous to ### as part of the ID.
	// This means that using the window instance ID and the static class name we can create a deterministic ID for the given window.
	return FString::Printf(TEXT("%s###%s_%i"), *WindowSettings.WindowTitle, *GetClass()->GetName(), WindowID);
}

int32 UTBDebugWindow_Base::GetWindowID() const
{
	return WindowID;
}
