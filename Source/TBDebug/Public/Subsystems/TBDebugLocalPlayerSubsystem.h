// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Subsystems/LocalPlayerSubsystem.h>

#include "TBDebugLocalPlayerSubsystem.generated.h"

class APlayerController;
class UPlayerInput;

/// @brief Called to restore the project's own input mode when the debugger releases input.
DECLARE_DELEGATE_OneParam(FTBDebugRestoreInputEvent, APlayerController* /* PlayerController */);

/// @brief Used to handle input and commands with a local player for DebugToolbox.
/// @note It exists only on locally controlled clients.
UCLASS()
class TBDEBUG_API UTBDebugLocalPlayerSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:

	static const UTBDebugLocalPlayerSubsystem* Get();
	static const UTBDebugLocalPlayerSubsystem& GetChecked();
	static UTBDebugLocalPlayerSubsystem* GetMutable();
	static UTBDebugLocalPlayerSubsystem& GetMutableChecked();
	
	/// Begin ULocalPlayerSubsystem Override
	virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;
	/// End ULocalPlayerSubsystem Override

	/// @brief Add a command binding to a given key.
	/// @param InCommand Command string to add to the local players input.
	/// @param InKey Which key the command should be bound to.
	void AddCommandBinding(const FString& InCommand, const FKey& InKey);

	/// @brief Remove a command binding from a given key if it exists.
	/// @param InCommand Command string to remove from local players input.
	/// @param InKey Which key the command should be unbound from.
	void RemoveCommandBinding(const FString& InCommand, const FKey& InKey);
	
	/// @brief Get player controller from the current subsystems local player.
	APlayerController* GetPlayerController() const;
	
	/// @brief Get player input from this subsystem's local player.
	UPlayerInput* GetPlayerInput() const;

	/// @brief Enabled/Disable ImGui input mode.
	/// @param bEnable Should the input be enabled (true) or disabled (false)
	void SetDebugInputEnabled(bool bEnable);

	/// @brief Re-apply the active debug input mode without re-capturing the restore state.
	/// @note Used to re-focus the ImGui viewport after modes like selection temporarily changed input.
	void RefreshDebugInput();

	/// @brief Returns true if debug input is currently enabled for this local player.
	bool IsDebugInputEnabled() const;

	/// Optional project hook to restore its own input mode when the debugger releases input.
	FTBDebugRestoreInputEvent OnRestoreInputMode;
	
protected:
	
	/// @brief Initialize the default debug command bindings.
	void InitializeDefaultCommandBindings();
	
	/// @brief Restore the input state that was captured when debug input was enabled.
	void RestoreGameInputState(APlayerController* InPlayerController);

private:

	bool bDebugInputEnabled = false;
	bool bShowMouseCursor = false;
	bool bHideCursorDuringCapture = false;
	
	EMouseCaptureMode MouseCaptureMode = EMouseCaptureMode::CapturePermanently;
	EMouseLockMode MouseLockMode = EMouseLockMode::LockOnCapture;
};
