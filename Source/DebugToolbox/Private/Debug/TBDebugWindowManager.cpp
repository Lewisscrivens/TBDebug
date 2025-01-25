// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/TBDebugWindowManager.h"

#include <imgui_internal.h>

#include "Debug/TBDebugSubsystems.h"
#include "Debug/TBDebugMenuBar.h"
#include "Debug/Types/TBDebugMenuTypes.h"

DEFINE_LOG_CATEGORY_STATIC(LogDebugWindowManager, Log, All);

void UTBDebugWindowManager::Initialise()
{
	UTBDebugSubsystem* const DebugSubsystem = Cast<UTBDebugSubsystem>(GetOuter());
	if (!ensureMsgf(IsValid(DebugSubsystem), TEXT("No owning subsystem?!")))
	{
		return;
	}

	UTBDebugMenuBar* const MenuBar = DebugSubsystem->GetMenuBar();
	if (!ensureMsgf(IsValid(MenuBar), TEXT("No menu bar to register layout options?!")))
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
	MenuBar->RegisterMenuItem(ResetLayoutMenuItem);
	
	FTBDebugMenuItem_Button CloseAllMenuItem = FTBDebugMenuItem_Button("Close All", "Window",
	FTBDebugMenuEvent::CreateLambda([this]
	{
		CloseAllWindows();
	}));

	ResetLayoutMenuItem.SetTooltip("Close all windows.");
	MenuBar->RegisterMenuItem(CloseAllMenuItem);

	DebugSubsystem->OnDebugStateChanged.AddUObject(this, &UTBDebugWindowManager::OnDebugStateChanged);
}

