// Copyright Lewis Scrivens. All Rights Reserved.

#include "Subsystems/TBDebugFilterSubsystem.h"

#include <Engine/World.h>
#include <UObject/UObjectIterator.h>
#include <AssetRegistry/AssetData.h>
#include <AssetRegistry/IAssetRegistry.h>

#include <TBImGuiUtils.h>

#include "Library/TBDebugLibrary.h"

DEFINE_LOG_CATEGORY_STATIC(LogDebugObjectSubsystem, Log, All);

const UTBDebugFilterSubsystem* UTBDebugFilterSubsystem::Get()
{
	return GetMutable();
}

const UTBDebugFilterSubsystem& UTBDebugFilterSubsystem::GetChecked()
{
	const UTBDebugFilterSubsystem* const DebugObjectSubsystem = Get();
	check(IsValid(DebugObjectSubsystem));
	return *DebugObjectSubsystem;
}

UTBDebugFilterSubsystem* UTBDebugFilterSubsystem::GetMutable()
{
	UWorld* const CurrentWorld = FTBImGuiUtils::GetWorld();
	if (!IsValid(CurrentWorld))
	{
		UE_LOG(LogDebugObjectSubsystem, Warning, TEXT("Cannot find a valid world! Returning null UTBDebugObjectSubsystem!"));
		return nullptr;
	}
	
	return CurrentWorld->GetSubsystem<UTBDebugFilterSubsystem>();
}

UTBDebugFilterSubsystem& UTBDebugFilterSubsystem::GetMutableChecked()
{
	UTBDebugFilterSubsystem* const MutableDebugLocalPlayerSubsystem = GetMutable();
	check(IsValid(MutableDebugLocalPlayerSubsystem));
	return *MutableDebugLocalPlayerSubsystem;
}

const TArray<UObject*>& UTBDebugFilterSubsystem::GetObjects(const FTBDebugObjectFilter& InFilter, bool bForceRefresh)
{
	const bool bNeedsRefresh = bForceRefresh ? true : LastObjectFilter != InFilter;
	if (!bNeedsRefresh)
	{
		return CachedObjects;
	}
	
	CachedObjects.Empty();
	LastObjectFilter = InFilter;
	if (!InFilter.IsValid())
	{
		return CachedObjects;
	}
	
	for (TObjectIterator<UObject> It; It; ++It)
	{
		UObject* const Object = *It;
		if (!FTBDebugLibrary::PassesObjectFilter(Object, InFilter))
		{
			continue;
		}

		if (!InFilter.FilterString.IsEmpty() && !Object->GetName().Contains(InFilter.FilterString))
		{
			continue;
		}

		CachedObjects.Add(Object);
	}

	if (InFilter.bSorted)
	{
		FTBDebugLibrary::SortObjectList(CachedObjects);
	}
	
	return CachedObjects;
}

const TArray<UClass*>& UTBDebugFilterSubsystem::GetClasses(const FTBDebugObjectFilter& InFilter, bool bForceRefresh)
{
	const bool bNeedsRefresh = bForceRefresh ? true : LastClassFilter != InFilter;
	if (!bNeedsRefresh)
	{
		return CachedClasses;
	}

	CachedClasses.Empty();
	LastClassFilter = InFilter;
	if (!InFilter.IsValid())
	{
		return CachedClasses;
	}
	
	for (TObjectIterator<UClass> It; It; ++It)
	{
		UClass* const Class = *It;
		if (!Class->IsChildOf(InFilter.ClassType))
		{
			continue;
		}
		
		if (!InFilter.FilterString.IsEmpty() && !FTBDebugLibrary::GetClassName(Class).Contains(InFilter.FilterString))
		{
			continue;
		}

		CachedClasses.Add(Class);
	}

	if (InFilter.bSorted)
	{
		FTBDebugLibrary::SortClassList(CachedClasses);
	}
	
	return CachedClasses;
}

const TArray<FAssetData>& UTBDebugFilterSubsystem::GetAssets(const FTBDebugAssetFilter& InFilter, bool bForceRefresh)
{
	const bool bNeedsRefresh = bForceRefresh ? true : LastAssetFilter != InFilter;
	if (!bNeedsRefresh)
	{
		return CachedAssets;
	}

	CachedAssets.Empty();
	LastAssetFilter = InFilter;
	
	const IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();
	if (InFilter.AssetFilter.IsEmpty())
	{
		AssetRegistry.GetAllAssets(CachedAssets, false);
	}
	else
	{
		AssetRegistry.GetAssets(InFilter.AssetFilter, CachedAssets);
	}
	
	if (!InFilter.FilterString.IsEmpty())
	{
		for (int32 i = CachedAssets.Num() - 1; i >= 0; i--)
		{
			const FString AssetPath = CachedAssets[i].GetFullName();
			if (!AssetPath.Contains(InFilter.FilterString))
			{
				CachedAssets.RemoveAt(i);
			}
		}
	}

	if (InFilter.bSorted)
	{
		FTBDebugLibrary::SortAssetList(CachedAssets);
	}

	return CachedAssets;
}

bool UTBDebugFilterSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}
