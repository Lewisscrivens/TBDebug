// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/TBDebugSubsystems.h"

#if WITH_EDITOR
#include <UnrealEd.h>
#endif

#include <imgui.h>
#include <ImGuiContext.h>

#include "Debug/TBDebugMenuBar.h"
#include "Debug/TBDebugSettings.h"
#include "Debug/TBDebugThemeManager.h"
#include "Debug/TBDebugLayoutManager.h"
#include "Debug/TBDebugWindowManager.h"
#include "Debug/Library/TBDebugImGuiLibrary.h"
#include "Debug/TBDebugServerLiaison.h"
#include "Debug/Types/TBDebugInputTypes.h"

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
			InitialiseImGuiViewport();
		}
		else
		{
			UGameViewportClient::OnViewportCreated().AddUObject(this, &UTBDebugSubsystem::InitialiseImGuiViewport);
		}
	}
}

void UTBDebugSubsystem::Deinitialize()
{
	if (OnWorldBeginPlayHandle.IsValid())
	{
		FWorldDelegates::OnWorldInitializedActors.Remove(OnWorldBeginPlayHandle);
	}

	if (IsValid(WindowManager))
	{
		WindowManager->Deinitialize();
	}
}

void UTBDebugSubsystem::InitialiseImGuiViewport()
{
	LoadConfig();
	
	// Initializes ImGui viewport context.
	const ImGui::FScopedContext ScopedContext;
	if (!ensureAlwaysMsgf(ScopedContext.IsValid(), TEXT("ImGui main viewport context could not be created! DebugToolbox will not function!")))
	{
		return;
	}
	
	MenuBar = NewObject<UTBDebugMenuBar>(this);
	checkf(IsValid(MenuBar), TEXT("Failed to create menu bar!"));
	
	MenuBar->Initialize();
	FTBDebugMenuItem_Custom SettingsMenuItem = FTBDebugMenuItem_Custom("Settings", "File",
		FTBDebugMenuEvent::CreateUObject(this, &UTBDebugSubsystem::DrawDebugUserSettings));
	MenuBar->RegisterMenuItem(SettingsMenuItem);
	
	ThemeManager = NewObject<UTBDebugThemeManager>(this);
	checkf(IsValid(ThemeManager), TEXT("Failed to create theme manager!"));
	ThemeManager->Initialise();

	WindowManager = NewObject<UTBDebugWindowManager>(this);
	checkf(IsValid(WindowManager), TEXT("Failed to create window manager!"));
	WindowManager->Initialise();
	
	LayoutManager = NewObject<UTBDebugLayoutManager>(this);
	checkf(IsValid(LayoutManager), TEXT("Failed to create layout manager!"));
	LayoutManager->Initialise();
	
	bInitialised = true;
}

void UTBDebugSubsystem::WorldInitialised(const FActorsInitializedParams& ActorsInitializedParams)
{
	UWorld* const World = ActorsInitializedParams.World;
	checkf(IsValid(World), TEXT("Null world was initialised?!"));
	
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
	
	if (!ensureAlwaysMsgf(IsValid(MenuBar), TEXT("Menu bar doesn't exist?! Cannot tick debug subsystem!")))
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

	if (bFirstDraw)
	{
		ApplyConfig();
		bFirstDraw = false;
	}

	LayoutManager->UpdateLayout();
	
	if (DebugUserSettings.bViewportDockspace)
    {
    	ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_PassthruCentralNode
    		| ImGuiDockNodeFlags_NoDockingOverCentralNode);
    }
	
	if (bDebugEnabled)
	{
		if (!bHideDebugger)
		{
			MenuBar->Draw();
		}

		MenuBar->Tick();
	}
	else if (!DebugUserSettings.bAlwaysDrawOpenWindows)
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

UTBDebugWindowManager* UTBDebugSubsystem::GetWindowManager()
{
	return WindowManager;
}

UTBDebugLayoutManager* UTBDebugSubsystem::GetLayoutManager()
{
	return LayoutManager;
}

UTBDebugMenuBar* UTBDebugSubsystem::GetMenuBar()
{
	return MenuBar;
}

const FTBDebugUserSettings& UTBDebugSubsystem::GetDebugUserSettings() const
{
	return DebugUserSettings;
}

void UTBDebugSubsystem::ApplyConfig()
{
	const ImGui::FScopedContext ScopedContext;
	if (!ScopedContext)
	{
		return;
	}

	ScopedContext->SetInputMousePassthrough(DebugUserSettings.bMousePassthrough);
	ScopedContext->SetInputKeyboardPassthrough(DebugUserSettings.bKeyboardPassthrough);
}

void UTBDebugSubsystem::DrawDebugUserSettings()
{
	bool bModified = false;

	if (ImGui::BeginTable("##DebugUserSettingsTable", 2, ImGuiTableFlags_SizingFixedSame))
	{
		ImGui::TableSetupColumn("");
		ImGui::TableSetupColumn("");
			
		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		ImGui::Text("Enable Dockspace");
		if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
		{
			ImGui::SetTooltip("Should viewport dock-space be enabled?");
		}
		
		ImGui::TableNextColumn();
		if (ImGui::Checkbox("##ViewportDockspaceCheckbox", &DebugUserSettings.bViewportDockspace))
		{
			bModified = true;
		}

		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		ImGui::Text("Always Draw Windows");
		if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
		{
			ImGui::SetTooltip("Should always draw open windows,\neven when the debugger is not active.");
		}
		
		ImGui::TableNextColumn();
		if (ImGui::Checkbox("##AlwaysDrawOpenWindows", &DebugUserSettings.bAlwaysDrawOpenWindows))
		{
			bModified = true;
		}

		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		ImGui::Text("Keyboard Passthrough");
		if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
		{
			ImGui::SetTooltip("Pass keyboard input through the game viewport\nif ImGui doesn't need it.");
		}
		
		ImGui::TableNextColumn();
		if (ImGui::Checkbox("##KeyboardPassthrough", &DebugUserSettings.bKeyboardPassthrough))
		{
			bModified = true;
		}

		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		ImGui::Text("Mouse Passthrough");
		if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
		{
			ImGui::SetTooltip("Pass mouse input through the game viewport\nif ImGui doesn't need it.");
		}
		
		ImGui::TableNextColumn();
		if (ImGui::Checkbox("##MousePassthrough", &DebugUserSettings.bMousePassthrough))
		{
			bModified = true;
		}

		ImGui::EndTable();
	}
	
	if (bModified)
	{
		SaveConfig();
		ApplyConfig();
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
	APlayerController* const PlayerController = GetPlayerController();
	if (!ensureMsgf(IsValid(PlayerController), TEXT("No local player controller!? Cannot modify debug input!")))
	{
		return;
	}

	bDebugInputEnabled = bEnabled;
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