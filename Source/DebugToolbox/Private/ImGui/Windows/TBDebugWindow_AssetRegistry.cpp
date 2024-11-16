// Copyright Lewis Scrivens. All Rights Reserved.

#include "ImGui/Windows/TBDebugWindow_AssetRegistry.h"

#include <AssetRegistry/IAssetRegistry.h>

#include <imgui.h>
#include <imgui_internal.h>

UTBDebugWindow_AssetRegistry::UTBDebugWindow_AssetRegistry()
{
	WindowSettings.WindowTitle = "Asset Registry";
	WindowSettings.MenuTitle = "Asset Registry";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.bEnableMenuBar = true;
	WindowSettings.MenuTooltip = "Asset registry list";
}

void UTBDebugWindow_AssetRegistry::Initialise()
{	
	RefreshAssetList();
}

void UTBDebugWindow_AssetRegistry::DrawWindowContents()
{
	ImGui::PushID(GetUniqueID());
	ON_SCOPE_EXIT
	{
		ImGui::PopID();
	};
	
	if (ImGui::BeginMenuBar())
	{
		if (ImGui::BeginMenu("Options"))
		{
			if (ImGui::MenuItem("Refresh Asset List"))
			{
				RefreshAssetList();
			}
			
			ImGui::EndMenu();
		}

		ImGui::SameLine();
		ImGui::Dummy(ImVec2(1.0f, 0.0f));
		ImGui::SameLine();
		
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		SearchFilter.Draw();

		ImGui::EndMenuBar();
	}

	SearchString = SearchFilter.ToString();
	bSearchFilterActive = SearchFilter.IsSearchActive();

	if (AssetList.IsEmpty())
	{
		ImGui::Text("Asset list is empty?!");
		return;
	}

	constexpr ImGuiTableFlags TableFlags = ImGuiTableFlags_ScrollY | ImGuiTableFlags_Borders | ImGuiTableFlags_BordersH
		| ImGuiTableFlags_BordersV | ImGuiTableFlags_BordersInner | ImGuiTableFlags_BordersOuter | ImGuiTableFlags_RowBg
		| ImGuiTableFlags_Resizable | ImGuiTableFlags_Sortable;

	ImVec2 TableSize = ImVec2(0.0f, 0.0f);
	if (SelectedAsset.IsSet())
	{
		TableSize = ImVec2(0.0f, ImGui::GetContentRegionAvail().y * 0.6f);
	}

	TArray<FTBAssetData> FilteredAssetData;
	if (!bSearchFilterActive)
	{
		FilteredAssetData.Append(AssetList);
	}
	else
	{
		for (const FTBAssetData& AssetData : AssetList)
		{
			const FString AssetName = AssetData.AssetData.AssetName.ToString();
			if (AssetName.IsEmpty() || !AssetName.Contains(SearchString))
			{
				continue;
			}

			FilteredAssetData.Add(AssetData);
		}
	}
	
	if (ImGui::BeginTable("##AssetListTable", 2, TableFlags, TableSize))
	{
		ImGui::TableSetupColumn("Asset Name", ImGuiTableColumnFlags_DefaultSort
			| ImGuiTableColumnFlags_WidthStretch, 0.7f, 0);
		ImGui::TableSetupColumn("Loaded", ImGuiTableColumnFlags_DefaultSort
			| ImGuiTableColumnFlags_WidthStretch, 0.3f, 1);
		ImGui::TableHeadersRow();

		// Sort our data if sort specs have been changed!
		if (ImGuiTableSortSpecs* Sorting = ImGui::TableGetSortSpecs())
		{
			if (Sorting->Specs && (Sorting->SpecsDirty || bForceSort))
			{
				AssetList.Sort([Sorting](const FTBAssetData& First, const FTBAssetData& Second)
				{
					if (Sorting->Specs->ColumnIndex == 0)
					{
						const FString FirstName = First.AssetData.AssetName.ToString();
						const FString SecondName = Second.AssetData.AssetName.ToString();
						if (Sorting->Specs->SortDirection == ImGuiSortDirection_Ascending)
						{
							return FirstName < SecondName;
						}

						return FirstName > SecondName;
					}

					if (Sorting->Specs->SortDirection == ImGuiSortDirection_Ascending)
					{
						return First.bIsLoaded < Second.bIsLoaded;
					}

					return First.bIsLoaded > Second.bIsLoaded;
				});

				Sorting->SpecsDirty = false;
				bForceSort = false;
			}
		}
		
		ImGuiListClipper Clipper;
		Clipper.Begin(FilteredAssetData.Num());
		while (Clipper.Step())
		{
			for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
			{
				FTBAssetData& AssetData = FilteredAssetData[i];
				const FString AssetName = AssetData.AssetData.AssetName.ToString();
				if (bSearchFilterActive && !AssetName.Contains(SearchString))
				{
					continue;
				}
			
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				ImGui::PushID(AssetData.AssetID);

				const bool bIsSelected = SelectedAsset.IsSet() ? AssetData.AssetID == SelectedAsset.GetValue().AssetID : false;
				if (ImGui::Selectable("", bIsSelected, ImGuiSelectableFlags_SpanAllColumns
					| ImGuiSelectableFlags_AllowOverlap))
				{
					SelectedAsset = AssetData;
				}

				ImGui::SameLine();
				ImGui::Text(TCHAR_TO_ANSI(*AssetName));
				ImGui::TableNextColumn();
				
				const FColor LoadedColor = AssetData.bIsLoaded ? FColor::Green : FColor::Red;
				ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ConvertToImU32(LoadedColor));
				ImGui::Text(AssetData.bIsLoaded ? "Loaded" : "Unloaded");
				ImGui::PopStyleColor();
				
				ImGui::PopID();
			}
		}

		ImGui::EndTable();
	}

	if (!SelectedAsset.IsSet())
	{
		return;
	}

	ImGui::Separator();
	ImGui::Spacing();
	
	const FAssetData& AssetData = SelectedAsset.GetValue().AssetData;
	if (ImGui::BeginTable("##AssetDataTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		ImGui::Text("Name");
		ImGui::TableNextColumn();
		ImGui::TextSelectable(TCHAR_TO_ANSI(*AssetData.AssetName.ToString()));

		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		ImGui::Text("Class Path");
		ImGui::TableNextColumn();
		ImGui::TextSelectable(TCHAR_TO_ANSI(*AssetData.AssetClassPath.ToString()));

		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		ImGui::Text("Object Path");
		ImGui::TableNextColumn();
		ImGui::TextSelectable(TCHAR_TO_ANSI(*AssetData.GetSoftObjectPath().ToString()));

		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		if (AssetData.GetPrimaryAssetId().IsValid())
		{
			ImGui::Text("Primary Asset ID");
			ImGui::TableNextColumn();
			ImGui::TextSelectable(TCHAR_TO_ANSI(*AssetData.GetPrimaryAssetId().ToString()));

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
		}

		// Try draw memory size of the asset.
		UObject* const AssetObject = AssetData.GetAsset();
		if (IsValid(AssetObject))
		{
			ImGui::Text("Resource Size");
			ImGui::TableNextColumn();

			const uint64 EstimatedBytesSize = AssetObject->GetResourceSizeBytes(EResourceSizeMode::EstimatedTotal);
			const double EstimatedKilobytesSize = static_cast<double>(EstimatedBytesSize) / 1024.0;
			ImGui::Text("%.4f Kb", EstimatedKilobytesSize);
		}

		ImGui::EndTable();
	}
}

void UTBDebugWindow_AssetRegistry::SetAssetDataSelection(const FAssetData& SelectedAssetData)
{
	FTBAssetData* FoundAssetData = AssetList.FindByPredicate([SelectedAssetData](const FTBAssetData& AssetData)
	{
		return SelectedAssetData == AssetData.AssetData;
	});

	if (FoundAssetData)
	{
		SelectedAsset = *FoundAssetData;
	}
}

void UTBDebugWindow_AssetRegistry::RefreshAssetList()
{
	AssetList.Empty();
	const IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();

	TArray<FAssetData> AllAssetData;
	AssetRegistry.GetAllAssets(AllAssetData);
	
	for (int32 i = 0; i < AllAssetData.Num(); ++i)
	{
		const FAssetData& AssetData = AllAssetData[i];
		
		FTBAssetData NewAssetData;
		NewAssetData.AssetData = AssetData;
		NewAssetData.bIsLoaded = AssetData.IsAssetLoaded();
		NewAssetData.AssetID = i;
		AssetList.Add(NewAssetData);
	}

	bForceSort = true;
}
