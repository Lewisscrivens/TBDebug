// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Asset.h"

#include <AssetRegistry/AssetDataTagMap.h>
#include <AssetRegistry/IAssetRegistry.h>
#include <Interfaces/IPluginManager.h>

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Utils/TBDebugUtils.h"

namespace TBDebugAssetUtils
{
	enum EColumn : int32
	{
		Column_Name,
		Column_Type,
		Column_Path,
		Column_DiskSize,
		Column_Loaded
	};

	/// @brief Returns true if a content root is never shown as it has no assets to browse, false otherwise.
	static bool IsHiddenRoot(const FStringView InRoot)
	{
		return InRoot == TEXTVIEW("Script") || InRoot == TEXTVIEW("Temp") || InRoot == TEXTVIEW("Memory") || InRoot == TEXTVIEW("Extra");
	}

	/// @brief Returns the first path segment, e.g. "Game" for "/Game/Maps".
	static FStringView GetRoot(const FString& InPackagePath)
	{
		FStringView Path(InPackagePath);
		Path.RightChopInline(1);
		int32 SlashIndex = INDEX_NONE;
		return Path.FindChar(TEXT('/'), SlashIndex) ? Path.Left(SlashIndex) : Path;
	}

	/// @brief Get a color for a class that is always the same, so that types are easy to tell apart in the list.
	static FColor GetClassColor(FName InClassName)
	{
		const uint32 Hash = GetTypeHash(InClassName);
		return FLinearColor::MakeFromHSV8(static_cast<uint8>(Hash % 255), 150, 240).ToFColor(true);
	}

	/// @brief Get the text of a size in bytes, or a dash if the size is unknown.
	static FString GetSizeText(int64 InBytes)
	{
		return InBytes >= 0 ? FTBDebugWidgetLibrary::GetMemoryText(static_cast<uint64>(InBytes)) : FString("-");
	}
}

UTBDebugWindow_Asset::UTBDebugWindow_Asset()
{
	WindowSettings.WindowTitle = "Asset";
	WindowSettings.MenuTitle = "Asset";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Browse every asset by folder and type, with tags, dependencies and references";
	WindowSettings.WindowSize = FVector2D(1000.0, 720.0);
	WindowSettings.bAllowMultipleInstances = false;
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
}

void UTBDebugWindow_Asset::OnWindowCreated()
{
	Super::OnWindowCreated();

	SearchFilter.OnSearchUpdatedEvent.AddWeakLambda(this, [this]
	{
		RefreshFilteredList();
	});

	SelectedFolder = TEXT("/Game");
	RefreshAssetList();
}

bool UTBDebugWindow_Asset::IsPathVisible(const FString& InPackagePath) const
{
	const FStringView Root = TBDebugAssetUtils::GetRoot(InPackagePath);
	if (TBDebugAssetUtils::IsHiddenRoot(Root))
	{
		return false;
	}

	if (Root == TEXTVIEW("Game"))
	{
		return true;
	}

	if (Root == TEXTVIEW("Engine"))
	{
		return bShowEngineContent;
	}

	// Content from plugins. Engine plugins use the engine content option.
	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(Root);
	if (Plugin.IsValid() && Plugin->GetLoadedFrom() == EPluginLoadedFrom::Engine)
	{
		return bShowEngineContent;
	}

	return bShowPluginContent;
}

