// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Managers/TBDebugNetManager.h"
#include "Windows/TBDebugWindow_Base.h"
#include "Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugWindow_Net.generated.h"

class UNetDriver;

/// @brief A function that can be sent as an RPC from here, listed in the testing tab.
struct FTBDebugRPCFunctionEntry
{
	FString FunctionName = "";
	FString ObjectName = "";
	TWeakObjectPtr<UObject> ObjectWeak = nullptr;
	TWeakObjectPtr<UFunction> FunctionWeak = nullptr;
};

/// @brief Shows detailed network information during an active net connection.
/// @note This window is disabled when in standalone mode.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Net : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Net();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	virtual bool IsWindowEnabled() const override;
	virtual void OnWindowRemoved() override;
	/// End UTBDebugWindow Override
	
protected:
	
	/// Begin UTBDebugWindow Override
	virtual void Registered() override;
	/// End UTBDebugWindow Override

	/// @brief Draw the local player's connection to the server, with a graph of it.
	void DrawClientTab();

	/// @brief Draw the state of the server, which it replicates to its clients.
	void DrawServerTab();

	/// @brief Draw every connection this machine has, with a calculator for the bandwidth of a server.
	void DrawConnectionTab();

	/// @brief Draw the table of connections.
	void DrawConnectionsTable(const UNetDriver* InNetDriver, float InHeight);

	/// @brief Draw what a server would use for a number of players, from what the current ones use.
	void DrawBandwidthCalculator();

	/// @brief Average what the server sends to and receives from each player.
	void UpdateBandwidthAverages(const UNetDriver* InNetDriver);

#if !UE_BUILD_SHIPPING
	/// @brief Draw the RPCs sent by this process, and the data of the selected one.
	void DrawRPCTab();

	/// @brief Draw the RPC tab's record button, options, filter and search bar.
	void DrawRPCMenuBar(UTBDebugNetManager* InNetManager);

	/// @brief Draw the table of recorded RPCs.
	void DrawRPCTable(UTBDebugNetManager* InNetManager, float InHeight);

	/// @brief Draw the right click menu of a recorded RPC.
	void DrawRPCMenu(const UTBDebugNetManager* InNetManager, const FTBDebugRPCEntry& InRPC);

	/// @brief Draw the totals of each function that was recorded.
	void DrawRPCSummary(const UTBDebugNetManager* InNetManager);

	/// @brief Draw everything that is known about a recorded RPC.
	void DrawRPCDetails(const FTBDebugRPCEntry& InRPC);

	/// @brief Draw the RPCs that can be sent from here, and the test of the selected one.
	void DrawTestingTab();

	/// @brief Draw the table of RPCs that can be sent from here.
	void DrawRPCFunctionTable(float InHeight);

	/// @brief Draw the settings of the RPC test, its parameters and its results.
	void DrawRPCTest(UTBDebugNetManager* InNetManager);

	/// @brief Draw what happened in the running RPC test, or in the last one.
	void DrawRPCTestResult(const UTBDebugNetManager* InNetManager);

	/// @brief Will clear then populate the functions that can be sent as an RPC from here.
	void BuildRPCFunctionList();

	/// @brief Draw the emulation of a bad connection.
	void DrawEmulationTab();
#endif
	
private:

	/// Share of the height given to the graph in the client tab.
	float GraphHeightRatio = 0.5f;

#pragma region Calculator

	/// Share of the height given to the calculator in the connection tab.
	float CalculatorHeightRatio = 0.6f;

	/// Bytes per second the server sends to each player.
	float UploadPerPlayer = 0.0f;

	/// Bytes per second the server receives from each player.
	float DownloadPerPlayer = 0.0f;

	/// Seconds the bytes sent and received are averaged over.
	float AverageSeconds = 10.0f;

	/// True once the averages have a first value to start from.
	bool bHasAverages = false;

	/// If true, the bytes for each player follow the current connections, otherwise they are set by hand.
	bool bUseLiveAverages = true;

	int32 ProjectedPlayers = 16;
	float HoursPerDay = 24.0f;
	float CostPerGB = 0.0f;

#pragma endregion
	
#if !UE_BUILD_SHIPPING
#pragma region RPC

	FTBDebugWidget_SearchBar RPCSearchFilter;

	/// Directions that are listed, all of them when empty.
	TSet<ETBDebugRPCDirection> RPCDirectionFilter;

	/// ID of the RPC shown under the table, zero for none.
	uint32 SelectedRPCID = 0;

	/// True until the RPC that was just picked has been scrolled into view.
	bool bScrollToSelectedRPC = false;

	/// Share of the height given to the details of the selected RPC.
	float RPCDetailsHeightRatio = 0.4f;

	/// If true, the totals of each function are listed instead of every RPC.
	bool bShowRPCSummary = false;

#pragma endregion

#pragma region Testing

	TArray<FTBDebugRPCFunctionEntry> RPCFunctionEntries;
	FTBDebugWidget_SearchBar RPCFunctionSearchFilter;

	/// World the functions were gathered from.
	TWeakObjectPtr<UWorld> RPCFunctionWorldWeak = nullptr;

	/// Players there were when the functions were gathered.
	uint32 RPCFunctionPlayersHash = 0;

	/// The RPC that is picked in the table, with its parameters and settings.
	FTBDebugRPCTest RPCTest;

	/// Share of the height given to the test of the selected RPC.
	float RPCTestHeightRatio = 0.6f;

#pragma endregion
#endif
};
