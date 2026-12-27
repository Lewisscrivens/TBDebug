// Copyright Lewis Scrivens. All Rights Reserved.

#include "Managers/TBDebugLoadManager.h"

#include <HAL/PlatformStackWalk.h>
#include <Misc/CoreDelegates.h>
#include <Misc/ScopeLock.h>
#include <UObject/Package.h>
#include <UObject/Stack.h>
#include <UObject/UObjectGlobals.h>

#include "Subsystems/TBDebugSubsystem.h"

/// @brief Find a package that has finished loading.
static const UPackage* FindLoadedPackage(const FString& InPackageName)
{
	// Use the safe version, as this can be called while another package is being saved.
	const UPackage* const Package = static_cast<const UPackage*>(StaticFindObjectFastSafe(UPackage::StaticClass(), nullptr, FName(*InPackageName)));
	return IsValid(Package) && Package->IsFullyLoaded() ? Package : nullptr;
}

/// @brief Update a load that has not finished yet.
/// @param bLoadingDone True if nothing else is loading, so a package that is still missing has failed to load.
static void UpdateLoad(FTBDebugLoadEntry& OutLoad, bool bLoadingDone)
{
	if (OutLoad.State != ETBDebugLoadState::Loading)
	{
		return;
	}

	const UPackage* const Package = FindLoadedPackage(OutLoad.PackageName);
	if (IsValid(Package))
	{
		OutLoad.State = ETBDebugLoadState::Loaded;
		OutLoad.LoadTime = Package->GetLoadTime();
	}
	else if (bLoadingDone)
	{
		OutLoad.State = ETBDebugLoadState::NotFound;
	}
}

void UTBDebugLoadManager::Initialize()
{
	LoadConfig();
	SetRecording(bRecordOnStart);

	UTBDebugSubsystem* const DebugSubsystem = Cast<UTBDebugSubsystem>(GetOuter());
	if (IsValid(DebugSubsystem))
	{
		DebugSubsystem->OnTick().AddUObject(this, &ThisClass::Tick);
		DebugSubsystem->OnShutdown().AddUObject(this, &ThisClass::HandleShutdown);
	}
}

void UTBDebugLoadManager::Tick(float DeltaSeconds)
{
	// Check this before updating the loads, in case another load starts on a different thread in the meantime.
	const bool bLoadingDone = !IsAsyncLoading();
	for (FTBDebugLoadEntry& Load : Loads)
	{
		UpdateLoad(Load, bLoadingDone);
	}

	TArray<FTBDebugLoadEntry> AddedLoads;
	{
		FScopeLock Lock(&NewLoadsLock);
		Swap(AddedLoads, NewLoads);
	}

	for (FTBDebugLoadEntry& Load : AddedLoads)
	{
		// Sync loads block the game, so they have finished by now.
		UpdateLoad(Load, Load.Type == ETBDebugLoadType::Sync);
	}

	Loads.Append(MoveTemp(AddedLoads));

	const int32 NumToRemove = Loads.Num() - FMath::Max(HistoryLength, 0);
	if (NumToRemove > 0)
	{
		Loads.RemoveAt(0, NumToRemove);
	}
}

void UTBDebugLoadManager::HandleShutdown()
{
	SetRecording(false);
}

void UTBDebugLoadManager::SetRecording(bool bRecord)
{
	if (bRecord == IsRecording())
	{
		return;
	}

	if (bRecord)
	{
		OnSyncLoadHandle = FCoreDelegates::OnSyncLoadPackage.AddUObject(this, &ThisClass::HandleSyncLoad);
		OnAsyncLoadHandle = FCoreDelegates::GetOnAsyncLoadPackage().AddUObject(this, &ThisClass::HandleAsyncLoad);
	}
	else
	{
		FCoreDelegates::OnSyncLoadPackage.Remove(OnSyncLoadHandle);
		FCoreDelegates::GetOnAsyncLoadPackage().Remove(OnAsyncLoadHandle);
		OnSyncLoadHandle.Reset();
		OnAsyncLoadHandle.Reset();
		PendingSyncLoad.Empty();
	}
}

void UTBDebugLoadManager::HandleSyncLoad(const FString& InPackageName)
{
	PendingSyncLoad = InPackageName;
	AddLoad(InPackageName, ETBDebugLoadType::Sync);
}

void UTBDebugLoadManager::HandleAsyncLoad(FStringView InPackageName)
{
	// The engine also reports a sync load as an async load, so ignore the second one.
	const FString PackageName(InPackageName);
	if (IsInGameThread() && PendingSyncLoad == PackageName)
	{
		PendingSyncLoad.Empty();
		return;
	}

	AddLoad(PackageName, ETBDebugLoadType::Async);
}

void UTBDebugLoadManager::AddLoad(const FString& InPackageName, ETBDebugLoadType InType)
{
	// Only store the addresses here as it's fast. We look up the names when a load is selected.
	constexpr int32 MaxCallStackDepth = 48;
	uint64 CallStack[MaxCallStackDepth] = {};
	const uint32 CallStackDepth = FPlatformStackWalk::CaptureStackBackTrace(CallStack, MaxCallStackDepth);

	FTBDebugLoadEntry Load;
	Load.PackageName = InPackageName;
	Load.CallStack.Append(CallStack, FMath::Min<int32>(CallStackDepth, MaxCallStackDepth));
	Load.ThreadID = FPlatformTLS::GetCurrentThreadId();
	Load.FrameNumber = GFrameCounter;
	Load.StartTime = FPlatformTime::Seconds() - GStartTime;
	Load.Type = InType;

	if (IsInGameThread())
	{
		Load.BlueprintCallStack = FFrame::GetScriptCallstack(true);
		if (FindLoadedPackage(InPackageName))
		{
			Load.State = ETBDebugLoadState::InMemory;
		}
	}

	FScopeLock Lock(&NewLoadsLock);
	Load.ID = ++LastLoadID;
	NewLoads.Add(MoveTemp(Load));
}

void UTBDebugLoadManager::ClearLoads()
{
	Loads.Empty();
}

bool UTBDebugLoadManager::IsRecording() const
{
	return OnSyncLoadHandle.IsValid();
}

const TArray<FTBDebugLoadEntry>& UTBDebugLoadManager::GetLoads() const
{
	return Loads;
}
