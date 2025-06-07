// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/TBDebugSubsystems.h"

#include <GameFramework/PlayerInput.h>

#include <ImGuiContext.h>

#include "Debug/TBDebugSettings.h"
#include "Debug/TBDebugUserSettings.h"
#include "Debug/Managers/TBDebugMenuBarManager.h"
#include "Debug/Managers/TBDebugThemeManager.h"
#include "Debug/Managers/TBDebugLayoutManager.h"
#include "Debug/Managers/TBDebugWindowManager.h"
#include "Debug/Net/TBDebugServerLiaison.h"
#include "Debug/Net/TBDebugServerManager.h"
#include "Debug/Types/TBDebugInputTypes.h"
#include "Debug/Library/TBDebugLibrary.h"

DEFINE_LOG_CATEGORY_STATIC(LogDebugSubsystem, Log, All);

const UTBDebugSubsystem* UTBDebugSubsystem::Get()
{
	return GetMutable();
}

const UTBDebugSubsystem* UTBDebugSubsystem::GetChecked()
{
	const UTBDebugSubsystem* const DebugSubsystem = Get();
	check(IsValid(DebugSubsystem));
	return DebugSubsystem;
}

UTBDebugSubsystem* UTBDebugSubsystem::GetMutable()
{
	const UGameInstance* const GameInstance = FTBDebugLibrary::GetGameInstance();
	if (!IsValid(GameInstance))
	{
		UE_LOG(LogDebugSubsystem, Warning, TEXT("Cannot find a valid game instance! Returning null UTBDebugSubsystem!"));
		return nullptr;
	}
	
	return GetValid(GameInstance->GetSubsystem<UTBDebugSubsystem>());
}

UTBDebugSubsystem* UTBDebugSubsystem::GetMutableChecked()
{
	UTBDebugSubsystem* const MutableDebugSubsystem = GetMutable();
	check(IsValid(MutableDebugSubsystem));
	return MutableDebugSubsystem;
}

bool UTBDebugSubsystem::ShouldCreateSubsystem(UObject* InOuter) const
{
	const UTBDebugSettings* const ToolboxSettings = UTBDebugSettings::Get();
	check(IsValid(ToolboxSettings));
	
	const UWorld* const CurrentWorld = InOuter->GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return false;
	}
	
	return CurrentWorld->WorldType == EWorldType::PIE || CurrentWorld->WorldType == EWorldType::Game;
}

void UTBDebugSubsystem::Initialize(FSubsystemCollectionBase& InCollection)
{
	OnWorldInitializeActorsHandle = FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &UTBDebugSubsystem::WorldInitializeDebugActors);

	UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return;
	}
	
	// Dedicated servers are headless so no need to initialize ImGui debug tools.
	if (CurrentWorld->GetNetMode() != NM_DedicatedServer)
	{
		UGameInstance* const GameInstance = GetGameInstance();
		if (IsValid(GameInstance) && IsValid(GameInstance->GetGameViewportClient()))
		{
			InitializeImGuiViewport();
		}
		else
		{
			UGameViewportClient::OnViewportCreated().AddUObject(this, &UTBDebugSubsystem::InitializeImGuiViewport);
		}
	}
}

void UTBDebugSubsystem::Deinitialize()
{
	if (OnWorldInitializeActorsHandle.IsValid())
	{
		FWorldDelegates::OnWorldInitializedActors.Remove(OnWorldInitializeActorsHandle);
	}

	if (IsValid(WindowManager))
	{
		WindowManager->Deinitialize();
	}
}

void UTBDebugSubsystem::InitializeImGuiViewport()
{
	// Initialize ImGui viewport context.
	
	const ImGui::FScopedContext ScopedContext;
	if (!ensureAlwaysMsgf(ScopedContext.IsValid(), TEXT("ImGui main viewport context could not be created! DebugToolbox will not function!")))
	{
		return;
	}

	// Initialize debug management objects.
	
	MenuBarManager = NewObject<UTBDebugMenuBarManager>(this);
	checkf(IsValid(MenuBarManager), TEXT("Failed to create menu bar!"));
	
	UserSettings = NewObject<UTBDebugUserSettings>(this);
	checkf(IsValid(UserSettings), TEXT("Failed to create debug user settings!"));
	
	ThemeManager = NewObject<UTBDebugThemeManager>(this);
	checkf(IsValid(ThemeManager), TEXT("Failed to create theme manager!"));
	
	WindowManager = NewObject<UTBDebugWindowManager>(this);
	checkf(IsValid(WindowManager), TEXT("Failed to create window manager!"));
	
	LayoutManager = NewObject<UTBDebugLayoutManager>(this);
	checkf(IsValid(LayoutManager), TEXT("Failed to create layout manager!"));

	MenuBarManager->Initialize();
	UserSettings->Initialize();
	ThemeManager->Initialize();
	WindowManager->Initialize();
	LayoutManager->Initialize();

	MenuBarManager->PostInitialize();
	UserSettings->PostInitialize();
	ThemeManager->PostInitialize();
	WindowManager->PostInitialize();
	LayoutManager->PostInitialize();
	
	bInitialized = true;
}