void UTBDebugWindow_Asset::RefreshAssetList()
{
	AssetList.Empty();
	const IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();

	TArray<FAssetData> AllAssetData;
	AssetRegistry.GetAllAssets(AllAssetData);

	AssetList.Reserve(AllAssetData.Num());
	TMap<FName, int32> Counts;
	for (int32 i = 0; i < AllAssetData.Num(); ++i)
	{
		FTBAssetData NewAssetData;
		NewAssetData.AssetData = MoveTemp(AllAssetData[i]);
		NewAssetData.ClassName = NewAssetData.AssetData.AssetClassPath.GetAssetName();
		NewAssetData.PackagePath = NewAssetData.AssetData.PackagePath.ToString();
		NewAssetData.AssetID = i;
		++Counts.FindOrAdd(NewAssetData.ClassName);
		AssetList.Add(MoveTemp(NewAssetData));
	}

	ClassCounts.Empty();
	for (const TPair<FName, int32>& Pair : Counts)
	{
		ClassCounts.Emplace(Pair.Key, Pair.Value);
	}

	ClassCounts.Sort([] (const TPair<FName, int32>& First, const TPair<FName, int32>& Second)
	{
		return First.Value > Second.Value;
	});

	SelectedAssetIndex = INDEX_NONE;
	RebuildFolders();
	RefreshFilteredList();
	bForceSort = true;
}

void UTBDebugWindow_Asset::RebuildFolders()
{
	Folders.Empty();
	FolderIndices.Empty();

	FTBContentFolder& Root = Folders.AddDefaulted_GetRef();
	Root.Name = "All";

	auto FindOrAddFolder = [this] (const FString& InPath) -> int32
	{
		if (const int32* const ExistingIndex = FolderIndices.Find(InPath))
		{
			return *ExistingIndex;
		}

		// Walk down from the root creating each missing parent.
		TArray<FString> Segments;
		InPath.ParseIntoArray(Segments, TEXT("/"), true);

		int32 ParentIndex = 0;
		FString CurrentPath;
		for (const FString& Segment : Segments)
		{
			CurrentPath += TEXT("/") + Segment;
			if (const int32* const FolderIndex = FolderIndices.Find(CurrentPath))
			{
				ParentIndex = *FolderIndex;
				continue;
			}

			const int32 NewIndex = Folders.Num();
			FTBContentFolder& NewFolder = Folders.AddDefaulted_GetRef();
			NewFolder.Name = Segment;
			NewFolder.Path = CurrentPath;
			Folders[ParentIndex].Children.Add(NewIndex);
			FolderIndices.Add(CurrentPath, NewIndex);
			ParentIndex = NewIndex;
		}

		return ParentIndex;
	};

	for (const FTBAssetData& Asset : AssetList)
	{
		if (!IsPathVisible(Asset.PackagePath))
		{
			continue;
		}

		// Add the asset to the count of its folder and every parent folder.
		int32 FolderIndex = FindOrAddFolder(Asset.PackagePath);
		FString ParentPath = Asset.PackagePath;
		while (true)
		{
			++Folders[FolderIndex].TotalAssets;
			int32 SlashIndex = INDEX_NONE;
			if (!ParentPath.FindLastChar(TEXT('/'), SlashIndex) || SlashIndex <= 0)
			{
				break;
			}

			ParentPath.LeftInline(SlashIndex);
			const int32* const ParentIndex = FolderIndices.Find(ParentPath);
			if (!ParentIndex)
			{
				break;
			}

			FolderIndex = *ParentIndex;
		}

		++Folders[0].TotalAssets;
	}

	// Sort the children by name.
	for (FTBContentFolder& Folder : Folders)
	{
		Folder.Children.Sort([this] (int32 FirstIndex, int32 SecondIndex)
		{
			return Folders[FirstIndex].Name < Folders[SecondIndex].Name;
		});
	}
}

