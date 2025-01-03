// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Subsystems/GameInstanceSubsystem.h>
#include <Tickable.h>

#include "TBDebugSubsystems.generated.h"

class UObject;
class UWorld;
class UPlayerInput;
class APlayerController;

class UTBDebugMenuBar;
class UTBDebugThemeManager;
class UTBDebugLayoutManager;
class UTBDebugWindowManager;

struct FKey;

DECLARE_MULTICAST_DELEGATE_OneParam(FTBDebugStateChangedEvent, bool /* bState */);

USTRUCT()
struct FTBDebugUserSettings
{
	GENERATED_BODY()

	/// Should viewport dock-space be enabled?
	UPROPERTY(Config)
	bool bViewportDockspace = true;

	/// Should always draw open windows, even when the debugger is not active.
	UPROPERTY(Config)
	bool bAlwaysDrawOpenWindows = true;

	/// Pass keyboard input through the game viewport if ImGui doesn't need it.
	UPROPERTY(Config)
	bool bKeyboardPassthrough = false;

	/// Pass mouse input through the game viewport if ImGui doesn't need it.
	UPROPERTY(Config)
	bool bMousePassthrough = false;
};

/// @brief Main subsystem for local players to call windows and enable/disable the ImGui driven debug tools.
/// @note It exists only on both the client and server.
UCLASS(Config = DebugToolbox)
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
	void InitialiseImGuiViewport();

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

	/// @brief Returns the debug theme management object.
	UTBDebugThemeManager* GetThemeManager();

	/// @brief Returns the debug window management object.
	UTBDebugWindowManager* GetWindowManager();
	
	/// @brief Returns the debug layout management object.
	UTBDebugLayoutManager* GetLayoutManager();

	/// @brief Returns the debug menu bar object.
	UTBDebugMenuBar* GetMenuBar();
	
	/// @brief Returns the active user settings.
	const FTBDebugUserSettings& GetDebugUserSettings() const;

	/// Broadcasts when the debugger is enabled / disabled.
	FTBDebugStateChangedEvent OnDebugStateChanged;
	
protected:

	/// @brief Apply any config changes to the ImGui context.
	/// @note This should only be done during the ImGui scope.
	void ApplyConfig();
	
	/// @brief Draw the DebugUserSettings in the menu bar and handle saving the user config.
	void DrawDebugUserSettings();
	
	UPROPERTY(Transient)
	TObjectPtr<UTBDebugThemeManager> ThemeManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugWindowManager> WindowManager = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UTBDebugLayoutManager> LayoutManager = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UTBDebugMenuBar> MenuBar = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<ATBDebugServerLiaison> DebugServerLiaison = nullptr;
	
	UPROPERTY(Config)
	FTBDebugUserSettings DebugUserSettings = FTBDebugUserSettings();

private:

	bool bInitialised = false;
	bool bDebugEnabled = false;
	bool bHideDebugger = false;
	bool bFirstDraw = true;
	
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