void UTBDebugSubsystem::WorldInitializeDebugActors(const FActorsInitializedParams& InParams)
{
	UWorld* const World = InParams.World;
	checkf(IsValid(World), TEXT("Null world was initialized?!"));
	
	if (World->GetNetMode() == NM_DedicatedServer || World->GetNetMode() == NM_ListenServer)
	{
		const UTBDebugSettings* const ToolboxSettings = UTBDebugSettings::Get();
		check(IsValid(ToolboxSettings));
		
		// Create a debug server manager that will exist on all clients and be owned by the server to communicate debug
		// information from the Server -> Clients.

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ServerManager = World->SpawnActor<ATBDebugServerManager>(ToolboxSettings->GetServerManagerClass(), SpawnParams);
		check(IsValid(ServerManager));
		
		// Create a debug server liaison for each player that joins so they have access to Client->Server communication. 
		
		World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([this] (AActor* SpawnedActor)
		{
			if (IsValid(SpawnedActor) && SpawnedActor->IsA(APlayerController::StaticClass()))
			{
				HandlePlayerSpawned_Server(Cast<APlayerController>(SpawnedActor));
			}
		}));

		World->AddOnActorDestroyedHandler(FOnActorDestroyed::FDelegate::CreateLambda([this] (AActor* DestroyedActor)
		{
			if (DestroyedActor && DestroyedActor->IsA(APlayerController::StaticClass()))
			{
				HandlePlayerRemoved_Server(Cast<APlayerController>(DestroyedActor));
			}
		}));
	}
}

void UTBDebugSubsystem::HandlePlayerSpawned_Server(APlayerController* InController)
{
	const UTBDebugSettings* const ToolboxSettings = UTBDebugSettings::Get();
	check(IsValid(ToolboxSettings));
	
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = InController;
	
	ATBDebugServerLiaison* const DebugLiaison = GetWorld()->SpawnActor<ATBDebugServerLiaison>(ToolboxSettings->GetServerLiaisonClass(), SpawnParams);
	check(IsValid(DebugLiaison));

	DebugServerLiaisons.Add(InController, DebugLiaison);
}

void UTBDebugSubsystem::HandlePlayerRemoved_Server(APlayerController* InController)
{
	if (DebugServerLiaisons.Contains(InController))
	{
		if (ATBDebugServerLiaison* const DebugLiaison = GetValid(DebugServerLiaisons.FindRef(InController)))
		{
			DebugLiaison->Destroy();
		}
		
		DebugServerLiaisons.Remove(InController);
	}
}

void UTBDebugSubsystem::Tick(float DeltaTime)
{
	if (!bInitialized)
	{
		return;
	}
	
	if (!ensureAlwaysMsgf(IsValid(MenuBarManager), TEXT("Menu bar doesn't exist?! Cannot tick debug subsystem!")))
	{
		return;
	}

	if (!ensureAlwaysMsgf(IsValid(UserSettings), TEXT("User settings doesn't exist?! Cannot tick debug subsystem!")))
	{
		return;
	}

	if (!ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Window manager doesn't exist?! Cannot tick debug subsystem!")))
	{
		return;
	}
	
	if (!ensureAlwaysMsgf(IsValid(LayoutManager), TEXT("Layout manager doesn't exist?! Cannot tick debug subsystem!")))
	{
		return;
	}

	const ImGui::FScopedContext ScopedContext;
	if (!ScopedContext)
	{
		return;
	}
	
	LayoutManager->UpdateLayout();
	
	if (UserSettings->bViewportDockspace)
    {
    	ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_PassthruCentralNode
    		| ImGuiDockNodeFlags_NoDockingOverCentralNode);
    }
	
	if (bDebugEnabled)
	{
		if (!bHideDebugger)
		{
			MenuBarManager->Draw();
		}

		MenuBarManager->Tick();
	}
	else if (!UserSettings->bAlwaysDrawOpenWindows)
	{
		return;
	}

	WindowManager->DrawWindows(bHideDebugger);
}

bool UTBDebugSubsystem::IsTickable() const
{
	if (HasAnyFlags(RF_BeginDestroyed) || !IsValidChecked(this))
	{
		return false;
	}

	const UTBDebugSettings* const ToolboxSettings = UTBDebugSettings::Get();
	check(IsValid(ToolboxSettings));

	const UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld) || CurrentWorld->GetNetMode() == NM_DedicatedServer)
	{
		return false;
	}

	return CurrentWorld->WorldType == EWorldType::PIE || CurrentWorld->WorldType == EWorldType::Game;
}

ETickableTickType UTBDebugSubsystem::GetTickableTickType() const
{
	return (HasAnyFlags(RF_ClassDefaultObject) ? ETickableTickType::Never : ETickableTickType::Conditional);
}

TStatId UTBDebugSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UTBDebugSubsystem, STATGROUP_Tickables);
}

