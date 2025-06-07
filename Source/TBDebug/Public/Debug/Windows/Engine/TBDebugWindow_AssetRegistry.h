// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugWindow_AssetRegistry.generated.h"

// TODO: Update the structure of this window into a form of asset
// TODO: content browser so it can be a bit more useful in packaged builds.

struct FAssetData;

USTRUCT()
struct FTBAssetData
{
	GENERATED_BODY()

	FAssetData AssetData;
	bool bIsLoaded = false;
	int32 AssetID = 0;
};

/// @brief Renders a list of the entire asset registry.
/// Selecting assets from this list will show a detailed view of that asset data. 
UCLASS()
class TBDEBUG_API UTBDebugWindow_AssetRegistry : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_AssetRegistry();

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Sets the selected asset data.
	void SetAssetDataSelection(const FAssetData& InSelectedAssetData);

private:

	/// @brief Draw search filter and option to refresh asset list in the menu bar.
	void DrawMenuBar();

	/// @brief Cache asset list from the asset registry.
	void RefreshAssetList();
	
	TArray<FTBAssetData> AssetList;
	
	TOptional<FTBAssetData> SelectedAsset = {};
	
	FTBDebugWidget_SearchBar SearchFilter;
	
	bool bSearchFilterActive = false;
	bool bForceSort = false;
	
	FString SearchString = "";
};