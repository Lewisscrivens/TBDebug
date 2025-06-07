// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/TBDebugSubsystems.h"
#include "Debug/Net/TBDebugServerLiaison.h"
#include "Debug/Library/TBDebugLibrary.h"

static FAutoConsoleCommandWithWorld ToggleDebugCommand(
	TEXT("Toolbox.Debug"),
	TEXT("Open/Close the toolbox ImGui Debugger."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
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

static FAutoConsoleCommandWithWorldAndArgs TimeDilationCommand(
	TEXT("Toolbox.TimeDilation"),
	TEXT("Modify the worlds active time dilation. (Speed up / Slow down time)"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (!IsValid(World) || Args.Num() == 0)
		{
			return;
		}

		float TimeDilation = FCString::Atof(*Args[0]);

		// If we are standalone or on the server we can just modify directly.
		if (FTBDebugLibrary::IsStandalone() || FTBDebugLibrary::IsServer())
		{
			if (AWorldSettings* const WorldSettings = GetValid(World->GetWorldSettings()))
			{
				WorldSettings->SetTimeDilation(TimeDilation);
			}

			return;
		}

		// If we are on a client, we will need to send a RPC to the server to modify the time dilation.
		if (ATBDebugServerLiaison* const ServerLiaison = GetValid(FTBDebugLibrary::GetLocalServerLiaison()))
		{
			ServerLiaison->SetTimeDilation_Server(TimeDilation);
		}
	})
);