UWorld* UTBDebugSubsystem::GetTickableGameObjectWorld() const
{
	return GetWorld();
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
	
	bDebugEnabled = bEnabled;
	OnDebugStateChangedEvent.Broadcast(bEnabled);
	
	// Set the input context for ImGui.
	const ImGui::FScopedContext ScopedContext;
	if (ScopedContext)
	{
		ScopedContext->SetInputEnabled(bEnabled);
	}

	// Set the input context for the local players mouse visibility etc.
	UTBDebugLocalPlayerSubsystem* const DebugLocalPlayerSubsystem = UTBDebugLocalPlayerSubsystem::GetMutableChecked();
	DebugLocalPlayerSubsystem->SetDebugInputEnabled(bEnabled);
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

UTBDebugWindowManager* UTBDebugSubsystem::GetWindowManager() const
{
	return WindowManager;
}

UTBDebugLayoutManager* UTBDebugSubsystem::GetLayoutManager() const
{
	return LayoutManager;
}

ATBDebugServerManager* UTBDebugSubsystem::GetServerManager() const
{
	return ServerManager;
}

ATBDebugServerLiaison* UTBDebugSubsystem::GetServerLiaison(const APlayerController* InPlayerController) const
{
	if (DebugServerLiaisons.Contains(InPlayerController))
	{
		return DebugServerLiaisons.FindRef(InPlayerController);
	}
	
	return nullptr;
}

const UTBDebugLocalPlayerSubsystem* UTBDebugLocalPlayerSubsystem::Get()
{
	return GetMutable();
}

const UTBDebugLocalPlayerSubsystem* UTBDebugLocalPlayerSubsystem::GetChecked()
{
	const UTBDebugLocalPlayerSubsystem* const DebugLocalPlayerSubsystem = Get();
	check(IsValid(DebugLocalPlayerSubsystem));
	return DebugLocalPlayerSubsystem;
}

UTBDebugLocalPlayerSubsystem* UTBDebugLocalPlayerSubsystem::GetMutable()
{
	const ULocalPlayer* const LocalPlayer = FTBDebugLibrary::GetLocalPlayer();
	if (!IsValid(LocalPlayer))
	{
		UE_LOG(LogDebugSubsystem, Warning, TEXT("Cannot find a valid game instance! Returning null UTBDebugLocalPlayerSubsystem!"));
		return nullptr;
	}
	
	return LocalPlayer->GetSubsystem<UTBDebugLocalPlayerSubsystem>();
}

UTBDebugLocalPlayerSubsystem* UTBDebugLocalPlayerSubsystem::GetMutableChecked()
{
	UTBDebugLocalPlayerSubsystem* const MutableDebugLocalPlayerSubsystem = GetMutable();
	check(IsValid(MutableDebugLocalPlayerSubsystem));
	return MutableDebugLocalPlayerSubsystem;
}

void UTBDebugLocalPlayerSubsystem::PlayerControllerChanged(APlayerController* NewPlayerController)
{
	const UTBDebugSubsystem* DebugSubsystem = UTBDebugSubsystem::GetChecked();
	if (DebugSubsystem->IsInitialized())
	{
		InitializeDefaultCommandBindings();
	}
}

void UTBDebugLocalPlayerSubsystem::InitializeDefaultCommandBindings()
{
	const UTBDebugSettings* const DebugSettings = UTBDebugSettings::Get();
	if (!IsValid(DebugSettings))
	{
		return;
	}

	AddCommandBinding("Toolbox.Debug", DebugSettings->GetDebugKey());
}

void UTBDebugLocalPlayerSubsystem::AddCommandBinding(const FString& InCommand, const FKey& InKey)
{
	UPlayerInput* const PlayerInput = GetPlayerInput();
	if (!IsValid(PlayerInput))
	{
		UE_LOG(LogDebugSubsystem, Warning, TEXT("Trying to bind command to input with null player input!"));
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
		UE_LOG(LogDebugSubsystem, Warning, TEXT("Trying to bind command to input with null player input!"));
		return;
	}
	
	int32 FoundIndex = -1;
	for (int32 i = 0; i < PlayerInput->DebugExecBindings.Num(); i++)
	{
		FKeyBind& BoundKey = PlayerInput->DebugExecBindings[i];
		if (BoundKey.Key == InKey && BoundKey.Command == InCommand)
		{
			FoundIndex = i;
			break;
		}
	}

	if (PlayerInput->DebugExecBindings.IsValidIndex(FoundIndex))
	{
		PlayerInput->DebugExecBindings.RemoveAt(FoundIndex);
	}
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
	if (!ensureMsgf(IsValid(PlayerController), TEXT("No local player controller!? Cannot modify debug input!")))
	{
		return;
	}

	bDebugInputEnabled = bEnable;
	if (bDebugInputEnabled)
	{
		bWasCursorVisible = PlayerController->ShouldShowMouseCursor();
		PlayerController->SetShowMouseCursor(true);
		PlayerController->SetInputMode(FInputModeImGui());
	}
	else
	{
		PlayerController->SetShowMouseCursor(bWasCursorVisible);
		PlayerController->SetInputMode(FInputModeGameOnly());
		bWasCursorVisible = false;
	}
}