// Copyright Lewis Scrivens. All Rights Reserved.

#include "Subsystems/TBDebugSubsystem.h"

#include <Engine/World.h>
#include <Engine/GameInstance.h>

#include "Library/TBDebugLibrary.h"
#include "Managers/TBDebugWindowManager.h"
#include "Windows/TBDebugWindow_Base.h"

DEFINE_LOG_CATEGORY_STATIC(LogTBDebugCommands, Log, All);

static FAutoConsoleCommandWithWorld ToggleDebugCommand(
	TEXT("TB.Debug.Show"),
	TEXT("Open/Close the toolbox ImGui Debugger."),
	FConsoleCommandWithWorldDelegate::CreateLambda([] (UWorld* World)
	{
		if (!IsValid(World))
		{
			return;
		}

		const UGameInstance* const GameInstance = World->GetGameInstance();
		if (!IsValid(GameInstance))
		{
			return;
		}

		UTBDebugSubsystem* const DebugSubsystem = GameInstance->GetSubsystem<UTBDebugSubsystem>();
		if (IsValid(DebugSubsystem))
		{
			DebugSubsystem->ToggleDebug();
		}
	})
);

static FAutoConsoleCommandWithWorldAndArgs OpenWindowCommand(
	TEXT("TB.Debug.OpenWindow"),
	TEXT("Open a debug window by its menu title, window title or class name. e.g. 'TB.Debug.OpenWindow Find'"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([] (const TArray<FString>& Args, UWorld* World)
	{
		UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetFromWorld(World);
		if (!IsValid(DebugSubsystem) || !DebugSubsystem->IsInitialized() || Args.IsEmpty())
		{
			return;
		}

		UTBDebugWindowManager* const WindowManager = DebugSubsystem->GetWindowManager();
		if (!IsValid(WindowManager))
		{
			return;
		}

		// Titles can contain spaces, so every argument is part of the name.
		const FString WindowName = FString::Join(Args, TEXT(" "));

		TSubclassOf<UTBDebugWindow_Base> FoundWindowClass = nullptr;
		WindowManager->ForEachRegisteredWindow([&FoundWindowClass, &WindowName] (TSubclassOf<UTBDebugWindow_Base>& WindowClass)
		{
			if (IsValid(FoundWindowClass))
			{
				return;
			}

			const UTBDebugWindow_Base* const WindowCDO = WindowClass->GetDefaultObject<UTBDebugWindow_Base>();
			if (!IsValid(WindowCDO))
			{
				return;
			}

			const FTBDebugWindowSettings& WindowSettings = WindowCDO->GetWindowSettings();
			if (WindowSettings.MenuTitle.Equals(WindowName, ESearchCase::IgnoreCase)
				|| WindowSettings.WindowTitle.Equals(WindowName, ESearchCase::IgnoreCase)
				|| WindowClass->GetName().Equals(WindowName, ESearchCase::IgnoreCase))
			{
				FoundWindowClass = WindowClass;
			}
		});

		if (!IsValid(FoundWindowClass))
		{
			UE_LOG(LogTBDebugCommands, Warning, TEXT("No debug window is registered as '%s'."), *WindowName);
			return;
		}

		// Windows only draw while the debugger is open.
		DebugSubsystem->SetDebugEnabled(true);
		WindowManager->RequestCreateWindow(FoundWindowClass);
	})
);

static FAutoConsoleCommandWithWorld CloseWindowsCommand(
	TEXT("TB.Debug.CloseWindows"),
	TEXT("Close every open debug window."),
	FConsoleCommandWithWorldDelegate::CreateLambda([] (UWorld* World)
	{
		const UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetFromWorld(World);
		if (!IsValid(DebugSubsystem))
		{
			return;
		}

		UTBDebugWindowManager* const WindowManager = DebugSubsystem->GetWindowManager();
		if (!IsValid(WindowManager))
		{
			return;
		}

		WindowManager->RequestCloseAllWindows();
	})
);

static FAutoConsoleCommandWithWorldAndArgs TimeDilationCommand(
	TEXT("TB.Debug.TimeDilation"),
	TEXT("Modify the worlds active time dilation. (Speed up / Slow down time)"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([] (const TArray<FString>& Args, UWorld* World)
	{
		if (!IsValid(World) || Args.IsEmpty())
		{
			return;
		}
		
		FTBDebugLibrary::SetTimeDilation(World, FCString::Atof(*Args[0]));
	})
);
