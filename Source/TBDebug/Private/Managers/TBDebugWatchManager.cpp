// Copyright Lewis Scrivens. All Rights Reserved.

#include "Managers/TBDebugWatchManager.h"

#include <Engine/World.h>
#include <Misc/FileHelper.h>
#include <Misc/Paths.h>
#include <UObject/UnrealType.h>

#include "Subsystems/TBDebugSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogTBDebugWatch, Log, All);

static const FString DefaultWatchGroupName = "Default";

static FString GetWatchOwnerPath(const UObject* InOwner)
{
	// The name of a play world changes between sessions, so store the path relative to it.
	const UWorld* const World = InOwner->GetWorld();
	return IsValid(World) && InOwner->IsIn(World) ? InOwner->GetPathName(World) : InOwner->GetPathName();
}

UObject* UTBDebugWatchManager::FindWatchOwner(UWorld* InWorld, const FString& InOwnerPath)
{
	// If the path starts with a package then it's a full path. Otherwise, it's relative to the world.
	if (InOwnerPath.StartsWith(TEXT("/")))
	{
		return StaticFindObject(UObject::StaticClass(), nullptr, *InOwnerPath);
	}

	return IsValid(InWorld) ? StaticFindObject(UObject::StaticClass(), InWorld, *InOwnerPath) : nullptr;
}

void UTBDebugWatchManager::Initialize()
{
	LoadConfig();

	UTBDebugSubsystem* const DebugSubsystem = Cast<UTBDebugSubsystem>(GetOuter());
	if (IsValid(DebugSubsystem))
	{
		DebugSubsystem->OnTick().AddUObject(this, &ThisClass::Tick);
	}
}

void UTBDebugWatchManager::Tick(float DeltaSeconds)
{
	for (const FTBDebugWatchProperty& Watch : WatchProperties)
	{
		const FProperty* Property = nullptr;
		void* Container = nullptr;
		if (!Watch.bRecording || !Watch.History.IsValid() || !ResolveWatchProperty(Watch, Property, Container))
		{
			continue;
		}

		FString Value;
		Property->ExportTextItem_InContainer(Value, Container, nullptr, Watch.OwnerWeak.Get(), PPF_None);

		TArray<FTBDebugWatchRecord>& Records = Watch.History->Records;
		if (!Records.IsEmpty() && Records.Last().Value == Value)
		{
			continue;
		}

		// Remove the oldest records in blocks, as removing them one at a time is slow.
		const int32 RecordLimit = FMath::Max(MaxRecordHistory, 1);
		if (Records.Num() >= RecordLimit + RecordLimit / 4)
		{
			Records.RemoveAt(0, Records.Num() - RecordLimit + 1, EAllowShrinking::No);
		}

		Records.Add({ .Time = FPlatformTime::Seconds() - GStartTime, .FrameNumber = GFrameCounter, .Value = MoveTemp(Value) });
	}
}

bool UTBDebugWatchManager::AddWatchProperty(UObject* InOwner, const FString& InPropertyPath, bool bRecord)
{
	FTBDebugWatchProperty NewWatch;
	NewWatch.OwnerWeak = InOwner;
	NewWatch.PropertyPath = InPropertyPath;

	const FProperty* Property = nullptr;
	void* Container = nullptr;
	if (!ResolveWatchProperty(NewWatch, Property, Container))
	{
		return false;
	}

	int32 WatchIndex = WatchProperties.IndexOfByPredicate([&NewWatch] (const FTBDebugWatchProperty& Watch)
	{
		return Watch.OwnerWeak == NewWatch.OwnerWeak && Watch.PropertyPath == NewWatch.PropertyPath;
	});

	if (WatchIndex == INDEX_NONE)
	{
		NewWatch.OwnerPath = GetWatchOwnerPath(InOwner);
		WatchIndex = WatchProperties.Add(NewWatch);
	}

	if (bRecord)
	{
		SetWatchRecording(WatchIndex, true);
	}

	return true;
}

