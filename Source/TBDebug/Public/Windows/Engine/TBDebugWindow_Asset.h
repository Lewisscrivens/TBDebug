// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/TBDebugWindow_Base.h"

#include <AssetRegistry/AssetData.h>

#include "Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugWindow_Asset.generated.h"

/// @brief A single asset in the asset browser.
USTRUCT()
struct FTBAssetData
{
	GENERATED_BODY()

	FAssetData AssetData;

	/// Short class name, e.g. StaticMesh.
	FName ClassName = NAME_None;

	/// Package path as a string, e.g. /Game/Meshes.
	FString PackagePath = "";

	/// Size of the asset's package on disk in bytes, or -1 if it is unknown. Unset until it is needed.
	TOptional<int64> DiskSize = TOptional<int64>();

	int32 AssetID = 0;
};

/// @brief Folder in the asset browser tree.
struct FTBContentFolder
{
	FString Name;
	FString Path;
	TArray<int32> Children;

	/// Number of assets in this folder and all subfolders.
	int32 TotalAssets = 0;
};

/// @brief Browse every asset in the asset registry by folder, type and name without loading them.
/// Selecting an asset shows its registry tags, dependencies and referencers.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Asset : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Asset();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Select an asset, without changing what the table shows.
	void SetAssetDataSelection(const FAssetData& InSelectedAssetData);

	/// @brief Select an asset and scroll the table to it, showing its folder.
	/// @note Options and filters that hide the asset are changed so it can be seen.
	void ShowAsset(const FAssetData& InAssetData);

	/// @brief Sort the filtered assets by column.
	/// @param InColumn 0 == Name | 1 == Type | 2 == Path | 3 == Disk Size | 4 == Loaded
	/// @param bAscending True for ascending order.
	void SortByColumn(const int32 InColumn, bool bAscending);

protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	/// End UTBDebugWindow Override

private:

	/// @brief Draw the search, type filter and options.
	void DrawToolbar();

	/// @brief Draw the folder tree.
	void DrawFolderTree();

	/// @brief Draw one folder and its children.
	void DrawFolder(int32 InFolderIndex);

	/// @brief Draw the filtered asset table.
	void DrawAssetTable(float InHeight);

	/// @brief Draw the selected asset's details.
	void DrawAssetDetails();

	/// @brief Draw the type filter popup contents.
	void DrawTypeFilter();

	/// @brief Cache the asset list from the asset registry and rebuild the folder tree.
	void RefreshAssetList();

	/// @brief Rebuild the folder tree from the asset list.
	void RebuildFolders();

	/// @brief Rebuild the indices of assets that pass the filters.
	void RefreshFilteredList();

	/// @brief Returns true if a package path is shown with the current content options.
	bool IsPathVisible(const FString& InPackagePath) const;

	/// @brief Returns the disk size of an asset's package in bytes, which is cached the first time it is needed.
	/// @note Returns -1 if the size is unknown.
	int64 GetDiskSize(FTBAssetData& InAsset) const;

	/// @brief Select an asset by package name. (From the dependency/referencer lists)
	void SelectPackage(FName InPackageName);

	TArray<FTBAssetData> AssetList;

	/// Indices into AssetList that pass the current filters.
	TArray<int32> FilteredAssetIndices;

	/// Folder tree, index 0 is the root.
	TArray<FTBContentFolder> Folders;
	TMap<FString, int32> FolderIndices;

	/// Asset count per class, sorted for the type filter.
	TArray<TPair<FName, int32>> ClassCounts;

	/// Classes shown, all classes when empty.
	TSet<FName> TypeFilter;

	FString SelectedFolder;
	int32 SelectedAssetIndex = INDEX_NONE;
	
	/// Share of the height given to the details of the selected asset.
	float DetailsHeightRatio = 0.4f;
	
	/// Dependencies/referencers of the selected asset, gathered on selection.
	TArray<FName> SelectedDependencies;
	TArray<FName> SelectedReferencers;

	FTBDebugWidget_SearchBar SearchFilter;
	char TypeSearch[64] = "";

	bool bShowEngineContent = false;
	bool bShowPluginContent = true;
	bool bIncludeSubfolders = true;
	bool bLoadedOnly = false;
	bool bForceSort = false;

	/// Scroll the folders and the table to what is selected the next time it's drawn.
	bool bScrollToSelection = false;
};
