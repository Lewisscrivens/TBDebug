// Copyright Lewis Scrivens. All Rights Reserved.

#include "Widgets/TBDebugWidget_DataTable.h"

#include <DataTableUtils.h>
#include <Engine/DataTable.h>

THIRD_PARTY_INCLUDES_START
#include <imgui_internal.h>
THIRD_PARTY_INCLUDES_END

#if WITH_DATA_REGISTRY
#include <DataRegistry.h>
#include <DataRegistrySource.h>
#endif

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugPropertyLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Utils/TBDebugUtils.h"

FTBDebugWidget_StructTable::FTBDebugWidget_StructTable()
{
	RowPropertyTable.SetColumnFlags(ETBPropertyTreeColumnFlags::Minimal);
}

void FTBDebugWidget_StructTable::Clear()
{
	RowNames.Empty();
	RowNamesNumRows = INDEX_NONE;
	SelectedRowName = NAME_None;
	SelectedRowMemory = nullptr;
	RowPropertyTable.Clear();
}

void FTBDebugWidget_StructTable::Draw(const FString& InSearchString)
{
	const UScriptStruct* const RowStruct = GetRowStruct();
	if (!IsValid(RowStruct))
	{
		ImGui::TextDisabled("There is no row struct...");
		return;
	}

	const int32 NumRows = GetNumRows();
	if (NumRows != RowNamesNumRows || InSearchString != RowNamesSearchString)
	{
		RefreshRowNames(InSearchString);
	}

	// Set the struct again whenever the row's memory changes, so that we never show a row that was removed.
	uint8* const RowMemory = FindRow(SelectedRowName);
	if (RowMemory != SelectedRowMemory)
	{
		SelectedRowMemory = RowMemory;
		if (RowMemory)
		{
			RowPropertyTable.SetStruct(RowStruct, RowMemory);
		}
		else
		{
			RowPropertyTable.Clear();
		}
	}

	ImGui::SeparatorText(ImGui::FormatTemp("%d of %d rows of %s", RowNames.Num(), NumRows, TCHAR_TO_UTF8(*RowStruct->GetName())));

	// If a row is selected, make space for its properties under the table.
	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	DrawRows(RowMemory ? AvailableHeight * (1.0f - RowPropertiesHeightRatio) : 0.0f);

	if (!RowMemory)
	{
		return;
	}

	ImGui::VerticalSplitter("##RowPropertiesSplitter", AvailableHeight, RowPropertiesHeightRatio);

	ImGui::Spacing(2);
	ImGui::SameLine();
	ImGui::TextAligned("%s", TCHAR_TO_UTF8(*SelectedRowName.ToString()));
	ImGui::Separator();

	RowPropertyTable.bReadOnlyMode = bReadOnlyMode;
	if (ImGui::BeginChild("##RowPropertiesChildPanel", ImVec2()))
	{
		RowPropertyTable.Draw();
	}

	ImGui::EndChild();
}