void UTBDebugWindow_Asset::RefreshFilteredList()
{
	FilteredAssetIndices.Empty();

	const TArray<FString> SearchTerms = SearchFilter.ToStrings();
	const FString FolderPrefix = SelectedFolder + TEXT("/");
	for (int32 i = 0; i < AssetList.Num(); ++i)
	{
		const FTBAssetData& Asset = AssetList[i];
		if (!IsPathVisible(Asset.PackagePath))
		{
			continue;
		}

		// An empty selected folder is the "All" root.
		if (!SelectedFolder.IsEmpty() && Asset.PackagePath != SelectedFolder && !(bIncludeSubfolders && Asset.PackagePath.StartsWith(FolderPrefix)))
		{
			continue;
		}

		if (!TypeFilter.IsEmpty() && !TypeFilter.Contains(Asset.ClassName))
		{
			continue;
		}

		if (bLoadedOnly && !Asset.AssetData.IsAssetLoaded())
		{
			continue;
		}

		bool bPassesSearch = true;
		for (const FString& SearchTerm : SearchTerms)
		{
			if (!Asset.AssetData.AssetName.ToString().Contains(SearchTerm) && !Asset.PackagePath.Contains(SearchTerm))
			{
				bPassesSearch = false;
				break;
			}
		}

		if (bPassesSearch)
		{
			FilteredAssetIndices.Add(i);
		}
	}

	bForceSort = true;
}

int64 UTBDebugWindow_Asset::GetDiskSize(FTBAssetData& InAsset) const
{
	if (!InAsset.DiskSize.IsSet())
	{
		const TOptional<FAssetPackageData> PackageData = IAssetRegistry::GetChecked().GetAssetPackageDataCopy(InAsset.AssetData.PackageName);
		InAsset.DiskSize = PackageData.IsSet() ? PackageData->DiskSize : -1;
	}

	return InAsset.DiskSize.GetValue();
}

void UTBDebugWindow_Asset::SortByColumn(const int32 InColumn, bool bAscending)
{
	using namespace TBDebugAssetUtils;

	FilteredAssetIndices.Sort([this, InColumn, bAscending] (const int32 FirstIndex, const int32 SecondIndex)
	{
		FTBAssetData& First = AssetList[FirstIndex];
		FTBAssetData& Second = AssetList[SecondIndex];

		int64 Comparison = 0;
		switch (InColumn)
		{
			case Column_Type:
			{
				Comparison = First.ClassName.Compare(Second.ClassName);
				break;
			}
			case Column_Path:
			{
				Comparison = First.PackagePath.Compare(Second.PackagePath);
				break;
			}
			case Column_DiskSize:
			{
				Comparison = GetDiskSize(First) - GetDiskSize(Second);
				break;
			}
			case Column_Loaded:
			{
				Comparison = static_cast<int64>(First.AssetData.IsAssetLoaded()) - static_cast<int64>(Second.AssetData.IsAssetLoaded());
				break;
			}
			default: break;
		}

		if (Comparison == 0)
		{
			Comparison = First.AssetData.AssetName.Compare(Second.AssetData.AssetName);
		}

		return bAscending ? Comparison < 0 : Comparison > 0;
	});
}

