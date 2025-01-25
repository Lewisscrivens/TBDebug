// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Widgets/TBDebugSearchBar.h"

#include "TBDebugWindow_AssetRegistry.generated.h"

struct FAssetData;

USTRUCT()
struct FTBAssetData
{
	GENERATED_BODY()

	FAssetData AssetData;
	bool bIsLoaded = false;
	int32 AssetID = 0;
};

/// @brief Debug Window that renders a list of the entire asset registry.
/// Selecting assets from this list will show a detailed view of that asset data. 
UCLASS()
class DEBUGTOOLBOX_API UTBDebugWindow_AssetRegistry : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_AssetRegistry();

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void DrawMenuBar() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Sets the selected asset data.
	void SetAssetDataSelection(const FAssetData& SelectedAssetData);

private:
	
	void RefreshAssetList();
	
	TArray<FTBAssetData> AssetList;
	TOptional<FTBAssetData> SelectedAsset = {};
	
	FTBDebugSearchBar SearchFilter;
	bool bSearchFilterActive = false;
	bool bForceSort = false;
	FString SearchString = "";
};