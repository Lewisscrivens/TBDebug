// Copyright Lewis Scrivens. All Rights Reserved.

#include "Subsystems/TBDebugSubsystem.h"

#include <Engine/World.h>
#include <Engine/GameInstance.h>
#include <GameFramework/PlayerController.h>

#include <TBImGuiContext.h>
#include <TBImGuiSubsystem.h>

#include "TBDebugUserSettings.h"
#include "TBImGuiSettings.h"
#include "TBImGuiUtils.h"
#include "Library/TBDebugDrawLibrary.h"
#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugViewportLibrary.h"
#include "Subsystems/TBDebugLocalPlayerSubsystem.h"
#include "Managers/TBDebugMenuBarManager.h"
#include "Managers/TBDebugNetManager.h"
#include "Managers/TBDebugThemeManager.h"
#include "Managers/TBDebugPerformanceManager.h"
#include "Managers/TBDebugWatchManager.h"
#include "Managers/TBDebugGraphManager.h"
#include "Managers/TBDebugInputManager.h"
#include "Managers/TBDebugAudioManager.h"
#include "Managers/TBDebugLoadManager.h"
#include "Managers/TBDebugLayoutManager.h"
#include "Managers/TBDebugWindowManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogDebugSubsystem, Log, All);

const UTBDebugSubsystem* UTBDebugSubsystem::Get()
{
	return GetMutable();
}

const UTBDebugSubsystem& UTBDebugSubsystem::GetChecked()
{
	const UTBDebugSubsystem* const DebugSubsystem = Get();
	check(IsValid(DebugSubsystem));
	return *DebugSubsystem;
}

UTBDebugSubsystem* UTBDebugSubsystem::GetMutable()
{
	const UGameInstance* const GameInstance = FTBImGuiUtils::GetGameInstance();
	if (!IsValid(GameInstance))
	{
		UE_LOG(LogDebugSubsystem, Warning, TEXT("Cannot find a valid game instance! Returning null UTBDebugSubsystem!"));
		return nullptr;
	}
	
	return GetValid(GameInstance->GetSubsystem<UTBDebugSubsystem>());
}

UTBDebugSubsystem& UTBDebugSubsystem::GetMutableChecked()
{
	UTBDebugSubsystem* const MutableDebugSubsystem = GetMutable();
	check(IsValid(MutableDebugSubsystem));
	return *MutableDebugSubsystem;
}

UTBDebugSubsystem* UTBDebugSubsystem::GetFromWorld(const UWorld* InWorld)
{
	if (!IsValid(InWorld))
	{
		return nullptr;
	}

	const UGameInstance* const GameInstance = InWorld->GetGameInstance();
	if (!IsValid(GameInstance))
	{
		return nullptr;
	}

	return GameInstance->GetSubsystem<UTBDebugSubsystem>();
}

bool UTBDebugSubsystem::ShouldCreateSubsystem(UObject* InOuter) const
{
	const UWorld* const CurrentWorld = InOuter->GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return false;
	}
	
	const UTBImGuiSettings* const ImGuiSettings = UTBImGuiSettings::Get();
	if (!IsValid(ImGuiSettings) || !ImGuiSettings->ShouldCreateContext(CurrentWorld->GetNetMode()))
	{
		UE_LOG(LogDebugSubsystem, Log, TEXT("ImGui viewport context is disabled via settings, Skipping debug toolbox subsystem..."));
		return false;
	}
	
	return CurrentWorld->WorldType == EWorldType::PIE || CurrentWorld->WorldType == EWorldType::Game;
}

