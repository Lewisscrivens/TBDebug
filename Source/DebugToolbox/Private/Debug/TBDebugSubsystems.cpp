// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/TBDebugSubsystems.h"

#if WITH_EDITOR
#include <UnrealEd.h>
#endif

#include <imgui.h>
#include <ImGuiContext.h>

#include "Debug/TBDebugServerLiaison.h"
#include "Debug/TBDebugSettings.h"
#include "Debug/TBDebugThemeManager.h"
#include "Debug/Library/TBDebugImGuiLibrary.h"
#include "Debug/Menu/TBDebugMenuBar.h"
#include "Debug/Windows/TBDebugWindow_Base.h"

DEFINE_LOG_CATEGORY_STATIC(LogDebugSubsystem, Log, All);

#pragma region Commands

static FAutoConsoleCommandWithWorld ToggleDebugCommand(TEXT("Toolbox.Debug"),TEXT("Open/Close the toolbox ImGui Debugger."),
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

#pragma endregion

const UTBDebugSubsystem* UTBDebugSubsystem::Get()
{
	return GetMutable();
}

UTBDebugSubsystem* UTBDebugSubsystem::GetMutable()
{
	const UGameInstance* const GameInstance = UTBDebugImGuiLibrary::GetGameInstance();
	if (!IsValid(GameInstance))
	{
		UE_LOG(LogDebugSubsystem, Warning, TEXT("Cannot find a valid game instance! Returning null UTBDebugSubsystem!"));
		return nullptr;
	}
	
	return GameInstance->GetSubsystem<UTBDebugSubsystem>();
}

bool UTBDebugSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UTBDebugSettings* const ToolboxSettings = UTBDebugSettings::Get();
	if (IsValid(ToolboxSettings) && !ToolboxSettings->DebugEnabled())
	{
		return false;
	}
	
	const UWorld* const CurrentWorld = Outer->GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return false;
	}
	
	return CurrentWorld->WorldType == EWorldType::PIE || CurrentWorld->WorldType == EWorldType::Game;
}

void UTBDebugSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	OnWorldBeginPlayHandle = FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &UTBDebugSubsystem::WorldInitialised);
	
	UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return;
	}
	
	// Dedicated servers are headless so no need to initialise ImGui debug tools.
	if (CurrentWorld->GetNetMode() != NM_DedicatedServer)
	{
		UGameInstance* const GameInstance = GetGameInstance();
		if (IsValid(GameInstance) && IsValid(GameInstance->GetGameViewportClient()))
		{
			OnViewportCreated();
		}
		else
		{
			UGameViewportClient::OnViewportCreated().AddUObject(this, &UTBDebugSubsystem::OnViewportCreated);
		}
	}
}

void UTBDebugSubsystem::Deinitialize()
{
	if (OnWorldBeginPlayHandle.IsValid())
	{
		FWorldDelegates::OnWorldInitializedActors.Remove(OnWorldBeginPlayHandle);
	}
	
	if (!DebugWindows.IsEmpty())
	{
		for (UTBDebugWindow_Base* const DebugWindow : DebugWindows)
		{
			if (IsValid(DebugWindow))
			{
				DebugWindow->Deinitialise();
			}
		}
	}
}

void UTBDebugSubsystem::OnViewportCreated()
{
	// Initializes ImGui viewport context.
	const ImGui::FScopedContext ScopedContext;
	if (!ensureMsgf(ScopedContext.IsValid(), TEXT("ImGui main viewport context could not be created! DebugToolbox will not function!")))
	{
		return;
	}
	
	MenuBar = NewObject<UTBDebugMenuBar>();
	if (!ensureMsgf(IsValid(MenuBar), TEXT("Failed to create menu bar!")))
	{
		return;
	}
	
	MenuBar->Initialize();

	ThemeManager = NewObject<UTBDebugThemeManager>();
	if (IsValid(ThemeManager))
	{
		ThemeManager->InitialiseThemes();
	}
	else
	{
		ensureMsgf(IsValid(ThemeManager), TEXT("Failed to create themes!"));
	}

	const UTBDebugSettings* const DebugSettings = UTBDebugSettings::Get();
	if (IsValid(DebugSettings))
	{
		bDrawDebugWindowsAlways = DebugSettings->ShouldDrawDebugWindowsAlways();
	}
	
	bInitialised = true;
}

void UTBDebugSubsystem::WorldInitialised(const FActorsInitializedParams& ActorsInitializedParams)
{
	UWorld* const World = ActorsInitializedParams.World;
	if (!IsValid(World))
	{
		return;
	}
	
	if (World->GetNetMode() == NM_DedicatedServer || World->GetNetMode() == NM_ListenServer)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		DebugServerLiaison = Cast<ATBDebugServerLiaison>(World->SpawnActor(ATBDebugServerLiaison::StaticClass(),
			nullptr, nullptr, SpawnParams));
	}
}