void UTBDebugWindowManager::Deinitialize()
{
	if (!DebugWindows.IsEmpty())
	{
		for (UTBDebugWindow_Base* const DebugWindow : DebugWindows)
		{
			if (IsValid(DebugWindow))
			{
				DebugWindow->OnWindowRemoved();
			}
		}
	}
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

	OnPreDraw.Broadcast();
	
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

	OnPostDraw.Broadcast();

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

UTBDebugWindow_Base* UTBDebugWindowManager::TryCreateWindow(const TSubclassOf<UTBDebugWindow_Base>& CreateWindowClass, const TOptional<FTBDebugWindowSettings> WindowParams)
{
	if (!IsValid(CreateWindowClass))
	{
		UE_LOG(LogDebugWindowManager, Warning, TEXT("Trying to create debug window from invalid subclass! Will not create window!"));
		return nullptr;
	}

	if (!(CreateWindowClass->GetClassFlags() | CLASS_Abstract))
	{
		UE_LOG(LogDebugWindowManager, Warning, TEXT("Trying to create debug window from abstract subclass %s. Will not create window!"), *CreateWindowClass->GetName());
		return nullptr;
	}

	const int32 InstanceID = NumberOfWindows(CreateWindowClass);

	const UTBDebugWindow_Base* const DebugWindowCDO = CreateWindowClass->GetDefaultObject<UTBDebugWindow_Base>();
	if (!IsValid(DebugWindowCDO) || (InstanceID > 0 && !DebugWindowCDO->GetWindowSettings().bAllowMultipleInstances))
	{
		// Focus the existing version of this window.
		UTBDebugWindow_Base* const FoundWindow = FindWindow(CreateWindowClass);
		if (IsValid(FoundWindow))
		{
			FoundWindow->FocusWindow();
		}
		
		return nullptr;
	}
	
	UTBDebugWindow_Base* const NewDebugWindow = NewObject<UTBDebugWindow_Base>(this, CreateWindowClass);
	if (!IsValid(NewDebugWindow))
	{
		UE_LOG(LogDebugWindowManager, Warning, TEXT("Failed to create debug window from class %s! Will not create window!"), *CreateWindowClass->GetName());
		return nullptr;
	}
	
	DebugWindows.Add(NewDebugWindow);

	NewDebugWindow->Initialise(InstanceID + 1, WindowParams);
	NewDebugWindow->OnWindowCreated();

	return NewDebugWindow;
}

void UTBDebugWindowManager::RequestCreateWindow(const TSubclassOf<UTBDebugWindow_Base>& CreateWindowClass, const TOptional<FTBDebugWindowSettings> WindowParams, FTBDebugWindowRequestEvent Callback)
{
	FTBDebugCreateWindowRequest Request;
	Request.WindowClass = CreateWindowClass;
	Request.Callback = Callback;
	Request.WindowSettings = WindowParams;
	DebugWindowsPendingAdd.Add(Request);
}

void UTBDebugWindowManager::RequestCreateWindows(const TArray<TSubclassOf<UTBDebugWindow_Base>>& CreateWindowClasses, FTBDebugWindowsRequestEvent Callback)
{
	if (CreateWindowClasses.IsEmpty())
	{
		return;
	}
	
	struct FRequestWindowsState
	{
		TArray<UTBDebugWindow_Base*> OpenedWindows;
		int32 OpenedWindowsNum = 0;
	};

	const int32 NumWindowsToOpen = CreateWindowClasses.Num();
	TSharedRef<FRequestWindowsState> RequestWindowsState = MakeShared<FRequestWindowsState>();

	for (const TSubclassOf<UTBDebugWindow_Base>& DebugWindowClass : CreateWindowClasses)
	{
		FTBDebugCreateWindowRequest Request;
		Request.WindowClass = DebugWindowClass;
		Request.Callback = FTBDebugWindowRequestEvent::CreateLambda([NumWindowsToOpen, RequestWindowsState, Callback] (UTBDebugWindow_Base* DebugWindow)
		{
			if (IsValid(DebugWindow))
			{
				RequestWindowsState->OpenedWindows.Add(DebugWindow);
			}

			RequestWindowsState->OpenedWindowsNum++;
			if (RequestWindowsState->OpenedWindowsNum >= NumWindowsToOpen)
			{
				Callback.ExecuteIfBound(RequestWindowsState->OpenedWindows);
			}
		});
		
		DebugWindowsPendingAdd.Add(Request);
	}
}

void UTBDebugWindowManager::RequestCloseWindow(UTBDebugWindow_Base* CloseWindow, FTBDebugWindowRequestEvent Callback)
{
	if (!IsValid(CloseWindow))
	{
		return;
	}
	
	if (DebugWindows.Contains(CloseWindow))
	{
		FTBDebugRemoveWindowRequest Request;
		Request.Window = CloseWindow;
		Request.Callback = Callback;
		DebugWindowsPendingRemoval.Add(Request);
	}
}

void UTBDebugWindowManager::RequestCloseWindows(const TArray<UTBDebugWindow_Base*>& CloseWindows, FTBDebugWindowsRequestEvent Callback)
{
	if (CloseWindows.IsEmpty())
	{
		return;
	}
	
	struct FRequestWindowsState
	{
		TArray<UTBDebugWindow_Base*> RemovedWindows;
		int32 RemovedWindowsNum = 0;
	};

	const int32 NumWindowsToRemove = CloseWindows.Num();
	TSharedRef<FRequestWindowsState> RequestWindowsState = MakeShared<FRequestWindowsState>();

	for (UTBDebugWindow_Base* const DebugWindow : CloseWindows)
	{
		FTBDebugRemoveWindowRequest Request;
		Request.Window = DebugWindow;
		Request.Callback = FTBDebugWindowRequestEvent::CreateLambda([NumWindowsToRemove, RequestWindowsState, Callback] (UTBDebugWindow_Base* DebugWindow)
		{
			if (IsValid(DebugWindow))
			{
				RequestWindowsState->RemovedWindows.Add(DebugWindow);
			}

			RequestWindowsState->RemovedWindowsNum++;
			if (RequestWindowsState->RemovedWindowsNum >= NumWindowsToRemove)
			{
				Callback.ExecuteIfBound(RequestWindowsState->RemovedWindows);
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

void UTBDebugWindowManager::RequestCloseAllWindows(FTBDebugWindowsRequestEvent Callback)
{
	if (DebugWindows.IsEmpty())
	{
		return;
	}

	RequestCloseWindows(DebugWindows, Callback);
}

void UTBDebugWindowManager::CloseWindow(UTBDebugWindow_Base* CloseWindow)
{
	if (!IsValid(CloseWindow))
	{
		return;
	}
	
	if (!ensureMsgf(DebugWindows.Contains(CloseWindow), TEXT("Trying to remove invalid/null window?!")))
	{
		return;
	}
	
	CloseWindow->OnWindowRemoved();
	DebugWindows.Remove(CloseWindow);
}

const TArray<UTBDebugWindow_Base*>& UTBDebugWindowManager::GetOpenWindows() const
{
	return DebugWindows;
}

UTBDebugWindow_Base* UTBDebugWindowManager::FindWindow(const TSubclassOf<UTBDebugWindow_Base>& WindowClass, const FString& WindowID)
{
	UTBDebugWindow_Base* const FoundWindow = *DebugWindows.FindByPredicate([WindowClass, WindowID](UTBDebugWindow_Base* DebugWindow)
	{
		if (WindowID.IsEmpty())
		{
			return DebugWindow->IsA(WindowClass);
		}
		
		return DebugWindow->IsA(WindowClass) && DebugWindow->GetWindowID().Equals(WindowID);
	});

	return FoundWindow;
}

TArray<UTBDebugWindow_Base*> UTBDebugWindowManager::FindWindows(const TSubclassOf<UTBDebugWindow_Base>& WindowClass)
{
	TArray<UTBDebugWindow_Base*> FoundWindows;
	for (UTBDebugWindow_Base* const DebugWindow : DebugWindows)
	{
		if (!IsValid(DebugWindow))
		{
			continue;
		}

		if (DebugWindow->IsA(WindowClass))
		{
			FoundWindows.Add(DebugWindow);
		}
	}

	return FoundWindows;
}

int32 UTBDebugWindowManager::NumberOfWindows(const TSubclassOf<UTBDebugWindow_Base>& WindowClass) const
{
	int32 Num = 0;
	for (const UTBDebugWindow_Base* const DebugWindow : DebugWindows)
	{
		if (!IsValid(DebugWindow))
		{
			continue;
		}

		if (DebugWindow->IsA(WindowClass))
		{
			Num++;
		}
	}

	return Num;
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