void UTBDebugSubsystem::Initialize(FSubsystemCollectionBase& InCollection)
{
	ImGuiSubsystemWeak = InCollection.InitializeDependency<UTBImGuiSubsystem>();
	if (!ImGuiSubsystemWeak.IsValid() || !ImGuiSubsystemWeak->HasContext())
	{
		UE_LOG(LogDebugSubsystem, Warning, TEXT("UTBImGuiSubsystem could not be initialized! Cannot initialize UTBDebugSubsystem!"));
		return;
	}
	
	UGameInstance* const GameInstance = GetGameInstance();
	if (!IsValid(GameInstance))
	{
		UE_LOG(LogDebugSubsystem, Warning, TEXT("Cannot find a valid game instance! Cannot initialize UTBDebugSubsystem!"));
		return;
	}
	
	UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return;
	}
	
	FTBImGuiContextScope ContextScope(GameInstance);
	if (!ensureMsgf(ContextScope.IsValid(), TEXT("Failed to create ImGui context! Cannot initialize UTBDebugSubsystem!")))
	{
		return;
	}
	
	// Register draw function callback to draw all debug content.
	ContextScope->OnPreRender().AddUObject(this, &UTBDebugSubsystem::OnImGuiFrame);
	
	// Initialize the teardown callback for when ImGui is shut down.
	ImGuiSubsystemWeak->OnImGuiShutdown().AddUObject(this, &UTBDebugSubsystem::OnImGuiShutdown);
	
	// Initialize debug management objects.
	{
		MenuBarManager = NewObject<UTBDebugMenuBarManager>(this);
		checkf(IsValid(MenuBarManager), TEXT("Failed to create menu bar!"));
	
		UserSettings = NewObject<UTBDebugUserSettings>(this);
		checkf(IsValid(UserSettings), TEXT("Failed to create debug user settings!"));
	
		ThemeManager = NewObject<UTBDebugThemeManager>(this);
		checkf(IsValid(ThemeManager), TEXT("Failed to create theme manager!"));

		PerformanceManager = NewObject<UTBDebugPerformanceManager>(this);
		checkf(IsValid(PerformanceManager), TEXT("Failed to create performance manager!"));

		WatchManager = NewObject<UTBDebugWatchManager>(this);
		checkf(IsValid(WatchManager), TEXT("Failed to create watch manager!"));

		GraphManager = NewObject<UTBDebugGraphManager>(this);
		checkf(IsValid(GraphManager), TEXT("Failed to create graph manager!"));

		NetManager = NewObject<UTBDebugNetManager>(this);
		checkf(IsValid(NetManager), TEXT("Failed to create net manager!"));

		AudioManager = NewObject<UTBDebugAudioManager>(this);
		checkf(IsValid(AudioManager), TEXT("Failed to create audio manager!"));

		LoadManager = NewObject<UTBDebugLoadManager>(this);
		checkf(IsValid(LoadManager), TEXT("Failed to create load manager!"));

		InputManager = NewObject<UTBDebugInputManager>(this);
		checkf(IsValid(InputManager), TEXT("Failed to create input manager!"));
	
		WindowManager = NewObject<UTBDebugWindowManager>(this);
		checkf(IsValid(WindowManager), TEXT("Failed to create window manager!"));
	
		LayoutManager = NewObject<UTBDebugLayoutManager>(this);
		checkf(IsValid(LayoutManager), TEXT("Failed to create layout manager!"));
		
		MenuBarManager->Initialize();
		UserSettings->Initialize();
		ThemeManager->Initialize();
		PerformanceManager->Initialize();
		WatchManager->Initialize();
		GraphManager->Initialize();
		NetManager->Initialize();
		AudioManager->Initialize();
		LoadManager->Initialize();
		InputManager->Initialize();
		WindowManager->Initialize();
		LayoutManager->Initialize();
	}
	
	bInitialized = true;
	OnInitializedEvent.Broadcast();
}

void UTBDebugSubsystem::Deinitialize()
{
	OnImGuiShutdown();
}

void UTBDebugSubsystem::AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector)
{
	Super::AddReferencedObjects(InThis, Collector);
	
	UTBDebugSubsystem* const DebugSubsystem = CastChecked<UTBDebugSubsystem>(InThis);
	DebugSubsystem->DataRegistry.AddReferencedObjects(Collector);
}

void UTBDebugSubsystem::OnImGuiFrame()
{
	if (!bInitialized)
	{
		return;
	}
	
	OnTickEvent.Broadcast(FApp::GetDeltaTime());
	
	if (UserSettings->bViewportDockspace)
	{
		ImGui::DockSpaceOverViewport(0, nullptr, 
			ImGuiDockNodeFlags_PassthruCentralNode | ImGuiDockNodeFlags_NoDockingOverCentralNode);
	}
	
	// Early out if debug is disabled and we don't draw windows.
	// Call draw events in case there is any custom drawing implemented.
	if (!bDebugEnabled && !UserSettings->bAlwaysDrawOpenWindows)
	{
		return;
	}
	
	OnPreDrawEvent.Broadcast(bDebugEnabled);
	{
		if (bDebugEnabled && !bHideDebugger)
		{
			MenuBarManager->Draw();
		}
		
		WindowManager->DrawWindows(bHideDebugger);
		
		if (bSelectionMode)
		{
			UpdateSelectionMode();
		}
	}
	OnPostDrawEvent.Broadcast(bDebugEnabled);
}