void UTBDebugWatchManager::RemoveWatchProperty(int32 InWatchIndex)
{
	if (WatchProperties.IsValidIndex(InWatchIndex))
	{
		WatchProperties.RemoveAt(InWatchIndex);
	}
}

void UTBDebugWatchManager::SetWatchRecording(int32 InWatchIndex, bool bRecord)
{
	if (!WatchProperties.IsValidIndex(InWatchIndex))
	{
		return;
	}

	FTBDebugWatchProperty& Watch = WatchProperties[InWatchIndex];
	Watch.bRecording = bRecord;
	if (bRecord && !Watch.History.IsValid())
	{
		Watch.History = MakeShared<FTBDebugWatchHistory>();
		Watch.History->Name = FString::Printf(TEXT("%s.%s"), *GetNameSafe(Watch.OwnerWeak.Get()), *Watch.PropertyPath);
	}
}

void UTBDebugWatchManager::ClearWatchHistory(int32 InWatchIndex)
{
	if (WatchProperties.IsValidIndex(InWatchIndex) && WatchProperties[InWatchIndex].History.IsValid())
	{
		WatchProperties[InWatchIndex].History->Records.Empty();
	}
}

bool UTBDebugWatchManager::ExportWatchHistory(const FTBDebugWatchHistory& InHistory, FString& OutFilePath)
{
	if (InHistory.Records.IsEmpty())
	{
		UE_LOG(LogTBDebugWatch, Warning, TEXT("Cannot export %s as nothing is recorded!"), *InHistory.Name);
		return false;
	}

	FString Csv = "Time (s),Frame,Value";
	Csv += LINE_TERMINATOR;
	for (const FTBDebugWatchRecord& Record : InHistory.Records)
	{
		// Wrap the values in quotes, as structs contain commas.
		Csv += FString::Printf(TEXT("%.4f,%llu,\"%s\"%s"), Record.Time, Record.FrameNumber, *Record.Value.Replace(TEXT("\""), TEXT("\"\"")), LINE_TERMINATOR);
	}

	const FString FileName = FString::Printf(TEXT("%s_%s.csv"), *FPaths::MakeValidFileName(InHistory.Name, TEXT('_')),
		*FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	OutFilePath = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("TBDebug/Watches") / FileName);

	// Save as UTF-8 with a BOM so that Excel reads it correctly.
	if (!FFileHelper::SaveStringToFile(Csv, *OutFilePath, FFileHelper::EEncodingOptions::ForceUTF8))
	{
		UE_LOG(LogTBDebugWatch, Warning, TEXT("Failed to export %s to %s!"), *InHistory.Name, *OutFilePath);
		return false;
	}

	UE_LOG(LogTBDebugWatch, Display, TEXT("Exported %s to %s"), *InHistory.Name, *OutFilePath);
	return true;
}

void UTBDebugWatchManager::ClearWatchProperties()
{
	WatchProperties.Reset();
}

const TArray<FTBDebugWatchProperty>& UTBDebugWatchManager::GetWatchProperties() const
{
	return WatchProperties;
}

void UTBDebugWatchManager::RefreshWatchProperties(UWorld* InWorld)
{
	for (FTBDebugWatchProperty& Watch : WatchProperties)
	{
		if (!Watch.OwnerWeak.IsValid())
		{
			Watch.OwnerWeak = FindWatchOwner(InWorld, Watch.OwnerPath);
		}
	}
}