void UTBDebugWindow_Asset::DrawWindowContents()
{
	DrawToolbar();

	if (AssetList.IsEmpty())
	{
		ImGui::TextDisabled("The asset registry is empty.");
		return;
	}

	// Two resizable columns: folder tree | assets and details.
	if (!ImGui::BeginTable("##ContentBrowserLayout", 2, ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV, ImGui::GetContentRegionAvail()))
	{
		return;
	}

	ImGui::TableSetupColumn("Folders", ImGuiTableColumnFlags_WidthStretch, 0.25f);
	ImGui::TableSetupColumn("Assets", ImGuiTableColumnFlags_WidthStretch, 0.75f);
	ImGui::TableNextRow();

	ImGui::TableNextColumn();
	if (ImGui::BeginChild("##Folders"))
	{
		DrawFolderTree();
	}

	ImGui::EndChild();

	ImGui::TableNextColumn();
	
	// Check this before drawing the table, as the selection can change while it's being drawn.
	const bool bDrawDetails = SelectedAssetIndex != INDEX_NONE;
	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	const float DetailsHeight = bDrawDetails ? AvailableHeight * DetailsHeightRatio : 0.0f;
	DrawAssetTable(AvailableHeight - DetailsHeight);
	if (bDrawDetails)
	{
		ImGui::VerticalSplitter("##DetailsSplitter", AvailableHeight, DetailsHeightRatio);
		
		if (ImGui::BeginChild("##AssetDetails"))
		{
			DrawAssetDetails();
		}
		
		ImGui::EndChild();
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Asset::DrawToolbar()
{
	if (!ImGui::BeginMenuBar())
	{
		return;
	}

	if (ImGui::BeginMenu("Options"))
	{
		if (ImGui::MenuItem("Refresh Asset List"))
		{
			RefreshAssetList();
		}

		ImGui::Separator();

		bool bRebuild = false;
		bRebuild |= ImGui::MenuItem("Show Engine Content", nullptr, &bShowEngineContent);
		bRebuild |= ImGui::MenuItem("Show Plugin Content", nullptr, &bShowPluginContent);
		if (bRebuild)
		{
			RebuildFolders();
			RefreshFilteredList();
		}

		if (ImGui::MenuItem("Show Loaded Only", nullptr, &bLoadedOnly))
		{
			RefreshFilteredList();
		}

		if (ImGui::MenuItem("Include Subfolders", nullptr, &bIncludeSubfolders))
		{
			RefreshFilteredList();
		}

		ImGui::EndMenu();
	}

	// Show how many types are picked, so that you can tell the list is filtered while the menu is closed.
	if (ImGui::BeginMenu(TypeFilter.IsEmpty() ? "Filter###TypeFilter" : ImGui::FormatTemp("Filter [%d]###TypeFilter", TypeFilter.Num())))
	{
		DrawTypeFilter();
		ImGui::EndMenu();
	}
	
	if (ImGui::BeginPopupContextItem("##TypeFilterContext"))
	{
		if (ImGui::MenuItem("Clear"))
		{
			TypeFilter.Empty();
			RefreshFilteredList();
		}

		ImGui::EndPopup();
	}

	ImGui::TextDisabled("%d / %d", FilteredAssetIndices.Num(), AssetList.Num());

	ImGui::SetNextItemSpan();
	SearchFilter.Draw();

	ImGui::EndMenuBar();
}

void UTBDebugWindow_Asset::DrawTypeFilter()
{
	ImGui::SetNextItemSpan();
	ImGui::InputTextWithHint("##TypeSearch", "Search types...", TypeSearch, IM_ARRAYSIZE(TypeSearch));

	// Ensure the list is wide enough for all items to avoid jarring resize during search.
	float ListWidth = 200.0f;
	for (const TPair<FName, int32>& ClassCount : ClassCounts)
	{
		const char* const TypeLabel = ImGui::FormatTemp("%s (%d)", TCHAR_TO_UTF8(*ClassCount.Key.ToString()), ClassCount.Value);
		ListWidth = FMath::Max(ListWidth, ImGui::CalcTextSize(TypeLabel).x);
	}

	const ImGuiStyle& Style = ImGui::GetStyle();
	ListWidth += ImGui::GetFontSize() * 2.0f + Style.ItemSpacing.x * 3.0f + Style.ScrollbarSize;

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Style.ItemSpacing.x, 0.0f));
	const bool bDrawTypes = ImGui::BeginChild("##Types", ImVec2(ListWidth, 360.0f), ImGuiChildFlags_AlwaysUseWindowPadding);
	ImGui::PopStyleVar();

	const FString TypeSearchString = UTF8_TO_TCHAR(TypeSearch);
	if (bDrawTypes)
	{
		// Keep the menu open so that multiple types can be picked.
		ImGui::PushItemFlag(ImGuiItemFlags_AutoClosePopups, false);

		for (const TPair<FName, int32>& ClassCount : ClassCounts)
		{
			const FString ClassName = ClassCount.Key.ToString();
			if (!TypeSearchString.IsEmpty() && !ClassName.Contains(TypeSearchString))
			{
				continue;
			}

			const bool bSelected = TypeFilter.Contains(ClassCount.Key);
			ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ToImVec4(TBDebugAssetUtils::GetClassColor(ClassCount.Key)));
			if (ImGui::MenuItem(ImGui::FormatTemp("%s (%d)", TCHAR_TO_UTF8(*ClassName), ClassCount.Value), nullptr, bSelected))
			{
				if (bSelected)
				{
					TypeFilter.Remove(ClassCount.Key);
				}
				else
				{
					TypeFilter.Add(ClassCount.Key);
				}

				RefreshFilteredList();
			}

			ImGui::PopStyleColor();
		}

		ImGui::PopItemFlag();
	}

	ImGui::EndChild();
}

