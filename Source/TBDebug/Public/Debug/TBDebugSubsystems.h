// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Subsystems/GameInstanceSubsystem.h>

#include <Tickable.h>

#include "TBDebugSubsystems.generated.h"

class UObject;
class UWorld;
class UPlayerInput;
class APlayerController;

class UTBDebugMenuBarManager;
class UTBDebugUserSettings;
class UTBDebugThemeManager;
class UTBDebugLayoutManager;
class UTBDebugWindowManager;
class ATBDebugServerManager;

struct FKey;

DECLARE_MULTICAST_DELEGATE_OneParam(FTBDebugStateChangedEvent, bool /* bState */);

/// @brief Main subsystem for local players to call windows and enable/disable the ImGui driven debug tools.
/// @note It exists for both the client and server, but in the case of a dedicated server no ImGui components are created.
UCLASS()
class TBDEBUG_API UTBDebugSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()
	
	friend class ATBDebugServerLiaison;

public:

	static const UTBDebugSubsystem* Get();
	static const UTBDebugSubsystem* GetChecked();
	static UTBDebugSubsystem* GetMutable();
	static UTBDebugSubsystem* GetMutableChecked();
	
	/// Begin USubsystem Override
	virtual bool ShouldCreateSubsystem(UObject* InOuter) const override;
	virtual void Initialize(FSubsystemCollectionBase& InCollection) override;
	virtual void Deinitialize() override;
	/// End USubsystem Override
	
	/// Begin FTickableGameObject Override
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual TStatId GetStatId() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	/// End FTickableGameObject Override

	/// @brief Returns true if the DebugSubsystem successfully initialized. False otherwise.
	bool IsInitialized() const;
	
	/// @brief Enabled/Disable the debug ImGui rendering / input of the menu bar / windows.
	void SetDebugEnabled(bool bEnabled);

	/// @brief Toggle the debug ImGui rendering / input of the menu bar / windows.
	void ToggleDebug();

	/// @brief Show/Hide the windows / menu bar separate from disabling them entirely.
	/// @note The windows / menu bar are no longer drawn when hidden but are still ticked.
	void SetHideDebugger(bool bHide);

	/// @brief Is the debugger enabled but hidden?
	bool ShouldHideDebugger() const;
	
	/// @brief Get the debug menu bar object.
	UTBDebugMenuBarManager* GetMenuBarManager() const;

	/// @brief Get the debug user settings object.
	UTBDebugUserSettings* GetUserSettings() const;
	
	/// @brief Get the debug theme management object.
	UTBDebugThemeManager* GetThemeManager() const;

	/// @brief Get the debug window management object.
	UTBDebugWindowManager* GetWindowManager() const;
	
	/// @brief Get the debug layout management object.
	UTBDebugLayoutManager* GetLayoutManager() const;

	/// @brief Get the server manager actor.
	/// @note Will not exist if in standalone... obviously.
	ATBDebugServerManager* GetServerManager() const;
	
	/// @brief Get the server liaison actor for a given controller.
	/// @note Will not exist if in standalone... obviously.
	/// @param InPlayerController Owner of the debug server liaison object.
	ATBDebugServerLiaison* GetServerLiaison(const APlayerController* InPlayerController) const;

	/// Broadcasts when the debugger is enabled / disabled.
	FTBDebugStateChangedEvent OnDebugStateChangedEvent;
	
protected:

	/// @brief Ran at the earliest point before viewport creation.
	/// Creates various management classes for features like the menu-bar, themes, etc.
	void InitializeImGuiViewport();

	/// @brief Ran when the world is initializing actors.
	void WorldInitializeDebugActors(const FActorsInitializedParams& InParams);

	/// @brief Ran whenever a player controller is spawned on a server instance of this subsystem.
	void HandlePlayerSpawned_Server(APlayerController* InController);

	/// @brief Ran whenever a player controller is removed on a server instance of this subsystem.
	void HandlePlayerRemoved_Server(APlayerController* InController);
	
	UPROPERTY(Transient)
	TObjectPtr<UTBDebugMenuBarManager> MenuBarManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugUserSettings> UserSettings = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UTBDebugThemeManager> ThemeManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugWindowManager> WindowManager = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UTBDebugLayoutManager> LayoutManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<ATBDebugServerManager> ServerManager = nullptr;
	
	UPROPERTY(Transient)
	TMap<TObjectPtr<APlayerController>, TObjectPtr<ATBDebugServerLiaison>> DebugServerLiaisons;
	
private:

	bool bInitialized = false;
	bool bDebugEnabled = false;
	bool bHideDebugger = false;
	
	FDelegateHandle OnWorldInitializeActorsHandle;
};

/// @brief Used to handle input and commands with a local player for DebugToolbox.
/// @note It exists only on locally controlled clients.
UCLASS()
class TBDEBUG_API UTBDebugLocalPlayerSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:

	static const UTBDebugLocalPlayerSubsystem* Get();
	static const UTBDebugLocalPlayerSubsystem* GetChecked();
	static UTBDebugLocalPlayerSubsystem* GetMutable();
	static UTBDebugLocalPlayerSubsystem* GetMutableChecked();
	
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
	
	/// @brief Get player input from this subsystems local player.
	UPlayerInput* GetPlayerInput() const;

	/// @brief Enabled/Disable ImGui input mode.
	/// @param bEnable Should the input be enabled (true) or disabled (false)
	void SetDebugInputEnabled(bool bEnable);

protected:
	
	/// @brief Initialize the default debug command bindings.
	void InitializeDefaultCommandBindings();

private:

	bool bDebugInputEnabled = false;
	bool bWasCursorVisible = false;
};