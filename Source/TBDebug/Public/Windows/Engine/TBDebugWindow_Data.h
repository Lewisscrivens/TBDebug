// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/TBDebugWindow_Base.h"

#include <AssetRegistry/AssetData.h>

#include "Widgets/TBDebugWidget_DataTable.h"
#include "Widgets/TBDebugWidget_FilterCombo.h"
#include "Widgets/TBDebugWidget_PropertyTable.h"
#include "Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugWindow_Data.generated.h"

class UCurveTable;
class UDataAsset;
class UDataRegistry;
class UDataTable;

/// @brief Tabs of the data window.
enum class ETBDataWindowTab : uint8
{
	DataAssets,
	DataTables,
	CurveTables,
	DataRegistries
};

/// @brief One of the asset lists of the data window, with its filters.
struct FTBDataWindowAssetList
{
	/// Assets found in the asset registry, sorted by name.
	TArray<FAssetData> Assets;

	/// Asset registry tag holding the type the assets are filtered by, none to filter by their class.
	FName TypeTag = NAME_None;

	/// Paths of the types the assets have, sorted by name.
	TArray<FString> TypePaths;

	/// Path of the type to list, empty to list every type.
	FString SelectedTypePath = "";

	FTBDebugWidget_FilterCombo TypeCombo;
	FTBDebugWidget_SearchBar SearchBar;
};

/// @brief Browse data assets, data tables, curve tables and data registries.
/// @note Data tables are shown as they are in their object window, and curves are plotted.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Data : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Data();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Returns true if the text contains every one of the search terms, false otherwise.
	static bool PassesSearch(const TArray<FString>& InSearchTerms, const FString& InText);

protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	/// End UTBDebugWindow Override

	/// @brief Draw the options menu.
	void DrawMenuBar();

	/// @brief Draw the data assets and the properties of the selected one.
	void DrawDataAssetsTab();

	/// @brief Draw the data tables and the rows of the selected one.
	void DrawDataTablesTab();

	/// @brief Draw the curve tables, the curves of the selected one and a plot of the ticked curves.
	void DrawCurveTablesTab();

	/// @brief Draw the data registries, with the details and items of the selected one.
	void DrawDataRegistriesTab();

	/// @brief Returns every registered data registry, none if the DataRegistry plugin is not enabled.
	static TArray<UDataRegistry*> GetDataRegistries();

	/// @brief Gather what the given tab lists again.
	void RefreshTab(ETBDataWindowTab InTab);

	/// @brief Gather the assets of a class, and the types they can be filtered by.
	static void RefreshAssetList(FTBDataWindowAssetList& OutAssetList, const UClass* InAssetClass);

	/// @brief Returns the path of the type an asset is filtered by.
	static FString GetAssetTypePath(const FAssetData& InAsset, FName InTypeTag);

	/// @brief Draw the combo box that picks which type of asset is listed.
	static void DrawTypeFilter(FTBDataWindowAssetList& InAssetList);

	/// @brief Draw the assets that pass the filters of a list.
	/// @param InID ImGui ID of the list.
	/// @param InAssetList List to draw.
	/// @param InSelectedPath Path of the asset to draw as selected.
	/// @param bDrawTypeFilter Draw the type filter above the search bar.
	/// @returns The asset that was clicked, null if none was.
	static const FAssetData* DrawAssetList(const char* InID, FTBDataWindowAssetList& InAssetList, const FSoftObjectPath& InSelectedPath, bool bDrawTypeFilter);

	/// The selected data asset, held so it stays loaded while its properties are shown.
	UPROPERTY(Transient)
	TObjectPtr<UDataAsset> SelectedDataAsset = nullptr;

	/// The selected data table, held so it stays loaded while its rows are shown.
	UPROPERTY(Transient)
	TObjectPtr<UDataTable> SelectedDataTable = nullptr;

	/// The selected curve table, held so it stays loaded while its curves are plotted.
	UPROPERTY(Transient)
	TObjectPtr<UCurveTable> SelectedCurveTable = nullptr;

	/// If true, the selected data asset or row cannot be edited.
	bool bReadOnly = true;

private:

	/// Tab that was last drawn, which is the one refresh applies to.
	ETBDataWindowTab CurrentTab = ETBDataWindowTab::DataAssets;

	FTBDataWindowAssetList DataAssetList;
	FTBDataWindowAssetList DataTableList;
	FTBDataWindowAssetList CurveTableList;

	FTBDebugWidget_SearchBar RowSearchBar;
	FTBDebugWidget_SearchBar RegistrySearchBar;
	FTBDebugWidget_SearchBar RegistryItemSearchBar;

	/// Shows the properties of the selected data asset.
	FTBDebugWidget_PropertyTable DataAssetPropertyTable;

	/// Shows the rows of the selected data table.
	FTBDebugWidget_DataTable DataTableWidget;

	/// Names of the curves that are plotted from the selected curve table.
	TSet<FName> PlottedCurveNames;

#if WITH_DATA_REGISTRY
	/// Shows the details and items of the selected data registry.
	FTBDebugWidget_DataRegistry DataRegistryWidget;
#endif

	/// Share of the height given to the details of the selected data registry.
	float RegistryDetailsHeightRatio = 0.4f;
};
