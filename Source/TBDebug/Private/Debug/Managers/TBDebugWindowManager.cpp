// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Managers/TBDebugWindowManager.h"

#include <imgui_internal.h>

#include "Debug/TBDebugSubsystems.h"
#include "Debug/Managers/TBDebugMenuBarManager.h"
#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Types/TBDebugMenuTypes.h"
#include "Debug/Windows/TBDebugWindow_Base.h"
#include "Debug/Windows/Core/TBDebugWindow_Custom.h"

DEFINE_LOG_CATEGORY_STATIC(LogDebugWindowManager, Log, All);

void UTBDebugWindowManager::Initialize()
{
	// Register debug windows.
	TArray<UClass*> DebugWindowClasses;
	GetDerivedClasses(UTBDebugWindow_Base::StaticClass(), DebugWindowClasses, true);
	if (!DebugWindowClasses.IsEmpty())
	{
		for (UClass* const DebugWindowClass : DebugWindowClasses)
		{
			if (!IsValid(DebugWindowClass) || DebugWindowClass->HasAnyClassFlags(CLASS_Abstract))
			{
				continue;
			}

			RegisteredDebugWindows.Add(DebugWindowClass);
			if (UTBDebugWindow_Base* const DebugWindowCDO = GetValid(Cast<UTBDebugWindow_Base>(DebugWindowClass->GetDefaultObject())))
			{
				DebugWindowCDO->Registered();
			}
		}
	}
	
	RegisterMenuItems();
	
	UTBDebugSubsystem* const DebugSubsystem = Cast<UTBDebugSubsystem>(GetOuter());
	if (ensureMsgf(IsValid(DebugSubsystem), TEXT("No owning subsystem?!")))
	{
		DebugSubsystem->OnDebugStateChangedEvent.AddUObject(this, &UTBDebugWindowManager::OnDebugStateChanged);
	}
}

void UTBDebugWindowManager::Deinitialize()
{
	if (!DebugWindows.IsEmpty())
	{
		for (UTBDebugWindow_Base* const DebugWindow : DebugWindows)
		{
			if (IsValid(DebugWindow))
			{
				DebugWindow->WindowRemoved();
				OnWindowClosedEvent.Broadcast(DebugWindow);
			}
		}

		DebugWindows.Empty();
	}
}

void UTBDebugWindowManager::RegisterMenuItems()
{
	UTBDebugMenuBarManager* const MenuBarManager = FTBDebugLibrary::GetMenuBarManager();
	if (!ensureMsgf(IsValid(MenuBarManager), TEXT("No menu bar to register layout options?!")))
	{
		return;
	}

	FTBDebugMenuItem_Button ResetLayoutMenuItem = FTBDebugMenuItem_Button("Reset Layout", "Window",
	FTBDebugMenuEvent::CreateLambda([]
	{
		ImGui::ClearIniSettings();
		ImGui::ClearAllWindowSettings();
		ImGui::SaveIniSettings();
	}));

	ResetLayoutMenuItem.SetTooltip("Reset all saved window positions \nand docking info.");
	MenuBarManager->RegisterMenuItem(ResetLayoutMenuItem);
	
	FTBDebugMenuItem_Button CloseAllMenuItem = FTBDebugMenuItem_Button("Close All", "Window",
	FTBDebugMenuEvent::CreateLambda([this]
	{
		CloseAllWindows();
	}));

	ResetLayoutMenuItem.SetTooltip("Close all windows.");
	MenuBarManager->RegisterMenuItem(CloseAllMenuItem);
}

