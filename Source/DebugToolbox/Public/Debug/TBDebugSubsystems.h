// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Subsystems/GameInstanceSubsystem.h>
#include <Tickable.h>

#include "TBDebugSubsystems.generated.h"

class UObject;
class UWorld;
class UPlayerInput;
class APlayerController;

class UTBDebugWindow_Base;
class UTBDebugMenuBar;
class UTBDebugThemeManager;

struct FKey;

DECLARE_MULTICAST_DELEGATE(FTBDebugEvent);
DECLARE_MULTICAST_DELEGATE_OneParam(FTBDebugStateChangedEvent, bool);

DECLARE_DELEGATE_OneParam(FTBDebugWindowCallback, UTBDebugWindow_Base*);

USTRUCT()
struct FTBDebugWindowRequest
{
	GENERATED_BODY()
	
	UPROPERTY(Transient)
	TSubclassOf<UTBDebugWindow_Base> Window = nullptr;
	
	FTBDebugWindowCallback Callback;
};

/// @brief Main subsystem for local players to call windows and enable/disable the ImGui driven debug tools.
/// @note It exists only on both the client and server.
UCLASS()
class DEBUGTOOLBOX_API UTBDebugSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

	friend class ATBDebugServerLiaison;

public:

	static const UTBDebugSubsystem* Get();
	static UTBDebugSubsystem* GetMutable();

	/// Begin USubsystem Override
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	/// End USubsystem Override

	/// @brief Ran when the viewport is created and initialised.
	void OnViewportCreated();

	/// @brief Ran on any world when initialised.
	void WorldInitialised(const FActorsInitializedParams& ActorsInitializedParams);
	
	/// Begin FTickableGameObject Override
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual TStatId GetStatId() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	/// End FTickableGameObject Override

	/// @brief Returns true if the DebugSubsystem successfully initialised. False otherwise.
	bool IsInitialised() const;
	
	/// @brief Enabled/Disable the debug ImGui rendering / input of the menu bar / windows.
	void SetDebugEnabled(bool bEnabled);

	/// @brief Toggle the debug ImGui rendering / input of the menu bar / windows.
	void ToggleDebug();

	/// @brief Show/Hide the windows / menu bar separate from disabling them entirely.
	/// @note The windows / menu bar are no longer drawn when hidden but are still ticked.
	void SetHideDebugger(bool bHide);

	/// @brief Is the debugger enabled but hidden?
	bool ShouldHideDebugger() const;

	/// @brief Get the server liaison actor.
	/// @note Will not exist if in standalone... obviously.
	ATBDebugServerLiaison* GetDebugServerLiaison();

	/// @brief Returns the debug theme management class.
	UTBDebugThemeManager* GetThemeManager();
	
	/// @brief Open an instance of the debug window class.
	/// @note DO NOT USE THIS WITHIN WINDOW DRAW CODE. (It will error due to modifying the window count during the draw loop)
	/// Instead use RequestWindow and use the callback to react to the window opening if need-be.
	UTBDebugWindow_Base* CreateWindow(const TSubclassOf<UTBDebugWindow_Base>& DebugWindowClass);
	
	/// @brief Will open an instance of the debug window class at the start of the debug tick.
	void RequestWindow(const TSubclassOf<UTBDebugWindow_Base>& DebugWindowClass, FTBDebugWindowCallback Callback = FTBDebugWindowCallback());

	/// @brief Marks window as pending removal, these are removed at the end of the subsystems tick.
	void RemoveWindow(UTBDebugWindow_Base* DebugWindow);

	/// Broadcasts on tick right before any ImGui is drawn to the screen.
	/// @note Only runs when the debugger is enabled/visible.
	FTBDebugEvent OnPreDebugDraw;

	/// Broadcasts on tick right after all ImGui drawing is completed.
	/// @note Only runs when the debugger is enabled/visible.
	FTBDebugEvent OnPostDebugDraw;

	/// Broadcasts when the debugger is enabled / disabled.
	FTBDebugStateChangedEvent OnDebugStateChanged;
	
protected:

	/// @brief Returns true if the subsystem should tick in the current context.
	bool CanTick() const;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugThemeManager> ThemeManager = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UTBDebugMenuBar> MenuBar = nullptr;
	
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTBDebugWindow_Base>> DebugWindows;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTBDebugWindow_Base>> DebugWindowsPendingRemoval;

	UPROPERTY(Transient)
	TArray<FTBDebugWindowRequest> DebugWindowsPendingAdd;

	UPROPERTY(Transient)
	TObjectPtr<ATBDebugServerLiaison> DebugServerLiaison = nullptr;

private:

	bool bInitialised = false;
	bool bDebugEnabled = false;
	bool bHideDebugger = false;
	bool bDrawDebugWindowsAlways = false;
	
	FDelegateHandle OnWorldBeginPlayHandle;
};

/// @brief Used to handle input and commands with a local player for DebugToolbox.
/// @note It exists only on locally controlled clients.
UCLASS()
class DEBUGTOOLBOX_API UTBDebugLocalPlayerSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:

	static const UTBDebugLocalPlayerSubsystem* Get();
	static UTBDebugLocalPlayerSubsystem* GetMutable();

	/// Begin ULocalPlayerSubsystem
	virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;
	/// End ULocalPlayerSubsystem

	/// @brief Add a command binding to a given key.
	void AddCommandBinding(const FString& Command, const FKey& Key);

	/// @brief Remove a command binding from a given key if it exists.
	void RemoveCommandBinding(const FString& Command, const FKey& Key);
	
	/// @brief Get player controller from this subsystems local player.
	APlayerController* GetPlayerController() const;
	
	/// @brief Get player input from this subsystems local player.
	UPlayerInput* GetPlayerInput() const;

	/// @brief Enabled/Disable ImGui input mode.
	void SetDebugInputEnabled(bool bEnabled);

protected:

	/// @brief Initialise the local players debug settings.
	void InitialiseLocalPlayer(APlayerController* PlayerController);
	
	/// @brief Initialise the default debug commands and bindings.
	void InitialiseDefaultCommands();

private:

	bool bDebugInputEnabled = false;
	bool bWasCursorVisible = false;
};