void UTBDebugSubsystem::Tick(float DeltaTime)
{
	if (!bInitialised)
	{
		return;
	}
	
	if (!ensureMsgf(IsValid(MenuBar), TEXT("Menu bar doesn't exist? Cannot tick debug system!")))
	{
		return;
	}

	const ImGui::FScopedContext ScopedContext;
	if (!ScopedContext)
	{
		return;
	}
	
	if (bDebugEnabled)
	{
		if (!bHideDebugger)
		{
			MenuBar->Draw();
		}

		MenuBar->Tick();
	}
	else if (!bDrawDebugWindowsAlways)
	{
		return;
	}

	for (const FTBDebugWindowRequest& WindowRequest : DebugWindowsPendingAdd)
	{
		if (!IsValid(WindowRequest.Window))
		{
			continue;
		}
		
		UTBDebugWindow_Base* const Window = CreateWindow(WindowRequest.Window);
		if (WindowRequest.Callback.IsBound())
		{
			WindowRequest.Callback.Execute(Window);
		}
	}
	DebugWindowsPendingAdd.Empty();

	OnPreDebugDraw.Broadcast();
	
	if (!DebugWindows.IsEmpty())
	{
		for (UTBDebugWindow_Base* const DebugWindow : DebugWindows)
		{
			if (!IsValid(DebugWindow))
			{
				continue;
			}
			
			DebugWindow->TickWindow();
			if (!bHideDebugger)
			{
				DebugWindow->Draw();
			}
		}
	}

	OnPostDebugDraw.Broadcast();

	if (!DebugWindowsPendingRemoval.IsEmpty())
	{
		for (UTBDebugWindow_Base* const DebugWindow : DebugWindowsPendingRemoval)
		{
			if (!IsValid(DebugWindow))
			{
				continue;
			}

			DebugWindows.Remove(DebugWindow);
		}

		DebugWindowsPendingRemoval.Empty();
	}
}