void UTBDebugSubsystem::OnImGuiShutdown()
{
	if (!bInitialized)
	{
		return;
	}

	OnShutdownEvent.Broadcast();

	if (IsValid(WindowManager))
	{
		WindowManager->Deinitialize();
	}
	
	if (IsValid(LayoutManager))
	{
		LayoutManager->Deinitialize();
	}
	
	if (IsValid(ThemeManager))
	{
		ThemeManager->Deinitialize();
	}
	
	// Shutdown is reached from both Deinitialize and the ImGui shutdown event, it must only run once.
	bInitialized = false;
}

void UTBDebugSubsystem::UpdateSelectionMode()
{
	const UWorld* const CurrentWorld = FTBImGuiUtils::GetWorld();
	if (!IsValid(CurrentWorld) || ImGui::IsMouseClicked(ImGuiMouseButton_Right))
	{
		ExitSelectionMode();
		return;
	}
	
	FTBDebugViewportLibrary::DrawScreenSpaceText("Selection Mode Active. [LMB] Select [RMB] Cancel", EImGuiPositionOffset::TopMiddle);
	
	FHitResult Hit;
	FCollisionQueryParams Params = FCollisionQueryParams(SCENE_QUERY_STAT(TBDebugSelection));
	if (AActor* const LocalPawn = GetValid(FTBDebugLibrary::GetLocalPawn()))
	{
		Params.AddIgnoredActor(LocalPawn);
	}

	AActor* FoundActor = nullptr;
	FVector MouseWorldLocation;
	FVector MouseWorldDirection;
	if (FTBDebugViewportLibrary::GetImGuiMouseWorldPositionAndDirection(MouseWorldLocation, MouseWorldDirection))
	{
		const FVector EndLocation = MouseWorldLocation + MouseWorldDirection * 100000.0f;
		if (CurrentWorld->LineTraceSingleByChannel(Hit, MouseWorldLocation, EndLocation, ECC_Visibility, Params))
		{
			AActor* const HitActor = Hit.GetActor();
			if (IsValid(HitActor) && SelectionFilter.IsValid() && HitActor->IsA(SelectionFilter.ClassType))
			{
				FoundActor = HitActor;
			}
		}
	}
	
	if (IsValid(FoundActor))
	{
		FTBDebugDrawLibrary::DrawActor(FoundActor->GetWorld(), FoundActor, { .Thickness = 3.0f });

		if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
		{
			const FTBDebugSelectionEvent Callback = MoveTemp(SelectionCallback);
			SelectionCallback.Unbind();
			ExitSelectionMode();
			Callback.ExecuteIfBound(FoundActor);
		}
	}
}

bool UTBDebugSubsystem::IsInitialized() const
{
	return bInitialized;
}

void UTBDebugSubsystem::SetDebugEnabled(bool bEnabled)
{
	if (!ensureAlwaysMsgf(bInitialized, TEXT("DebugToolbox failed to initialize! Cannot enable debug mode!")))
	{
		return;
	}
	
	if (bDebugEnabled == bEnabled)
	{
		return;
	}
	
	// Disable selection mode when switching debug states.
	if (bSelectionMode)
	{
		ExitSelectionMode();
	}
	
	bDebugEnabled = bEnabled;
	OnDebugStateChangedEvent.Broadcast(bEnabled);
	
	// Set the input context for ImGui.
	const FTBImGuiContextScope ContextScope;
	if (ContextScope.IsValid())
	{
		ContextScope->SetInputMode(bEnabled ? ETBImGuiInputMode::All : ETBImGuiInputMode::ViewportsOnly);
	}
	
	// Set the input context for the local players mouse visibility etc.
	UTBDebugLocalPlayerSubsystem* const DebugLocalPlayerSubsystem = UTBDebugLocalPlayerSubsystem::GetMutable();
	if (ensureMsgf(IsValid(DebugLocalPlayerSubsystem), TEXT("No existing debug local player subsystem! Cannot enable debug input!")))
	{
		DebugLocalPlayerSubsystem->SetDebugInputEnabled(bEnabled);
	}
}