void UTBDebugWindow_Asset::DrawFolderTree()
{
	if (Folders.IsEmpty())
	{
		return;
	}

	const bool bRootSelected = SelectedFolder.IsEmpty();
	ImGuiTreeNodeFlags RootFlags = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
	if (bRootSelected)
	{
		RootFlags |= ImGuiTreeNodeFlags_Selected;
	}

	const bool bRootOpen = ImGui::TreeNodeEx("##AllFolders", RootFlags, "All (%d)", Folders[0].TotalAssets);
	if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
	{
		SelectedFolder.Empty();
		RefreshFilteredList();
	}

	if (bRootOpen)
	{
		for (const int32 ChildIndex : Folders[0].Children)
		{
			DrawFolder(ChildIndex);
		}

		ImGui::TreePop();
	}
}

void UTBDebugWindow_Asset::DrawFolder(int32 InFolderIndex)
{
	const FTBContentFolder& Folder = Folders[InFolderIndex];
	IMGUI_ID_SCOPE(InFolderIndex);

	ImGuiTreeNodeFlags Flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_SpanAvailWidth;
	if (Folder.Children.IsEmpty())
	{
		Flags |= ImGuiTreeNodeFlags_Leaf;
	}

	if (SelectedFolder == Folder.Path)
	{
		Flags |= ImGuiTreeNodeFlags_Selected;
	}

	// Keep the path to the selected folder open.
	if (!SelectedFolder.IsEmpty() && SelectedFolder.StartsWith(Folder.Path + TEXT("/")))
	{
		ImGui::SetNextItemOpen(true, bScrollToSelection ? ImGuiCond_Always : ImGuiCond_Appearing);
	}

	const bool bOpen = ImGui::TreeNodeEx("##Folder", Flags, ICON_FA_FOLDER " %s (%d)", TCHAR_TO_UTF8(*Folder.Name), Folder.TotalAssets);
	if (bScrollToSelection && SelectedFolder == Folder.Path)
	{
		ImGui::SetScrollHereY();
	}

	if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
	{
		SelectedFolder = Folder.Path;
		RefreshFilteredList();
	}

	if (bOpen)
	{
		for (const int32 ChildIndex : Folder.Children)
		{
			DrawFolder(ChildIndex);
		}

		ImGui::TreePop();
	}
}

