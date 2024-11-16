// Copyright Lewis Scrivens. All Rights Reserved.

#include "ImGui/Windows/TBDebugWindow_Base.h"

#include <imgui.h>

#include "ImGui/TBDebugSubsystems.h"
#include "ImGui/Components/TBDebugComponent_Base.h"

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
	ImGui::SetNextWindowSize(WindowSettings.WindowSize, ImGuiCond_Once);
	if (WindowSettings.WindowLocation.IsSet())
	{
		ImGui::SetNextWindowPos(WindowSettings.WindowLocation.GetValue(), ImGuiCond_Once);
	}
	if (WindowSettings.WindowBackgroundAlpha.IsSet())
	{
		ImGui::SetNextWindowBgAlpha(WindowSettings.WindowBackgroundAlpha.GetValue());
	}
	
	DrawWindow();

	// Window has been closed, remove it from the subsystem.
	if (!bWindowOpen)
	{
		UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
		if (ensureMsgf(IsValid(DebugSubsystem), TEXT("Cannot remove window, subsystem is null?!")))
		{
			DebugSubsystem->RemoveWindow(this);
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
	
	if (ImGui::Begin(TCHAR_TO_ANSI(*(WindowSettings.WindowTitle + "###" + Guid.ToString())), &bWindowOpen, WindowFlags))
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

const FTBDebugWindowSettings& UTBDebugWindow_Base::GetWindowSettings() const
{
	return WindowSettings;
}