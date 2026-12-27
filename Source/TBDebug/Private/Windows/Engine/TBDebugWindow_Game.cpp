// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Game.h"

#include <AssetRegistry/IAssetRegistry.h>
#include <Engine/GameInstance.h>
#include <Engine/World.h>
#include <GameFramework/CheatManager.h>
#include <GameFramework/GameModeBase.h>
#include <GameFramework/GameState.h>
#include <GameFramework/Pawn.h>
#include <GameFramework/PlayerController.h>
#include <GameFramework/PlayerState.h>
#include <GameFramework/WorldSettings.h>
#include <Interfaces/IPluginManager.h>
#include <Kismet/GameplayStatics.h>

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Net/TBDebugServerLiaisonComponent.h"
#include "Utils/TBDebugUtils.h"

UTBDebugWindow_Game::UTBDebugWindow_Game()
{
	WindowSettings.WindowTitle = "Game";
	WindowSettings.MenuTitle = "Game";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "World info, players and levels";
	WindowSettings.WindowSize = FVector2D(600.0, 450.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_Game::OnWindowCreated()
{
	Super::OnWindowCreated();
	RefreshMaps();
}

void UTBDebugWindow_Game::DrawWindowContents()
{
	if (!ImGui::BeginTabBar("##GameTabs"))
	{
		return;
	}

	if (ImGui::BeginTabItem("Info"))
	{
		DrawInfoTab();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Players"))
	{
		DrawPlayersTab();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Maps"))
	{
		DrawMapsTab();
		ImGui::EndTabItem();
	}

	ImGui::EndTabBar();
}

void UTBDebugWindow_Game::DrawInfoTab()
{
	UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		ImGui::TextDisabled("No world.");
		return;
	}

	if (ImGui::BeginTable("##WorldInfoTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

		FTBDebugWidgetLibrary::DrawDetailsRow("Map", CurrentWorld->GetMapName());
		FTBDebugWidgetLibrary::DrawDetailsRow("Net Mode", ToString(CurrentWorld->GetNetMode()));
		FTBDebugWidgetLibrary::DrawDetailsRow("World Time", FString::Printf(TEXT("%.2f (s)"), CurrentWorld->GetTimeSeconds()));
		FTBDebugWidgetLibrary::DrawDetailsRow("Real Time", FString::Printf(TEXT("%.2f (s)"), CurrentWorld->GetRealTimeSeconds()));

		APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
		AWorldSettings* const WorldSettings = CurrentWorld->GetWorldSettings();
		if (IsValid(WorldSettings))
		{
			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Time Dilation");
			ImGui::TableNextColumn();

			{
				IMGUI_DISABLE_CONDITION_SCOPE(!IsValid(PlayerController));

				const bool bPaused = CurrentWorld->IsPaused();
				if (ImGui::Button(bPaused ? ICON_FA_PLAY "###PauseGame" : ICON_FA_PAUSE "###PauseGame", ImVec2(ImGui::GetFrameHeight(), 0.0f)))
				{
					// This is sent to the server if we are on a client.
					PlayerController->Pause();
				}

				ImGui::HoveredTooltip("%s", bPaused ? "Play" : "Pause");
			}

			ImGui::SameLine();
			if (ImGui::Button(ICON_FA_ROTATE_LEFT "###ResetTimeDilation", ImVec2(ImGui::GetFrameHeight(), 0.0f)))
			{
				FTBDebugLibrary::SetTimeDilation(CurrentWorld, 1.0f);
			}

			ImGui::HoveredTooltip("Reset");

			ImGui::SameLine();
			ImGui::SetNextItemSpan();

			// Clients have to wait for the server to change this, so keep our own value while it's being dragged.
			float TimeDilation = DraggedTimeDilation.Get(WorldSettings->TimeDilation);
			if (ImGui::DragFloat("##TimeDilation", &TimeDilation, 0.01f, WorldSettings->MinGlobalTimeDilation, WorldSettings->MaxGlobalTimeDilation, "%.2f", ImGuiSliderFlags_AlwaysClamp))
			{
				FTBDebugLibrary::SetTimeDilation(CurrentWorld, TimeDilation);
			}

			DraggedTimeDilation = ImGui::IsItemActive() ? TimeDilation : TOptional<float>();
		}

		FTBDebugWidgetLibrary::DrawDetailsRow("World Settings", WorldSettings);
		FTBDebugWidgetLibrary::DrawDetailsRow("Cheat Manager", IsValid(PlayerController) ? PlayerController->CheatManager.Get() : nullptr);

		// The game mode only exists on the server.
		FTBDebugWidgetLibrary::DrawDetailsRow("Game Mode", CurrentWorld->GetAuthGameMode());

		AGameStateBase* const GameState = CurrentWorld->GetGameState();
		FTBDebugWidgetLibrary::DrawDetailsRow("Game State", GameState);

		const AGameState* const MatchGameState = Cast<AGameState>(GameState);
		if (IsValid(MatchGameState))
		{
			FTBDebugWidgetLibrary::DrawDetailsRow("Match State", MatchGameState->GetMatchState().ToString());
			FTBDebugWidgetLibrary::DrawDetailsRow("Elapsed Time", FString::Printf(TEXT("%d (s)"), MatchGameState->ElapsedTime));
		}

		FTBDebugWidgetLibrary::DrawDetailsRow("Game Instance", CurrentWorld->GetGameInstance());

		ImGui::EndTable();
	}
}

void UTBDebugWindow_Game::DrawPlayersTab()
{
	const UWorld* const CurrentWorld = GetWorld();
	const AGameStateBase* const GameState = IsValid(CurrentWorld) ? CurrentWorld->GetGameState() : nullptr;
	if (!IsValid(GameState))
	{
		ImGui::TextDisabled("No game state.");
		return;
	}

	if (!ImGui::BeginTable("##PlayersTable", 4, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.3f);
	ImGui::TableSetupColumn("Ping", ImGuiTableColumnFlags_WidthStretch, 0.12f);
	ImGui::TableSetupColumn("Pawn", ImGuiTableColumnFlags_WidthStretch, 0.28f);
	ImGui::TableSetupColumn("Location", ImGuiTableColumnFlags_WidthStretch, 0.3f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	for (APlayerState* const PlayerState : GameState->PlayerArray)
	{
		if (!IsValid(PlayerState))
		{
			continue;
		}

		IMGUI_ID_SCOPE(PlayerState);

		const APawn* const Pawn = PlayerState->GetPawn();

		ImGui::TableNextRowFirstColumn();
		ImGui::TableRowHighlightOnHovered();
		ImGui::Text("%s%s", TCHAR_TO_UTF8(*PlayerState->GetPlayerName()), PlayerState->IsABot() ? " (Bot)" : "");

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%.0f ms", PlayerState->GetPingInMilliseconds());
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*GetNameSafe(Pawn)));
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::TextUnformatted(IsValid(Pawn) ? TCHAR_TO_UTF8(*Pawn->GetActorLocation().ToCompactString()) : "None");
		}

		if (ImGui::TableRowBeginPopupContextItem("##PlayerMenu"))
		{
			DrawPlayerMenu(PlayerState);
			ImGui::EndPopup();
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Game::DrawPlayerMenu(APlayerState* InPlayerState)
{
	APawn* const Pawn = InPlayerState->GetPawn();
	APawn* const LocalPawn = FTBDebugLibrary::GetLocalPawn();
	
	if (IsValid(Pawn) && ImGui::Selectable("Open Pawn"))
	{
		FTBDebugLibrary::OpenObjectWindow(Pawn);
	}
	
	// If you're a client, this won't be visible for other players, only your local one.
	// But if you're a listen/dedicated server, this will be visible for all players.
	AController* const Controller = InPlayerState->GetOwningController();
	if (IsValid(Controller) && ImGui::Selectable("Open Controller"))
	{
		FTBDebugLibrary::OpenObjectWindow(Controller);
	}
	
	if (ImGui::Selectable("Open Player State"))
	{
		FTBDebugLibrary::OpenObjectWindow(InPlayerState);
	}
	
	const APlayerController* const LocalPlayerController = FTBDebugLibrary::GetLocalPlayerController();
	if (IsValid(LocalPlayerController) && LocalPlayerController->PlayerState == InPlayerState)
	{
		return;
	}

	if (IsValid(Pawn) && IsValid(LocalPawn))
	{
		if (ImGui::Selectable("Teleport To"))
		{
			TeleportPawnToPawn(LocalPawn, Pawn);
		}

		if (ImGui::Selectable("Teleport Here"))
		{
			TeleportPawnToPawn(Pawn, LocalPawn);
		}
	}

	if (!InPlayerState->IsABot() && ImGui::Selectable("Kick"))
	{
		KickPlayer(InPlayerState);
	}
}

void UTBDebugWindow_Game::TeleportPawnToPawn(APawn* InPawn, const APawn* InTargetPawn)
{
	// Teleport behind the other pawn so that they don't overlap.
	const float Distance = InPawn->GetSimpleCollisionRadius() + InTargetPawn->GetSimpleCollisionRadius() + 50.0f;
	const FVector TargetLocation = InTargetPawn->GetActorLocation() - InTargetPawn->GetActorForwardVector() * Distance;

	if (InPawn->HasAuthority())
	{
		InPawn->TeleportTo(TargetLocation, InPawn->GetActorRotation());
		return;
	}

	// If we are on a client, we will need to send an RPC to the server to move the pawn.
	UTBDebugServerLiaisonComponent* const ServerLiaison = FTBDebugLibrary::GetLocalServerLiaison();
	if (IsValid(ServerLiaison))
	{
		ServerLiaison->TeleportPawnTo_Server(InPawn, TargetLocation);
	}
}

void UTBDebugWindow_Game::KickPlayer(APlayerState* InPlayerState)
{
	// This runs straight away on the server. If we are on a client, it's sent to the server.
	UTBDebugServerLiaisonComponent* const ServerLiaison = FTBDebugLibrary::GetLocalServerLiaison();
	if (IsValid(ServerLiaison))
	{
		ServerLiaison->KickPlayer_Server(InPlayerState);
	}
}

void UTBDebugWindow_Game::DrawMapsTab()
{
	UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		ImGui::TextDisabled("No world.");
		return;
	}

	ImGui::SetNextItemSpan();
	MapsSearchFilter.Draw();

	if (!ImGui::BeginTable("##MapsTable", 2, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);

	// A dedicated server can only travel with everyone, so it only needs one button.
	const ENetMode NetMode = CurrentWorld->GetNetMode();
	const bool bDedicatedServer = NetMode == NM_DedicatedServer;
	const bool bHasServer = NetMode == NM_ListenServer || NetMode == NM_Client;

	const FString SearchString = MapsSearchFilter.ToString();
	for (const FString& MapPath : MapPaths)
	{
		if (!SearchString.IsEmpty() && !MapPath.Contains(SearchString))
		{
			continue;
		}

		IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*MapPath));

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("%s", TCHAR_TO_UTF8(*MapPath));

		ImGui::TableNextColumn();
		if (ImGui::Button("Open"))
		{
			if (bDedicatedServer)
			{
				ServerTravel(MapPath);
			}
			else
			{
				UGameplayStatics::OpenLevel(CurrentWorld, FName(*MapPath));
			}
		}

		ImGui::HoveredTooltip("%s", bDedicatedServer ? "Move the server and its players to this level." : "Open this level, leaving any server.");

		if (!bDedicatedServer)
		{
			ImGui::SameLine();
			if (ImGui::Button("Listen"))
			{
				UGameplayStatics::OpenLevel(CurrentWorld, FName(*MapPath), true, "listen");
			}

			ImGui::HoveredTooltip("Open this level as a listen server that other players can join.");
		}

		if (bHasServer)
		{
			ImGui::SameLine();
			if (ImGui::Button("Server Travel"))
			{
				ServerTravel(MapPath);
			}

			ImGui::HoveredTooltip("Move the server and its players to this level.");
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Game::ServerTravel(const FString& InLevelPath)
{
	UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return;
	}

	if (CurrentWorld->GetNetMode() != NM_Client)
	{
		CurrentWorld->ServerTravel(InLevelPath);
		return;
	}

	// If we are on a client, we will need to send an RPC to the server to travel.
	UTBDebugServerLiaisonComponent* const ServerLiaison = FTBDebugLibrary::GetLocalServerLiaison();
	if (IsValid(ServerLiaison))
	{
		ServerLiaison->ServerTravel_Server(InLevelPath);
	}
}

void UTBDebugWindow_Game::RefreshMaps()
{
	MapPaths.Empty();

	TArray<FAssetData> Maps;
	IAssetRegistry::GetChecked().GetAssetsByClass(UWorld::StaticClass()->GetClassPathName(), Maps);
	for (const FAssetData& Map : Maps)
	{
		// Skip levels from the engine and its plugins, as they're for editors and tests.
		const FString MapPath = Map.PackageName.ToString();
		const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPluginFromPath(MapPath);
		const bool bEnginePlugin = Plugin.IsValid() && Plugin->GetLoadedFrom() == EPluginLoadedFrom::Engine;
		if (!bEnginePlugin && !MapPath.StartsWith(TEXT("/Engine/")) && !MapPath.StartsWith(TEXT("/Temp/")))
		{
			MapPaths.Add(MapPath);
		}
	}

	MapPaths.Sort();
}