void UTBDebugWindow_Asset::DrawAssetTable(float InHeight)
{
	using namespace TBDebugAssetUtils;

	constexpr ImGuiTableFlags TableFlags = ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable
		| ImGuiTableFlags_Sortable | ImGuiTableFlags_Hideable | ImGuiTableFlags_SizingStretchProp;

	if (!ImGui::BeginTable("##AssetListTable", 5, TableFlags, ImVec2(0.0f, InHeight)))
	{
		return;
	}

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_WidthStretch, 0.35f, Column_Name);
	ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 0.18f, Column_Type);
	ImGui::TableSetupColumn("Path", ImGuiTableColumnFlags_WidthStretch, 0.3f, Column_Path);
	ImGui::TableSetupColumn("Disk Size", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_PreferSortDescending, 0.1f, Column_DiskSize);
	ImGui::TableSetupColumn("Loaded", ImGuiTableColumnFlags_WidthStretch, 0.07f, Column_Loaded);
	ImGui::TableHeadersRow();

	if (ImGuiTableSortSpecs* const SortSpecs = ImGui::TableGetSortSpecs())
	{
		if (SortSpecs->SpecsCount > 0 && (SortSpecs->SpecsDirty || bForceSort))
		{
			SortByColumn(SortSpecs->Specs[0].ColumnUserID, SortSpecs->Specs[0].SortDirection == ImGuiSortDirection_Ascending);
			SortSpecs->SpecsDirty = false;
			bForceSort = false;
		}
	}

	// Showing a folder rebuilds the filtered list, so wait until every row has been drawn.
	int32 ShowFolderAssetIndex = INDEX_NONE;

	const int32 ScrollToRow = bScrollToSelection ? FilteredAssetIndices.Find(SelectedAssetIndex) : INDEX_NONE;
	bScrollToSelection = false;

	ImGuiListClipper Clipper;
	Clipper.Begin(FilteredAssetIndices.Num());
	if (ScrollToRow != INDEX_NONE)
	{
		// Make sure this row is drawn even if it's out of view, otherwise we can't scroll to it.
		Clipper.IncludeItemByIndex(ScrollToRow);
	}

	while (Clipper.Step())
	{
		for (int32 Row = Clipper.DisplayStart; Row < Clipper.DisplayEnd; ++Row)
		{
			const int32 AssetIndex = FilteredAssetIndices[Row];
			FTBAssetData& Asset = AssetList[AssetIndex];
			IMGUI_ID_SCOPE(Asset.AssetID);

			ImGui::TableNextRowFirstColumn();
			const bool bSelected = SelectedAssetIndex == AssetIndex;
			if (ImGui::Selectable("##AssetSelectable", bSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap))
			{
				if (bSelected)
				{
					SelectedAssetIndex = INDEX_NONE;
				}
				else
				{
					SetAssetDataSelection(Asset.AssetData);
				}
			}

			if (Row == ScrollToRow)
			{
				ImGui::SetScrollHereY();
			}

			if (ImGui::BeginPopupContextItem("##AssetContext"))
			{
				if (ImGui::MenuItem("Open (loads the asset)"))
				{
					FTBDebugLibrary::OpenObjectWindow(Asset.AssetData.GetAsset(), true);
				}

				if (ImGui::MenuItem("Copy Object Path"))
				{
					ImGui::SetClipboardText(TCHAR_TO_UTF8(*Asset.AssetData.GetSoftObjectPath().ToString()));
				}

				if (ImGui::MenuItem("Copy Reference"))
				{
					ImGui::SetClipboardText(TCHAR_TO_UTF8(*Asset.AssetData.GetExportTextName()));
				}

				if (ImGui::MenuItem("Show Folder"))
				{
					ShowFolderAssetIndex = AssetIndex;
				}

				ImGui::EndPopup();
			}

			ImGui::SameLine();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*Asset.AssetData.AssetName.ToString()));

			ImGui::TableNextColumn();
			ImGui::TextColored(ImGui::ToImVec4(GetClassColor(Asset.ClassName)), "%s", TCHAR_TO_UTF8(*Asset.ClassName.ToString()));

			ImGui::TableNextColumn();
			ImGui::TextDisabled("%s", TCHAR_TO_UTF8(*Asset.PackagePath));

			ImGui::TableNextColumn();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*GetSizeText(GetDiskSize(Asset))));

			ImGui::TableNextColumn();
			// Read the live state, assets can be loaded/unloaded after the list was gathered.
			if (Asset.AssetData.IsAssetLoaded())
			{
				ImGui::TextColored(ImGui::ToImVec4(FColor(90, 210, 110)), "Yes");
			}
			else
			{
				ImGui::TextDisabled("No");
			}
		}
	}

	ImGui::EndTable();

	if (AssetList.IsValidIndex(ShowFolderAssetIndex))
	{
		SelectedFolder = AssetList[ShowFolderAssetIndex].PackagePath;
		RefreshFilteredList();
	}
}

