// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Data.h"

#include <AssetRegistry/IAssetRegistry.h>
#include <Curves/RealCurve.h>
#include <Engine/CurveTable.h>
#include <Engine/DataAsset.h>
#include <Engine/DataTable.h>
#include <Misc/PackageName.h>

THIRD_PARTY_INCLUDES_START
#include <implot.h>
THIRD_PARTY_INCLUDES_END

#if WITH_DATA_REGISTRY
#include <DataRegistry.h>
#include <DataRegistrySubsystem.h>
#endif

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Utils/TBDebugUtils.h"

UTBDebugWindow_Data::UTBDebugWindow_Data()
{
	WindowSettings.WindowTitle = "Data";
	WindowSettings.MenuTitle = "Data";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Browse data assets, data tables, curve tables and data registries";
	WindowSettings.WindowSize = FVector2D(1000.0, 600.0);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
	WindowSettings.bAllowMultipleInstances = false;

	// Filter data tables by their row struct. The asset registry knows this without loading them.
	DataTableList.TypeTag = "RowStructure";

	DataAssetPropertyTable.SetColumnFlags(ETBPropertyTreeColumnFlags::Minimal);
}

void UTBDebugWindow_Data::DrawWindowContents()
{
	DrawMenuBar();

	if (!ImGui::BeginTabBar("##DataTabBar"))
	{
		return;
	}

	if (ImGui::BeginTabItem(ImGui::FormatTemp("Data [%d]###DataAssets", DataAssetList.Assets.Num())))
	{
		CurrentTab = ETBDataWindowTab::DataAssets;
		DrawDataAssetsTab();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem(ImGui::FormatTemp("Data Tables [%d]###DataTables", DataTableList.Assets.Num())))
	{
		CurrentTab = ETBDataWindowTab::DataTables;
		DrawDataTablesTab();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem(ImGui::FormatTemp("Curve Tables [%d]###CurveTables", CurveTableList.Assets.Num())))
	{
		CurrentTab = ETBDataWindowTab::CurveTables;
		DrawCurveTablesTab();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem(ImGui::FormatTemp("Data Registries [%d]###DataRegistries", GetDataRegistries().Num())))
	{
		CurrentTab = ETBDataWindowTab::DataRegistries;
		DrawDataRegistriesTab();
		ImGui::EndTabItem();
	}

	ImGui::EndTabBar();
}

bool UTBDebugWindow_Data::PassesSearch(const TArray<FString>& InSearchTerms, const FString& InText)
{
	for (const FString& SearchTerm : InSearchTerms)
	{
		if (!InText.Contains(SearchTerm))
		{
			return false;
		}
	}

	return true;
}

void UTBDebugWindow_Data::OnWindowCreated()
{
	Super::OnWindowCreated();

	RefreshTab(ETBDataWindowTab::DataAssets);
	RefreshTab(ETBDataWindowTab::DataTables);
	RefreshTab(ETBDataWindowTab::CurveTables);
}

void UTBDebugWindow_Data::DrawMenuBar()
{
	if (!ImGui::BeginMenuBar())
	{
		return;
	}
	
	FTBDebugWidgetLibrary::DrawReadOnlyButton(bReadOnly);

	if (ImGui::BeginMenu("Options"))
	{
		if (ImGui::MenuItem("Refresh"))
		{
			RefreshTab(CurrentTab);
		}

		ImGui::HoveredTooltip("Refresh what the current tab lists.");

		ImGui::EndMenu();
	}

	ImGui::EndMenuBar();
}