bool UTBDebugSubsystem::IsTickable() const
{
	if (HasAnyFlags(RF_BeginDestroyed) || !IsValidChecked(this))
	{
		return false;
	}

	const UTBDebugSettings* const ToolboxSettings = UTBDebugSettings::Get();
	if (IsValid(ToolboxSettings) && !ToolboxSettings->DebugEnabled())
	{
		return false;
	}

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

bool UTBDebugSubsystem::IsInitialised() const
{
	return bInitialised;
}

void UTBDebugSubsystem::SetDebugEnabled(bool bEnabled)
{
	if (!ensureAlwaysMsgf(bInitialised, TEXT("DebugToolbox failed to initialise! Cannot enable debug mode!")))
	{
		return;
	}
	
	if (bDebugEnabled == bEnabled)
	{
		return;
	}
	
	bDebugEnabled = bEnabled;
	OnDebugStateChanged.Broadcast(bEnabled);

	// Call all debug window debug enabled/disabled function.
	if (!DebugWindows.IsEmpty())
	{
		for (UTBDebugWindow_Base* const DebugWindow : DebugWindows)
		{
			if (!IsValid(DebugWindow))
			{
				continue;
			}
			
			DebugWindow->OnDebugStateChanged(bEnabled);
		}
	}

	// Set the input context for ImGui.
	const ImGui::FScopedContext ScopedContext;
	if (ScopedContext)
	{
		ScopedContext->SetInputEnabled(bEnabled);
	}

	// Set the input context for the local players mouse visibility etc.
	UTBDebugLocalPlayerSubsystem* const DebugLocalPlayerSubsystem = UTBDebugLocalPlayerSubsystem::GetMutable();
	if (IsValid(DebugLocalPlayerSubsystem))
	{
		DebugLocalPlayerSubsystem->SetDebugInputEnabled(bEnabled);
	}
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

ATBDebugServerLiaison* UTBDebugSubsystem::GetDebugServerLiaison()
{
	return DebugServerLiaison;
}

UTBDebugThemeManager* UTBDebugSubsystem::GetThemeManager()
{
	return ThemeManager;
}

UTBDebugWindow_Base* UTBDebugSubsystem::CreateWindow(const TSubclassOf<UTBDebugWindow_Base>& DebugWindowClass)
{
	if (!IsValid(DebugWindowClass))
	{
		UE_LOG(LogDebugSubsystem, Warning, TEXT("Trying to create debug window from invalid subclass! Will not create window!"));
		return nullptr;
	}

	if (!(DebugWindowClass->GetClassFlags() | CLASS_Abstract))
	{
		UE_LOG(LogDebugSubsystem, Warning, TEXT("Trying to create debug window from abstract subclass %s. Will not create window!"), *DebugWindowClass->GetName());
		return nullptr;
	}
	
	UTBDebugWindow_Base* const NewDebugWindow = NewObject<UTBDebugWindow_Base>(this, DebugWindowClass);
	if (!IsValid(NewDebugWindow))
	{
		UE_LOG(LogDebugSubsystem, Warning, TEXT("Failed to create debug window from class %s! Will not create window!"), *DebugWindowClass->GetName());
		return nullptr;
	}
	
	DebugWindows.Add(NewDebugWindow);
	NewDebugWindow->Initialise();
	return NewDebugWindow;
}

void UTBDebugSubsystem::RequestWindow(const TSubclassOf<UTBDebugWindow_Base>& DebugWindowClass, FTBDebugWindowCallback Callback)
{
	FTBDebugWindowRequest Request;
	Request.Window = DebugWindowClass;
	Request.Callback = Callback;
	DebugWindowsPendingAdd.Add(Request);
}

void UTBDebugSubsystem::RemoveWindow(UTBDebugWindow_Base* DebugWindow)
{
	if (!IsValid(DebugWindow))
	{
		return;
	}
	
	if (DebugWindows.Contains(DebugWindow) && !DebugWindowsPendingRemoval.Contains(DebugWindow))
	{
		DebugWindow->Deinitialise();
		DebugWindowsPendingRemoval.Add(DebugWindow);
	}
}

const UTBDebugLocalPlayerSubsystem* UTBDebugLocalPlayerSubsystem::Get()
{
	return GetMutable();
}

UTBDebugLocalPlayerSubsystem* UTBDebugLocalPlayerSubsystem::GetMutable()
{
	const ULocalPlayer* const LocalPlayer = UTBDebugImGuiLibrary::GetLocalPlayer();
	if (!IsValid(LocalPlayer))
	{
		UE_LOG(LogDebugSubsystem, Warning, TEXT("Cannot find a valid game instance! Returning null UTBDebugLocalPlayerSubsystem!"));
		return nullptr;
	}
	
	return LocalPlayer->GetSubsystem<UTBDebugLocalPlayerSubsystem>();
}

void UTBDebugLocalPlayerSubsystem::PlayerControllerChanged(APlayerController* NewPlayerController)
{
	const UTBDebugSubsystem* DebugSubsystem = UTBDebugSubsystem::Get();
	if (!ensureAlwaysMsgf(IsValid(DebugSubsystem), TEXT("Debug subsystem should be started by now! Something has gone wrong!")))
	{
		return;
	}

	if (DebugSubsystem->IsInitialised())
	{
		InitialiseLocalPlayer(NewPlayerController);
	}
}

void UTBDebugLocalPlayerSubsystem::InitialiseLocalPlayer(APlayerController* PlayerController)
{
	if (!IsValid(PlayerController) || !IsValid(PlayerController->PlayerInput))
	{
		UE_LOG(LogDebugSubsystem, Warning, TEXT("Failed to initialise local player debugging due to null player controller or input!"));
		return;
	}
	
	InitialiseDefaultCommands();
}

void UTBDebugLocalPlayerSubsystem::InitialiseDefaultCommands()
{
	const UTBDebugSettings* const DebugSettings = UTBDebugSettings::Get();
	if (!IsValid(DebugSettings))
	{
		return;
	}

	AddCommandBinding("Toolbox.Debug", DebugSettings->GetDebugKey());
}

void UTBDebugLocalPlayerSubsystem::AddCommandBinding(const FString& Command, const FKey& Key)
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
		if (BoundKey.Key == Key && BoundKey.Command == Command)
		{
			return;
		}
	}
	
	FKeyBind& NewKeyBind = PlayerInput->DebugExecBindings.AddDefaulted_GetRef();
	NewKeyBind.Key = Key;
	NewKeyBind.Command = Command;
	NewKeyBind.Control = false;
	NewKeyBind.bIgnoreCtrl = false;
}

void UTBDebugLocalPlayerSubsystem::RemoveCommandBinding(const FString& Command, const FKey& Key)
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
		if (BoundKey.Key == Key && BoundKey.Command == Command)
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

void UTBDebugLocalPlayerSubsystem::SetDebugInputEnabled(bool bEnabled)
{
	ULocalPlayer* const LocalPlayer = GetLocalPlayer();
	if (!ensureMsgf(IsValid(LocalPlayer), TEXT("No local player!? Cannot enable debug input!")))
	{
		return;
	}
	
	APlayerController* const PlayerController = LocalPlayer->PlayerController;
	if (!ensureMsgf(IsValid(PlayerController), TEXT("No local player controller!? Cannot enable input!")))
	{
		return;
	}

	if (!ensureMsgf(GEngine && GEngine->GameViewport, TEXT("No game viewport!? Cannot enable input!")))
	{
		return;
	}

	bDebugInputEnabled = bEnabled;
	if (bDebugInputEnabled)
	{
		bWasCursorVisible = PlayerController->ShouldShowMouseCursor();
		PlayerController->SetShowMouseCursor(true);
		LocalPlayer->GetSlateOperations().ReleaseMouseLock().ReleaseMouseCapture();
	}
	else
	{
		PlayerController->SetShowMouseCursor(bWasCursorVisible);
		LocalPlayer->GetSlateOperations().CaptureMouse(GEngine->GameViewport->GetGameViewportWidget().ToSharedRef());
		LocalPlayer->GetSlateOperations().LockMouseToWidget(GEngine->GameViewport->GetGameViewportWidget().ToSharedRef());
		bWasCursorVisible = false;
	}
}