void UTBDebugWindow_Asset::DrawAssetDetails()
{
	if (!AssetList.IsValidIndex(SelectedAssetIndex))
	{
		return;
	}

	FTBAssetData& Asset = AssetList[SelectedAssetIndex];
	const FAssetData& AssetData = Asset.AssetData;
	
	ImGui::Spacing(2);
	ImGui::SameLine();
	ImGui::TextAligned("%s", TCHAR_TO_UTF8(*AssetData.AssetName.ToString()));
	
	UObject* const LoadedObject = AssetData.FastGetAsset(false);

	// Right align the buttons.
	const ImGuiStyle& Style = ImGui::GetStyle();
	const float ButtonsWidth = ImGui::CalcTextSize(LoadedObject ? "Open" : "Load").x + ImGui::CalcTextSize("Copy Path").x
		+ Style.FramePadding.x * 4.0f + Style.ItemSpacing.x;
	ImGui::SameLine();
	ImGui::RightAlignItem(ButtonsWidth);
	
	if (LoadedObject)
	{
		if (ImGui::SmallButton("Open"))
		{
			FTBDebugLibrary::OpenObjectWindow(LoadedObject, true);
		}
	}
	else if (ImGui::SmallButton("Load"))
	{
		LoadPackage(nullptr, *AssetData.PackageName.ToString(), LOAD_None, nullptr, nullptr);
	}
	
	ImGui::SameLine();
	if (ImGui::SmallButton("Copy Path"))
	{
		ImGui::SetClipboardText(TCHAR_TO_UTF8(*AssetData.GetSoftObjectPath().ToString()));
	}
	
	ImGui::Separator();
	
	ImGui::Spacing();
	if (!ImGui::BeginTabBar("##AssetDetailTabs"))
	{
		return;
	}

	if (ImGui::BeginTabItem("Info", nullptr))
	{
		if (ImGui::BeginTable("##AssetInfo", 2, FTBDebugUtils::DebugTableFlags | ImGuiTableFlags_ScrollY))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

			FTBDebugWidgetLibrary::DrawDetailsRow("Class", AssetData.AssetClassPath.ToString());
			FTBDebugWidgetLibrary::DrawDetailsRow("Object Path", AssetData.GetSoftObjectPath().ToString());
			FTBDebugWidgetLibrary::DrawDetailsRow("Package", AssetData.PackageName.ToString());
			if (AssetData.GetPrimaryAssetId().IsValid())
			{
				FTBDebugWidgetLibrary::DrawDetailsRow("Primary Asset ID", AssetData.GetPrimaryAssetId().ToString());
			}

			FTBDebugWidgetLibrary::BeginDetailsRow("Disk Size");
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*TBDebugAssetUtils::GetSizeText(GetDiskSize(Asset))));

			// Only show this if something else has already loaded the asset. We never want to load it just to view it.
			FTBDebugWidgetLibrary::BeginDetailsRow("Resource Size");
			if (LoadedObject)
			{
				FTBDebugWidgetLibrary::DrawMemoryText(LoadedObject->GetResourceSizeBytes(EResourceSizeMode::EstimatedTotal));
			}
			else
			{
				ImGui::TextDisabled("Not loaded");
			}

			ImGui::EndTable();
		}

		ImGui::EndTabItem();
	}
	
	if (ImGui::BeginTabItem("Tags", nullptr))
	{
		if (ImGui::BeginTable("##AssetTags", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable))
		{
			ImGui::TableSetupColumn("Tag", ImGuiTableColumnFlags_WidthStretch, 0.3f);
			ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.7f);
			ImGui::TableHeadersRow();

			AssetData.EnumerateTags([] (TPair<FName, FAssetTagValueRef> InTag)
			{
				IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*InTag.Key.ToString()));

				ImGui::TableNextRowFirstColumn();
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*InTag.Key.ToString()));
				ImGui::TableNextColumn();
				ImGui::TextSelectable("%s", TCHAR_TO_UTF8(*InTag.Value.AsString()));
			});

			ImGui::EndTable();
		}

		ImGui::EndTabItem();
	}

	auto DrawPackageList = [this] (const char* InId, const TArray<FName>& InPackages)
	{
		if (InPackages.IsEmpty())
		{
			ImGui::TextDisabled("None");
			return;
		}

		// Selecting a package changes the list we're drawing, so wait until the loop has finished.
		FName PackageToSelect = NAME_None;
		if (ImGui::BeginChild(InId))
		{
			for (const FName PackageName : InPackages)
			{
				if (ImGui::Selectable(TCHAR_TO_UTF8(*PackageName.ToString())))
				{
					PackageToSelect = PackageName;
				}
			}
		}

		ImGui::EndChild();

		if (!PackageToSelect.IsNone())
		{
			SelectPackage(PackageToSelect);
		}
	};
	
	if (ImGui::BeginTabItem("Dependencies", nullptr))
	{
		DrawPackageList("##Dependencies", SelectedDependencies);
		ImGui::EndTabItem();
	}
	
	if (ImGui::BeginTabItem("Referencers", nullptr))
	{
		DrawPackageList("##Referencers", SelectedReferencers);
		ImGui::EndTabItem();
	}

	ImGui::EndTabBar();
}