bool UTBDebugSubsystem::TryEnterSelectionMode(const FTBDebugObjectFilter& InSelectionFilter, const FTBDebugSelectionEvent& InSelectionCallback)
{
	if (bSelectionMode || !bInitialized)
	{
		return false;
	}
	
	SetDebugEnabled(true);
	if (!bDebugEnabled)
	{
		return false;
	}
	
	bSelectionMode = true;
	SelectionCallback = InSelectionCallback;
	SelectionFilter = InSelectionFilter.IsValid() ? InSelectionFilter : FTBDebugObjectFilter::DefaultActorFilter;
	SetHideDebugger(true);
	
	const FTBImGuiContextScope ContextScope(GetGameInstance());
	if (ContextScope.IsValid())
	{
		// Flush input when entering to avoid stuck on input issues.
		ImGui::FlushInput();
		FTBImGuiUtils::FlushGameInput(GetGameInstance());
		
		// Disable input passthrough, we want to consume everything while in selection mode.
		FTBImGuiUtils::DisableGameViewportInputPassthrough();
	}
	
	return true;
}

void UTBDebugSubsystem::ExitSelectionMode()
{
	if (!bSelectionMode)
	{
		return;
	}
	
	bSelectionMode = false;
	SetHideDebugger(false);
	
	if (SelectionCallback.IsBound())
	{
		SelectionCallback.Execute(nullptr);
		SelectionCallback = FTBDebugSelectionEvent();
	}
	
	const FTBImGuiContextScope ContextScope;
	if (ContextScope.IsValid())
	{
		// Flush input when exiting, otherwise ImGui never sees the release of the click that ended selection.
		ImGui::FlushInput();

		FTBImGuiUtils::EnableGameViewportInputPassthrough();
	}
	
	// Re-apply local player input state to re-focus the game viewport.
	if (UTBDebugLocalPlayerSubsystem* const DebugLocalPlayerSubsystem = GetValid(UTBDebugLocalPlayerSubsystem::GetMutable()))
	{
		DebugLocalPlayerSubsystem->SetDebugInputEnabled(bDebugEnabled);
	}
}

bool UTBDebugSubsystem::IsDebugEnabled() const
{
	return bDebugEnabled;
}

void UTBDebugSubsystem::ToggleDebug()
{
	SetDebugEnabled(!bDebugEnabled);
}

void UTBDebugSubsystem::SetHideDebugger(bool bHide)
{
	bHideDebugger = bHide;
}

bool UTBDebugSubsystem::ShouldHideDebugger() const
{
	return bHideDebugger;
}

UTBDebugMenuBarManager* UTBDebugSubsystem::GetMenuBarManager() const
{
	return MenuBarManager;
}

UTBDebugUserSettings* UTBDebugSubsystem::GetUserSettings() const
{
	return UserSettings;
}

UTBDebugThemeManager* UTBDebugSubsystem::GetThemeManager() const
{
	return ThemeManager;
}

UTBDebugPerformanceManager* UTBDebugSubsystem::GetPerformanceManager() const
{
	return PerformanceManager;
}

UTBDebugWatchManager* UTBDebugSubsystem::GetWatchManager() const
{
	return WatchManager;
}

UTBDebugGraphManager* UTBDebugSubsystem::GetGraphManager() const
{
	return GraphManager;
}

UTBDebugNetManager* UTBDebugSubsystem::GetNetManager() const
{
	return NetManager;
}

UTBDebugAudioManager* UTBDebugSubsystem::GetAudioManager() const
{
	return AudioManager;
}

UTBDebugLoadManager* UTBDebugSubsystem::GetLoadManager() const
{
	return LoadManager;
}

UTBDebugInputManager* UTBDebugSubsystem::GetInputManager() const
{
	return InputManager;
}

UTBDebugWindowManager* UTBDebugSubsystem::GetWindowManager() const
{
	return WindowManager;
}

UTBDebugLayoutManager* UTBDebugSubsystem::GetLayoutManager() const
{
	return LayoutManager;
}

FTBDebugDataRegistry& UTBDebugSubsystem::GetDataRegistry()
{
	return DataRegistry;
}

FSimpleMulticastDelegate& UTBDebugSubsystem::OnInitialized()
{
	return OnInitializedEvent;
}

FSimpleMulticastDelegate& UTBDebugSubsystem::OnShutdown()
{
	return OnShutdownEvent;
}

FTBDebugTickEvent& UTBDebugSubsystem::OnTick()
{
	return OnTickEvent;
}

FTBDebugDrawEvent& UTBDebugSubsystem::OnPreDraw()
{
	return OnPreDrawEvent;
}

FTBDebugDrawEvent& UTBDebugSubsystem::OnPostDraw()
{
	return OnPostDrawEvent;
}

FTBDebugStateChangedEvent& UTBDebugSubsystem::OnDebugStateChanged()
{
	return OnDebugStateChangedEvent;
}