void UTBDebugWindowManager::DrawWindows(bool bHidden)
{
	for (const FTBDebugCreateWindowRequest& WindowCreateRequest : DebugWindowsPendingAdd)
	{
		if (!IsValid(WindowCreateRequest.WindowClass))
		{
			WindowCreateRequest.Callback.Execute(nullptr);
			continue;
		}
		
		UTBDebugWindow_Base* const Window = TryCreateWindow(WindowCreateRequest.WindowClass, WindowCreateRequest.WindowSettings);
		WindowCreateRequest.Callback.ExecuteIfBound(Window);
	}
	
	DebugWindowsPendingAdd.Empty();

	OnPreDrawEvent.Broadcast();
	
	if (!DebugWindows.IsEmpty())
	{
		for (UTBDebugWindow_Base* const DebugWindow : DebugWindows)
		{
			if (!IsValid(DebugWindow))
			{
				continue;
			}
			
			DebugWindow->TickWindow();
			if (!bHidden)
			{
				DebugWindow->Draw();
			}
		}
	}

	OnPostDrawEvent.Broadcast();

	if (!DebugWindowsPendingRemoval.IsEmpty())
	{
		for (const FTBDebugRemoveWindowRequest& WindowRemoveRequest : DebugWindowsPendingRemoval)
		{
			if (!IsValid(WindowRemoveRequest.Window) || !DebugWindows.Contains(WindowRemoveRequest.Window))
			{
				WindowRemoveRequest.Callback.ExecuteIfBound(nullptr);
				continue;
			}
			
			CloseWindow(WindowRemoveRequest.Window);
			WindowRemoveRequest.Callback.ExecuteIfBound(WindowRemoveRequest.Window);
		}

		DebugWindowsPendingRemoval.Empty();
	}
}

UTBDebugWindow_Base* UTBDebugWindowManager::TryCreateWindow(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass, const TOptional<FTBDebugWindowSettings> InWindowParams)
{
	if (!IsValid(InWindowClass))
	{
		UE_LOG(LogDebugWindowManager, Warning, TEXT("Trying to create debug window from invalid subclass! Will not create window!"));
		return nullptr;
	}

	if (!(InWindowClass->GetClassFlags() | CLASS_Abstract))
	{
		UE_LOG(LogDebugWindowManager, Warning, TEXT("Trying to create debug window from abstract subclass %s. Will not create window!"), *InWindowClass->GetName());
		return nullptr;
	}
	
	const UTBDebugWindow_Base* const DebugWindowCDO = InWindowClass->GetDefaultObject<UTBDebugWindow_Base>();
	if (!IsValid(DebugWindowCDO))
	{
		return nullptr;
	}

	const int32 InstanceID = GetNumberOfWindows(InWindowClass);
	if (InstanceID > 0 && !DebugWindowCDO->GetWindowSettings().bAllowMultipleInstances)
	{
		// Focus the existing version of this window.
		UTBDebugWindow_Base* const FoundWindow = FindWindow(InWindowClass);
		if (IsValid(FoundWindow))
		{
			FoundWindow->FocusWindow();
			return FoundWindow;
		}

		return nullptr;
	}
	
	UTBDebugWindow_Base* const NewDebugWindow = NewObject<UTBDebugWindow_Base>(this, InWindowClass);
	if (!IsValid(NewDebugWindow))
	{
		UE_LOG(LogDebugWindowManager, Warning, TEXT("Failed to create debug window from class %s! Will not create window!"), *InWindowClass->GetName());
		return nullptr;
	}
	
	DebugWindows.Add(NewDebugWindow);
	
	NewDebugWindow->WindowInitialize(InstanceID + 1, InWindowParams);
	NewDebugWindow->WindowCreated();

	OnWindowCreatedEvent.Broadcast(NewDebugWindow);

	return NewDebugWindow;
}

void UTBDebugWindowManager::RequestCreateWindow(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass, const TOptional<FTBDebugWindowSettings> InWindowParams, const FTBDebugWindowRequestEvent& InCallback)
{
	FTBDebugCreateWindowRequest Request;
	Request.WindowClass = InWindowClass;
	Request.Callback = InCallback;
	Request.WindowSettings = InWindowParams;
	DebugWindowsPendingAdd.Add(Request);
}

void UTBDebugWindowManager::RequestCreateWindows(const TArray<TSubclassOf<UTBDebugWindow_Base>>& InWindowClasses, const FTBDebugWindowsRequestEvent& InCallback)
{
	if (InWindowClasses.IsEmpty())
	{
		return;
	}
	
	struct FRequestWindowsState
	{
		TArray<UTBDebugWindow_Base*> OpenedWindows;
		int32 OpenedWindowsNum = 0;
	};

	const int32 NumWindowsToOpen = InWindowClasses.Num();
	TSharedRef<FRequestWindowsState> RequestWindowsState = MakeShared<FRequestWindowsState>();

	for (const TSubclassOf<UTBDebugWindow_Base>& DebugWindowClass : InWindowClasses)
	{
		FTBDebugCreateWindowRequest Request;
		Request.WindowClass = DebugWindowClass;
		Request.Callback = FTBDebugWindowRequestEvent::CreateLambda([NumWindowsToOpen, RequestWindowsState, InCallback] (UTBDebugWindow_Base* DebugWindow)
		{
			if (IsValid(DebugWindow))
			{
				RequestWindowsState->OpenedWindows.Add(DebugWindow);
			}

			RequestWindowsState->OpenedWindowsNum++;
			if (RequestWindowsState->OpenedWindowsNum >= NumWindowsToOpen)
			{
				InCallback.ExecuteIfBound(RequestWindowsState->OpenedWindows);
			}
		});
		
		DebugWindowsPendingAdd.Add(Request);
	}
}

