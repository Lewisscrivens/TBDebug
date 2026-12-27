// Copyright Lewis Scrivens. All Rights Reserved.

#include "Subsystems/TBDebugLocalPlayerSubsystem.h"

#include <Engine/World.h>
#include <Engine/LocalPlayer.h>
#include <Engine/GameInstance.h>
#include <Engine/GameViewportClient.h>
#include <GameFramework/PlayerInput.h>

#include "TBDebugSettings.h"
#include "Library/TBDebugLibrary.h"
#include "Subsystems/TBDebugSubsystem.h"
#include "Types/TBDebugInputTypes.h"

DEFINE_LOG_CATEGORY_STATIC(LogDebugLocalPlayerSubsystem, Log, All);

const UTBDebugLocalPlayerSubsystem* UTBDebugLocalPlayerSubsystem::Get()
{
	return GetMutable();
}

const UTBDebugLocalPlayerSubsystem& UTBDebugLocalPlayerSubsystem::GetChecked()
{
	const UTBDebugLocalPlayerSubsystem* const DebugLocalPlayerSubsystem = Get();
	check(IsValid(DebugLocalPlayerSubsystem));
	return *DebugLocalPlayerSubsystem;
}

UTBDebugLocalPlayerSubsystem* UTBDebugLocalPlayerSubsystem::GetMutable()
{
	const ULocalPlayer* const LocalPlayer = FTBDebugLibrary::GetLocalPlayer();
	if (!IsValid(LocalPlayer))
	{
		UE_LOG(LogDebugLocalPlayerSubsystem, Warning, TEXT("Cannot find a valid local player! Returning null UTBDebugLocalPlayerSubsystem!"));
		return nullptr;
	}
	
	return LocalPlayer->GetSubsystem<UTBDebugLocalPlayerSubsystem>();
}

UTBDebugLocalPlayerSubsystem& UTBDebugLocalPlayerSubsystem::GetMutableChecked()
{
	UTBDebugLocalPlayerSubsystem* const MutableDebugLocalPlayerSubsystem = GetMutable();
	check(IsValid(MutableDebugLocalPlayerSubsystem));
	return *MutableDebugLocalPlayerSubsystem;
}

void UTBDebugLocalPlayerSubsystem::PlayerControllerChanged(APlayerController* NewPlayerController)
{
	// The debug subsystem is not created when the ImGui context is disabled for this net mode.
	const UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::Get();
	if (IsValid(DebugSubsystem) && DebugSubsystem->IsInitialized())
	{
		InitializeDefaultCommandBindings();

		if (DebugSubsystem->IsDebugEnabled())
		{
			SetDebugInputEnabled(true);
		}
	}
}

void UTBDebugLocalPlayerSubsystem::InitializeDefaultCommandBindings()
{
	const UTBDebugSettings* const DebugSettings = UTBDebugSettings::Get();
	if (!IsValid(DebugSettings))
	{
		return;
	}

	AddCommandBinding("TB.Debug.Show", DebugSettings->OpenDebuggerKey);
}

void UTBDebugLocalPlayerSubsystem::AddCommandBinding(const FString& InCommand, const FKey& InKey)
{
	UPlayerInput* const PlayerInput = GetPlayerInput();
	if (!IsValid(PlayerInput))
	{
		UE_LOG(LogDebugLocalPlayerSubsystem, Warning, TEXT("Trying to bind command to input with null player input!"));
		return;
	}

	// If key is already bound to this command, ignore.
	for (FKeyBind& BoundKey : PlayerInput->DebugExecBindings)
	{
		if (BoundKey.Key == InKey && BoundKey.Command == InCommand)
		{
			return;
		}
	}
	
	FKeyBind& NewKeyBind = PlayerInput->DebugExecBindings.AddDefaulted_GetRef();
	NewKeyBind.Key = InKey;
	NewKeyBind.Command = InCommand;
	NewKeyBind.Control = false;
	NewKeyBind.bIgnoreCtrl = false;
}

