// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Subsystems/WorldSubsystem.h>

#include "Types/TBDebugTypes.h"

#include "TBDebugFilterSubsystem.generated.h"

/// @brief World management and indexing of objects/classes over time.
/// @note This allows us to build and cache a list for actively drawn widgets and helps skip the
/// indexing step of what objects we are filtering during draw functions, saving on performance.
UCLASS()
class TBDEBUG_API UTBDebugFilterSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	
	static const UTBDebugFilterSubsystem* Get();
	static const UTBDebugFilterSubsystem& GetChecked();
	static UTBDebugFilterSubsystem* GetMutable();
	static UTBDebugFilterSubsystem& GetMutableChecked();
	
	/// @brief Get objects using the given filter.
	/// @note If the filter is already cached, return the CachedObjects list.
	/// @param InFilter The filtering options for the objects being gathered.
	/// @param bForceRefresh Should we cache a fresh list of objects?
	/// @WARNING Calling this multiple times per frame with different filters will cause a drop-in performance!
	const TArray<UObject*>& GetObjects(const FTBDebugObjectFilter& InFilter, bool bForceRefresh = false);

	/// @brief Get classes using the given filter.
	/// @note If the filter is already cached, return the CachedClasses list.
	/// @param InFilter The filtering options for the classes being gathered.
	/// @param bForceRefresh Should we cache a fresh list of classes?
	/// @WARNING Calling this multiple times per frame with different filters will cause a drop-in performance!
	const TArray<UClass*>& GetClasses(const FTBDebugObjectFilter& InFilter, bool bForceRefresh = false);

	/// @brief Get assets using the given filter.
	/// @note If the filter is already cached, return the CachedAssets list.
	/// @param InFilter The filtering options for the assets being gathered.
	/// @param bForceRefresh Should we cache a fresh list of assets?
	/// @WARNING Calling this multiple times per frame with different filters will cause a drop-in performance!
	const TArray<FAssetData>& GetAssets(const FTBDebugAssetFilter& InFilter, bool bForceRefresh = false);
	
protected:

	/// Begin UWorldSubsystem Override
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	/// Begin UWorldSubsystem Override

	/// @brief Cached list of last filtered objects.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> CachedObjects;

	/// @brief Cached list of last filtered classes.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UClass>> CachedClasses;

	/// @brief Cached list of last filtered classes.
	UPROPERTY(Transient)
	TArray<FAssetData> CachedAssets;
	
	FTBDebugObjectFilter LastObjectFilter = FTBDebugObjectFilter::EmptyFilter;
	FTBDebugObjectFilter LastClassFilter = FTBDebugObjectFilter::EmptyFilter;
	FTBDebugAssetFilter LastAssetFilter = FTBDebugAssetFilter::EmptyFilter;
};