void FTBDebugWidget_StructTable::DrawRows(float InHeight)
{
	// The first column is always the row name.
	const TArray<FString> ExtraColumns = GetExtraColumns();
	const int32 FirstPropertyColumn = ExtraColumns.Num() + 1;

	// ImGui has a limit on the number of columns in a table.
	const int32 MaxPropertyColumns = IMGUI_TABLE_MAX_COLUMNS - 1 - FirstPropertyColumn;

	const UScriptStruct* const RowStruct = GetRowStruct();
	TArray<const FProperty*> Properties;
	for (TFieldIterator<FProperty> PropertyIt(RowStruct); PropertyIt && Properties.Num() < MaxPropertyColumns; ++PropertyIt)
	{
		Properties.Add(*PropertyIt);
	}

	// Use a separate ID for each row struct so that they save their own column settings.
	IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*RowStruct->GetPathName()));

	constexpr float MinColumnWidth = 150.0f;

	// Make the columns share the full width so that there is no empty space after the last one.
	// The table only scrolls sideways when that would make the columns too narrow.
	const int32 NumColumns = FirstPropertyColumn + Properties.Num();
	const float MinTableWidth = NumColumns * MinColumnWidth;
	ImGuiTableFlags TableFlags = ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_Resizable
		| ImGuiTableFlags_Reorderable | ImGuiTableFlags_Hideable | ImGuiTableFlags_SizingStretchSame;
	if (MinTableWidth > ImGui::GetContentRegionAvail().x)
	{
		TableFlags |= ImGuiTableFlags_ScrollX;
	}

	if (!ImGui::BeginTable("##Rows", NumColumns, TableFlags, ImVec2(0.0f, InHeight), MinTableWidth))
	{
		return;
	}

	ImGui::TableSetupScrollFreeze(1, 1);
	ImGui::TableSetupColumn("Row Name", ImGuiTableColumnFlags_NoHide);
	for (const FString& ExtraColumn : ExtraColumns)
	{
		ImGui::TableSetupColumn(TCHAR_TO_UTF8(*ExtraColumn));
	}

	for (const FProperty* const Property : Properties)
	{
		ImGui::TableSetupColumn(TCHAR_TO_UTF8(*FTBDebugPropertyLibrary::GetPropertyDisplayName(Property)));
	}

	ImGui::TableHeadersRow();

	ImGuiListClipper Clipper;
	Clipper.Begin(RowNames.Num());
	while (Clipper.Step())
	{
		for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
		{
			IMGUI_ID_SCOPE(i);

			const FName RowName = RowNames[i];
			ImGui::TableNextRowFirstColumn();

			const bool bSelected = RowName == SelectedRowName;
			if (ImGui::Selectable(TCHAR_TO_UTF8(*RowName.ToString()), bSelected, ImGuiSelectableFlags_SpanAllColumns))
			{
				SelectedRowName = bSelected ? NAME_None : RowName;
			}

			DrawRowContextMenu(RowName);

			for (int32 ExtraColumnIdx = 0; ExtraColumnIdx < ExtraColumns.Num(); ++ExtraColumnIdx)
			{
				if (ImGui::TableSetColumnIndex(ExtraColumnIdx + 1))
				{
					DrawExtraColumn(ExtraColumnIdx, RowName);
				}
			}

			// The row isn't loaded, or it was removed after we cached the row names.
			const uint8* const RowMemory = FindRow(RowName);
			if (!RowMemory)
			{
				continue;
			}

			for (int32 PropertyIdx = 0; PropertyIdx < Properties.Num(); ++PropertyIdx)
			{
				// Skip columns that are hidden or scrolled out of view.
				if (!ImGui::TableSetColumnIndex(FirstPropertyColumn + PropertyIdx))
				{
					continue;
				}

				const FString Value = DataTableUtils::GetPropertyValueAsString(Properties[PropertyIdx], RowMemory, EDataTableExportFlags::None);
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*Value));
				if (ImGui::IsItemHovered())
				{
					ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*Value));
				}
			}
		}
	}

	ImGui::EndTable();
}

void FTBDebugWidget_StructTable::RefreshRowNames(const FString& InSearchString)
{
	RowNames = GetRowNames();
	RowNamesNumRows = GetNumRows();
	RowNamesSearchString = InSearchString;

	if (!InSearchString.IsEmpty())
	{
		RowNames.RemoveAll([&InSearchString] (FName InRowName)
		{
			return !InRowName.ToString().Contains(InSearchString);
		});
	}
}

void FTBDebugWidget_DataTable::Draw(const UDataTable* InDataTable, const FString& InSearchString)
{
	if (InDataTable != DrawnDataTable.Get())
	{
		Clear();
		DrawnDataTable = InDataTable;
	}

	FTBDebugWidget_StructTable::Draw(InSearchString);
}

const UScriptStruct* FTBDebugWidget_DataTable::GetRowStruct() const
{
	const UDataTable* const DataTable = DrawnDataTable.Get();
	return IsValid(DataTable) ? DataTable->GetRowStruct() : nullptr;
}

int32 FTBDebugWidget_DataTable::GetNumRows() const
{
	const UDataTable* const DataTable = DrawnDataTable.Get();
	return IsValid(DataTable) ? DataTable->GetRowMap().Num() : 0;
}

TArray<FName> FTBDebugWidget_DataTable::GetRowNames() const
{
	const UDataTable* const DataTable = DrawnDataTable.Get();
	return IsValid(DataTable) ? DataTable->GetRowNames() : TArray<FName>();
}

uint8* FTBDebugWidget_DataTable::FindRow(FName InRowName) const
{
	const UDataTable* const DataTable = DrawnDataTable.Get();
	return IsValid(DataTable) ? DataTable->FindRowUnchecked(InRowName) : nullptr;
}

#if WITH_DATA_REGISTRY
void FTBDebugWidget_DataRegistry::SetRegistry(UDataRegistry* InRegistry)
{
	Clear();
	RegistryWeak = InRegistry;
	Refresh();
}

