// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Managers/TBDebugWindowManager.h"
#include "Debug/Components/TBDebugComponent_Base.h"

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

void UTBDebugWindow_Base::TickWindow()
{
	if (!DebugComponents.IsEmpty())
	{
		for (UTBDebugComponent_Base* const DebugComponent : DebugComponents)
		{
			if (IsValid(DebugComponent) && DebugComponent->IsTickEnabled())
			{
				DebugComponent->Tick();
			}
		}
	}
}

void UTBDebugWindow_Base::Draw()
{
	ImGui::SetNextWindowSize(WindowSettings.WindowSize, ImGuiCond_FirstUseEver);
	
	if (WindowSettings.WindowLocation.IsSet())
	{
		ImGui::SetNextWindowPos(WindowSettings.WindowLocation.GetValue(), ImGuiCond_FirstUseEver);
	}

	if (WindowSettings.WindowBackgroundAlpha.IsSet())
	{
		ImGui::SetNextWindowBgAlpha(WindowSettings.WindowBackgroundAlpha.GetValue());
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

void UTBDebugWindow_Base::DrawWindow()
{
	if (bWantsFocus)
	{
		ImGui::SetNextWindowFocus();
		bWantsFocus = false;
	}
	
	if (ImGui::Begin(TCHAR_TO_ANSI(*GetWindowID()), &bWindowOpen, WindowSettings.WindowFlags))
	{
		DrawWindowContents();
	}

	ImGui::End();
}

void UTBDebugWindow_Base::DrawWindowContents()
{
	// By default, we just render whatever is registered, but it is advised to override
	// this function and call your components manually without calling the super.
	if (!DebugComponents.IsEmpty())
	{
		for (UTBDebugComponent_Base* const DebugComponent : DebugComponents)
		{
			if (IsValid(DebugComponent))
			{
				DebugComponent->Draw();
			}
		}
	}
}

void UTBDebugWindow_Base::OnDebugStateChanged(bool bEnabled)
{
	if (!DebugComponents.IsEmpty())
	{
		for (UTBDebugComponent_Base* const DebugComponent : DebugComponents)
		{
			if (IsValid(DebugComponent))
			{
				DebugComponent->OnDebugStateChanged(bEnabled);
			}
		}
	}
}

bool UTBDebugWindow_Base::IsWindowEnabled() const
{
	return true;
}

void UTBDebugWindow_Base::RegisterDebugComponent(UTBDebugComponent_Base* InDebugComponent)
{
	if (DebugComponents.Contains(InDebugComponent))
	{
		return;
	}

	DebugComponents.Add(InDebugComponent);
}

void UTBDebugWindow_Base::RemoveDebugComponent(UTBDebugComponent_Base* InDebugComponent)
{
	if (DebugComponents.Contains(InDebugComponent))
	{
		DebugComponents.Remove(InDebugComponent);
	}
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

FString UTBDebugWindow_Base::GetWindowID() const
{
	return WindowSettings.WindowTitle + "##" + FString::FromInt(WindowID);
}