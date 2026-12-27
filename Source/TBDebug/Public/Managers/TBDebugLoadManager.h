// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <HAL/CriticalSection.h>
#include <UObject/Object.h>

#include "TBDebugLoadManager.generated.h"

/// @brief How a package was asked for.
UENUM()
enum class ETBDebugLoadType : uint8
{
	Sync, 	/// Blocks the game thread until it is loaded.
	Async 	/// Loads in the background.
};

/// @brief The state of a recorded load.
UENUM()
enum class ETBDebugLoadState : uint8
{
	Loading, 	/// Not finished yet.
	Loaded, 	/// Finished.
	InMemory, 	/// Was already loaded when it was asked for.
	NotFound 	/// Not in memory once loading was done, as it failed, was redirected or was unloaded again.
};

/// @brief A package that was asked for by code or by another asset.
struct FTBDebugLoadEntry
{
	FString PackageName = "";

	/// Blueprint functions that led to the load, empty if there were none.
	FString BlueprintCallStack = "";

	/// Addresses of the native functions that led to the load, innermost first.
	TArray<uint64> CallStack;

	/// Unique to each load, higher for newer ones.
	uint32 ID = 0;

	uint32 ThreadID = 0;
	uint64 FrameNumber = 0;

	/// Time the package was asked for, in seconds since the engine started.
	double StartTime = 0.0;

	/// Seconds the package took to load, with everything it needs.
	float LoadTime = 0.0f;

	ETBDebugLoadType Type = ETBDebugLoadType::Async;
	ETBDebugLoadState State = ETBDebugLoadState::Loading;
};

/// @brief Records every package that is loaded, with what asked for it.
/// @note Loads belong to the process, so in the editor they include the ones of other play sessions and of the editor.
UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugLoadManager : public UObject
{
	GENERATED_BODY()

	friend class UTBDebugSubsystem;

public:

	/// @brief Start or pause recording.
	void SetRecording(bool bRecord);

	/// @brief Returns true while loads are being recorded, false otherwise.
	bool IsRecording() const;

	/// @brief Get the recorded loads, oldest first.
	const TArray<FTBDebugLoadEntry>& GetLoads() const;

	/// @brief Forget every recorded load.
	void ClearLoads();

	/// If true, recording starts with the game, without the memory window ever being opened.
	UPROPERTY(Config)
	bool bRecordOnStart = true;

	/// Number of loads that are kept.
	UPROPERTY(Config)
	int32 HistoryLength = 4096;

private:

	/// @brief Read the config and start recording if it is set to.
	void Initialize();

	/// @brief Take the loads that were asked for since the last tick, and find the ones that have finished.
	void Tick(float DeltaSeconds);

	/// @brief Stop recording with the play session.
	void HandleShutdown();

	/// @brief Ran on the game thread when a package is about to be loaded while the game waits for it.
	void HandleSyncLoad(const FString& InPackageName);

	/// @brief Ran on any thread when a package is asked for, sync loads included.
	void HandleAsyncLoad(FStringView InPackageName);

	/// @brief Record a load along with what is asking for it.
	void AddLoad(const FString& InPackageName, ETBDebugLoadType InType);

	TArray<FTBDebugLoadEntry> Loads;

	/// Loads that were asked for since the last tick, from any thread.
	TArray<FTBDebugLoadEntry> NewLoads;
	FCriticalSection NewLoadsLock;
	uint32 LastLoadID = 0;

	/// The sync load that is about to be asked for as an async load by the engine, so it is not recorded twice.
	FString PendingSyncLoad = "";

	FDelegateHandle OnSyncLoadHandle;
	FDelegateHandle OnAsyncLoadHandle;
};