UDataRegistry* FTBDebugWidget_DataRegistry::GetRegistry() const
{
	return RegistryWeak.Get();
}

void FTBDebugWidget_DataRegistry::Refresh()
{
	ItemNames.Empty();
	SourceItemCounts.Empty();
	RowNamesNumRows = INDEX_NONE;

	const UDataRegistry* const Registry = GetRegistry();
	if (!IsValid(Registry))
	{
		return;
	}

	TArray<FDataRegistryId> ItemIDs;
	Registry->GetPossibleRegistryIds(ItemIDs);

	ItemNames.Reserve(ItemIDs.Num());
	for (const FDataRegistryId& ItemID : ItemIDs)
	{
		ItemNames.Add(ItemID.ItemName);
	}

	for (const UDataRegistrySource* const Source : Registry->GetRuntimeSources())
	{
		if (IsValid(Source))
		{
			TArray<FName> SourceItemNames;
			Source->GetResolvedNames(SourceItemNames);
			SourceItemCounts.Add(Source, SourceItemNames.Num());
		}
	}
}

void FTBDebugWidget_DataRegistry::DrawDetails() const
{
	const UDataRegistry* const Registry = GetRegistry();
	if (!IsValid(Registry))
	{
		return;
	}

	ImGui::Spacing(2);
	ImGui::SameLine();
	ImGui::TextAligned("%s", TCHAR_TO_UTF8(*Registry->GetRegistryType().ToString()));
	ImGui::Separator();

	auto DrawDetailRow = [] (const char* InLabel, const FString& InValue)
	{
		IMGUI_ID_SCOPE(InLabel);

		ImGui::TableNextRowFirstColumn();
		ImGui::TextUnformatted(InLabel);
		ImGui::TableNextColumn();
		ImGui::TextSelectable("%s", TCHAR_TO_UTF8(*InValue));
	};

	if (ImGui::BeginTable("##RegistryInfo", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.35f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.65f);

		DrawDetailRow("Asset", Registry->GetPathName());
		DrawDetailRow("Item Struct", GetNameSafe(Registry->GetItemStruct()));
		DrawDetailRow("Items", FString::FromInt(ItemNames.Num()));
		DrawDetailRow("Initialized", BOOL_STRING(Registry->IsInitialized()));

		// This is only set when the items are named using gameplay tags.
		const FGameplayTag BaseTag = Registry->GetIdFormat().BaseGameplayTag;
		if (BaseTag.IsValid())
		{
			DrawDetailRow("Base Tag", BaseTag.ToString());
		}

		ImGui::EndTable();
	}

	const TArray<TObjectPtr<UDataRegistrySource>>& Sources = Registry->GetRuntimeSources();
	ImGui::SeparatorText(ImGui::FormatTemp("Sources [%d]", Sources.Num()));
	ImGui::HoveredTooltip("An item that is in more than one source comes from the first of them.");

	if (!ImGui::BeginTable("##RegistrySources", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingStretchProp))
	{
		return;
	}

	ImGui::TableSetupColumn("Source");
	ImGui::TableSetupColumn("Items");
	ImGui::TableSetupColumn("Availability");
	ImGui::TableHeadersRow();

	for (int32 i = 0; i < Sources.Num(); ++i)
	{
		const UDataRegistrySource* const Source = Sources[i];
		if (!IsValid(Source))
		{
			continue;
		}

		IMGUI_ID_SCOPE(i);

		const FSoftObjectPath SourcePath = Source->GetSourceAssetPath();
		ImGui::TableNextRowFirstColumn();
		ImGui::TextUnformatted(TCHAR_TO_UTF8(*GetSourceName(Source)));
		ImGui::HoveredTooltip("%s\n%s", TCHAR_TO_UTF8(*Source->GetClass()->GetName()), TCHAR_TO_UTF8(*SourcePath.ToString()));

		if (SourcePath.IsValid() && ImGui::BeginPopupContextItem("##SourceContext"))
		{
			if (ImGui::MenuItem("Open"))
			{
				FTBDebugLibrary::OpenObjectWindow(SourcePath.TryLoad());
			}
			ImGui::HoveredTooltip("Open this object in a new window.");

			ImGui::EndPopup();
		}

		ImGui::TableNextColumn();
		ImGui::Text("%d", SourceItemCounts.FindRef(Source));

		ImGui::TableNextColumn();
		FTBDebugWidgetLibrary::DrawEnumText(Source->GetSourceAvailability());
	}

	ImGui::EndTable();
}