void UTBDebugWindow_Asset::SetAssetDataSelection(const FAssetData& InSelectedAssetData)
{
	SelectedAssetIndex = AssetList.IndexOfByPredicate([&InSelectedAssetData] (const FTBAssetData& AssetData)
	{
		return InSelectedAssetData == AssetData.AssetData;
	});

	SelectedDependencies.Empty();
	SelectedReferencers.Empty();
	if (SelectedAssetIndex == INDEX_NONE)
	{
		return;
	}

	const IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();
	AssetRegistry.GetDependencies(InSelectedAssetData.PackageName, SelectedDependencies);
	AssetRegistry.GetReferencers(InSelectedAssetData.PackageName, SelectedReferencers);
	SelectedDependencies.Sort(FNameLexicalLess());
	SelectedReferencers.Sort(FNameLexicalLess());
}

void UTBDebugWindow_Asset::ShowAsset(const FAssetData& InAssetData)
{
	SetAssetDataSelection(InAssetData);
	if (SelectedAssetIndex == INDEX_NONE)
	{
		// The asset could be newer than our list, so refresh it and try again.
		RefreshAssetList();
		SetAssetDataSelection(InAssetData);
	}

	if (SelectedAssetIndex == INDEX_NONE)
	{
		return;
	}

	SelectedFolder = AssetList[SelectedAssetIndex].PackagePath;
	if (!IsPathVisible(SelectedFolder))
	{
		bShowEngineContent = true;
		bShowPluginContent = true;
		RebuildFolders();
	}

	// Only clear the filters if they're hiding the asset.
	RefreshFilteredList();
	if (!FilteredAssetIndices.Contains(SelectedAssetIndex))
	{
		TypeFilter.Empty();
		bLoadedOnly = false;
		SearchFilter.ClearSearchFilter();
		RefreshFilteredList();
	}

	bScrollToSelection = true;
}

void UTBDebugWindow_Asset::SelectPackage(FName InPackageName)
{
	const FTBAssetData* const Asset = AssetList.FindByPredicate([InPackageName] (const FTBAssetData& InAsset)
	{
		return InAsset.AssetData.PackageName == InPackageName;
	});

	if (Asset)
	{
		ShowAsset(Asset->AssetData);
	}
}