void UTBDebugLocalPlayerSubsystem::RemoveCommandBinding(const FString& InCommand, const FKey& InKey)
{
	UPlayerInput* const PlayerInput = GetPlayerInput();
	if (!IsValid(PlayerInput))
	{
		UE_LOG(LogDebugLocalPlayerSubsystem, Warning, TEXT("Trying to bind command to input with null player input!"));
		return;
	}
	
	PlayerInput->DebugExecBindings.RemoveAll([&InCommand, &InKey] (const FKeyBind& BoundKey)
	{
		return BoundKey.Key == InKey && BoundKey.Command == InCommand;
	});
}

APlayerController* UTBDebugLocalPlayerSubsystem::GetPlayerController() const
{
	const UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return nullptr;
	}

	ULocalPlayer* const LocalPlayer = GetLocalPlayer();
	if (IsValid(LocalPlayer))
	{
		return LocalPlayer->GetPlayerController(CurrentWorld);
	}

	return nullptr;
}

UPlayerInput* UTBDebugLocalPlayerSubsystem::GetPlayerInput() const
{
	APlayerController* const PlayerController = GetPlayerController();
	if (IsValid(PlayerController))
	{
		return PlayerController->PlayerInput;	
	}

	return nullptr;
}

void UTBDebugLocalPlayerSubsystem::SetDebugInputEnabled(bool bEnable)
{
	APlayerController* const PlayerController = GetPlayerController();
	if (!IsValid(PlayerController))
	{
		bDebugInputEnabled = false;
		return;
	}
	
	ULocalPlayer* const LocalPlayer = GetLocalPlayer();
	check(IsValid(LocalPlayer));
	
	if (bDebugInputEnabled == bEnable)
	{
		RefreshDebugInput();
		return;
	}

	bDebugInputEnabled = bEnable;
	if (bDebugInputEnabled)
	{
		bShowMouseCursor = PlayerController->ShouldShowMouseCursor();
		if (const UGameViewportClient* const ViewportClient = GetValid(LocalPlayer->ViewportClient))
		{
			MouseCaptureMode = ViewportClient->GetMouseCaptureMode();
			MouseLockMode = ViewportClient->GetMouseLockMode();
			bHideCursorDuringCapture = ViewportClient->HideCursorDuringCapture();
		}
		
		RefreshDebugInput();
	}
	else
	{
		RestoreGameInputState(PlayerController);
	}
}

void UTBDebugLocalPlayerSubsystem::RefreshDebugInput()
{
	if (!bDebugInputEnabled)
	{
		return;
	}

	APlayerController* const PlayerController = GetPlayerController();
	if (!IsValid(PlayerController))
	{
		return;
	}

	PlayerController->SetShowMouseCursor(true);
	PlayerController->SetInputMode(FInputModeImGui());
}

bool UTBDebugLocalPlayerSubsystem::IsDebugInputEnabled() const
{
	return bDebugInputEnabled;
}

void UTBDebugLocalPlayerSubsystem::RestoreGameInputState(APlayerController* InPlayerController)
{
	if (!IsValid(InPlayerController))
	{
		return;
	}
	
	InPlayerController->SetShowMouseCursor(bShowMouseCursor);
	
	if (OnRestoreInputMode.IsBound())
	{
		OnRestoreInputMode.Execute(InPlayerController);
		return;
	}
	
	const bool bWasGameOnly = !bShowMouseCursor && (MouseCaptureMode == EMouseCaptureMode::CapturePermanently
		|| MouseCaptureMode == EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown);
	
	if (bWasGameOnly)
	{
		FInputModeGameOnly InputMode;
		InputMode.SetConsumeCaptureMouseDown(MouseCaptureMode == EMouseCaptureMode::CapturePermanently);
		InPlayerController->SetInputMode(InputMode);
	}
	else
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(bHideCursorDuringCapture);
		InputMode.SetLockMouseToViewportBehavior(MouseLockMode);
		InPlayerController->SetInputMode(InputMode);
	}
}