const UScriptStruct* FTBDebugWidget_DataRegistry::GetRowStruct() const
{
	const UDataRegistry* const Registry = GetRegistry();
	return IsValid(Registry) ? Registry->GetItemStruct() : nullptr;
}

int32 FTBDebugWidget_DataRegistry::GetNumRows() const
{
	return ItemNames.Num();
}

TArray<FName> FTBDebugWidget_DataRegistry::GetRowNames() const
{
	return ItemNames;
}

uint8* FTBDebugWidget_DataRegistry::FindRow(FName InRowName) const
{
	if (const uint8* const ItemMemory = FindCachedItem(InRowName))
	{
		return const_cast<uint8*>(ItemMemory);
	}

	// If the item isn't cached, try to get it from its data table.
	FName SourceRowName = NAME_None;
	const UDataRegistrySource* const Source = FindItemSource(InRowName, SourceRowName);
	const UDataTable* const SourceTable = IsValid(Source) ? Cast<UDataTable>(Source->GetSourceAssetPath().ResolveObject()) : nullptr;
	if (!IsValid(SourceTable) || !IsValid(SourceTable->GetRowStruct()) || !SourceTable->GetRowStruct()->IsChildOf(GetRowStruct()))
	{
		return nullptr;
	}

	return SourceTable->FindRowUnchecked(SourceRowName);
}

TArray<FString> FTBDebugWidget_DataRegistry::GetExtraColumns() const
{
	return { "Source", "Cached" };
}

void FTBDebugWidget_DataRegistry::DrawExtraColumn(int32 InColumnIdx, FName InRowName) const
{
	if (InColumnIdx == 0)
	{
		FName SourceRowName = NAME_None;
		const UDataRegistrySource* const Source = FindItemSource(InRowName, SourceRowName);
		ImGui::TextUnformatted(IsValid(Source) ? TCHAR_TO_UTF8(*GetSourceName(Source)) : "Unknown");
		return;
	}

	if (FindCachedItem(InRowName))
	{
		ImGui::TextColored(ImGui::ToImVec4(FColor(90, 210, 110)), "Yes");
	}
	else
	{
		ImGui::TextDisabled("No");
	}
}

void FTBDebugWidget_DataRegistry::DrawRowContextMenu(FName InRowName)
{
	UDataRegistry* const Registry = GetRegistry();
	if (!IsValid(Registry) || FindCachedItem(InRowName) || !ImGui::BeginPopupContextItem())
	{
		return;
	}

	if (ImGui::MenuItem("Acquire"))
	{
		Registry->AcquireItem(FDataRegistryId(Registry->GetRegistryType(), InRowName), FDataRegistryItemAcquiredCallback());
	}

	ImGui::HoveredTooltip("Load the item into the registry cache.");
	ImGui::EndPopup();
}

FString FTBDebugWidget_DataRegistry::GetSourceName(const UDataRegistrySource* InSource)
{
	const FSoftObjectPath SourcePath = InSource->GetSourceAssetPath();
	return SourcePath.IsValid() ? SourcePath.GetAssetName() : InSource->GetClass()->GetName();
}

const uint8* FTBDebugWidget_DataRegistry::FindCachedItem(FName InItemName) const
{
	const UDataRegistry* const Registry = GetRegistry();
	if (!IsValid(Registry))
	{
		return nullptr;
	}

	const uint8* ItemMemory = nullptr;
	const UScriptStruct* ItemStruct = nullptr;
	Registry->GetCachedItemRaw(ItemMemory, ItemStruct, FDataRegistryId(Registry->GetRegistryType(), InItemName));
	return ItemMemory;
}

const UDataRegistrySource* FTBDebugWidget_DataRegistry::FindItemSource(FName InItemName, FName& OutSourceRowName) const
{
	const UDataRegistry* const Registry = GetRegistry();
	if (!IsValid(Registry))
	{
		return nullptr;
	}

	FDataRegistryLookup Lookup;
	Registry->ResolveDataRegistryId(Lookup, FDataRegistryId(Registry->GetRegistryType(), InItemName));
	for (int32 i = 0; i < Lookup.GetNum(); ++i)
	{
		// The lookup includes sources that aren't loaded, so find the first one that has the item.
		const UDataRegistrySource* const Source = Registry->LookupSource(OutSourceRowName, Lookup, i);
		if (IsValid(Source) && Source->GetItemAvailability(OutSourceRowName, nullptr) != EDataRegistryAvailability::Unknown)
		{
			return Source;
		}
	}

	return nullptr;
}
#endif
