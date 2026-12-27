// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Widgets/TBDebugWidget_PropertyTable.h"

class UDataRegistry;
class UDataRegistrySource;
class UDataTable;

/// @brief ImGui debug widget showing structs as the rows of a table, like the engine's data table editor.
/// @note Rows are only viewed in the table. Selecting one shows its properties under the table.
struct TBDEBUG_API FTBDebugWidget_StructTable
{
	FTBDebugWidget_StructTable();
	virtual ~FTBDebugWidget_StructTable() = default;

	/// @brief Clear the listed rows and the selected row.
	virtual void Clear();

	/// @brief Draw the table of rows, with the properties of the selected row under it.
	/// @param InSearchString Only rows with this in their name are listed, empty to list every row.
	void Draw(const FString& InSearchString);

	/// If true, the properties of the selected row cannot be edited.
	bool bReadOnlyMode = false;

protected:

	/// @brief Returns the struct of the rows, null if there is none.
	virtual const UScriptStruct* GetRowStruct() const = 0;

	/// @brief Returns the number of rows, ignoring the search. The listed rows are rebuilt when this changes.
	virtual int32 GetNumRows() const = 0;

	/// @brief Returns the name of every row, ignoring the search.
	virtual TArray<FName> GetRowNames() const = 0;

	/// @brief Returns the memory of a row, null if it has been removed or is not loaded.
	virtual uint8* FindRow(FName InRowName) const = 0;

	/// @brief Returns the names of the columns to draw between the row name and the properties.
	virtual TArray<FString> GetExtraColumns() const
	{
		return {};
	}

	/// @brief Draw a cell of one of the extra columns.
	/// @param InColumnIdx Index of the column in the extra columns.
	/// @param InRowName Name of the row.
	virtual void DrawExtraColumn(int32 InColumnIdx, FName InRowName) const {}

	/// @brief Called after the name of a row is drawn, to add a context menu to the row.
	virtual void DrawRowContextMenu(FName InRowName) {}

	/// @brief Draw a line for each row, with a column for each property of the row struct.
	/// @param InHeight Height of the table, zero to fill the space left.
	void DrawRows(float InHeight);

	/// @brief Rebuild the names of the rows that pass the search.
	void RefreshRowNames(const FString& InSearchString);

	/// Shows the properties of the selected row.
	FTBDebugWidget_PropertyTable RowPropertyTable;

	/// Names of the rows that pass the search.
	TArray<FName> RowNames;

	/// Search string the row names were built from.
	FString RowNamesSearchString = "";

	/// Number of rows there were when the row names were built.
	int32 RowNamesNumRows = INDEX_NONE;

	/// Name of the row selected in the table.
	FName SelectedRowName = NAME_None;

	/// Memory of the row the property table shows, kept to tell when the row has moved.
	uint8* SelectedRowMemory = nullptr;

	/// Share of the height given to the properties of the selected row.
	float RowPropertiesHeightRatio = 0.5f;
};

/// @brief ImGui debug widget showing the rows of a data table.
struct TBDEBUG_API FTBDebugWidget_DataTable : public FTBDebugWidget_StructTable
{
	/// @brief Draw the table of rows, with the properties of the selected row under it.
	/// @param InDataTable Table to draw. The selection is cleared when this changes.
	/// @param InSearchString Only rows with this in their name are listed, empty to list every row.
	void Draw(const UDataTable* InDataTable, const FString& InSearchString);

protected:

	/// Begin FTBDebugWidget_StructTable Override
	virtual const UScriptStruct* GetRowStruct() const override;
	virtual int32 GetNumRows() const override;
	virtual TArray<FName> GetRowNames() const override;
	virtual uint8* FindRow(FName InRowName) const override;
	/// End FTBDebugWidget_StructTable Override

	/// Table that was last drawn.
	TWeakObjectPtr<const UDataTable> DrawnDataTable = nullptr;
};

#if WITH_DATA_REGISTRY

/// @brief ImGui debug widget showing the items of a data registry, with the source each one comes from.
struct TBDEBUG_API FTBDebugWidget_DataRegistry : public FTBDebugWidget_StructTable
{
	/// @brief Set the registry to show the items of. The selected item is cleared.
	void SetRegistry(UDataRegistry* InRegistry);

	/// @brief Returns the registry being shown, null if there is none.
	UDataRegistry* GetRegistry() const;

	/// @brief Gather the items of the registry again.
	void Refresh();

	/// @brief Draw what the registry holds and the sources it is made of.
	void DrawDetails() const;

protected:

	/// Begin FTBDebugWidget_StructTable Override
	virtual const UScriptStruct* GetRowStruct() const override;
	virtual int32 GetNumRows() const override;
	virtual TArray<FName> GetRowNames() const override;
	virtual uint8* FindRow(FName InRowName) const override;
	virtual TArray<FString> GetExtraColumns() const override;
	virtual void DrawExtraColumn(int32 InColumnIdx, FName InRowName) const override;
	virtual void DrawRowContextMenu(FName InRowName) override;
	/// End FTBDebugWidget_StructTable Override

	/// @brief Returns the name of a source's asset, or of its class if it has no asset.
	static FString GetSourceName(const UDataRegistrySource* InSource);

	/// @brief Returns the memory of an item in the registry cache, null if it is not cached.
	const uint8* FindCachedItem(FName InItemName) const;

	/// @brief Find the source an item comes from.
	/// @param InItemName Name of the item.
	/// @param OutSourceRowName Name the source has for the item.
	/// @returns The source, null if none of the loaded sources have the item.
	const UDataRegistrySource* FindItemSource(FName InItemName, FName& OutSourceRowName) const;

	/// Registry the items are from.
	TWeakObjectPtr<UDataRegistry> RegistryWeak = nullptr;

	/// Names of the items in the registry.
	TArray<FName> ItemNames;

	/// Number of items in each source. Kept as counting them can load the source.
	TMap<TObjectKey<UDataRegistrySource>, int32> SourceItemCounts;
};

#endif
