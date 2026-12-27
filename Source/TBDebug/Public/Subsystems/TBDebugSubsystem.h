// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Subsystems/GameInstanceSubsystem.h>

#include <TBImGuiSubsystem.h>

#include "Types/TBDebugTypes.h"

#include "TBDebugSubsystem.generated.h"

class UObject;
class UWorld;
class UPlayerInput;
class APlayerController;

struct FKey;

class UTBDebugMenuBarManager;
class UTBDebugUserSettings;
class UTBDebugThemeManager;
class UTBDebugPerformanceManager;
class UTBDebugWatchManager;
class UTBDebugGraphManager;
class UTBDebugNetManager;
class UTBDebugAudioManager;
class UTBDebugLoadManager;
class UTBDebugInputManager;
class UTBDebugLayoutManager;
class UTBDebugWindowManager;

DECLARE_MULTICAST_DELEGATE_OneParam(FTBDebugStateChangedEvent, bool /* bState */);
DECLARE_MULTICAST_DELEGATE_OneParam(FTBDebugTickEvent, float /* DeltaSeconds */);
DECLARE_MULTICAST_DELEGATE_OneParam(FTBDebugDrawEvent, bool /* bDebugEnabled */);

/// @brief Main subsystem for local players to call windows and enable/disable the ImGui driven debug tools.
/// @note It exists for both the client and server, but in the case of a dedicated server, no ImGui components are created.
UCLASS()
class TBDEBUG_API UTBDebugSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	static const UTBDebugSubsystem* Get();
	static const UTBDebugSubsystem& GetChecked();
	static UTBDebugSubsystem* GetMutable();
	static UTBDebugSubsystem& GetMutableChecked();
	static UTBDebugSubsystem* GetFromWorld(const UWorld* InWorld);
	
	/// Begin USubsystem Override
	virtual bool ShouldCreateSubsystem(UObject* InOuter) const override;
	virtual void Initialize(FSubsystemCollectionBase& InCollection) override;
	virtual void Deinitialize() override;
	/// End USubsystem Override
	
	/// Begin UObject Override
	static void AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector);
	/// End UObject Override
	
	/// @brief Returns true if the DebugSubsystem successfully initialized. False otherwise.
	bool IsInitialized() const;
	
	/// @brief Enabled/Disable the debug ImGui rendering / input of the menu bar / windows.
	void SetDebugEnabled(bool bEnabled);
	
	/// @brief Returns true if the debug menu is open, false if not.
	bool IsDebugEnabled() const;

	/// @brief Toggle the debug ImGui rendering / input of the menu bar / windows.
	void ToggleDebug();

	/// @brief Show/Hide the windows / menu bar separate from disabling them entirely.
	/// @note The windows / menu bar are no longer drawn when hidden but are still ticked.
	void SetHideDebugger(bool bHide);

	/// @brief Is the debugger enabled but hidden?
	bool ShouldHideDebugger() const;
	
	/// @brief Enter selection mode and call the callback function when an actor is selected.
	bool TryEnterSelectionMode(const FTBDebugObjectFilter& InSelectionFilter, const FTBDebugSelectionEvent& InSelectionCallback);
	
	/// @brief Exit selection mode.
	void ExitSelectionMode();
	
	/// @brief Get the debug menu bar object.
	UTBDebugMenuBarManager* GetMenuBarManager() const;

	/// @brief Get the debug user settings object.
	UTBDebugUserSettings* GetUserSettings() const;
	
	/// @brief Get the debug theme management object.
	UTBDebugThemeManager* GetThemeManager() const;

	/// @brief Get the debug performance management object.
	UTBDebugPerformanceManager* GetPerformanceManager() const;

	/// @brief Get the debug watch management object.
	UTBDebugWatchManager* GetWatchManager() const;

	/// @brief Get the debug graph management object.
	UTBDebugGraphManager* GetGraphManager() const;

	/// @brief Get the debug net management object.
	UTBDebugNetManager* GetNetManager() const;

	/// @brief Get the debug audio management object.
	UTBDebugAudioManager* GetAudioManager() const;

	/// @brief Get the debug load management object.
	UTBDebugLoadManager* GetLoadManager() const;

	/// @brief Get the debug input management object.
	UTBDebugInputManager* GetInputManager() const;

	/// @brief Get the debug window management object.
	UTBDebugWindowManager* GetWindowManager() const;
	
	/// @brief Get the debug layout management object.
	UTBDebugLayoutManager* GetLayoutManager() const;
	
	/// @brief Return the storage registry for static widget data.
	FTBDebugDataRegistry& GetDataRegistry();
	
	/// @brief Called when the debug subsystem has been fully initialized.
	FSimpleMulticastDelegate& OnInitialized();
	
	/// @brief Called right before the debug subsystem is shutdown.
	FSimpleMulticastDelegate& OnShutdown();
	
	/// @brief Called before any debug content is drawn.
	FTBDebugTickEvent& OnTick();
	
	/// @brief Called before all debug content is drawn.
	FTBDebugDrawEvent& OnPreDraw();
	
	/// @brief Called after all debug content is drawn.
	FTBDebugDrawEvent& OnPostDraw();
	
	/// @brief Called when the debug state is enabled / disabled.
	FTBDebugStateChangedEvent& OnDebugStateChanged();

protected:
	
	/// @brief Called when ImGui is drawing a new frame.
	void OnImGuiFrame();

	/// @brief Tear down management classes for features like the menu-bar, 
	/// windows, themes, etc.
	void OnImGuiShutdown();
	
	/// @brief Update the selection mode while active during the draw frame.
	void UpdateSelectionMode();
	
	UPROPERTY(Transient)
	TWeakObjectPtr<UTBImGuiSubsystem> ImGuiSubsystemWeak = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UTBDebugMenuBarManager> MenuBarManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugUserSettings> UserSettings = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UTBDebugThemeManager> ThemeManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugPerformanceManager> PerformanceManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugWatchManager> WatchManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugGraphManager> GraphManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugNetManager> NetManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugAudioManager> AudioManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugLoadManager> LoadManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugInputManager> InputManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugWindowManager> WindowManager = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UTBDebugLayoutManager> LayoutManager = nullptr;
	
	FSimpleMulticastDelegate OnInitializedEvent;
	FSimpleMulticastDelegate OnShutdownEvent;
	FTBDebugTickEvent OnTickEvent;
	FTBDebugDrawEvent OnPreDrawEvent;
	FTBDebugDrawEvent OnPostDrawEvent;
	FTBDebugStateChangedEvent OnDebugStateChangedEvent;
	
	FTBDebugDataRegistry DataRegistry;
	
private:
	
	bool bInitialized = false;
	bool bDebugEnabled = false;
	bool bHideDebugger = false;
	
	bool bSelectionMode = false;
	FTBDebugObjectFilter SelectionFilter = FTBDebugObjectFilter::DefaultActorFilter;
	FTBDebugSelectionEvent SelectionCallback;
};
