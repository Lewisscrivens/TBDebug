// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Types/TBDebugMenuTypes.h"

#include <imgui.h>
#include <imgui_internal.h>

#include "Debug/Managers/TBDebugWindowManager.h"
#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Windows/TBDebugWindow_Base.h"
#include "Debug/Windows/Core/TBDebugWindow_Custom.h"

bool FTBDebugMenuItem_Base::DrawItem()
{
	if (!IsItemActive())
	{
		return false;
	}
	
	bool bActivated = false;
	if (ImGui::Selectable(TCHAR_TO_ANSI(*Name), false))
	{
		ExecItem();
		bActivated = true;
	}

	DrawTooltip();
	
	return bActivated;
}

void FTBDebugMenuItem_Base::DrawTooltip()
{
	if (MenuItemTooltip.IsSet())
	{
		ImGui::HoveredTooltip(TCHAR_TO_ANSI(*MenuItemTooltip.GetValue()));
	}
}

void FTBDebugMenuItem_Base::SetTooltip(const FString& InTooltip)
{
	MenuItemTooltip = InTooltip;
}

void FTBDebugMenuItem_Command::ExecItem()
{
	UWorld* const CurrentWorld = FTBDebugLibrary::GetWorld();
	if (IsValid(CurrentWorld))
	{
		check(IsValid(GEngine));
		GEngine->Exec(CurrentWorld, *Command);
	}
}

void FTBDebugMenuItem_Window::ExecItem()
{
	if (!IsValid(DebugWindowClass))
	{
		return;
	}
	
	UTBDebugWindowManager* const WindowManager = FTBDebugLibrary::GetWindowManager();
	if (ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot create window!")))
	{
		WindowManager->TryCreateWindow(DebugWindowClass);
	}
}

bool FTBDebugMenuItem_Window::IsItemActive() const
{
	const UTBDebugWindow_Base* const DefaultWindow = Cast<UTBDebugWindow_Base>(DebugWindowClass->GetDefaultObject());
	if (IsValid(DefaultWindow) && DefaultWindow->IsWindowEnabled())
	{
		return true;
	}

	return false;
}

FTBDebugMenuItem_CustomWindow::FTBDebugMenuItem_CustomWindow(const FTBDebugWindowSettings& InWindowSettings, const FTBDebugWindowEvent& InCustomDrawEvent, bool bIsSearchable)
	: FTBDebugMenuItem_Window(InWindowSettings.MenuTitle, InWindowSettings.MenuCategory, UTBDebugWindow_Custom::StaticClass(),
		InWindowSettings.MenuPriority, bIsSearchable)
	, WindowSettings(InWindowSettings)
	, DrawEvent(InCustomDrawEvent)
{
}

void FTBDebugMenuItem_CustomWindow::ExecItem()
{
	if (!DrawEvent.IsBound())
	{
		return;
	}
	
	UTBDebugWindowManager* const WindowManager = FTBDebugLibrary::GetWindowManager();
	if (ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot create custom window!")))
	{
		if (UTBDebugWindow_Custom* const NewCustomWindow = GetValid(WindowManager->TryCreateWindow<UTBDebugWindow_Custom>(WindowSettings)))
		{
			NewCustomWindow->Initialize(DrawEvent);
		}
	}
}

void FTBDebugMenuItem_Button::ExecItem()
{
	CallbackEvent.ExecuteIfBound();
}

bool FTBDebugMenuItem_Custom::DrawItem()
{
	if (!IsItemActive() || !DrawEvent.IsBound())
	{
		return false;
	}
	
	if (ImGui::BeginMenu(TCHAR_TO_ANSI(*Name)))
	{
		DrawEvent.Execute();
		ImGui::EndMenu();
	}
	
	DrawTooltip();

	return true;
}

bool FTBDebugMenuItem_Custom::IsItemActive() const
{
	if (!IsActiveEvent.IsBound())
	{
		return FTBDebugMenuItem_Base::IsItemActive();
	}
	
	return IsActiveEvent.Execute();
}

void FTBDebugMenuCategory::DrawItems()
{
	if (Items.IsEmpty())
	{
		return;
	}
	
	for (TPair<FString, FInstancedStruct>& ItemPair : Items)
	{
		FTBDebugMenuItem_Base* const Item = ItemPair.Value.GetMutablePtr<FTBDebugMenuItem_Base>();
		if (!Item)
		{
			continue;
		}
		
		Item->DrawItem();
	}
}

void FTBDebugMenuCategory::Sort()
{
	Items.ValueSort([](const FInstancedStruct& First, const FInstancedStruct& Second)
	{
		const FTBDebugMenuItem_Base* const FirstPtr = First.GetPtr<FTBDebugMenuItem_Base>();
		const FTBDebugMenuItem_Base* const SecondPtr = Second.GetPtr<FTBDebugMenuItem_Base>();
		if (!FirstPtr || !SecondPtr)
		{
			return false;
		}
		
		if (FirstPtr->Priority != SecondPtr->Priority)
		{
			return FirstPtr->Priority > SecondPtr->Priority;
		}

		return FirstPtr->Name < SecondPtr->Name;
	});
}

bool FTBDebugMenuItem_SubCategory::DrawItem()
{
	if (ImGui::BeginMenu(TCHAR_TO_ANSI(*Name)))
	{
		SubMenuCategory.DrawItems();
		ImGui::EndMenu();
	}

	return true;
}