void UTBDebugWatchManager::SaveWatchGroup(const FString& InGroupName)
{
	const FString TrimmedName = InGroupName.TrimStartAndEnd();

	FTBDebugSavedWatchGroup NewGroup;
	NewGroup.Name = TrimmedName.IsEmpty() ? DefaultWatchGroupName : TrimmedName;
	for (const FTBDebugWatchProperty& Watch : WatchProperties)
	{
		FTBDebugSavedWatchProperty& SavedWatch = NewGroup.Properties.AddDefaulted_GetRef();
		SavedWatch.OwnerPath = Watch.OwnerPath;
		SavedWatch.PropertyPath = Watch.PropertyPath;
		SavedWatch.bRecord = Watch.bRecording;
	}

	// If the name already exists, replace that group instead of adding another one.
	const int32 ExistingIndex = SavedWatchGroups.IndexOfByKey(NewGroup.Name);
	if (ExistingIndex != INDEX_NONE)
	{
		SavedWatchGroups[ExistingIndex] = NewGroup;
	}
	else
	{
		SavedWatchGroups.Add(NewGroup);
	}

	SaveConfig();
}

void UTBDebugWatchManager::LoadWatchGroup(const FString& InGroupName, UWorld* InWorld)
{
	const int32 GroupIndex = SavedWatchGroups.IndexOfByKey(InGroupName);
	if (GroupIndex == INDEX_NONE)
	{
		UE_LOG(LogTBDebugWatch, Warning, TEXT("Cannot find saved watches %s to load!"), *InGroupName);
		return;
	}

	for (const FTBDebugSavedWatchProperty& SavedWatch : SavedWatchGroups[GroupIndex].Properties)
	{
		UObject* const Owner = FindWatchOwner(InWorld, SavedWatch.OwnerPath);
		if (!AddWatchProperty(Owner, SavedWatch.PropertyPath, SavedWatch.bRecord))
		{
			UE_LOG(LogTBDebugWatch, Warning, TEXT("Cannot load watch %s on %s, the object or property was not found!"),
				*SavedWatch.PropertyPath, *SavedWatch.OwnerPath);
		}
	}
}

void UTBDebugWatchManager::DeleteSavedWatchGroup(const FString& InGroupName)
{
	const int32 GroupIndex = SavedWatchGroups.IndexOfByKey(InGroupName);
	if (GroupIndex == INDEX_NONE)
	{
		UE_LOG(LogTBDebugWatch, Warning, TEXT("Cannot find saved watches %s to delete!"), *InGroupName);
		return;
	}

	SavedWatchGroups.RemoveAt(GroupIndex);
	SaveConfig();
}

void UTBDebugWatchManager::ClearSavedWatchGroups()
{
	SavedWatchGroups.Reset();
	SaveConfig();
}

TArray<FString> UTBDebugWatchManager::GetSavedWatchGroupNames() const
{
	TArray<FString> GroupNames;
	for (const FTBDebugSavedWatchGroup& Group : SavedWatchGroups)
	{
		GroupNames.Add(Group.Name);
	}

	return GroupNames;
}

bool UTBDebugWatchManager::ResolveWatchProperty(const FTBDebugWatchProperty& InWatch, const FProperty*& OutProperty, void*& OutContainer)
{
	UObject* const Owner = InWatch.OwnerWeak.Get();
	if (!IsValid(Owner))
	{
		return false;
	}

	TArray<FString> PropertyNames;
	InWatch.PropertyPath.ParseIntoArray(PropertyNames, TEXT("."));

	const UStruct* ContainerType = Owner->GetClass();
	void* Container = Owner;
	for (int32 i = 0; i < PropertyNames.Num(); ++i)
	{
		const FProperty* const Property = ContainerType->FindPropertyByName(*PropertyNames[i]);
		if (Property == nullptr)
		{
			return false;
		}

		if (i == PropertyNames.Num() - 1)
		{
			OutProperty = Property;
			OutContainer = Container;
			return true;
		}

		// We can only step into structs, so elements of arrays, sets and maps can't be found.
		const FStructProperty* const StructProperty = CastField<FStructProperty>(Property);
		if (!StructProperty)
		{
			return false;
		}

		Container = StructProperty->ContainerPtrToValuePtr<void>(Container);
		ContainerType = StructProperty->Struct;
	}

	return false;
}
