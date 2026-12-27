// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Net.h"

#include <Engine/NetConnection.h>
#include <Engine/NetDriver.h>
#include <Engine/NetSerialization.h>
#include <Engine/NetworkSettings.h>
#include <EngineUtils.h>
#include <GameFramework/CharacterMovementComponent.h>
#include <GameFramework/CharacterMovementReplication.h>
#include <GameFramework/GameStateBase.h>
#include <GameFramework/Pawn.h>
#include <GameFramework/PlayerController.h>
#include <GameFramework/PlayerState.h>
#include <GameFramework/WorldSettings.h>
#include <UObject/CoreNet.h>

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugPropertyLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Managers/TBDebugGraphManager.h"
#include "Net/TBDebugServerLiaisonComponent.h"
#include "Net/TBDebugServerProxy.h"
#include "Utils/TBDebugUtils.h"

static void DrawDetailsRow(const char* InLabel, const FString& InValue)
{
	ImGui::TableNextRowFirstColumn();
	ImGui::TextAligned("%s", InLabel);
	ImGui::TableNextColumn();
	ImGui::TextAligned("%s", TCHAR_TO_UTF8(*InValue));
}

#pragma region Character Movement Component Custom Draw Functions

/// @brief Begin the table for a character's packed movement bit reader.
static bool BeginMovementTable(const FNetBitReader& InReader)
{
	if (InReader.IsError())
	{
		ImGui::TextDisabled("%lld bits that could not be read.", static_cast<long long>(InReader.GetNumBits()));
		return false;
	}

	if (!ImGui::BeginTable("##MovementTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return false;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);
	return true;
}

/// @brief Draw the move a client sends for its character.
static bool DrawServerMove(void* InValue, bool bReadOnly)
{
	const FCharacterServerMovePackedBits& PackedBits = *static_cast<const FCharacterServerMovePackedBits*>(InValue);
	FNetBitReader Reader(nullptr, reinterpret_cast<const uint8*>(PackedBits.DataBits.GetData()), PackedBits.DataBits.Num());
	FArchive& Archive = Reader;

	bool bSuccess = true;
	float TimeStamp = 0.0f;
	FVector_NetQuantize10 Acceleration(ForceInitToZero);
	FVector_NetQuantize100 Location(ForceInitToZero);
	FRotator ControlRotation = FRotator::ZeroRotator;
	uint8 MoveFlags = 0;

	// This needs to be in the same order as FCharacterNetworkMoveData::Serialize.
	Archive << TimeStamp;
	Acceleration.NetSerialize(Archive, nullptr, bSuccess);
	Location.NetSerialize(Archive, nullptr, bSuccess);
	ControlRotation.NetSerialize(Archive, nullptr, bSuccess);
	SerializeOptionalValue<uint8>(false, Archive, MoveFlags, 0);

	if (BeginMovementTable(Reader))
	{
		DrawDetailsRow("Time", FString::Printf(TEXT("%.3f (s)"), TimeStamp));
		DrawDetailsRow("Location", Location.ToCompactString());
		DrawDetailsRow("Acceleration", Acceleration.ToCompactString());
		DrawDetailsRow("Control Rotation", ControlRotation.ToCompactString());
		DrawDetailsRow("Jump", BOOL_STRING((MoveFlags & FSavedMove_Character::FLAG_JumpPressed) != 0));
		DrawDetailsRow("Crouch", BOOL_STRING((MoveFlags & FSavedMove_Character::FLAG_WantsToCrouch) != 0));
		ImGui::EndTable();
	}

	return false;
}

/// @brief Draw the server's response to a move, this is an acked move or a correction.
static bool DrawMoveResponse(void* InValue, bool bReadOnly)
{
	const FCharacterMoveResponsePackedBits& PackedBits = *static_cast<const FCharacterMoveResponsePackedBits*>(InValue);
	FNetBitReader Reader(nullptr, reinterpret_cast<const uint8*>(PackedBits.DataBits.GetData()), PackedBits.DataBits.Num());
	FArchive& Archive = Reader;

	bool bSuccess = true;
	bool bGoodMove = false;
	float TimeStamp = 0.0f;
	FVector Location = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;

	// This needs to be in the same order as FCharacterMoveResponseDataContainer::Serialize. A good move only has a time.
	Archive.SerializeBits(&bGoodMove, 1);
	Archive << TimeStamp;
	if (!bGoodMove)
	{
		constexpr int32 NumCorrectionFlags = 4;
		uint8 CorrectionFlags = 0;
		Archive.SerializeBits(&CorrectionFlags, NumCorrectionFlags);
		Location.NetSerialize(Archive, nullptr, bSuccess);
		Velocity.NetSerialize(Archive, nullptr, bSuccess);
	}

	if (BeginMovementTable(Reader))
	{
		DrawDetailsRow("Result", bGoodMove ? "Good move" : "Corrected");
		DrawDetailsRow("Time", FString::Printf(TEXT("%.3f (s)"), TimeStamp));
		if (!bGoodMove)
		{
			DrawDetailsRow("Location", Location.ToCompactString());
			DrawDetailsRow("Velocity", Velocity.ToCompactString());
		}

		ImGui::EndTable();
	}

	return false;
}

#pragma endregion

#if !UE_BUILD_SHIPPING
/// @brief Get a hash that changes when a player joins, leaves or gets another pawn.
static uint32 GetNetPlayersHash(const UNetDriver* InNetDriver)
{
	uint32 PlayersHash = 0;
	auto AddConnection = [&PlayersHash] (const UNetConnection* InConnection)
	{
		const APlayerController* const PlayerController = IsValid(InConnection) ? InConnection->PlayerController.Get() : nullptr;
		PlayersHash = HashCombine(PlayersHash, PointerHash(PlayerController));
		PlayersHash = HashCombine(PlayersHash, PointerHash(IsValid(PlayerController) ? PlayerController->GetPawn() : nullptr));
	};

	AddConnection(InNetDriver->ServerConnection);
	for (const UNetConnection* const ClientConnection : InNetDriver->ClientConnections)
	{
		AddConnection(ClientConnection);
	}

	return PlayersHash;
}

static void DrawRPCDirection(ETBDebugRPCDirection InDirection)
{
	FColor DirectionColor(110, 170, 255);
	if (InDirection == ETBDebugRPCDirection::ServerToClient)
	{
		DirectionColor = FColor(90, 210, 110);
	}
	else if (InDirection == ETBDebugRPCDirection::Multicast)
	{
		DirectionColor = FColor(255, 190, 60);
	}

	ImGui::TextColored(ImGui::ToImVec4(DirectionColor), "%s", TCHAR_TO_UTF8(*UEnum::GetDisplayValueAsText(InDirection).ToString()));
}
#endif

UTBDebugWindow_Net::UTBDebugWindow_Net()
{
	WindowSettings.WindowTitle = "Net";
	WindowSettings.MenuTitle = "Net";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Tools and data for active net connection";
	WindowSettings.WindowSize = FVector2D(850.0, 580.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_Net::Registered()
{
	Super::Registered();

	// Register custom draw functions for the character movement components move/response structs so they can be viewed in the RPC tab.
	// This also serves as an example for other windows on how to do this with game code from other modules.
	FTBDebugPropertyLibrary::RegisterDrawFunction<FCharacterServerMovePackedBits>(&DrawServerMove);
	FTBDebugPropertyLibrary::RegisterDrawFunction<FCharacterMoveResponsePackedBits>(&DrawMoveResponse);
}

void UTBDebugWindow_Net::DrawWindowContents()
{
	if (ImGui::BeginTabBar("##NetTabs"))
	{
		if (FTBDebugLibrary::GetNetMode() == NM_Client && ImGui::BeginTabItem("Client"))
		{
			DrawClientTab();
			ImGui::EndTabItem();
		}
		
		if (ImGui::BeginTabItem("Server"))
		{
			DrawServerTab();
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Connection"))
		{
			DrawConnectionTab();
			ImGui::EndTabItem();
		}
		
#if !UE_BUILD_SHIPPING
		if (ImGui::BeginTabItem("RPC"))
		{
			if (ImGui::BeginChild("##RPCChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
			{
				DrawRPCTab();
			}

			ImGui::EndChild();
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Testing"))
		{
			if (ImGui::BeginChild("##TestingChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
			{
				DrawTestingTab();
			}

			ImGui::EndChild();
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Emulation"))
		{
			if (ImGui::BeginChild("##EmulationChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
			{
				DrawEmulationTab();
			}

			ImGui::EndChild();
			ImGui::EndTabItem();
		}
#endif
		
		ImGui::EndTabBar();
	}
}

void UTBDebugWindow_Net::OnWindowRemoved()
{
	UTBDebugNetManager* const NetManager = FTBDebugLibrary::GetNetManager();
	if (IsValid(NetManager))
	{
		NetManager->SetRecordRPCs(false);
		NetManager->StopRPCTest("The window closed.");
	}

	Super::OnWindowRemoved();
}

bool UTBDebugWindow_Net::IsWindowEnabled() const
{
	return FTBDebugLibrary::GetNetMode() != NM_Standalone;
}

void UTBDebugWindow_Net::DrawClientTab()
{
	APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	const UNetConnection* const NetConnection = IsValid(PlayerController) ? PlayerController->GetNetConnection() : nullptr;
	if (!IsValid(NetConnection))
	{
		ImGui::TextDisabled("No connection to a server.");
		return;
	}

	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	const float GraphHeight = AvailableHeight * GraphHeightRatio;
	if (ImGui::BeginChild("##ClientDetails", ImVec2(0.0f, AvailableHeight - GraphHeight - ImGui::GetStyle().ItemSpacing.y)))
	{
		if (ImGui::BeginTable("##ClientDetailsTable", 2, FTBDebugUtils::DebugTableFlags))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

			const APlayerState* const PlayerState = PlayerController->PlayerState;
			DrawDetailsRow("Name", IsValid(PlayerState) ? PlayerState->GetPlayerName() : FString("None"));
			DrawDetailsRow("Player ID", IsValid(PlayerState) ? FString::FromInt(PlayerState->GetPlayerId()) : FString("None"));

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Pawn");
			ImGui::TableNextColumn();
			FTBDebugWidgetLibrary::DrawObjectButton(PlayerController->GetPawn());

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Player Controller");
			ImGui::TableNextColumn();
			FTBDebugWidgetLibrary::DrawObjectButton(PlayerController);

			DrawDetailsRow("Ping", FString::Printf(TEXT("%.1f (ms)"), NetConnection->AvgLag * 1000.0f));
			DrawDetailsRow("Net ID", NetConnection->PlayerId.ToString());
			DrawDetailsRow("Online Platform", NetConnection->GetPlayerOnlinePlatformName().ToString());
			DrawDetailsRow("Connection State", LexToString(NetConnection->GetConnectionState()));
			DrawDetailsRow("Remote Address", NetConnection->RemoteAddr.IsValid() ? NetConnection->RemoteAddr->ToString(true) : FString("None"));

			ImGui::EndTable();
		}
	}

	ImGui::EndChild();

	ImGui::VerticalSplitter("##GraphSplitter", AvailableHeight, GraphHeightRatio);

	if (ImGui::BeginChild("##ClientGraph"))
	{
		FTBDebugWidgetLibrary::DrawGraph(TBDebugGraphs::Graph_Network);
	}

	ImGui::EndChild();
}

void UTBDebugWindow_Net::DrawServerTab()
{
	const UWorld* const CurrentWorld = GetWorld();
	const AGameStateBase* const GameState = IsValid(CurrentWorld) ? CurrentWorld->GetGameState() : nullptr;
	if (!IsValid(GameState))
	{
		ImGui::TextDisabled("No game state.");
		return;
	}

	if (!ImGui::BeginTable("##ServerDetailsTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

	const AWorldSettings* const WorldSettings = CurrentWorld->GetWorldSettings();
	DrawDetailsRow("World Time", FString::Printf(TEXT("%.1f (s)"), GameState->GetServerWorldTimeSeconds()));
	DrawDetailsRow("Time Dilation", FString::Printf(TEXT("%.2f"), IsValid(WorldSettings) ? WorldSettings->GetEffectiveTimeDilation() : 1.0f));
	DrawDetailsRow("Players", FString::FromInt(GameState->PlayerArray.Num()));

	// Only the server knows the rest of these, so get them from its replicated proxy.
	const ATBDebugServerProxy* const ServerProxy = FTBDebugLibrary::GetServerProxy();
	if (IsValid(ServerProxy))
	{
		DrawDetailsRow("Connections", FString::FromInt(ServerProxy->GetNumServerConnections()));
		DrawDetailsRow("Actors", FString::FromInt(ServerProxy->GetNumServerActors()));
		DrawDetailsRow("Frame Rate", FString::Printf(TEXT("%.1f"), ServerProxy->GetServerFrameRate()));
		DrawDetailsRow("Frame Time", FString::Printf(TEXT("%.2f (ms)"), ServerProxy->GetServerFrameTime()));
		DrawDetailsRow("Idle Time", FString::Printf(TEXT("%.2f (ms)"), ServerProxy->GetServerIdleTime()));
	}
	else
	{
		DrawDetailsRow("Server Proxy", "None");
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Net::DrawConnectionTab()
{
	const UWorld* const CurrentWorld = GetWorld();
	const UNetDriver* const NetDriver = IsValid(CurrentWorld) ? CurrentWorld->GetNetDriver() : nullptr;
	if (!IsValid(NetDriver))
	{
		ImGui::TextDisabled("No net driver.");
		return;
	}

	UpdateBandwidthAverages(NetDriver);

	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	DrawConnectionsTable(NetDriver, AvailableHeight * (1.0f - CalculatorHeightRatio));

	ImGui::VerticalSplitter("##CalculatorSplitter", AvailableHeight, CalculatorHeightRatio);

	if (ImGui::BeginChild("##Calculator"))
	{
		DrawBandwidthCalculator();
	}

	ImGui::EndChild();
}

void UTBDebugWindow_Net::DrawConnectionsTable(const UNetDriver* InNetDriver, float InHeight)
{
	if (!ImGui::BeginTable("##ConnectionsTable", 12, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY, ImVec2(0.0f, InHeight)))
	{
		return;
	}

	ImGui::TableSetupColumn("Connection", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.2f);
	ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultHide, 0.08f);
	ImGui::TableSetupColumn("Ping", ImGuiTableColumnFlags_WidthStretch, 0.08f);
	ImGui::TableSetupColumn("In", ImGuiTableColumnFlags_WidthStretch, 0.09f);
	ImGui::TableSetupColumn("Out", ImGuiTableColumnFlags_WidthStretch, 0.09f);
	ImGui::TableSetupColumn("Packets In", ImGuiTableColumnFlags_WidthStretch, 0.09f);
	ImGui::TableSetupColumn("Packets Out", ImGuiTableColumnFlags_WidthStretch, 0.1f);
	ImGui::TableSetupColumn("Loss In", ImGuiTableColumnFlags_WidthStretch, 0.07f);
	ImGui::TableSetupColumn("Loss Out", ImGuiTableColumnFlags_WidthStretch, 0.08f);
	ImGui::TableSetupColumn("Channels", ImGuiTableColumnFlags_WidthStretch, 0.08f);
	ImGui::TableSetupColumn("Net Speed", ImGuiTableColumnFlags_WidthStretch, 0.09f);
	ImGui::TableSetupColumn("Saturation", ImGuiTableColumnFlags_WidthStretch, 0.09f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	// The server has a connection for each client, but a client only has one to the server.
	TArray<UNetConnection*> Connections = ObjectPtrDecay(InNetDriver->ClientConnections);
	if (IsValid(InNetDriver->ServerConnection))
	{
		Connections.Add(InNetDriver->ServerConnection);
	}

	for (UNetConnection* const Connection : Connections)
	{
		if (!IsValid(Connection))
		{
			continue;
		}

		IMGUI_ID_SCOPE(Connection);

		const APlayerController* const PlayerController = Connection->PlayerController;
		const APlayerState* const PlayerState = IsValid(PlayerController) ? PlayerController->PlayerState.Get() : nullptr;

		ImGui::TableNextRowFirstColumn();
		ImGui::TableRowHighlightOnHovered();
		ImGui::TextUnformatted(TCHAR_TO_UTF8(*(IsValid(PlayerState) ? PlayerState->GetPlayerName() : Connection->LowLevelGetRemoteAddress(true))));

		if (ImGui::TableNextColumn())
		{
			ImGui::TextUnformatted(TCHAR_TO_UTF8(LexToString(Connection->GetConnectionState())));
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%.0f ms", Connection->AvgLag * 1000.0f);
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%.2f KB/s", Connection->InBytesPerSecond / 1024.0f);
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%.2f KB/s", Connection->OutBytesPerSecond / 1024.0f);
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%d /s", Connection->InPacketsPerSecond);
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%d /s", Connection->OutPacketsPerSecond);
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%.2f %%", Connection->GetInLossPercentage().GetLossPercentage() * 100.0f);
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%.2f %%", Connection->GetOutLossPercentage().GetLossPercentage() * 100.0f);
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%d", Connection->OpenChannels.Num());
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%.1f KB/s", Connection->CurrentNetSpeed / 1024.0f);
			ImGui::HoveredTooltip("The most this connection is allowed to send.");
		}

		if (ImGui::TableNextColumn())
		{
			const float Saturation = Connection->CurrentNetSpeed > 0 ? static_cast<float>(Connection->OutBytesPerSecond) / Connection->CurrentNetSpeed : 0.0f;
			FColor SaturationColor = FColor(90, 210, 110);
			if (Saturation > 0.9f)
			{
				SaturationColor = FColor(255, 90, 90);
			}
			else if (Saturation > 0.75f)
			{
				SaturationColor = FColor(255, 190, 60);
			}

			ImGui::TextColored(ImGui::ToImVec4(SaturationColor), "%.1f %%", Saturation * 100.0f);
			ImGui::HoveredTooltip("How much of its net speed this connection is sending.");
		}

		if (ImGui::TableRowBeginPopupContextItem("##ConnectionMenu"))
		{
			if (ImGui::Selectable("Open"))
			{
				FTBDebugLibrary::OpenObjectWindow(Connection);
			}

			if (ImGui::Selectable("Copy Address"))
			{
				ImGui::SetClipboardText(TCHAR_TO_UTF8(*Connection->LowLevelGetRemoteAddress(true)));
			}

			ImGui::EndPopup();
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Net::UpdateBandwidthAverages(const UNetDriver* InNetDriver)
{
	if (!bUseLiveAverages)
	{
		return;
	}

	double Upload = 0.0;
	double Download = 0.0;
	if (IsValid(InNetDriver->ServerConnection))
	{
		// This is from the server's side, so what we receive is what it uploads.
		Upload = InNetDriver->ServerConnection->InBytesPerSecond;
		Download = InNetDriver->ServerConnection->OutBytesPerSecond;
	}
	else if (!InNetDriver->ClientConnections.IsEmpty())
	{
		for (const UNetConnection* const Connection : InNetDriver->ClientConnections)
		{
			if (IsValid(Connection))
			{
				Upload += Connection->OutBytesPerSecond;
				Download += Connection->InBytesPerSecond;
			}
		}

		Upload /= InNetDriver->ClientConnections.Num();
		Download /= InNetDriver->ClientConnections.Num();
	}
	else
	{
		return;
	}

	// Blend towards the current value to get a moving average.
	const float Blend = bHasAverages ? 1.0f - FMath::Exp(-ImGui::GetIO().DeltaTime / AverageSeconds) : 1.0f;
	UploadPerPlayer = FMath::Lerp(UploadPerPlayer, static_cast<float>(Upload), Blend);
	DownloadPerPlayer = FMath::Lerp(DownloadPerPlayer, static_cast<float>(Download), Blend);
	bHasAverages = true;
}

void UTBDebugWindow_Net::DrawBandwidthCalculator()
{
	ImGui::SeparatorText("Bandwidth Calculator");

	constexpr float SecondsPerHour = 3600.0f;
	constexpr float DaysPerMonth = 30.0f;
	constexpr double BytesPerGB = 1024.0 * 1024.0 * 1024.0;

	if (ImGui::BeginTable("##CalculatorTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		auto BeginRow = [] (const char* InLabel)
		{
			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("%s", InLabel);
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
		};

		auto DrawRateRow = [this, &BeginRow] (const char* InLabel, const char* InID, float& OutBytes)
		{
			BeginRow(InLabel);
			IMGUI_DISABLE_CONDITION_SCOPE(bUseLiveAverages);
			float Kilobytes = OutBytes / 1024.0f;
			if (ImGui::DragFloat(InID, &Kilobytes, 0.1f, 0.0f, 100000.0f, "%.2f KB/s"))
			{
				OutBytes = Kilobytes * 1024.0f;
			}
		};

		BeginRow("Use Current Average");
		ImGui::Checkbox("##UseLiveAverages", &bUseLiveAverages);
		ImGui::HoveredTooltip("Follow what the current connections use. Turn this off to set the values by hand.");

		if (bUseLiveAverages)
		{
			BeginRow("Average Over");
			ImGui::DragFloat("##AverageSeconds", &AverageSeconds, 0.1f, 1.0f, 600.0f, "%.1f (s)", ImGuiSliderFlags_AlwaysClamp);
		}

		DrawRateRow("Upload Per Player", "##UploadPerPlayer", UploadPerPlayer);
		DrawRateRow("Download Per Player", "##DownloadPerPlayer", DownloadPerPlayer);

		BeginRow("Projected Players");
		ImGui::DragInt("##ProjectedPlayers", &ProjectedPlayers, 0.2f, 1, 100000, "%d", ImGuiSliderFlags_AlwaysClamp);

		BeginRow("Hours Per Day");
		ImGui::DragFloat("##HoursPerDay", &HoursPerDay, 0.1f, 0.0f, 24.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::HoveredTooltip("How long the server has this many players each day.");

		BeginRow("Cost Per GB");
		ImGui::DragFloat("##CostPerGB", &CostPerGB, 0.001f, 0.0f, 100.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::HoveredTooltip("What the host charges for each GB of upload. The cost for a month is shown once this is set.");

		const double ServerUpload = static_cast<double>(UploadPerPlayer) * ProjectedPlayers;
		const double ServerDownload = static_cast<double>(DownloadPerPlayer) * ProjectedPlayers;
		const double SecondsPerMonth = HoursPerDay * SecondsPerHour * DaysPerMonth;
		DrawDetailsRow("Server Bandwidth", FString::Printf(TEXT("%.2f Mbps up, %.2f Mbps down"), ServerUpload * 8.0 / 1000000.0, ServerDownload * 8.0 / 1000000.0));

		if (CostPerGB > 0.0f)
		{
			const double CostPerMonth = ServerUpload * SecondsPerMonth / BytesPerGB * CostPerGB;
			DrawDetailsRow("Cost Per Month", FString::Printf(TEXT("%.2f, %.4f per player"), CostPerMonth, CostPerMonth / ProjectedPlayers));
		}

		ImGui::EndTable();
	}

	ImGui::Spacing();
	if (!ImGui::BeginTable("##ProjectionTable", 4, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg))
	{
		return;
	}

	ImGui::TableSetupColumn("Server Total", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn("Upload", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn("Download", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn("Both", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableHeadersRow();

	const float SecondsPerDay = HoursPerDay * SecondsPerHour;
	const TPair<const char*, float> Timespans[] =
	{
		{ "Second", 1.0f },
		{ "Minute", 60.0f },
		{ "Hour", SecondsPerHour },
		{ "Day", SecondsPerDay },
		{ "Month (30 days)", SecondsPerDay * DaysPerMonth }
	};

	for (const TPair<const char*, float>& Timespan : Timespans)
	{
		const double Upload = static_cast<double>(UploadPerPlayer) * ProjectedPlayers * Timespan.Value;
		const double Download = static_cast<double>(DownloadPerPlayer) * ProjectedPlayers * Timespan.Value;

		ImGui::TableNextRowFirstColumn();
		ImGui::TextUnformatted(Timespan.Key);

		ImGui::TableNextColumn();
		FTBDebugWidgetLibrary::DrawMemoryText(static_cast<uint64>(Upload));

		ImGui::TableNextColumn();
		FTBDebugWidgetLibrary::DrawMemoryText(static_cast<uint64>(Download));

		ImGui::TableNextColumn();
		FTBDebugWidgetLibrary::DrawMemoryText(static_cast<uint64>(Upload + Download));
	}

	ImGui::EndTable();
}

#if !UE_BUILD_SHIPPING
void UTBDebugWindow_Net::DrawRPCTab()
{
	UTBDebugNetManager* const NetManager = FTBDebugLibrary::GetNetManager();
	if (!IsValid(NetManager))
	{
		return;
	}

	DrawRPCMenuBar(NetManager);

	if (bShowRPCSummary)
	{
		DrawRPCSummary(NetManager);
		return;
	}

	// Check this before drawing the table, as the selection can change while it's being drawn.
	const FTBDebugRPCEntry* const SelectedRPC = SelectedRPCID != 0 ? NetManager->FindRPC(SelectedRPCID) : nullptr;
	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	const float DetailsHeight = SelectedRPC ? AvailableHeight * RPCDetailsHeightRatio : 0.0f;
	DrawRPCTable(NetManager, AvailableHeight - DetailsHeight);
	if (SelectedRPC)
	{
		ImGui::VerticalSplitter("##RPCDetailsSplitter", AvailableHeight, RPCDetailsHeightRatio);

		// Find the RPC again, as sending one from the table's menu can move the entries.
		const FTBDebugRPCEntry* const ShownRPC = NetManager->FindRPC(SelectedRPCID);
		if (ImGui::BeginChild("##RPCDetails") && ShownRPC)
		{
			DrawRPCDetails(*ShownRPC);
		}

		ImGui::EndChild();
	}
}

void UTBDebugWindow_Net::DrawRPCMenuBar(UTBDebugNetManager* InNetManager)
{
	if (!ImGui::BeginMenuBar())
	{
		return;
	}

	const bool bRecording = InNetManager->IsRecordingRPCs();
	ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ToImVec4(bRecording ? FColor(255, 90, 90) : FColor(90, 210, 110)));
	const bool bPressed = ImGui::MenuItem(bRecording ? ICON_FA_SQUARE "###Record" : ICON_FA_CIRCLE "###Record");
	ImGui::PopStyleColor();
	ImGui::HoveredTooltip("%s", bRecording ? "Stop recording" : "Record");
	if (bPressed)
	{
		InNetManager->SetRecordRPCs(!bRecording);
	}

	if (ImGui::BeginMenu("Options"))
	{
		if (ImGui::BeginTable("##RPCOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("RPC Buffer");
			ImGui::TableNextColumn();

			ImGui::SetNextItemWidth(100.0f);
			ImGui::DragInt("##RPCBufferLength", &InNetManager->RPCBufferLength, 16.0f, 64, 100000, "%d", ImGuiSliderFlags_AlwaysClamp);
			ImGui::HoveredTooltip("Number of RPCs that are kept.");
			if (ImGui::IsItemDeactivatedAfterEdit())
			{
				InNetManager->SaveConfig();
			}

			ImGui::EndTable();
		}

		ImGui::AlignTextToFramePadding();
		if (ImGui::MenuItem("Capture Data", nullptr, &InNetManager->bCaptureRPCData))
		{
			InNetManager->SaveConfig();
		}

		ImGui::HoveredTooltip("Keep the parameters of each RPC, so they can be looked at and sent again.");

		ImGui::AlignTextToFramePadding();
		ImGui::MenuItem("Show Summary", nullptr, &bShowRPCSummary);
		ImGui::HoveredTooltip("List the totals of each function instead of every RPC.");

		ImGui::AlignTextToFramePadding();
		if (ImGui::MenuItem("Clear"))
		{
			InNetManager->ClearRPCs();
		}

		ImGui::EndMenu();
	}

	// Show how many directions are picked, so that you can tell the list is filtered while the menu is closed.
	if (ImGui::BeginMenu(RPCDirectionFilter.IsEmpty() ? "Filter###DirectionFilter" : ImGui::FormatTemp("Filter [%d]###DirectionFilter", RPCDirectionFilter.Num())))
	{
		for (const ETBDebugRPCDirection Direction : TEnumRange<ETBDebugRPCDirection>())
		{
			const bool bPicked = RPCDirectionFilter.Contains(Direction);
			ImGui::PushItemFlag(ImGuiItemFlags_AutoClosePopups, false);
			if (ImGui::MenuItem(TCHAR_TO_UTF8(*UEnum::GetDisplayValueAsText(Direction).ToString()), nullptr, bPicked))
			{
				if (bPicked)
				{
					RPCDirectionFilter.Remove(Direction);
				}
				else
				{
					RPCDirectionFilter.Add(Direction);
				}
			}

			ImGui::PopItemFlag();
		}

		ImGui::EndMenu();
	}

	if (ImGui::BeginPopupContextItem("##DirectionFilterContext"))
	{
		if (ImGui::MenuItem("Clear"))
		{
			RPCDirectionFilter.Empty();
		}

		ImGui::EndPopup();
	}

	ImGui::SetNextItemSpan();
	RPCSearchFilter.Draw();

	ImGui::EndMenuBar();
}

void UTBDebugWindow_Net::DrawRPCTable(UTBDebugNetManager* InNetManager, float InHeight)
{
	const TArray<FTBDebugRPCEntry>& RPCs = InNetManager->GetRPCs();
	const FString SearchString = RPCSearchFilter.ToString();

	TArray<int32> VisibleRows;
	VisibleRows.Reserve(RPCs.Num());
	for (int32 EntryIdx = 0; EntryIdx < RPCs.Num(); ++EntryIdx)
	{
		const FTBDebugRPCEntry& RPC = RPCs[EntryIdx];
		const bool bPassesDirection = RPCDirectionFilter.IsEmpty() || RPCDirectionFilter.Contains(RPC.Direction);
		if (bPassesDirection && (SearchString.IsEmpty() || RPC.ObjectName.Contains(SearchString) || RPC.FunctionName.Contains(SearchString)))
		{
			VisibleRows.Add(EntryIdx);
		}
	}

	const float TextHeight = ImGui::GetTextLineHeightWithSpacing();
	ImGui::TextDisabled("%d / %d RPCs", VisibleRows.Num(), RPCs.Num());

	const bool bShowData = InNetManager->bCaptureRPCData;
	if (!ImGui::BeginTable(bShowData ? "##RPCDataTable" : "##RPCTable", bShowData ? 9 : 8, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame |
		ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY, ImVec2(0.0f, InHeight - TextHeight)))
	{
		return;
	}

	ImGui::TableSetupColumn("Time", ImGuiTableColumnFlags_WidthStretch, 0.08f);
	ImGui::TableSetupColumn("Direction", ImGuiTableColumnFlags_WidthStretch, 0.12f);
	ImGui::TableSetupColumn("From", ImGuiTableColumnFlags_WidthStretch, 0.08f);
	ImGui::TableSetupColumn("To", ImGuiTableColumnFlags_WidthStretch, 0.12f);
	ImGui::TableSetupColumn("Object", ImGuiTableColumnFlags_WidthStretch, 0.18f);
	ImGui::TableSetupColumn("Function", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.2f);
	ImGui::TableSetupColumn("Reliable", ImGuiTableColumnFlags_WidthStretch, 0.07f);
	ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthStretch, 0.07f);
	if (bShowData)
	{
		ImGui::TableSetupColumn("Data", ImGuiTableColumnFlags_WidthStretch, 0.25f);
	}

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	// Sending an RPC adds an entry, so wait until every row has been drawn.
	uint32 ResendID = 0;

	ImGuiListClipper Clipper;
	Clipper.Begin(VisibleRows.Num());
	while (Clipper.Step())
	{
		for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
		{
			const FTBDebugRPCEntry& RPC = RPCs[VisibleRows[RowIdx]];

			IMGUI_ID_SCOPE(static_cast<int32>(RPC.ID));

			ImGui::TableNextRowFirstColumn();

			const bool bSelected = SelectedRPCID == RPC.ID;
			if (bSelected && bScrollToSelectedRPC)
			{
				// Scroll to the picked row, as making space for the details can hide it.
				ImGui::SetScrollHereY();
				bScrollToSelectedRPC = false;
			}

			if (ImGui::Selectable("##RPCSelectable", bSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap))
			{
				SelectedRPCID = bSelected ? 0 : RPC.ID;
				bScrollToSelectedRPC = !bSelected;
			}

			if (ImGui::BeginPopupContextItem("##RPCMenu"))
			{
				DrawRPCMenu(InNetManager, RPC);
				if (InNetManager->CanResendRPC(RPC) && ImGui::MenuItem("Resend"))
				{
					ResendID = RPC.ID;
				}

				ImGui::EndPopup();
			}

			ImGui::SameLine();
			ImGui::Text("%.2f", RPC.Time);

			if (ImGui::TableNextColumn())
			{
				DrawRPCDirection(RPC.Direction);
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*RPC.From));
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*RPC.To));
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*RPC.ObjectName));
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::Text("%s%s", TCHAR_TO_UTF8(*RPC.FunctionName), RPC.bDropped ? " (Dropped)" : "");
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextUnformatted(RPC.bReliable ? "Yes" : "No");
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::Text("%d B", RPC.Size);
			}

			if (bShowData && ImGui::TableNextColumn())
			{
				ImGui::TextDisabled("%s", TCHAR_TO_UTF8(*UTBDebugNetManager::GetDataText(RPC).Left(256)));
			}
		}
	}

	// Follow new entries while the table is scrolled to the bottom.
	if (InNetManager->IsRecordingRPCs() && ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
	{
		ImGui::SetScrollHereY(1.0f);
	}

	ImGui::EndTable();

	const FTBDebugRPCEntry* const ResentRPC = ResendID != 0 ? InNetManager->FindRPC(ResendID) : nullptr;
	if (ResentRPC)
	{
		// Send a copy, as sending it adds to the list that this entry is in.
		InNetManager->ResendRPC(FTBDebugRPCEntry(*ResentRPC));
	}
}

void UTBDebugWindow_Net::DrawRPCMenu(const UTBDebugNetManager* InNetManager, const FTBDebugRPCEntry& InRPC)
{
	UObject* const Object = InRPC.ObjectWeak.Get();
	AActor* const Actor = InRPC.ActorWeak.Get();
	UFunction* const Function = InRPC.FunctionWeak.Get();

	if (IsValid(Object) && ImGui::MenuItem("Open Object"))
	{
		FTBDebugLibrary::OpenObjectWindow(Object);
	}

	// Components are owned by their actor. Actors are owned by whatever was set as their owner.
	AActor* Owner = Actor;
	if (Object == Actor)
	{
		Owner = IsValid(Actor) ? Actor->GetOwner() : nullptr;
	}

	if (IsValid(Owner) && ImGui::MenuItem("Open Owner"))
	{
		FTBDebugLibrary::OpenObjectWindow(Owner);
	}

	if (IsValid(Object) && IsValid(Function) && ImGui::MenuItem("Open Function"))
	{
		FTBDebugLibrary::OpenFunctionWindow(Object, Function);
	}
}

void UTBDebugWindow_Net::DrawRPCSummary(const UTBDebugNetManager* InNetManager)
{
	/// @brief The totals of one function.
	struct FSummary
	{
		ETBDebugRPCDirection Direction = ETBDebugRPCDirection::ClientToServer;
		int32 Count = 0;
		int64 Size = 0;
	};

	const TArray<FTBDebugRPCEntry>& RPCs = InNetManager->GetRPCs();
	const FString SearchString = RPCSearchFilter.ToString();

	TMap<FString, FSummary> Summaries;
	for (const FTBDebugRPCEntry& RPC : RPCs)
	{
		const bool bPassesDirection = RPCDirectionFilter.IsEmpty() || RPCDirectionFilter.Contains(RPC.Direction);
		if (bPassesDirection && (SearchString.IsEmpty() || RPC.FunctionName.Contains(SearchString)))
		{
			FSummary& Summary = Summaries.FindOrAdd(RPC.FunctionName);
			Summary.Direction = RPC.Direction;
			Summary.Size += RPC.Size;
			++Summary.Count;
		}
	}

	Summaries.ValueSort([] (const FSummary& First, const FSummary& Second)
	{
		return First.Size > Second.Size;
	});

	if (!ImGui::BeginTable("##RPCSummaryTable", 6, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("Function", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.3f);
	ImGui::TableSetupColumn("Direction", ImGuiTableColumnFlags_WidthStretch, 0.2f);
	ImGui::TableSetupColumn("Calls", ImGuiTableColumnFlags_WidthStretch, 0.1f);
	ImGui::TableSetupColumn("Calls Per Second", ImGuiTableColumnFlags_WidthStretch, 0.15f);
	ImGui::TableSetupColumn("Total Size", ImGuiTableColumnFlags_WidthStretch, 0.13f);
	ImGui::TableSetupColumn("Average Size", ImGuiTableColumnFlags_WidthStretch, 0.13f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	const double Duration = RPCs.Num() > 1 ? FMath::Max(RPCs.Last().Time - RPCs[0].Time, 1.0) : 1.0;
	for (const TPair<FString, FSummary>& Summary : Summaries)
	{
		ImGui::TableNextRowFirstColumn();
		ImGui::TextUnformatted(TCHAR_TO_UTF8(*Summary.Key));

		if (ImGui::TableNextColumn())
		{
			DrawRPCDirection(Summary.Value.Direction);
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%d", Summary.Value.Count);
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%.1f", Summary.Value.Count / Duration);
		}

		if (ImGui::TableNextColumn())
		{
			FTBDebugWidgetLibrary::DrawMemoryText(Summary.Value.Size);
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%lld B", Summary.Value.Size / Summary.Value.Count);
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Net::DrawRPCDetails(const FTBDebugRPCEntry& InRPC)
{
	ImGui::Text("%s  %s > %s", TCHAR_TO_UTF8(*InRPC.FunctionName), TCHAR_TO_UTF8(*InRPC.From), TCHAR_TO_UTF8(*InRPC.To));
	ImGui::SameLine();
	ImGui::TextDisabled("%s, %.3f (s), %d B%s", TCHAR_TO_UTF8(*InRPC.ObjectName), InRPC.Time, InRPC.Size, InRPC.bDropped ? ", dropped" : "");

	if (!InRPC.Data.IsValid() || !InRPC.Data->IsValid())
	{
		ImGui::TextDisabled("Turn on Options > Capture Data to keep the parameters of new RPCs.");
		return;
	}

	TArray<const FProperty*> Parameters;
	for (TFieldIterator<FProperty> PropertyIt(InRPC.Data->GetStruct()); PropertyIt; ++PropertyIt)
	{
		if (PropertyIt->HasAnyPropertyFlags(CPF_Parm) && !PropertyIt->HasAnyPropertyFlags(CPF_ReturnParm))
		{
			Parameters.Add(*PropertyIt);
		}
	}

	if (Parameters.IsEmpty())
	{
		ImGui::TextDisabled("No parameters.");
		return;
	}

	if (!ImGui::BeginTable("##RPCDetailsTable", 3, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.25f);
	ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 0.25f);
	ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.5f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	for (const FProperty* const Parameter : Parameters)
	{
		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("%s", TCHAR_TO_UTF8(*Parameter->GetName()));

		ImGui::TableNextColumn();
		ImGui::TextAligned("%s", TCHAR_TO_UTF8(*Parameter->GetCPPType()));

		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		FTBDebugPropertyLibrary::DrawProperty(Parameter, InRPC.Data->GetStructMemory(), nullptr, true);
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Net::DrawTestingTab()
{
	UTBDebugNetManager* const NetManager = FTBDebugLibrary::GetNetManager();
	if (!IsValid(NetManager))
	{
		return;
	}

	const UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld) || !IsValid(CurrentWorld->GetNetDriver()))
	{
		ImGui::TextDisabled("No net driver.");

		// The test could have closed the connection, so still show its results.
		DrawRPCTestResult(NetManager);
		return;
	}

	// Update the list when players join or leave, as it changes what can be sent.
	const uint32 PlayersHash = GetNetPlayersHash(CurrentWorld->GetNetDriver());
	if (RPCFunctionWorldWeak != CurrentWorld || RPCFunctionPlayersHash != PlayersHash)
	{
		RPCFunctionPlayersHash = PlayersHash;
		BuildRPCFunctionList();
	}

	if (ImGui::BeginMenuBar())
	{
		if (ImGui::MenuItem(ICON_FA_ARROWS_ROTATE "###RefreshRPCFunctions"))
		{
			BuildRPCFunctionList();
		}

		ImGui::HoveredTooltip("Refresh");

		ImGui::SetNextItemSpan();
		RPCFunctionSearchFilter.Draw();

		ImGui::EndMenuBar();
	}

	const bool bDrawTest = RPCTest.ObjectWeak.IsValid() && RPCTest.FunctionWeak.IsValid();
	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	const float TestHeight = bDrawTest ? AvailableHeight * RPCTestHeightRatio : 0.0f;
	DrawRPCFunctionTable(AvailableHeight - TestHeight);
	if (bDrawTest)
	{
		ImGui::VerticalSplitter("##RPCTestSplitter", AvailableHeight, RPCTestHeightRatio);

		if (ImGui::BeginChild("##RPCTest"))
		{
			DrawRPCTest(NetManager);
		}

		ImGui::EndChild();
	}
}

void UTBDebugWindow_Net::DrawRPCFunctionTable(float InHeight)
{
	if (!ImGui::BeginTable("##RPCFunctionsTable", 5, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY, ImVec2(0.0f, InHeight)))
	{
		return;
	}

	ImGui::TableSetupColumn("Function", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.35f);
	ImGui::TableSetupColumn("Object", ImGuiTableColumnFlags_WidthStretch, 0.35f);
	ImGui::TableSetupColumn("Sent To", ImGuiTableColumnFlags_WidthStretch, 0.12f);
	ImGui::TableSetupColumn("Reliable", ImGuiTableColumnFlags_WidthStretch, 0.08f);
	ImGui::TableSetupColumn("Validated", ImGuiTableColumnFlags_WidthStretch, 0.1f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	const FString SearchString = RPCFunctionSearchFilter.ToString();

	TArray<int32> VisibleRows;
	VisibleRows.Reserve(RPCFunctionEntries.Num());
	for (int32 EntryIdx = 0; EntryIdx < RPCFunctionEntries.Num(); ++EntryIdx)
	{
		const FTBDebugRPCFunctionEntry& FunctionEntry = RPCFunctionEntries[EntryIdx];
		const bool bExists = FunctionEntry.ObjectWeak.IsValid() && FunctionEntry.FunctionWeak.IsValid();
		if (bExists && (SearchString.IsEmpty() || FunctionEntry.FunctionName.Contains(SearchString) || FunctionEntry.ObjectName.Contains(SearchString)))
		{
			VisibleRows.Add(EntryIdx);
		}
	}

	ImGuiListClipper Clipper;
	Clipper.Begin(VisibleRows.Num());
	while (Clipper.Step())
	{
		for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
		{
			const FTBDebugRPCFunctionEntry& FunctionEntry = RPCFunctionEntries[VisibleRows[RowIdx]];
			UFunction* const Function = FunctionEntry.FunctionWeak.Get();

			IMGUI_ID_SCOPE(VisibleRows[RowIdx]);

			ImGui::TableNextRowFirstColumn();

			const bool bSelected = RPCTest.ObjectWeak == FunctionEntry.ObjectWeak && RPCTest.FunctionWeak == FunctionEntry.FunctionWeak;
			if (ImGui::Selectable("##FunctionSelectable", bSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap))
			{
				if (bSelected)
				{
					RPCTest.ObjectWeak = nullptr;
					RPCTest.FunctionWeak = nullptr;
					RPCTest.Params = nullptr;
				}
				else
				{
					RPCTest.ObjectWeak = FunctionEntry.ObjectWeak;
					RPCTest.FunctionWeak = FunctionEntry.FunctionWeak;
					RPCTest.Params = MakeShared<FStructOnScope>(Function);
				}
			}

			ImGui::SameLine();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*FunctionEntry.FunctionName));

			if (ImGui::TableNextColumn())
			{
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*FunctionEntry.ObjectName));
			}

			const bool bServerRPC = Function->HasAnyFunctionFlags(FUNC_NetServer);
			if (ImGui::TableNextColumn())
			{
				const char* ReceiverName = "Client";
				if (bServerRPC)
				{
					ReceiverName = "Server";
				}
				else if (Function->HasAnyFunctionFlags(FUNC_NetMulticast))
				{
					ReceiverName = "Everyone";
				}

				ImGui::TextUnformatted(ReceiverName);
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextUnformatted(Function->HasAnyFunctionFlags(FUNC_NetReliable) ? "Yes" : "No");
			}

			if (ImGui::TableNextColumn())
			{
				// Only RPCs that are sent to the server can have validation.
				if (Function->HasAnyFunctionFlags(FUNC_NetValidate))
				{
					ImGui::TextUnformatted("Yes");
				}
				else if (bServerRPC)
				{
					ImGui::TextColored(ImGui::ToImVec4(FColor(255, 190, 60)), "No");
					ImGui::HoveredTooltip("Has no WithValidation, so check that the function itself rejects bad values.");
				}
			}
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Net::DrawRPCTest(UTBDebugNetManager* InNetManager)
{
	UFunction* const Function = RPCTest.FunctionWeak.Get();
	const bool bTesting = InNetManager->IsTestingRPC();

	ImGui::Spacing(2);
	ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ToImVec4(bTesting ? FColor(255, 90, 90) : FColor(90, 210, 110)));
	const bool bPressed = ImGui::Button(bTesting ? ICON_FA_SQUARE "###Test" : ICON_FA_PLAY "###Test", ImVec2(ImGui::GetFrameHeight(), 0.0f));
	ImGui::PopStyleColor();
	ImGui::HoveredTooltip("%s", bTesting ? "Stop" : "Start sending");
	if (bPressed && bTesting)
	{
		InNetManager->StopRPCTest("Stopped.");
	}
	else if (bPressed)
	{
		InNetManager->StartRPCTest(RPCTest);
	}

	ImGui::SameLine();
	ImGui::TextAligned("%s", TCHAR_TO_UTF8(*Function->GetName()));

	DrawRPCTestResult(InNetManager);

	IMGUI_DISABLE_CONDITION_SCOPE(bTesting);

	ImGui::SeparatorText("Settings");
	if (ImGui::BeginTable("##RPCTestTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		auto DrawFloatRow = [] (const char* InLabel, const char* InID, float& OutValue, float InSpeed, float InMax, const char* InFormat, const char* InTooltip)
		{
			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("%s", InLabel);
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			ImGui::DragFloat(InID, &OutValue, InSpeed, 0.0f, InMax, InFormat, ImGuiSliderFlags_AlwaysClamp);
			ImGui::HoveredTooltip("%s", InTooltip);
		};

		DrawFloatRow("Sends Per Second", "##Rate", RPCTest.Rate, 1.0f, 100000.0f, "%.0f", "How many times the RPC is sent each second.");
		DrawFloatRow("Increase Per Second", "##RateIncrease", RPCTest.RateIncrease, 1.0f, 10000.0f, "%.0f", "Added to the sends each second, to find how many the server can take.");
		DrawFloatRow("Duration", "##Duration", RPCTest.Duration, 0.1f, 3600.0f, "%.1f (s)", "Zero runs until it is stopped.");
		DrawFloatRow("Stop Below Server FPS", "##MinServerFrameRate", RPCTest.MinServerFrameRate, 0.5f, 1000.0f, "%.0f", "Stops once the server is slower than this. Zero never stops it.");

		bool bFloodDetection = false;
		GConfig->GetBool(TEXT("GameNetDriver RPCDoSDetection"), TEXT("bRPCDoSDetection"), bFloodDetection, GEngineIni);
		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Engine Flood Detection");
		ImGui::TableNextColumn();
		ImGui::TextAligned("%s", bFloodDetection ? "On" : "Off");
		ImGui::HoveredTooltip("The engine can limit and kick players that flood the server with RPCs.\nSet bRPCDoSDetection=true under [GameNetDriver RPCDoSDetection] in DefaultEngine.ini to turn it on.");

		ImGui::EndTable();
	}

	if (Function->HasAnyFunctionFlags(FUNC_NetReliable))
	{
		ImGui::TextDisabled("Reliable. Sending more than %d before they are received closes the connection.", static_cast<int32>(RELIABLE_BUFFER));
	}

	if (RPCTest.Params.IsValid() && RPCTest.Params->IsValid())
	{
		FTBDebugWidgetLibrary::DrawFunctionPanel(Function, RPCTest.Params->GetStructMemory());
	}
}

void UTBDebugWindow_Net::DrawRPCTestResult(const UTBDebugNetManager* InNetManager)
{
	const FTBDebugRPCTestResult& Result = InNetManager->GetRPCTestResult();
	if (Result.Time <= 0.0f || !ImGui::BeginTable("##RPCTestResultTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

	DrawDetailsRow("Result", InNetManager->IsTestingRPC() ? FString("Running") : Result.EndReason);
	DrawDetailsRow("Sent", FString::Printf(TEXT("%d in %.1f (s), %.0f a second"), Result.NumSent, Result.Time, Result.Rate));
	DrawDetailsRow("Server Frame Rate", FString::Printf(TEXT("%.1f before, %.1f at its lowest"), Result.StartServerFrameRate, Result.LowestServerFrameRate));
	if (Result.HighestPing > 0.0f)
	{
		DrawDetailsRow("Ping", FString::Printf(TEXT("%.0f (ms) before, %.0f (ms) at its highest"), Result.StartPing, Result.HighestPing));
	}

	DrawDetailsRow("Most Sent", FString::Printf(TEXT("%.1f KB/s"), Result.HighestOutRate));

	ImGui::EndTable();
}

void UTBDebugWindow_Net::BuildRPCFunctionList()
{
	RPCFunctionEntries.Empty();
	RPCFunctionWorldWeak = GetWorld();

	UWorld* const CurrentWorld = GetWorld();
	const UNetDriver* const NetDriver = IsValid(CurrentWorld) ? CurrentWorld->GetNetDriver() : nullptr;
	if (!IsValid(NetDriver))
	{
		return;
	}

	const bool bIsServer = NetDriver->IsServer();
	auto AddFunctions = [this, bIsServer] (UObject* InObject, const AActor* InActor)
	{
		// Skip the debugger's own RPCs, as testing them wouldn't be useful.
		if (InObject->IsA<UTBDebugServerLiaisonComponent>())
		{
			return;
		}

		// Server and client RPCs need an actor that is owned by a client. Anything that's replicated can multicast.
		const bool bHasConnection = IsValid(InActor->GetNetConnection());
		for (TFieldIterator<UFunction> FunctionIt(InObject->GetClass()); FunctionIt; ++FunctionIt)
		{
			const bool bServerRPC = FunctionIt->HasAnyFunctionFlags(FUNC_NetServer);
			const bool bClientRPC = FunctionIt->HasAnyFunctionFlags(FUNC_NetClient);
			const bool bMulticastRPC = FunctionIt->HasAnyFunctionFlags(FUNC_NetMulticast);
			const bool bCanSend = bIsServer ? bMulticastRPC || (bClientRPC && bHasConnection) : bServerRPC && bHasConnection;
			if (bCanSend)
			{
				RPCFunctionEntries.Add({
					.FunctionName = FunctionIt->GetName(),
					.ObjectName = InObject == InActor ? InActor->GetName() : FString::Printf(TEXT("%s.%s"), *InActor->GetName(), *InObject->GetName()),
					.ObjectWeak = InObject,
					.FunctionWeak = *FunctionIt });
			}
		}
	};

	for (TActorIterator<AActor> ActorIt(CurrentWorld); ActorIt; ++ActorIt)
	{
		AActor* const Actor = *ActorIt;
		// Check the remote role instead of bReplicates, as player controllers aren't marked as replicated on clients.
		if (Actor->GetRemoteRole() == ROLE_None)
		{
			continue;
		}

		AddFunctions(Actor, Actor);
		for (UActorComponent* const Component : Actor->GetComponents())
		{
			if (IsValid(Component) && Component->GetIsReplicated())
			{
				AddFunctions(Component, Actor);
			}
		}
	}

	RPCFunctionEntries.Sort([] (const FTBDebugRPCFunctionEntry& First, const FTBDebugRPCFunctionEntry& Second)
	{
		return First.FunctionName != Second.FunctionName ? First.FunctionName < Second.FunctionName : First.ObjectName < Second.ObjectName;
	});
}

void UTBDebugWindow_Net::DrawEmulationTab()
{
	UTBDebugNetManager* const NetManager = FTBDebugLibrary::GetNetManager();
	if (!IsValid(NetManager))
	{
		return;
	}
	
	// Edit a copy of the settings, so that the net driver only gets ones that have been validated.
	FPacketSimulationSettings Settings = NetManager->GetEmulationSettings();
	bool bModified = false;

	if (ImGui::BeginMenuBar())
	{
		if (ImGui::BeginMenu("Options"))
		{
			ImGui::AlignTextToFramePadding();
			if (ImGui::BeginMenu("Profiles"))
			{
				for (const FNetworkEmulationProfileDescription& Profile : GetDefault<UNetworkSettings>()->NetworkEmulationProfiles)
				{
					ImGui::AlignTextToFramePadding();
					if (ImGui::MenuItem(TCHAR_TO_UTF8(*Profile.ProfileName)))
					{
						bModified |= Settings.LoadEmulationProfile(*Profile.ProfileName);
					}

					ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*Profile.ToolTip));
				}

				ImGui::EndMenu();
			}

			ImGui::AlignTextToFramePadding();
			if (ImGui::MenuItem("Reset"))
			{
				NetManager->ResetEmulation();
				Settings = NetManager->GetEmulationSettings();
			}

			ImGui::HoveredTooltip("Turn off everything that is emulated.");

			ImGui::EndMenu();
		}

		ImGui::EndMenuBar();
	}

	auto DrawValueRow = [&bModified] (const char* InLabel, int32& OutValue, int32 InMax, const char* InFormat, const char* InTooltip)
	{
		IMGUI_ID_SCOPE(InLabel);

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("%s", InLabel);
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		bModified |= ImGui::DragInt("##Value", &OutValue, 1.0f, 0, InMax, InFormat, ImGuiSliderFlags_AlwaysClamp);
		ImGui::HoveredTooltip("%s", InTooltip);
	};

	constexpr int32 MaxTime = 5000;
	constexpr int32 MaxFrames = 100;
	constexpr int32 MaxPacketSize = 2048;

	// Use two resizable columns for the outgoing and incoming settings.
	if (!ImGui::BeginTable("##EmulationLayout", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV))
	{
		return;
	}
	
	ImGui::TableNextRowFirstColumn();
	ImGui::SeparatorText("Outgoing");
	if (ImGui::BeginTable("##OutgoingTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		DrawValueRow("Lag", Settings.PktLag, MaxTime, "%d ms", "Added to every packet.");
		{
			IMGUI_DISABLE_CONDITION_SCOPE(Settings.PktLag == 0);
			DrawValueRow("Lag Variance", Settings.PktLagVariance, MaxTime, "\xc2\xb1%d ms", "How far the lag of each packet is from Lag. Needs Lag to be set.");
		}

		DrawValueRow("Lag Min", Settings.PktLagMin, MaxTime, "%d ms", "Each packet is given a lag between Lag Min and Lag Max.");
		DrawValueRow("Lag Max", Settings.PktLagMax, MaxTime, "%d ms", "Each packet is given a lag between Lag Min and Lag Max.");
		DrawValueRow("Jitter", Settings.PktJitter, MaxTime, "%d ms", "How far the lag jumps between one packet and the next.");
		DrawValueRow("Loss", Settings.PktLoss, 100, "%d%%", "Share of packets that are lost.");
		DrawValueRow("Loss Min Size", Settings.PktLossMinSize, MaxPacketSize, "%d bytes", "Only packets larger than this are lost.");
		DrawValueRow("Loss Max Size", Settings.PktLossMaxSize, MaxPacketSize, Settings.PktLossMaxSize == 0 ? "No limit" : "%d bytes", "Only packets smaller than this are lost.");
		DrawValueRow("Duplicate", Settings.PktDup, 100, "%d%%", "Share of packets that are sent twice.");
		DrawValueRow("Frame Delay", Settings.PktFrameDelay, MaxFrames, "%d frames", "Packets are held for this many frames.");
		DrawValueRow("Buffer Bloat", Settings.PktBufferBloatInMS, MaxTime, "%d ms", "Lag that builds up as more is sent, like a full router.");

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Out Of Order");
		ImGui::TableNextColumn();
		bool bOutOfOrder = Settings.PktOrder != 0;
		if (ImGui::Checkbox("##OutOfOrder", &bOutOfOrder))
		{
			Settings.PktOrder = bOutOfOrder ? 1 : 0;
			bModified = true;
		}

		ImGui::HoveredTooltip("Packets are sent in a random order. The lag settings are not used while this is on.");

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Drop Unreliable RPCs");
		ImGui::TableNextColumn();
		bool bDropRPCs = NetManager->IsDroppingUnreliableRPCs();
		if (ImGui::Checkbox("##DropUnreliableRPCs", &bDropRPCs))
		{
			NetManager->SetDropUnreliableRPCs(bDropRPCs);
		}

		ImGui::HoveredTooltip("Drops %.0f%% of the unreliable RPCs in every direction.", UTBDebugNetManager::DropShare * 100.0f);

		ImGui::EndTable();
	}
	
	ImGui::TableNextColumn();
	ImGui::SeparatorText("Incoming");
	if (ImGui::BeginTable("##IncomingTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		DrawValueRow("Lag Min", Settings.PktIncomingLagMin, MaxTime, "%d ms", "Each packet is given a lag between Lag Min and Lag Max.");
		DrawValueRow("Lag Max", Settings.PktIncomingLagMax, MaxTime, "%d ms", "Each packet is given a lag between Lag Min and Lag Max.");
		DrawValueRow("Loss", Settings.PktIncomingLoss, 100, "%d%%", "Share of packets that are lost.");
		DrawValueRow("Frame Delay", Settings.PktIncomingFrameDelay, MaxFrames, "%d frames", "Packets are held for this many frames.");
		DrawValueRow("Buffer Bloat", Settings.PktIncomingBufferBloatInMS, MaxTime, "%d ms", "Lag that builds up as more is received, like a full router.");

		ImGui::EndTable();
	}

	ImGui::EndTable();

	if (bModified)
	{
		NetManager->SetEmulationSettings(Settings);
	}
}
#endif
