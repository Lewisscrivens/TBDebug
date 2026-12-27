// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include "TBDebugWatchManager.generated.h"

/// @brief A watched property as it is saved in the config.
USTRUCT()
struct FTBDebugSavedWatchProperty
{
	GENERATED_BODY()

	/// Path the owner is found by, relative to its world when it is part of one.
	UPROPERTY(Config)
	FString OwnerPath = "";

	/// Property names from the owner down to the watched property, separated by dots.
	UPROPERTY(Config)
	FString PropertyPath = "";
	
	/// If true, the value is recorded once the watch is loaded.
	UPROPERTY(Config)
	bool bRecord = false;
};

/// @brief A named group of watched properties as it is saved in the config.
USTRUCT()
struct FTBDebugSavedWatchGroup
{
	GENERATED_BODY()

	bool operator==(const FString& InName) const
	{
		return Name == InName;
	}

	/// Name the group is saved, loaded and deleted by.
	UPROPERTY(Config)
	FString Name = "";

	UPROPERTY(Config)
	TArray<FTBDebugSavedWatchProperty> Properties;
};

/// @brief A value that a watched property was changed to.
struct FTBDebugWatchRecord
{
	/// Seconds since the engine started.
	double Time = 0.0;

	uint64 FrameNumber = 0;

	FString Value = "";
};

/// @brief The values a watched property has had while it was recorded.
struct FTBDebugWatchHistory
{
	/// Name of the owner and the path of the property, for when the watch is gone.
	FString Name = "";

	/// The values, oldest first.
	TArray<FTBDebugWatchRecord> Records;
};

/// @brief A property on an object that is being watched.
struct FTBDebugWatchProperty
{
	/// Object the property path starts from.
	TWeakObjectPtr<UObject> OwnerWeak = nullptr;

	/// Path the owner is found by when the watch is saved and loaded again.
	FString OwnerPath = "";

	/// Property names from the owner down to the watched property, separated by dots.
	FString PropertyPath = "";

	/// Values that were recorded, null until the property is recorded.
	/// @note Shared with the windows that show it, so they stay open when the watch is removed.
	TSharedPtr<FTBDebugWatchHistory> History = nullptr;

	/// If true, the value is recorded each time it changes.
	bool bRecording = false;
};

/// @brief Holds the properties picked to be watched, which the watch window shows.
UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugWatchManager : public UObject
{
	GENERATED_BODY()

	friend class UTBDebugSubsystem;

public:

	/// @brief Start watching a property on an object, unless it is watched already.
	/// @param InOwner Object the property path starts from.
	/// @param InPropertyPath Property names from the owner down to the property, separated by dots.
	/// @param bRecord If true, the value is recorded too, also when it is watched already.
	/// @returns True if the property is watched after the call, false if it cannot be found.
	bool AddWatchProperty(UObject* InOwner, const FString& InPropertyPath, bool bRecord = false);

	/// @brief Stop watching the watch at the given index.
	void RemoveWatchProperty(int32 InWatchIndex);

	/// @brief Stop watching everything.
	void ClearWatchProperties();

	/// @brief Start or stop recording the value of the watch at the given index.
	void SetWatchRecording(int32 InWatchIndex, bool bRecord);

	/// @brief Forget the recorded values of the watch at the given index.
	void ClearWatchHistory(int32 InWatchIndex);

	/// @brief Write recorded values to a CSV file in Saved/TBDebug/Watches.
	/// @param OutFilePath Full path of the file that was written.
	/// @returns False if there are no values or the file could not be written.
	static bool ExportWatchHistory(const FTBDebugWatchHistory& InHistory, FString& OutFilePath);

	/// @brief Get everything being watched.
	const TArray<FTBDebugWatchProperty>& GetWatchProperties() const;

	/// @brief Find the owners that are gone again by the path they were watched at.
	/// @param InWorld World that the owners saved relative to a world are looked for in.
	void RefreshWatchProperties(UWorld* InWorld);

	/// @brief Save the current watches to the config as a group.
	/// @param InGroupName Name of the group, an empty name saves to the default group.
	/// @note Saving with the name of an existing group overwrites it.
	void SaveWatchGroup(const FString& InGroupName);

	/// @brief Add a saved group to the current watches, logging a warning for each watch that cannot be found.
	/// @param InWorld World that the owners saved relative to a world are looked for in.
	void LoadWatchGroup(const FString& InGroupName, UWorld* InWorld);

	/// @brief Delete a saved group from the config.
	void DeleteSavedWatchGroup(const FString& InGroupName);

	/// @brief Delete every saved group from the config.
	void ClearSavedWatchGroups();

	/// @brief Get the names of the groups saved in the config.
	TArray<FString> GetSavedWatchGroupNames() const;

	/// @brief Find the property a watch points at.
	/// @param OutProperty The watched property.
	/// @param OutContainer The memory that holds the watched property.
	/// @returns False if the owner is gone or the path does not lead to a property.
	static bool ResolveWatchProperty(const FTBDebugWatchProperty& InWatch, const FProperty*& OutProperty, void*& OutContainer);

	/// @brief Find the owner of a watch by the path it was watched at.
	/// @param InWorld World that an owner saved relative to a world is looked for in.
	/// @returns Null if no object is found at the path.
	static UObject* FindWatchOwner(UWorld* InWorld, const FString& InOwnerPath);

	/// Number of values each watch keeps while it is recorded.
	UPROPERTY(Config)
	int32 MaxRecordHistory = 10000;

private:

	/// @brief Read the saved groups from the config and start recording.
	void Initialize();

	/// @brief Record the values that have changed.
	void Tick(float DeltaSeconds);

	TArray<FTBDebugWatchProperty> WatchProperties;

	/// Groups of watches saved so they can be loaded again in a later play session.
	UPROPERTY(Config)
	TArray<FTBDebugSavedWatchGroup> SavedWatchGroups;
};