void UTBDebugWindow_Data::DrawDataAssetsTab()
{
	if (!ImGui::BeginTable("##DataAssetsLayout", 2, ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV, ImGui::GetContentRegionAvail()))
	{
		return;
	}

	ImGui::TableSetupColumn("Assets", ImGuiTableColumnFlags_WidthStretch, 0.3f);
	ImGui::TableSetupColumn("Asset", ImGuiTableColumnFlags_WidthStretch, 0.7f);
	ImGui::TableNextRowFirstColumn();

	if (const FAssetData* const ClickedAsset = DrawAssetList("##DataAssetList", DataAssetList, FSoftObjectPath(SelectedDataAsset.Get()), true))
	{
		SelectedDataAsset = Cast<UDataAsset>(ClickedAsset->GetAsset());
		DataAssetPropertyTable.Clear();
		if (IsValid(SelectedDataAsset))
		{
			DataAssetPropertyTable.SetObject(SelectedDataAsset);
		}
	}

	ImGui::TableNextColumn();

	if (IsValid(SelectedDataAsset))
	{
		DataAssetPropertyTable.bReadOnlyMode = bReadOnly;
		if (ImGui::BeginChild("##DataAssetProperties"))
		{
			DataAssetPropertyTable.Draw();
		}

		ImGui::EndChild();
	}
	else
	{
		ImGui::TextDisabled("Select a data asset...");
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Data::DrawDataTablesTab()
{
	if (!ImGui::BeginTable("##DataTablesLayout", 2, ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV, ImGui::GetContentRegionAvail()))
	{
		return;
	}

	ImGui::TableSetupColumn("Tables", ImGuiTableColumnFlags_WidthStretch, 0.25f);
	ImGui::TableSetupColumn("Table", ImGuiTableColumnFlags_WidthStretch, 0.75f);
	ImGui::TableNextRowFirstColumn();

	if (const FAssetData* const ClickedAsset = DrawAssetList("##DataTableList", DataTableList, FSoftObjectPath(SelectedDataTable.Get()), true))
	{
		SelectedDataTable = Cast<UDataTable>(ClickedAsset->GetAsset());
	}

	ImGui::TableNextColumn();

	if (IsValid(SelectedDataTable))
	{
		ImGui::SetNextItemSpan();
		RowSearchBar.Draw();

		DataTableWidget.bReadOnlyMode = bReadOnly;
		DataTableWidget.Draw(SelectedDataTable, RowSearchBar.ToString());
	}
	else
	{
		ImGui::TextDisabled("Select a data table...");
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Data::DrawCurveTablesTab()
{
	if (!ImGui::BeginTable("##CurveTablesLayout", 3, ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV, ImGui::GetContentRegionAvail()))
	{
		return;
	}

	ImGui::TableSetupColumn("Tables", ImGuiTableColumnFlags_WidthStretch, 0.25f);
	ImGui::TableSetupColumn("Curves", ImGuiTableColumnFlags_WidthStretch, 0.2f);
	ImGui::TableSetupColumn("Plot", ImGuiTableColumnFlags_WidthStretch, 0.55f);
	ImGui::TableNextRowFirstColumn();

	if (const FAssetData* const ClickedAsset = DrawAssetList("##CurveTableList", CurveTableList, FSoftObjectPath(SelectedCurveTable.Get()), false))
	{
		SelectedCurveTable = Cast<UCurveTable>(ClickedAsset->GetAsset());
		PlottedCurveNames.Empty();
	}

	ImGui::TableNextColumn();

	if (!IsValid(SelectedCurveTable))
	{
		ImGui::TextDisabled("Select a curve table...");
		ImGui::EndTable();
		return;
	}

	// Plot every curve that is ticked.
	const TMap<FName, FRealCurve*>& CurveMap = SelectedCurveTable->GetRowMap();
	if (ImGui::BeginChild("##Curves"))
	{
		for (const TPair<FName, FRealCurve*>& CurvePair : CurveMap)
		{
			bool bPlotted = PlottedCurveNames.Contains(CurvePair.Key);
			if (ImGui::Checkbox(TCHAR_TO_UTF8(*CurvePair.Key.ToString()), &bPlotted))
			{
				if (bPlotted)
				{
					PlottedCurveNames.Add(CurvePair.Key);
				}
				else
				{
					PlottedCurveNames.Remove(CurvePair.Key);
				}
			}

			if (CurvePair.Value)
			{
				ImGui::SameLine();
				ImGui::TextDisabled("%d keys", CurvePair.Value->GetNumKeys());
			}
		}
	}

	ImGui::EndChild();

	ImGui::TableNextColumn();

	if (ImPlot::BeginPlot("##CurvePlot", ImVec2(-1.0f, -1.0f)))
	{
		ImPlot::SetupAxes("Time", "Value", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);

		for (const TPair<FName, FRealCurve*>& CurvePair : CurveMap)
		{
			if (CurvePair.Value && PlottedCurveNames.Contains(CurvePair.Key))
			{
				FTBDebugUtils::PlotCurve(CurvePair.Key.ToString(), *CurvePair.Value);
			}
		}

		ImPlot::EndPlot();
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Data::DrawDataRegistriesTab()
{
#if WITH_DATA_REGISTRY
	const TArray<UDataRegistry*> Registries = GetDataRegistries();
	if (Registries.IsEmpty())
	{
		ImGui::TextDisabled("No data registries are registered...");
		return;
	}

	if (!ImGui::BeginTable("##DataRegistriesLayout", 2, ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV, ImGui::GetContentRegionAvail()))
	{
		return;
	}

	ImGui::TableSetupColumn("Registries", ImGuiTableColumnFlags_WidthStretch, 0.25f);
	ImGui::TableSetupColumn("Registry", ImGuiTableColumnFlags_WidthStretch, 0.75f);
	ImGui::TableNextRowFirstColumn();

	ImGui::SetNextItemSpan();
	RegistrySearchBar.Draw();

	// Check this before drawing the list, as the selection can change while it's being drawn.
	const UDataRegistry* const SelectedRegistry = DataRegistryWidget.GetRegistry();
	const bool bRegistrySelected = IsValid(SelectedRegistry);
	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	const float ListHeight = bRegistrySelected ? AvailableHeight * (1.0f - RegistryDetailsHeightRatio) : 0.0f;

	const TArray<FString> SearchTerms = RegistrySearchBar.ToStrings();
	if (ImGui::BeginChild("##Registries", ImVec2(0.0f, ListHeight)))
	{
		for (UDataRegistry* const Registry : Registries)
		{
			const FString RegistryName = Registry->GetRegistryType().ToString();
			if (PassesSearch(SearchTerms, RegistryName) && ImGui::Selectable(TCHAR_TO_UTF8(*RegistryName), Registry == SelectedRegistry))
			{
				DataRegistryWidget.SetRegistry(Registry);
			}
		}
	}

	ImGui::EndChild();

	if (bRegistrySelected)
	{
		ImGui::VerticalSplitter("##RegistryDetailsSplitter", AvailableHeight, RegistryDetailsHeightRatio);

		if (ImGui::BeginChild("##RegistryDetails"))
		{
			DataRegistryWidget.DrawDetails();
		}

		ImGui::EndChild();
	}

	ImGui::TableNextColumn();

	if (bRegistrySelected)
	{
		ImGui::SetNextItemSpan();
		RegistryItemSearchBar.Draw();

		DataRegistryWidget.bReadOnlyMode = bReadOnly;
		DataRegistryWidget.Draw(RegistryItemSearchBar.ToString());
	}
	else
	{
		ImGui::TextDisabled("Select a data registry...");
	}

	ImGui::EndTable();
#else
	ImGui::TextDisabled("Enable the DataRegistry plugin in the .uproject and rebuild to browse data registries...");
#endif
}

TArray<UDataRegistry*> UTBDebugWindow_Data::GetDataRegistries()
{
	TArray<UDataRegistry*> Registries;

#if WITH_DATA_REGISTRY
	const UDataRegistrySubsystem* const RegistrySubsystem = UDataRegistrySubsystem::Get();
	if (IsValid(RegistrySubsystem))
	{
		RegistrySubsystem->GetAllRegistries(Registries);
	}
#endif

	return Registries;
}

void UTBDebugWindow_Data::RefreshTab(ETBDataWindowTab InTab)
{
	switch (InTab)
	{
	case ETBDataWindowTab::DataAssets:
		RefreshAssetList(DataAssetList, UDataAsset::StaticClass());
		break;
	case ETBDataWindowTab::DataTables:
		RefreshAssetList(DataTableList, UDataTable::StaticClass());
		break;
	case ETBDataWindowTab::CurveTables:
		RefreshAssetList(CurveTableList, UCurveTable::StaticClass());
		break;
	case ETBDataWindowTab::DataRegistries:
#if WITH_DATA_REGISTRY
		DataRegistryWidget.Refresh();
#endif
		break;
	default:
		break;
	}
}

void UTBDebugWindow_Data::RefreshAssetList(FTBDataWindowAssetList& OutAssetList, const UClass* InAssetClass)
{
	OutAssetList.Assets.Empty();
	IAssetRegistry::GetChecked().GetAssetsByClass(InAssetClass->GetClassPathName(), OutAssetList.Assets, true);
	OutAssetList.Assets.Sort([] (const FAssetData& First, const FAssetData& Second)
	{
		return First.AssetName.LexicalLess(Second.AssetName);
	});

	TSet<FString> TypePaths;
	for (const FAssetData& Asset : OutAssetList.Assets)
	{
		TypePaths.Add(GetAssetTypePath(Asset, OutAssetList.TypeTag));
	}

	OutAssetList.TypePaths = TypePaths.Array();
	OutAssetList.TypePaths.Sort([] (const FString& First, const FString& Second)
	{
		return FPackageName::ObjectPathToObjectName(First) < FPackageName::ObjectPathToObjectName(Second);
	});

	// There are no assets left of the selected type.
	if (!TypePaths.Contains(OutAssetList.SelectedTypePath))
	{
		OutAssetList.SelectedTypePath.Empty();
	}
}

FString UTBDebugWindow_Data::GetAssetTypePath(const FAssetData& InAsset, FName InTypeTag)
{
	FString TypePath;
	if (InTypeTag.IsNone() || !InAsset.GetTagValue(InTypeTag, TypePath) || TypePath.IsEmpty())
	{
		return InAsset.AssetClassPath.ToString();
	}

	return TypePath;
}

void UTBDebugWindow_Data::DrawTypeFilter(FTBDataWindowAssetList& InAssetList)
{
	const FString SelectedTypeName = InAssetList.SelectedTypePath.IsEmpty() ? "All" : FPackageName::ObjectPathToObjectName(InAssetList.SelectedTypePath);

	ImGui::SetNextItemSpan();
	if (!InAssetList.TypeCombo.Begin("##TypeFilter", TCHAR_TO_UTF8(*SelectedTypeName)))
	{
		return;
	}

	if (ImGui::Selectable("All", InAssetList.SelectedTypePath.IsEmpty()))
	{
		InAssetList.SelectedTypePath.Empty();
		ImGui::CloseCurrentPopup();
	}

	const FString TypeSearch = InAssetList.TypeCombo.GetSearchFilter();
	for (int32 i = 0; i < InAssetList.TypePaths.Num(); ++i)
	{
		const FString& TypePath = InAssetList.TypePaths[i];
		const FString TypeName = FPackageName::ObjectPathToObjectName(TypePath);
		if (!TypeSearch.IsEmpty() && !TypeName.Contains(TypeSearch))
		{
			continue;
		}

		// Types in different folders can have the same name.
		IMGUI_ID_SCOPE(i);

		if (ImGui::Selectable(TCHAR_TO_UTF8(*TypeName), TypePath == InAssetList.SelectedTypePath))
		{
			InAssetList.SelectedTypePath = TypePath;
			ImGui::CloseCurrentPopup();
		}

		ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*TypePath));
	}

	InAssetList.TypeCombo.End();
}

const FAssetData* UTBDebugWindow_Data::DrawAssetList(const char* InID, FTBDataWindowAssetList& InAssetList, const FSoftObjectPath& InSelectedPath, bool bDrawTypeFilter)
{
	IMGUI_ID_SCOPE(InID);

	if (bDrawTypeFilter)
	{
		DrawTypeFilter(InAssetList);
	}

	ImGui::SetNextItemSpan();
	InAssetList.SearchBar.Draw();

	const TArray<FString> SearchTerms = InAssetList.SearchBar.ToStrings();
	const FAssetData* ClickedAsset = nullptr;
	if (ImGui::BeginChild("##AssetList"))
	{
		for (int32 i = 0; i < InAssetList.Assets.Num(); ++i)
		{
			const FAssetData& Asset = InAssetList.Assets[i];
			if (!InAssetList.SelectedTypePath.IsEmpty() && GetAssetTypePath(Asset, InAssetList.TypeTag) != InAssetList.SelectedTypePath)
			{
				continue;
			}

			const FString AssetName = Asset.AssetName.ToString();
			if (!PassesSearch(SearchTerms, AssetName))
			{
				continue;
			}

			// Assets in different folders can have the same name.
			IMGUI_ID_SCOPE(i);

			if (ImGui::Selectable(TCHAR_TO_UTF8(*AssetName), Asset.GetSoftObjectPath() == InSelectedPath))
			{
				ClickedAsset = &Asset;
			}

			if (ImGui::IsItemHovered())
			{
				ImGui::HoveredTooltip("%s\n%s%s", TCHAR_TO_UTF8(*Asset.AssetClassPath.GetAssetName().ToString()), TCHAR_TO_UTF8(*Asset.PackageName.ToString()),
					Asset.IsAssetLoaded() ? "" : "\nNot loaded, selecting it loads it.");
			}

			if (ImGui::BeginPopupContextItem())
			{
				if (ImGui::Selectable("Open"))
				{
					FTBDebugLibrary::OpenObjectWindow(Asset.GetAsset());
				}
				ImGui::HoveredTooltip("Open this object in a new window.");
				
				ImGui::EndPopup();
			}
		}
	}

	ImGui::EndChild();
	return ClickedAsset;
}
