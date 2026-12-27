// Copyright Lewis Scrivens. All Rights Reserved.

#include "Types/TBDebugMenuTypes.h"

#include <Engine/Engine.h>
#include <Engine/World.h>

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
THIRD_PARTY_INCLUDES_END

#include <TBImGuiUtils.h>

#include "Managers/TBDebugWindowManager.h"
#include "Library/TBDebugLibrary.h"
#include "Windows/TBDebugWindow_Base.h"
#include "Windows/Core/TBDebugWindow_Custom.h"

bool FTBDebugMenuItem_Base::DrawItem()
{
	if (!IsItemActive())
	{
		return false;
	}
	
	bool bActivated = false;
	if (ImGui::Selectable(TCHAR_TO_UTF8(*Name), false))
	{
		ExecItem();
		bActivated = true;
	}

	DrawTooltip();
	
	return bActivated;
}

bool FTBDebugMenuItem_Base::IsItemActive() const
{
	return !IsActiveEvent.IsBound() || IsActiveEvent.Execute();
}

FTBDebugMenuIsActiveEvent& FTBDebugMenuItem_Base::OnIsActive()
{
	return IsActiveEvent;
}

void FTBDebugMenuItem_Base::DrawTooltip()
{
	if (MenuItemTooltip.IsSet())
	{
		ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*MenuItemTooltip.GetValue()));
	}
}

void FTBDebugMenuItem_Base::SetTooltip(const FString& InTooltip)
{
	MenuItemTooltip = InTooltip;
}

void FTBDebugMenuItem_Command::ExecItem()
{
	FTBImGuiContextScope ContextScope;
	
	UWorld* const CurrentWorld = FTBImGuiUtils::GetWorld();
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
		WindowManager->RequestCreateWindow(DebugWindowClass);
	}
}

bool FTBDebugMenuItem_Window::IsItemActive() const
{
	if (!FTBDebugMenuItem_Base::IsItemActive() || !IsValid(DebugWindowClass))
	{
		return false;
	}
	
	const UTBDebugWindow_Base* const DefaultWindow = Cast<UTBDebugWindow_Base>(DebugWindowClass->GetDefaultObject());
	if (IsValid(DefaultWindow) && DefaultWindow->IsWindowEnabled())
	{
		return true;
	}

	return false;
}

FTBDebugMenuItem_CustomWindow::FTBDebugMenuItem_CustomWindow(const FTBDebugWindowSettings& InWindowSettings, bool bIsSearchable)
	: FTBDebugMenuItem_Window(InWindowSettings.MenuTitle, InWindowSettings.MenuCategory, UTBDebugWindow_Custom::StaticClass(),
		InWindowSettings.MenuPriority, bIsSearchable)
	, WindowSettings(InWindowSettings)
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

FTBDebugWindowEvent& FTBDebugMenuItem_CustomWindow::OnDraw()
{
	return DrawEvent;
}

void FTBDebugMenuItem_Button::ExecItem()
{
	CallbackEvent.ExecuteIfBound();
}

FTBDebugMenuEvent& FTBDebugMenuItem_Button::OnButtonPressed()
{
	return CallbackEvent;
}

bool FTBDebugMenuItem_Config::DrawItem()
{
	if (!IsItemActive())
	{
		return false;
	}
	
	ImGui::MenuItem(TCHAR_TO_UTF8(*Name), nullptr, ConfigValue);
	DrawTooltip();
	
	return true;
}

bool FTBDebugMenuItem_Custom::DrawItem()
{
	if (!IsItemActive() || !DrawEvent.IsBound())
	{
		return false;
	}
	
	if (ImGui::BeginMenu(TCHAR_TO_UTF8(*Name)))
	{
		DrawEvent.Execute();
		ImGui::EndMenu();
	}
	
	DrawTooltip();
	return true;
}

FTBDebugMenuEvent& FTBDebugMenuItem_Custom::OnDraw()
{
	return DrawEvent;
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

bool FTBDebugMenuCategory::HasActiveItems() const
{
	for (const TPair<FString, FInstancedStruct>& ItemPair : Items)
	{
		const FTBDebugMenuItem_Base* const Item = ItemPair.Value.GetPtr<FTBDebugMenuItem_Base>();
		if (Item && Item->IsItemActive())
		{
			return true;
		}
	}
 
	return false;
}

void FTBDebugMenuCategory::Sort()
{
	Items.ValueSort([] (const FInstancedStruct& First, const FInstancedStruct& Second)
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
	if (!IsItemActive())
	{
		return false;
	}
	
	if (ImGui::BeginMenu(TCHAR_TO_UTF8(*Name)))
	{
		SubMenuCategory.DrawItems();
		ImGui::EndMenu();
	}

	return true;
}

bool FTBDebugMenuItem_SubCategory::IsItemActive() const
{
	return FTBDebugMenuItem_Base::IsItemActive() && SubMenuCategory.HasActiveItems();
}
