// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Engine/NetDriver.h>
#include <UObject/Object.h>
#include <UObject/StructOnScope.h>

#include "TBDebugNetManager.generated.h"

struct FFrame;
struct FOutParmRec;

/// @brief Where an RPC is sent.
UENUM()
enum class ETBDebugRPCDirection : uint8
{
	ClientToServer UMETA(DisplayName = "Client > Server"), 	/// Sent by a client and ran on the server.
	ServerToClient UMETA(DisplayName = "Server > Client"), 	/// Sent by the server and ran on the owning client.
	Multicast 												/// Sent by the server and ran on every client.
};

ENUM_RANGE_BY_FIRST_AND_LAST(ETBDebugRPCDirection, ETBDebugRPCDirection::ClientToServer, ETBDebugRPCDirection::Multicast)

/// @brief An RPC that was sent by a net driver in this process.
struct FTBDebugRPCEntry
{
	/// Counts up with each RPC, so an entry can still be found once older ones are removed.
	uint32 ID = 0;

	/// Seconds since the application started.
	double Time = 0.0;

	/// Object the RPC was called on, which is a component or other subobject of the actor when it is not the actor.
	TWeakObjectPtr<UObject> ObjectWeak = nullptr;
	TWeakObjectPtr<AActor> ActorWeak = nullptr;
	TWeakObjectPtr<UFunction> FunctionWeak = nullptr;

	FString ObjectName = "";
	FString FunctionName = "";
	FString From = "";
	FString To = "";

	ETBDebugRPCDirection Direction = ETBDebugRPCDirection::ClientToServer;

	/// Estimated size of the parameters in bytes, which is not exact as many types are compressed when they are sent.
	int32 Size = 0;

	/// Copy of the parameters, only made while data is captured.
	TSharedPtr<FStructOnScope> Data = nullptr;

	bool bReliable = false;

	/// True when the RPC was dropped by the emulation settings, so it was never sent.
	bool bDropped = false;

	/// True when it was sent from this game instance, where the server and clients of a play in editor session can share a process.
	bool bSentLocally = false;
};

/// @brief An RPC test send.
struct FTBDebugRPCTest
{
	TWeakObjectPtr<UObject> ObjectWeak = nullptr;
	TWeakObjectPtr<UFunction> FunctionWeak = nullptr;

	/// Parameters that are sent.
	TSharedPtr<FStructOnScope> Params = nullptr;

	/// Number of times it is sent each second.
	float Rate = 30.0f;

	/// Added to the rate each second, to find how many the server can take.
	float RateIncrease = 0.0f;

	/// Seconds the test runs for, zero to run until it is stopped.
	float Duration = 10.0f;

	/// Stops the test once the server runs slower than this, zero to never stop it.
	float MinServerFrameRate = 0.0f;
};

/// @brief What happened while an RPC was tested.
struct FTBDebugRPCTestResult
{
	int32 NumSent = 0;

	/// Seconds the test has run for.
	float Time = 0.0f;

	/// Number of times it was being sent each second.
	float Rate = 0.0f;

	/// Frame rate of the server before the test.
	float StartServerFrameRate = 0.0f;

	/// Lowest frame rate of the server during the test.
	float LowestServerFrameRate = 0.0f;

	/// Ping in milliseconds before the test.
	float StartPing = 0.0f;

	/// Highest ping in milliseconds during the test.
	float HighestPing = 0.0f;

	/// Most KB this machine has sent in a second.
	float HighestOutRate = 0.0f;

	/// Why the test ended, empty while it runs.
	FString EndReason = "";
};