void UTBDebugWindowManager::RequestCustomWindow(FTBDebugWindowEvent InDrawDelegate, const TOptional<FTBDebugWindowSettings> InWindowParams)
{
	RequestCreateWindow(UTBDebugWindow_Custom::StaticClass(), InWindowParams,
	FTBDebugWindowRequestEvent::CreateLambda([InDrawDelegate](UTBDebugWindow_Base* NewWindow)
	{
		UTBDebugWindow_Custom* const CustomWindow = Cast<UTBDebugWindow_Custom>(NewWindow);
		if (IsValid(CustomWindow))
		{
			CustomWindow->Initialize(InDrawDelegate);
		}
	}));
}

void UTBDebugWindowManager::RequestCloseWindow(UTBDebugWindow_Base* CloseWindow, const FTBDebugWindowRequestEvent& InCallback)
{
	if (!IsValid(CloseWindow))
	{
		return;
	}
	
	if (DebugWindows.Contains(CloseWindow))
	{
		FTBDebugRemoveWindowRequest Request;
		Request.Window = CloseWindow;
		Request.Callback = InCallback;
		DebugWindowsPendingRemoval.Add(Request);
	}
}

void UTBDebugWindowManager::RequestCloseWindows(const TArray<UTBDebugWindow_Base*>& InWindows, const FTBDebugWindowsRequestEvent& InCallback)
{
	if (InWindows.IsEmpty())
	{
		return;
	}
	
	struct FRequestWindowsState
	{
		TArray<UTBDebugWindow_Base*> RemovedWindows;
		int32 RemovedWindowsNum = 0;
	};

	const int32 NumWindowsToRemove = InWindows.Num();
	TSharedRef<FRequestWindowsState> RequestWindowsState = MakeShared<FRequestWindowsState>();

	for (UTBDebugWindow_Base* const DebugWindow : InWindows)
	{
		FTBDebugRemoveWindowRequest Request;
		Request.Window = DebugWindow;
		Request.Callback = FTBDebugWindowRequestEvent::CreateLambda([NumWindowsToRemove, RequestWindowsState, InCallback] (UTBDebugWindow_Base* DebugWindow)
		{
			if (IsValid(DebugWindow))
			{
				RequestWindowsState->RemovedWindows.Add(DebugWindow);
			}

			RequestWindowsState->RemovedWindowsNum++;
			if (RequestWindowsState->RemovedWindowsNum >= NumWindowsToRemove)
			{
				InCallback.ExecuteIfBound(RequestWindowsState->RemovedWindows);
			}
		});
		
		DebugWindowsPendingRemoval.Add(Request);
	}
}

void UTBDebugWindowManager::CloseAllWindows()
{
	const TArray<UTBDebugWindow_Base*> CloseWindows = DebugWindows;
	for (UTBDebugWindow_Base* const DebugWindow : CloseWindows)
	{
		if (IsValid(DebugWindow))
		{
			CloseWindow(DebugWindow);
		}
	}
}

void UTBDebugWindowManager::RequestCloseAllWindows(const FTBDebugWindowsRequestEvent& InCallback)
{
	if (DebugWindows.IsEmpty())
	{
		return;
	}

	RequestCloseWindows(DebugWindows, InCallback);
}

void UTBDebugWindowManager::CloseWindow(UTBDebugWindow_Base* InWindow)
{
	if (!IsValid(InWindow))
	{
		return;
	}
	
	if (!ensureMsgf(DebugWindows.Contains(InWindow), TEXT("Trying to remove invalid/null window?!")))
	{
		return;
	}
	
	InWindow->WindowRemoved();
	OnWindowClosedEvent.Broadcast(InWindow);
	DebugWindows.Remove(InWindow);
}

