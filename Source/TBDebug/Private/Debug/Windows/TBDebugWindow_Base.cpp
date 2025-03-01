// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/TBDebugWindow_Base.h"

#include <imgui.h>

#include "Debug/TBDebugWindowManager.h"
#include "Debug/Components/TBDebugComponent_Base.h"

void UTBDebugWindow_Base::Initialise(int32 InstanceID, const TOptional<FTBDebugWindowSettings> WindowParams)
{
	WindowID = InstanceID;
	
	if (WindowParams.IsSet())
	{
		WindowSettings = WindowParams.GetValue();
	}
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
	ImGuiWindowFlags WindowFlags = ImGuiWindowFlags_NoFocusOnAppearing;
	if (WindowSettings.bEnableMenuBar)
	{
		WindowFlags |= ImGuiWindowFlags_MenuBar;
	}

	if (bWantsFocus)
	{
		ImGui::SetNextWindowFocus();
		bWantsFocus = false;
	}
	
	if (ImGui::Begin(TCHAR_TO_ANSI(*GetWindowID()), &bWindowOpen, WindowFlags))
	{
		if (WindowSettings.bEnableMenuBar)
		{
			if (ImGui::BeginMenuBar())
			{
				DrawMenuBar();
				ImGui::EndMenuBar();
			}
		}
		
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

void UTBDebugWindow_Base::RegisterDebugComponent(UTBDebugComponent_Base* DebugComponent)
{
	if (DebugComponents.Contains(DebugComponent))
	{
		return;
	}

	DebugComponents.Add(DebugComponent);
}

void UTBDebugWindow_Base::RemoveDebugComponent(UTBDebugComponent_Base* DebugComponent)
{
	if (DebugComponents.Contains(DebugComponent))
	{
		DebugComponents.Remove(DebugComponent);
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