/// @brief Records, drops and tests RPCs, and keeps network emulation applied as net drivers come and go.
UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugNetManager : public UObject
{
	GENERATED_BODY()

	friend class UTBDebugSubsystem;

public:

	/// Begin UObject Override
	static void AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector);
	/// End UObject Override

	/// @brief Start or stop recording the RPCs sent by every net driver in this process.
	void SetRecordRPCs(bool bRecord);

	/// @brief Returns true while RPCs are being recorded, false otherwise.
	bool IsRecordingRPCs() const;

	/// @brief Get the recorded RPCs, oldest first.
	const TArray<FTBDebugRPCEntry>& GetRPCs() const;

	/// @brief Find a recorded RPC by its ID.
	/// @returns Null if it was never recorded or has been removed.
	const FTBDebugRPCEntry* FindRPC(uint32 InID) const;

	/// @brief Forget every recorded RPC.
	void ClearRPCs();

	/// @brief Returns true if a recorded RPC was sent from here and everything needed to send it again still exists, false otherwise.
	bool CanResendRPC(const FTBDebugRPCEntry& InEntry) const;

	/// @brief Send a recorded RPC again with the same parameters.
	void ResendRPC(const FTBDebugRPCEntry& InEntry) const;

	/// @brief Get the parameters of an RPC as text, such as Speed=600.0, bRun=True.
	static FString GetDataText(const FTBDebugRPCEntry& InEntry);

	/// @brief Start sending an RPC over and over.
	void StartRPCTest(const FTBDebugRPCTest& InTest);

	/// @brief Stop the RPC test.
	/// @param InReason Shown with the results as why the test ended.
	void StopRPCTest(const FString& InReason);

	/// @brief Returns true while an RPC is being tested, false otherwise.
	bool IsTestingRPC() const;

	/// @brief Get the results of the running test, or of the last one.
	const FTBDebugRPCTestResult& GetRPCTestResult() const;

	/// @brief Get the emulation settings of the net driver, or the ones to give it once there is one.
	FPacketSimulationSettings GetEmulationSettings() const;

	/// @brief Emulate a bad connection on this net driver, and any that replaces it.
	void SetEmulationSettings(const FPacketSimulationSettings& InSettings);

	/// @brief Turn off everything that is emulated.
	void ResetEmulation();

	/// @brief Set if a share of the unreliable RPCs sent by this process are dropped.
	void SetDropUnreliableRPCs(bool bDrop);

	/// @brief Returns true if a share of unreliable RPCs are dropped, false otherwise.
	bool IsDroppingUnreliableRPCs() const;

	/// Share of the unreliable RPCs that are dropped, the same as the engine's NetEmulation.DropAnyUnreliable.
	static constexpr float DropShare = 0.2f;

	/// If true, the parameters of each recorded RPC are kept so they can be looked at and sent again.
	UPROPERTY(Config)
	bool bCaptureRPCData = true;

	/// Number of RPCs that are kept.
	UPROPERTY(Config)
	int32 RPCBufferLength = 5000;

private:

	/// @brief Read the config and start ticking.
	void Initialize();

	void Tick(float DeltaSeconds);

	/// @brief Let go of the net drivers.
	void HandleShutdown();

	/// @brief Listen to every net driver in this process while RPCs are recorded or dropped, and to none otherwise.
	void UpdateHooks();

	void HandleSendRPC(AActor* InActor, UFunction* InFunction, void* InParameters, FOutParmRec* InOutParms, FFrame* InStack, UObject* InSubObject, bool& bOutBlockSendRPC, TWeakObjectPtr<UNetDriver> InNetDriverWeak);

	/// @brief Send the tested RPC as many times as are due and update its results.
	void UpdateRPCTest(float DeltaSeconds);

	/// @brief A net driver whose RPC hook is in use, with what was bound to it before.
	struct FHookedDriver
	{
		TWeakObjectPtr<UNetDriver> NetDriverWeak = nullptr;
		FOnSendRPC PreviousDelegate;
	};

	TArray<FHookedDriver> HookedDrivers;

	TArray<FTBDebugRPCEntry> RPCs;
	uint32 NextRPCID = 1;

	FTBDebugRPCTest RPCTest;
	FTBDebugRPCTestResult RPCTestResult;

	/// Part of a send that is left over from the last frame.
	float PendingSends = 0.0f;

	/// Average length of the server's frames in seconds while an RPC is tested.
	float ServerFrameTime = 0.0f;

	/// Emulation settings that were picked here, unset while the net driver is left with its own.
	TOptional<FPacketSimulationSettings> EmulationSettings;

	/// Net driver the emulation settings were last given to.
	TWeakObjectPtr<UNetDriver> EmulatedDriverWeak = nullptr;

	bool bRecordRPCs = false;
	bool bDropUnreliableRPCs = false;
	bool bTestingRPC = false;
};