const TArray<UTBDebugWindow_Base*>& UTBDebugWindowManager::GetOpenWindows() const
{
	return DebugWindows;
}

UTBDebugWindow_Base* UTBDebugWindowManager::FindWindow(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass, const FString& InWindowID)
{
	UTBDebugWindow_Base* const FoundWindow = *DebugWindows.FindByPredicate([InWindowClass, InWindowID](UTBDebugWindow_Base* DebugWindow)
	{
		if (InWindowID.IsEmpty())
		{
			return DebugWindow->IsA(InWindowClass);
		}
		
		return DebugWindow->IsA(InWindowClass) && DebugWindow->GetWindowID().Equals(InWindowID);
	});

	return FoundWindow;
}

TArray<UTBDebugWindow_Base*> UTBDebugWindowManager::FindWindows(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass)
{
	TArray<UTBDebugWindow_Base*> FoundWindows;
	for (UTBDebugWindow_Base* const DebugWindow : DebugWindows)
	{
		if (!IsValid(DebugWindow))
		{
			continue;
		}

		if (DebugWindow->IsA(InWindowClass))
		{
			FoundWindows.Add(DebugWindow);
		}
	}

	return FoundWindows;
}

int32 UTBDebugWindowManager::GetNumberOfWindows(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass) const
{
	int32 Num = 0;
	for (const UTBDebugWindow_Base* const DebugWindow : DebugWindows)
	{
		if (!IsValid(DebugWindow))
		{
			continue;
		}

		if (DebugWindow->IsA(InWindowClass))
		{
			Num++;
		}
	}

	return Num;
}

const TArray<TSubclassOf<UTBDebugWindow_Base>>& UTBDebugWindowManager::GetRegisteredDebugWindows() const
{
	return RegisteredDebugWindows;
}

TArray<TSubclassOf<UTBDebugWindow_Base>> UTBDebugWindowManager::GetRegisteredDebugWindowsOfType(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass, bool bInclusive) const
{
	if (!IsValid(InWindowClass))
	{
		return {};
	}
	
	TArray<TSubclassOf<UTBDebugWindow_Base>> FoundClasses;
	for (UClass* const WindowClass : RegisteredDebugWindows)
	{
		if (!IsValid(WindowClass))
		{
			continue;
		}
		
		if (!bInclusive && WindowClass == InWindowClass)
		{
			continue;
		}
		
		if (WindowClass->IsChildOf(InWindowClass))
		{
			FoundClasses.Add(WindowClass);
		}
	}
	
	return FoundClasses;
}

TSubclassOf<UTBDebugWindow_Base> UTBDebugWindowManager::GetRegisteredDebugWindowOfType(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass) const
{
	if (!IsValid(InWindowClass))
	{
		return {};
	}

	const TArray<TSubclassOf<UTBDebugWindow_Base>> FoundWindowClasses = GetRegisteredDebugWindowsOfType(InWindowClass);
	if (FoundWindowClasses.IsEmpty())
	{
		return {};
	}
	
	UClass* FoundClass = nullptr;
	int32 BestDistance = TNumericLimits<uint32>::Max();
	
	for (UClass* const WindowClass : FoundWindowClasses)
	{
		const int32 InheritanceDistance = FTBDebugLibrary::GetClassInheritanceDistance(InWindowClass, WindowClass);
		switch (InheritanceDistance)
		{
			case -1:	continue;
			case 0:		return WindowClass;	// Return first match immediately.
			default:
			{
				if (InheritanceDistance < BestDistance)
				{
					BestDistance = InheritanceDistance;
					FoundClass = WindowClass;
				}
			}
		}
	}

	return FoundClass;
}

void UTBDebugWindowManager::OnDebugStateChanged(bool bState)
{
	// Call all debug window debug enabled/disabled function.
	if (!DebugWindows.IsEmpty())
	{
		for (UTBDebugWindow_Base* const DebugWindow : DebugWindows)
		{
			if (!IsValid(DebugWindow))
			{
				continue;
			}
			
			DebugWindow->OnDebugStateChanged(bState);
		}
	}
}
