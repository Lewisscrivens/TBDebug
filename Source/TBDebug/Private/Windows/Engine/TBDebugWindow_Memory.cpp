// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Memory.h"

#include <ContentStreaming.h>
#include <DynamicRHI.h>
#include <Engine/Engine.h>
#include <Engine/SkeletalMesh.h>
#include <Engine/StaticMesh.h>
#include <Engine/Texture.h>
#include <Engine/Texture2D.h>
#include <Engine/TextureRenderTarget.h>
#include <Engine/TextureRenderTarget2D.h>
#include <HAL/PlatformMemory.h>
#include <HAL/ThreadManager.h>
#include <Misc/PackageName.h>
#include <Rendering/SkeletalMeshRenderData.h>
#include <RHI.h>
#include <RHIStats.h>
#include <UObject/GarbageCollection.h>
#include <UObject/UObjectArray.h>
#include <UObject/UObjectIterator.h>

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Managers/TBDebugGraphManager.h"
#include "Utils/TBDebugUtils.h"

static constexpr ImGuiTableFlags ListTableFlags = ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
	ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Sortable;

static void DrawMemoryRow(const char* InLabel, uint64 InBytes)
{
	ImGui::TableNextRowFirstColumn();
	ImGui::TextUnformatted(InLabel);
	ImGui::TableNextColumn();
	FTBDebugWidgetLibrary::DrawMemoryText(InBytes);
}

/// @brief Draw a labeled bar of how much is used, which changes color as it fills up.
static void DrawUsageBar(const char* InLabel, double InUsed, double InTotal, const FString& InText)
{
	const float Usage = InTotal > 0.0 ? static_cast<float>(FMath::Clamp(InUsed / InTotal, 0.0, 1.0)) : 0.0f;

	FColor BarColor(80, 170, 110);
	if (Usage > 0.9f)
	{
		BarColor = FColor(230, 80, 70);
	}
	else if (Usage > 0.75f)
	{
		BarColor = FColor(230, 170, 50);
	}

	ImGui::TextUnformatted(InLabel);
	ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImGui::ToImVec4(BarColor));
	ImGui::ProgressBar(Usage, ImVec2(-FLT_MIN, 0.0f), TCHAR_TO_UTF8(*InText));
	ImGui::PopStyleColor();
}

static void DrawMemoryUsageBar(const char* InLabel, uint64 InUsed, uint64 InTotal)
{
	const FString UsageText = FString::Printf(TEXT("%s / %s"), *FTBDebugWidgetLibrary::GetMemoryText(InUsed), *FTBDebugWidgetLibrary::GetMemoryText(InTotal));
	DrawUsageBar(InLabel, static_cast<double>(InUsed), static_cast<double>(InTotal), UsageText);
}

/// @brief Draw the menu options that open an object and its asset.
static void DrawOpenObjectOptions(UObject* InObject)
{
	if (ImGui::Selectable("Open Object"))
	{
		FTBDebugLibrary::OpenObjectWindow(InObject);
	}

	if (InObject->IsAsset() && ImGui::Selectable("Open Asset"))
	{
		FTBDebugLibrary::OpenAssetWindow(FAssetData(InObject));
	}
}

/// @brief Get the path of the object that made a GPU resource, empty if it was not made by one.
static FSoftObjectPath GetResourceOwnerPath(const FString& InOwnerName)
{
	if (!InOwnerName.StartsWith(TEXT("/")))
	{
		return FSoftObjectPath();
	}

	// Meshes have the LOD after their path and materials only have their package, so handle both of them here.
	FString OwnerPath = InOwnerName;
	int32 SpaceIdx = INDEX_NONE;
	if (OwnerPath.FindChar(TEXT(' '), SpaceIdx))
	{
		OwnerPath.LeftInline(SpaceIdx);
	}

	if (!OwnerPath.Contains(TEXT(".")))
	{
		OwnerPath += "." + FPackageName::GetShortName(OwnerPath);
	}

	return FSoftObjectPath(OwnerPath);
}

/// @brief Draw the right-click menu of the current table row for a GPU resource that is listed in it.
static void DrawResourceRowMenu(const FTBDebugGPUResourceEntry& InResource)
{
	if (!ImGui::TableRowBeginPopupContextItem("##ResourceRowMenu"))
	{
		return;
	}

	const FSoftObjectPath OwnerPath = GetResourceOwnerPath(InResource.OwnerName);
	UObject* const Owner = OwnerPath.ResolveObject();
	if (IsValid(Owner))
	{
		DrawOpenObjectOptions(Owner);
	}

	if (OwnerPath.IsValid() && ImGui::Selectable("Copy Path"))
	{
		ImGui::SetClipboardText(TCHAR_TO_UTF8(*OwnerPath.ToString()));
	}

	if (ImGui::Selectable("Copy Name"))
	{
		ImGui::SetClipboardText(TCHAR_TO_UTF8(*InResource.ItemName));
	}

	ImGui::EndPopup();
}

/// @brief Draw the right click menu of the current table row for an object that is listed in it.
static void DrawObjectRowMenu(UObject* InObject)
{
	if (!IsValid(InObject) || !ImGui::TableRowBeginPopupContextItem("##ObjectRowMenu"))
	{
		return;
	}

	DrawOpenObjectOptions(InObject);

	if (ImGui::Selectable("Copy Path"))
	{
		ImGui::SetClipboardText(TCHAR_TO_UTF8(*InObject->GetPathName()));
	}

	ImGui::EndPopup();
}

/// @brief Returns the text color of a type of load, where sync stands out as it blocks the game.
static FColor GetLoadTypeColor(ETBDebugLoadType InType)
{
	return InType == ETBDebugLoadType::Sync ? FColor(255, 190, 60) : FColor(110, 170, 255);
}

/// @brief Get the native functions that led to a load, innermost first.
static TArray<FString> GetLoadCallStack(const FTBDebugLoadEntry& InLoad)
{
	TArray<FString> Functions;
	Functions.Reserve(InLoad.CallStack.Num());
	for (const uint64 ProgramCounter : InLoad.CallStack)
	{
		Functions.Add(FTBDebugLibrary::GetFunctionName(ProgramCounter));
	}

	// Remove the functions that recorded the load, which are all before the engine's own load function.
	const int32 LoadFunctionIdx = Functions.IndexOfByPredicate([] (const FString& Function)
	{
		return Function.Contains(TEXT("LoadPackage"));
	});

	if (LoadFunctionIdx > 0)
	{
		Functions.RemoveAt(0, LoadFunctionIdx);
	}

	return Functions;
}

/// @brief Draw the right click menu of a load.
static void DrawLoadMenu(const FTBDebugLoadEntry& InLoad)
{
	UObject* const Asset = GetResourceOwnerPath(InLoad.PackageName).ResolveObject();
	if (IsValid(Asset))
	{
		DrawOpenObjectOptions(Asset);
	}

	if (ImGui::Selectable("Copy Path"))
	{
		ImGui::SetClipboardText(TCHAR_TO_UTF8(*InLoad.PackageName));
	}

	if (ImGui::Selectable("Copy Call Stack"))
	{
		const FString CallStackText = InLoad.BlueprintCallStack + FString::Join(GetLoadCallStack(InLoad), LINE_TERMINATOR);
		ImGui::SetClipboardText(TCHAR_TO_UTF8(*CallStackText));
	}
}

/// @brief Returns the column the current table should be sorted by, or INDEX_NONE if it is still in order.
static int32 UpdateTableSort(bool& bOutForceSort, bool& bOutAscending)
{
	ImGuiTableSortSpecs* const Sorting = ImGui::TableGetSortSpecs();
	if (!Sorting || !Sorting->Specs || (!Sorting->SpecsDirty && !bOutForceSort))
	{
		return INDEX_NONE;
	}

	Sorting->SpecsDirty = false;
	bOutForceSort = false;
	bOutAscending = Sorting->Specs->SortDirection == ImGuiSortDirection_Ascending;
	return Sorting->Specs->ColumnIndex;
}

/// @brief Get the name of a texture group without the prefix that they all share.
static FString GetTextureGroupName(TextureGroup InGroup)
{
	FString GroupName = StaticEnum<TextureGroup>()->GetNameStringByValue(InGroup);
	GroupName.RemoveFromStart(TEXT("TEXTUREGROUP_"));
	return GroupName;
}

/// @brief Get the color of a texture group, spread out so that groups next to each other are easy to tell apart.
static FColor GetTextureGroupColor(TextureGroup InGroup)
{
	return FLinearColor::MakeFromHSV8(static_cast<uint8>(InGroup * 158), 150, 230).ToFColor(true);
}

UTBDebugWindow_Memory::UTBDebugWindow_Memory()
{
	WindowSettings.WindowTitle = "Memory";
	WindowSettings.MenuTitle = "Memory";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "System, graphics and texture memory, with the textures, GPU resources and meshes that use it, and the packages that are loaded";
	WindowSettings.WindowSize = FVector2D(850.0, 700.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_Memory::DrawWindowContents()
{
	if (!ImGui::BeginTabBar("##MemoryTabs"))
	{
		return;
	}

	if (ImGui::BeginTabItem("Overview"))
	{
		DrawOverviewTab();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Textures"))
	{
		if (ImGui::BeginChild("##TexturesChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
		{
			DrawTexturesTab();
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Resources"))
	{
		if (ImGui::BeginChild("##GPUResourcesChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
		{
			DrawGPUResourcesTab();
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Meshes"))
	{
		if (ImGui::BeginChild("##MeshesChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
		{
			DrawMeshesTab();
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Loading"))
	{
		if (ImGui::BeginChild("##LoadingChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
		{
			DrawLoadingTab();
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	ImGui::EndTabBar();
}

void UTBDebugWindow_Memory::DrawOverviewTab()
{
	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	const float GraphHeight = AvailableHeight * GraphHeightRatio;
	if (ImGui::BeginChild("##MemoryTotals", ImVec2(0.0f, AvailableHeight - GraphHeight - ImGui::GetStyle().ItemSpacing.y)))
	{
		if (ImGui::BeginTable("##MemoryTotalsLayout", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_BordersInnerV))
		{
			ImGui::TableNextRowFirstColumn();
			DrawSystemMemory();

			ImGui::TableNextColumn();
			DrawGraphicsMemory();

			ImGui::EndTable();
		}
	}

	ImGui::EndChild();

	ImGui::VerticalSplitter("##GraphSplitter", AvailableHeight, GraphHeightRatio);

	if (ImGui::BeginChild("##MemoryGraph"))
	{
		FTBDebugWidgetLibrary::DrawGraph(TBDebugGraphs::Graph_Memory);
	}

	ImGui::EndChild();
}

void UTBDebugWindow_Memory::DrawSystemMemory()
{
	const FPlatformMemoryStats MemoryStats = FPlatformMemory::GetStats();

	ImGui::SeparatorText("System Memory");
	DrawMemoryUsageBar("Physical (process)", MemoryStats.UsedPhysical, MemoryStats.TotalPhysical);
	DrawMemoryUsageBar("Physical (system)", MemoryStats.TotalPhysical - MemoryStats.AvailablePhysical, MemoryStats.TotalPhysical);

	if (ImGui::BeginTable("##SystemMemoryTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		DrawMemoryRow("Used Physical", MemoryStats.UsedPhysical);
		DrawMemoryRow("Peak Used Physical", MemoryStats.PeakUsedPhysical);
		DrawMemoryRow("Available Physical", MemoryStats.AvailablePhysical);
		DrawMemoryRow("Total Physical", MemoryStats.TotalPhysical);
		DrawMemoryRow("Used Virtual", MemoryStats.UsedVirtual);
		DrawMemoryRow("Peak Used Virtual", MemoryStats.PeakUsedVirtual);

		ImGui::EndTable();
	}

	ImGui::SeparatorText("Garbage Collection");

	const int32 NumObjects = GUObjectArray.GetObjectArrayNumMinusAvailable();
	const int32 MaxObjects = GUObjectArray.GetObjectArrayCapacity();
	DrawUsageBar("UObjects", NumObjects, MaxObjects, FString::Printf(TEXT("%s / %s"), *FText::AsNumber(NumObjects).ToString(), *FText::AsNumber(MaxObjects).ToString()));

	if (ImGui::BeginTable("##GarbageCollectionTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Last Collection");
		ImGui::TableNextColumn();
		ImGui::TextAligned("%.1f (s) ago", FPlatformTime::Seconds() - GetLastGCTime());

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Collect Garbage");
		ImGui::TableNextColumn();
		if (ImGui::Button(ICON_FA_TRASH_CAN "###CollectGarbage"))
		{
			// This runs at the end of the world's tick, as we can't destroy objects while windows are drawing them.
			GEngine->ForceGarbageCollection(true);
		}

		ImGui::EndTable();
	}
}

void UTBDebugWindow_Memory::DrawGraphicsMemory()
{
	FTextureMemoryStats TextureStats;
	RHIGetTextureMemoryStats(TextureStats);

	ImGui::SeparatorText("GPU Memory");
	if (!TextureStats.AreHardwareStatsValid())
	{
		ImGui::TextDisabled("The RHI does not report its memory.");
	}
	else if (ImGui::BeginTable("##GPUMemoryTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		DrawMemoryRow("Dedicated Video Memory", TextureStats.DedicatedVideoMemory);
		DrawMemoryRow("Dedicated System Memory", TextureStats.DedicatedSystemMemory);
		DrawMemoryRow("Shared System Memory", TextureStats.SharedSystemMemory);
		DrawMemoryRow("Total Graphics Memory", TextureStats.TotalGraphicsMemory);

		ImGui::EndTable();
	}

	ImGui::SeparatorText("Textures");
	if (TextureStats.IsUsingLimitedPoolSize())
	{
		DrawMemoryUsageBar("Streaming Pool", TextureStats.StreamingMemorySize, TextureStats.TexturePoolSize);
	}

	if (!ImGui::BeginTable("##TextureMemoryTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return;
	}

	DrawMemoryRow("Streaming Textures", TextureStats.StreamingMemorySize);
	DrawMemoryRow("Non-Streaming Textures", TextureStats.NonStreamingMemorySize);

	if (TextureStats.IsUsingLimitedPoolSize())
	{
		DrawMemoryRow("Texture Pool Size", TextureStats.TexturePoolSize);
	}

	if (!IStreamingManager::HasShutdown())
	{
		const IRenderAssetStreamingManager& StreamingManager = IStreamingManager::Get().GetRenderAssetStreamingManager();
		DrawMemoryRow("Streamer Pool Size", FMath::Max<int64>(StreamingManager.GetPoolSize(), 0));
		DrawMemoryRow("Required Pool Size", StreamingManager.GetRequiredPoolSize());

		const int64 OverBudgetSize = StreamingManager.GetMemoryOverBudget();
		ImGui::TableNextRowFirstColumn();
		ImGui::TextUnformatted("Over Budget");
		ImGui::TableNextColumn();
		if (OverBudgetSize > 0)
		{
			ImGui::TextColored(ImGui::ToImVec4(FColor(230, 80, 70)), "%s", TCHAR_TO_UTF8(*FTBDebugWidgetLibrary::GetMemoryText(OverBudgetSize)));
			ImGui::HoveredTooltip("Textures are streamed in at a lower quality to fit the pool. r.Streaming.PoolSize sets its size.");
		}
		else
		{
			ImGui::TextColored(ImGui::ToImVec4(FColor(80, 170, 110)), "No");
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Memory::DrawTexturesTab()
{
	if (TextureEntries.IsEmpty())
	{
		BuildTextureList();
	}

	if (ImGui::BeginMenuBar())
	{
		if (ImGui::MenuItem(ICON_FA_ARROWS_ROTATE "###RefreshTextures"))
		{
			BuildTextureList();
		}

		ImGui::HoveredTooltip("Refresh");
		DrawTextureGroupMenu();

		ImGui::SetNextItemSpan();
		TextureSearchFilter.Draw();

		ImGui::EndMenuBar();
	}

	DrawTexturePoolBar();

	int64 ResidentSize = 0;
	int64 FullSize = 0;
	for (const FTBDebugTextureEntry& TextureEntry : TextureEntries)
	{
		ResidentSize += TextureEntry.ResidentSize;
		FullSize += TextureEntry.FullSize;
	}

	ImGui::Text("%d textures, %s resident (%s with all mips)", TextureEntries.Num(), TCHAR_TO_UTF8(*FTBDebugWidgetLibrary::GetMemoryText(ResidentSize)),
		TCHAR_TO_UTF8(*FTBDebugWidgetLibrary::GetMemoryText(FullSize)));

	if (!ImGui::BeginTable("##TexturesTable", 8, ListTableFlags))
	{
		return;
	}

	ImGui::TableSetupColumn("Texture", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.3f);
	ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_PreferSortDescending, 0.1f);
	ImGui::TableSetupColumn("Format", ImGuiTableColumnFlags_WidthStretch, 0.12f);
	ImGui::TableSetupColumn("Group", ImGuiTableColumnFlags_WidthStretch, 0.12f);
	ImGui::TableSetupColumn("Mips", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_PreferSortDescending, 0.06f);
	ImGui::TableSetupColumn("Resident", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_PreferSortDescending, 0.1f);
	ImGui::TableSetupColumn("All Mips", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_PreferSortDescending, 0.1f);
	ImGui::TableSetupColumn("Streaming", ImGuiTableColumnFlags_WidthStretch, 0.1f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	bool bAscending = false;
	const int32 SortColumn = UpdateTableSort(bSortTextureList, bAscending);
	if (SortColumn != INDEX_NONE)
	{
		SortTextureListByColumn(SortColumn, bAscending);
	}

	const FString SearchString = TextureSearchFilter.ToString();

	TArray<int32> VisibleRows;
	VisibleRows.Reserve(TextureEntries.Num());
	for (int32 EntryIdx = 0; EntryIdx < TextureEntries.Num(); ++EntryIdx)
	{
		const FTBDebugTextureEntry& TextureEntry = TextureEntries[EntryIdx];
		const bool bPassesGroup = TextureGroupFilter.IsEmpty() || TextureGroupFilter.Contains(TextureEntry.Group);
		if (bPassesGroup && (SearchString.IsEmpty() || TextureEntry.ItemName.Contains(SearchString)))
		{
			VisibleRows.Add(EntryIdx);
		}
	}

	ImGuiListClipper Clipper;
	Clipper.Begin(VisibleRows.Num());
	while (Clipper.Step())
	{
		for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
		{
			const FTBDebugTextureEntry& TextureEntry = TextureEntries[VisibleRows[RowIdx]];

			IMGUI_ID_SCOPE(VisibleRows[RowIdx]);

			ImGui::TableNextRowFirstColumn();
			ImGui::TableRowHighlightOnHovered();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*TextureEntry.ItemName));

			if (ImGui::TableNextColumn())
			{
				ImGui::Text("%dx%d", TextureEntry.Size.X, TextureEntry.Size.Y);
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextUnformatted(TextureEntry.Format != PF_Unknown ? TCHAR_TO_UTF8(GetPixelFormatString(TextureEntry.Format)) : "None");
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextColored(ImGui::ToImVec4(GetTextureGroupColor(TextureEntry.Group)), "%s", TCHAR_TO_UTF8(*GetTextureGroupName(TextureEntry.Group)));
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::Text("%d/%d", TextureEntry.NumResidentMips, TextureEntry.NumMips);
			}

			if (ImGui::TableNextColumn())
			{
				FTBDebugWidgetLibrary::DrawMemoryText(TextureEntry.ResidentSize);
			}

			if (ImGui::TableNextColumn())
			{
				FTBDebugWidgetLibrary::DrawMemoryText(TextureEntry.FullSize);
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextUnformatted(TextureEntry.bStreaming ? "Yes" : "No");
			}

			DrawObjectRowMenu(TextureEntry.TextureWeak.Get());
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Memory::DrawTexturePoolBar()
{
	int64 GroupsSize = 0;
	for (const FTBDebugTextureGroupUsage& Usage : TextureGroupUsages)
	{
		GroupsSize += Usage.Size;
	}

	const int64 BarBytes = FMath::Max3(TexturePoolSize, TexturePoolUsedSize, GroupsSize);
	if (BarBytes <= 0)
	{
		return;
	}

	const ImVec2 BarSize(FMath::Max(ImGui::GetContentRegionAvail().x, 1.0f), ImGui::GetFrameHeight());
	const bool bClicked = ImGui::InvisibleButton("##TexturePoolBar", BarSize);
	const bool bHovered = ImGui::IsItemHovered();
	const ImVec2 BarMin = ImGui::GetItemRectMin();
	const ImVec2 BarMax = ImGui::GetItemRectMax();

	ImDrawList* const DrawList = ImGui::GetWindowDrawList();
	DrawList->AddRectFilled(BarMin, BarMax, ImGui::GetColorU32(ImGuiCol_FrameBg));

	// Draw the next part of the bar. Returns true if the mouse is over it.
	double DrawnBytes = 0.0;
	auto DrawPart = [&] (const FColor& InColor, int64 InBytes)
	{
		const float MinX = BarMin.x + static_cast<float>(DrawnBytes / BarBytes) * BarSize.x;
		DrawnBytes += InBytes;
		const float MaxX = BarMin.x + static_cast<float>(DrawnBytes / BarBytes) * BarSize.x;
		DrawList->AddRectFilled(ImVec2(MinX, BarMin.y), ImVec2(MaxX, BarMax.y), ImGui::ToImU32(InColor));

		const float MouseX = ImGui::GetIO().MousePos.x;
		return bHovered && MouseX >= MinX && MouseX < MaxX;
	};

	for (const FTBDebugTextureGroupUsage& Usage : TextureGroupUsages)
	{
		const bool bListed = TextureGroupFilter.IsEmpty() || TextureGroupFilter.Contains(Usage.Group);
		if (!DrawPart(GetTextureGroupColor(Usage.Group).WithAlpha(bListed ? 255 : 70), Usage.Size))
		{
			continue;
		}

		ImGui::SetTooltip("%s\n%s in %d textures", TCHAR_TO_UTF8(*GetTextureGroupName(Usage.Group)),
			TCHAR_TO_UTF8(*FTBDebugWidgetLibrary::GetMemoryText(Usage.Size)), Usage.NumTextures);

		if (bClicked && TextureGroupFilter.Remove(Usage.Group) == 0)
		{
			TextureGroupFilter.Add(Usage.Group);
		}
	}

	const int64 OtherSize = TexturePoolUsedSize - GroupsSize;
	if (OtherSize > 0 && DrawPart(FColor(120, 120, 120), OtherSize))
	{
		ImGui::SetTooltip("Other\n%s that is not from a texture asset", TCHAR_TO_UTF8(*FTBDebugWidgetLibrary::GetMemoryText(OtherSize)));
	}

	FString PoolText = FTBDebugWidgetLibrary::GetMemoryText(TexturePoolUsedSize);
	if (TexturePoolSize > 0)
	{
		PoolText += " / " + FTBDebugWidgetLibrary::GetMemoryText(TexturePoolSize);
	}

	// Draw a shadow to keep the text readable on top of any color.
	const FTCHARToUTF8 PoolTextUTF8(*PoolText);
	const ImVec2 TextPosition(BarMin.x + ImGui::GetStyle().FramePadding.x, BarMin.y + ImGui::GetStyle().FramePadding.y);
	const bool bOverPool = TexturePoolSize > 0 && TexturePoolUsedSize > TexturePoolSize;
	DrawList->AddText(ImVec2(TextPosition.x + 1.0f, TextPosition.y + 1.0f), IM_COL32_BLACK, PoolTextUTF8.Get());
	DrawList->AddText(TextPosition, bOverPool ? ImGui::ToImU32(FColor(255, 110, 100)) : IM_COL32_WHITE, PoolTextUTF8.Get());
}

void UTBDebugWindow_Memory::DrawTextureGroupMenu()
{
	// Show how many groups are picked, so that you can tell the list is filtered while the menu is closed.
	if (ImGui::BeginMenu(TextureGroupFilter.IsEmpty() ? "Filter###GroupFilter" : ImGui::FormatTemp("Filter [%d]###GroupFilter", TextureGroupFilter.Num())))
	{
		TMap<TextureGroup, int32> GroupCounts;
		for (const FTBDebugTextureEntry& TextureEntry : TextureEntries)
		{
			++GroupCounts.FindOrAdd(TextureEntry.Group);
		}

		GroupCounts.KeySort([] (TextureGroup First, TextureGroup Second)
		{
			return GetTextureGroupName(First) < GetTextureGroupName(Second);
		});

		for (const TPair<TextureGroup, int32>& GroupCount : GroupCounts)
		{
			const bool bPicked = TextureGroupFilter.Contains(GroupCount.Key);
			ImGui::PushItemFlag(ImGuiItemFlags_AutoClosePopups, false);
			if (ImGui::MenuItem(ImGui::FormatTemp("%s [%d]", TCHAR_TO_UTF8(*GetTextureGroupName(GroupCount.Key)), GroupCount.Value), nullptr, bPicked))
			{
				if (bPicked)
				{
					TextureGroupFilter.Remove(GroupCount.Key);
				}
				else
				{
					TextureGroupFilter.Add(GroupCount.Key);
				}
			}

			ImGui::PopItemFlag();
		}

		ImGui::EndMenu();
	}

	if (ImGui::BeginPopupContextItem("##GroupFilterContext"))
	{
		if (ImGui::MenuItem("Clear"))
		{
			TextureGroupFilter.Empty();
		}

		ImGui::EndPopup();
	}
}

void UTBDebugWindow_Memory::BuildTextureList()
{
	TextureEntries.Empty();
	TextureGroupUsages.Empty();
	bSortTextureList = true;

	FTextureMemoryStats TextureStats;
	RHIGetTextureMemoryStats(TextureStats);
	TexturePoolUsedSize = static_cast<int64>(TextureStats.StreamingMemorySize);
	TexturePoolSize = TextureStats.TexturePoolSize;

	for (TObjectIterator<UTexture> TextureIt; TextureIt; ++TextureIt)
	{
		UTexture* const Texture = *TextureIt;

		FTBDebugTextureEntry& TextureEntry = TextureEntries.AddDefaulted_GetRef();
		TextureEntry.ItemName = Texture->GetName();
		TextureEntry.TextureWeak = Texture;
		TextureEntry.Size = FIntPoint(FMath::RoundToInt32(Texture->GetSurfaceWidth()), FMath::RoundToInt32(Texture->GetSurfaceHeight()));
		TextureEntry.Group = Texture->LODGroup;
		TextureEntry.ResidentSize = Texture->CalcTextureMemorySizeEnum(TMC_ResidentMips);
		TextureEntry.FullSize = Texture->CalcTextureMemorySizeEnum(TMC_AllMips);
		TextureEntry.bStreaming = Texture->IsStreamable();

		const UTexture2D* const Texture2D = Cast<UTexture2D>(Texture);
		const UTextureRenderTarget2D* const RenderTarget = Cast<UTextureRenderTarget2D>(Texture);
		if (IsValid(Texture2D))
		{
			TextureEntry.Format = Texture2D->GetPixelFormat();
			TextureEntry.NumResidentMips = Texture2D->GetNumResidentMips();
			TextureEntry.NumMips = Texture2D->GetNumMips();
		}
		else if (IsValid(RenderTarget))
		{
			TextureEntry.Format = RenderTarget->GetFormat();
			TextureEntry.NumResidentMips = 1;
			TextureEntry.NumMips = 1;
		}

		// Skip render targets as they aren't in the pool. Virtual textures have a pool of their own and report no size.
		if (Texture->IsA<UTextureRenderTarget>() || TextureEntry.ResidentSize <= 0)
		{
			continue;
		}

		FTBDebugTextureGroupUsage* Usage = TextureGroupUsages.FindByPredicate([&TextureEntry] (const FTBDebugTextureGroupUsage& GroupUsage)
		{
			return GroupUsage.Group == TextureEntry.Group;
		});

		if (!Usage)
		{
			Usage = &TextureGroupUsages.Add_GetRef({ .Group = TextureEntry.Group });
		}

		Usage->Size += TextureEntry.ResidentSize;
		++Usage->NumTextures;
	}

	TextureGroupUsages.Sort([] (const FTBDebugTextureGroupUsage& First, const FTBDebugTextureGroupUsage& Second)
	{
		return First.Size > Second.Size;
	});
}

void UTBDebugWindow_Memory::SortTextureListByColumn(const int32 InColumn, bool bAscending)
{
	TextureEntries.Sort([InColumn, bAscending] (const FTBDebugTextureEntry& First, const FTBDebugTextureEntry& Second)
	{
		int64 Order = 0;
		switch (InColumn)
		{
			case 1: // Sort by number of pixels
			{
				Order = static_cast<int64>(First.Size.X) * First.Size.Y - static_cast<int64>(Second.Size.X) * Second.Size.Y;
				break;
			}
			case 2: // Sort by format
			{
				Order = FCString::Strcmp(GetPixelFormatString(First.Format), GetPixelFormatString(Second.Format));
				break;
			}
			case 3: // Sort by group name
			{
				Order = GetTextureGroupName(First.Group).Compare(GetTextureGroupName(Second.Group));
				break;
			}
			case 4: // Sort by loaded mips
			{
				Order = First.NumResidentMips - Second.NumResidentMips;
				break;
			}
			case 5: // Sort by loaded size
			{
				Order = First.ResidentSize - Second.ResidentSize;
				break;
			}
			case 6: // Sort by full size
			{
				Order = First.FullSize - Second.FullSize;
				break;
			}
			case 7: // Sort by streaming
			{
				Order = static_cast<int64>(First.bStreaming) - static_cast<int64>(Second.bStreaming);
				break;
			}
			default: // Sort by texture name
			{
				Order = First.ItemName.Compare(Second.ItemName);
				break;
			}
		}

		if (Order == 0)
		{
			return First.ItemName < Second.ItemName;
		}

		return bAscending ? Order < 0 : Order > 0;
	});
}

void UTBDebugWindow_Memory::DrawGPUResourcesTab()
{
#if RHI_ENABLE_RESOURCE_INFO
	if (GPUResourceEntries.IsEmpty())
	{
		BuildGPUResourceList();
	}

	if (ImGui::BeginMenuBar())
	{
		if (ImGui::MenuItem(ICON_FA_ARROWS_ROTATE "###RefreshGPUResources"))
		{
			BuildGPUResourceList();
		}

		ImGui::HoveredTooltip("Refresh");

		ImGui::SetNextItemSpan();
		GPUResourceSearchFilter.Draw();

		ImGui::EndMenuBar();
	}

	DrawGPUResourceTotals();

	if (!ImGui::BeginTable("##GPUResourcesTable", 5, ListTableFlags))
	{
		return;
	}

	ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.35f);
	ImGui::TableSetupColumn("Owner", ImGuiTableColumnFlags_WidthStretch, 0.2f);
	ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 0.12f);
	ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_PreferSortDescending, 0.1f);
	ImGui::TableSetupColumn("Flags", ImGuiTableColumnFlags_WidthStretch, 0.23f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	bool bAscending = false;
	const int32 SortColumn = UpdateTableSort(bSortGPUResourceList, bAscending);
	if (SortColumn != INDEX_NONE)
	{
		SortGPUResourceListByColumn(SortColumn, bAscending);
	}

	const FString SearchString = GPUResourceSearchFilter.ToString();

	TArray<int32> VisibleRows;
	VisibleRows.Reserve(GPUResourceEntries.Num());
	for (int32 EntryIdx = 0; EntryIdx < GPUResourceEntries.Num(); ++EntryIdx)
	{
		const FTBDebugGPUResourceEntry& ResourceEntry = GPUResourceEntries[EntryIdx];
		if (SearchString.IsEmpty() || ResourceEntry.ItemName.Contains(SearchString) || ResourceEntry.OwnerName.Contains(SearchString))
		{
			VisibleRows.Add(EntryIdx);
		}
	}

	ImGuiListClipper Clipper;
	Clipper.Begin(VisibleRows.Num());
	while (Clipper.Step())
	{
		for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
		{
			const FTBDebugGPUResourceEntry& ResourceEntry = GPUResourceEntries[VisibleRows[RowIdx]];

			IMGUI_ID_SCOPE(VisibleRows[RowIdx]);

			ImGui::TableNextRowFirstColumn();
			ImGui::TableRowHighlightOnHovered();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*ResourceEntry.ItemName));

			if (ImGui::TableNextColumn())
			{
				ImGui::TextDisabled("%s", TCHAR_TO_UTF8(*ResourceEntry.OwnerName));
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*ResourceEntry.TypeName));
			}

			if (ImGui::TableNextColumn())
			{
				FTBDebugWidgetLibrary::DrawMemoryText(ResourceEntry.Size);
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextDisabled("%s", TCHAR_TO_UTF8(*ResourceEntry.FlagsText));
			}

			DrawResourceRowMenu(ResourceEntry);
		}
	}

	ImGui::EndTable();
#else
	ImGui::TextDisabled("GPU resources are not tracked in this build configuration.");
#endif
}

void UTBDebugWindow_Memory::DrawGPUResourceTotals()
{
	TMap<FString, int64> TypeSizes;
	int64 TotalSize = 0;
	int64 RenderTargetSize = 0;
	int64 StreamingSize = 0;
	int64 TransientSize = 0;
	int64 OtherSize = 0;
	for (const FTBDebugGPUResourceEntry& ResourceEntry : GPUResourceEntries)
	{
		TypeSizes.FindOrAdd(ResourceEntry.TypeName) += ResourceEntry.Size;
		TotalSize += ResourceEntry.Size;

		// Only count each resource once, so that the categories add up to the total.
		if (ResourceEntry.bTransient)
		{
			TransientSize += ResourceEntry.Size;
		}
		else if (ResourceEntry.bRenderTarget)
		{
			RenderTargetSize += ResourceEntry.Size;
		}
		else if (ResourceEntry.bStreaming)
		{
			StreamingSize += ResourceEntry.Size;
		}
		else
		{
			OtherSize += ResourceEntry.Size;
		}
	}

	TypeSizes.ValueSort([] (int64 First, int64 Second)
	{
		return First > Second;
	});

	ImGui::Text("%d resources, %s", GPUResourceEntries.Num(), TCHAR_TO_UTF8(*FTBDebugWidgetLibrary::GetMemoryText(TotalSize)));

	if (!ImGui::BeginTable("##GPUTotalsLayout", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_BordersInnerV))
	{
		return;
	}

	ImGui::TableNextRowFirstColumn();
	ImGui::SeparatorText("By Type");
	for (const TPair<FString, int64>& TypeSize : TypeSizes)
	{
		const float Share = TotalSize > 0 ? static_cast<float>(static_cast<double>(TypeSize.Value) / TotalSize) : 0.0f;
		const FString TypeText = FString::Printf(TEXT("%s  %s"), *TypeSize.Key, *FTBDebugWidgetLibrary::GetMemoryText(TypeSize.Value));
		ImGui::ProgressBar(Share, ImVec2(-FLT_MIN, 0.0f), TCHAR_TO_UTF8(*TypeText));
	}

	ImGui::TableNextColumn();
	ImGui::SeparatorText("By Category");
	if (ImGui::BeginTable("##GPUCategoriesTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		DrawMemoryRow("Render Targets / Depth", RenderTargetSize);
		DrawMemoryRow("Streaming", StreamingSize);
		DrawMemoryRow("Transient", TransientSize);
		DrawMemoryRow("Other", OtherSize);

		ImGui::EndTable();
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Memory::BuildGPUResourceList()
{
	GPUResourceEntries.Empty();
	bSortGPUResourceList = true;

#if RHI_ENABLE_RESOURCE_INFO
	TArray<TSharedPtr<FRHIResourceStats>> ResourceStats;
	RHIGetTrackedResourceStats(ResourceStats);

	GPUResourceEntries.Reserve(ResourceStats.Num());
	for (const TSharedPtr<FRHIResourceStats>& Stats : ResourceStats)
	{
		if (!Stats.IsValid())
		{
			continue;
		}

		GPUResourceEntries.Add({
			.ItemName = Stats->Name.ToString(),
			.OwnerName = Stats->OwnerName.ToString(),
			.TypeName = Stats->Type,
			.FlagsText = Stats->Flags,
			.Size = static_cast<int64>(Stats->SizeInBytes),
			.bRenderTarget = Stats->bRenderTarget || Stats->bDepthStencil,
			.bStreaming = Stats->bStreaming,
			.bTransient = Stats->bTransient });
	}
#endif
}

void UTBDebugWindow_Memory::SortGPUResourceListByColumn(const int32 InColumn, bool bAscending)
{
	GPUResourceEntries.Sort([InColumn, bAscending] (const FTBDebugGPUResourceEntry& First, const FTBDebugGPUResourceEntry& Second)
	{
		int64 Order = 0;
		switch (InColumn)
		{
			case 1: // Sort by owner
			{
				Order = First.OwnerName.Compare(Second.OwnerName);
				break;
			}
			case 2: // Sort by type
			{
				Order = First.TypeName.Compare(Second.TypeName);
				break;
			}
			case 3: // Sort by size
			{
				Order = First.Size - Second.Size;
				break;
			}
			case 4: // Sort by flags
			{
				Order = First.FlagsText.Compare(Second.FlagsText);
				break;
			}
			default: // Sort by name
			{
				Order = First.ItemName.Compare(Second.ItemName);
				break;
			}
		}

		if (Order == 0)
		{
			return First.ItemName < Second.ItemName;
		}

		return bAscending ? Order < 0 : Order > 0;
	});
}

void UTBDebugWindow_Memory::DrawMeshesTab()
{
	if (MeshEntries.IsEmpty())
	{
		BuildMeshList();
	}

	if (ImGui::BeginMenuBar())
	{
		if (ImGui::MenuItem(ICON_FA_ARROWS_ROTATE "###RefreshMeshes"))
		{
			BuildMeshList();
		}

		ImGui::HoveredTooltip("Refresh");

		ImGui::SetNextItemSpan();
		MeshSearchFilter.Draw();

		ImGui::EndMenuBar();
	}

	int64 TotalSize = 0;
	for (const FTBDebugMeshEntry& MeshEntry : MeshEntries)
	{
		TotalSize += MeshEntry.Size;
	}

	ImGui::Text("%d meshes, %s", MeshEntries.Num(), TCHAR_TO_UTF8(*FTBDebugWidgetLibrary::GetMemoryText(TotalSize)));

	if (!ImGui::BeginTable("##MeshesTable", 6, ListTableFlags))
	{
		return;
	}

	ImGui::TableSetupColumn("Mesh", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.38f);
	ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 0.15f);
	ImGui::TableSetupColumn("LODs", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_PreferSortDescending, 0.08f);
	ImGui::TableSetupColumn("Triangles (LOD0)", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_PreferSortDescending, 0.16f);
	ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_PreferSortDescending, 0.13f);
	ImGui::TableSetupColumn("Nanite", ImGuiTableColumnFlags_WidthStretch, 0.1f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	bool bAscending = false;
	const int32 SortColumn = UpdateTableSort(bSortMeshList, bAscending);
	if (SortColumn != INDEX_NONE)
	{
		SortMeshListByColumn(SortColumn, bAscending);
	}

	const FString SearchString = MeshSearchFilter.ToString();

	TArray<int32> VisibleRows;
	VisibleRows.Reserve(MeshEntries.Num());
	for (int32 EntryIdx = 0; EntryIdx < MeshEntries.Num(); ++EntryIdx)
	{
		if (SearchString.IsEmpty() || MeshEntries[EntryIdx].ItemName.Contains(SearchString))
		{
			VisibleRows.Add(EntryIdx);
		}
	}

	ImGuiListClipper Clipper;
	Clipper.Begin(VisibleRows.Num());
	while (Clipper.Step())
	{
		for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
		{
			const FTBDebugMeshEntry& MeshEntry = MeshEntries[VisibleRows[RowIdx]];

			IMGUI_ID_SCOPE(VisibleRows[RowIdx]);

			ImGui::TableNextRowFirstColumn();
			ImGui::TableRowHighlightOnHovered();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*MeshEntry.ItemName));

			if (ImGui::TableNextColumn())
			{
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*MeshEntry.ClassName));
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::Text("%d", MeshEntry.NumLODs);
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::Text("%d", MeshEntry.NumTriangles);
			}

			if (ImGui::TableNextColumn())
			{
				FTBDebugWidgetLibrary::DrawMemoryText(MeshEntry.Size);
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextUnformatted(MeshEntry.bNanite ? "Yes" : "No");
			}

			DrawObjectRowMenu(MeshEntry.MeshWeak.Get());
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Memory::DrawLoadingTab()
{
	UTBDebugLoadManager* const LoadManager = FTBDebugLibrary::GetLoadManager();
	if (!IsValid(LoadManager))
	{
		return;
	}

	DrawLoadingMenuBar(LoadManager);

	int32 NumSyncLoads = 0;
	const FTBDebugLoadEntry* SelectedLoad = nullptr;
	const TArray<FTBDebugLoadEntry>& Loads = LoadManager->GetLoads();
	for (const FTBDebugLoadEntry& Load : Loads)
	{
		NumSyncLoads += Load.Type == ETBDebugLoadType::Sync ? 1 : 0;
		if (SelectedLoadID.IsSet() && SelectedLoadID.GetValue() == Load.ID)
		{
			SelectedLoad = &Load;
		}
	}

	auto DrawLoadText = [] (const FString& Text, const int32 NumLoads, const FColor& TextColor)
	{
		ImGui::SameLine();
		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ToImVec4(TextColor));
		ImGui::Text("%s %i", TCHAR_TO_UTF8(*Text), NumLoads);
		ImGui::PopStyleColor();
	};
	
	ImGui::Text("%d loads: ", Loads.Num());
	DrawLoadText(TEXT("Sync "), NumSyncLoads, FColor::Green);
	DrawLoadText(TEXT("Async "), Loads.Num() - NumSyncLoads, FColor::Blue);
	
	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	const float DetailsHeight = SelectedLoad ? AvailableHeight * LoadDetailsHeightRatio + ImGui::GetStyle().ItemSpacing.y : 0.0f;
	DrawLoadTable(Loads, AvailableHeight - DetailsHeight);

	if (SelectedLoad)
	{
		ImGui::VerticalSplitter("##LoadDetailsSplitter", AvailableHeight, LoadDetailsHeightRatio);

		if (ImGui::BeginChild("##LoadDetails"))
		{
			DrawLoadDetails(*SelectedLoad);
		}

		ImGui::EndChild();
	}
}

void UTBDebugWindow_Memory::DrawLoadingMenuBar(UTBDebugLoadManager* InLoadManager)
{
	if (!ImGui::BeginMenuBar())
	{
		return;
	}

	const bool bRecording = InLoadManager->IsRecording();
	if (ImGui::MenuItem(bRecording ? ICON_FA_PAUSE "###RecordLoads" : ICON_FA_PLAY "###RecordLoads"))
	{
		InLoadManager->SetRecording(!bRecording);
	}
	ImGui::HoveredTooltip("%s", bRecording ? "Pause recording" : "Record");

	if (ImGui::MenuItem(ICON_FA_TRASH_CAN "###ClearLoads"))
	{
		InLoadManager->ClearLoads();
	}
	ImGui::HoveredTooltip("Clear");

	if (ImGui::BeginMenu("Options"))
	{
		if (ImGui::MenuItem("Record On Start", nullptr, &InLoadManager->bRecordOnStart))
		{
			InLoadManager->SaveConfig();
		}
		ImGui::HoveredTooltip("Start recording with the game, before this window is opened.");

		if (ImGui::BeginTable("##LoadingOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("History Length");
			ImGui::HoveredTooltip("Number of loads that are kept.");
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(100.0f);
			ImGui::DragInt("##LoadHistoryLength", &InLoadManager->HistoryLength, 8.0f, 16, 65536, "%d", ImGuiSliderFlags_AlwaysClamp);
			if (ImGui::IsItemDeactivatedAfterEdit())
			{
				InLoadManager->SaveConfig();
			}

			ImGui::EndTable();
		}

		ImGui::EndMenu();
	}

	if (ImGui::BeginMenu("Filter"))
	{
		for (const ETBDebugLoadType Type : { ETBDebugLoadType::Sync, ETBDebugLoadType::Async })
		{
			const FString TypeName = StaticEnum<ETBDebugLoadType>()->GetAuthoredNameStringByValue(static_cast<int64>(Type));
			const bool bListed = LoadTypeFilter.Contains(Type);
			ImGui::PushItemFlag(ImGuiItemFlags_AutoClosePopups, false);
			if (ImGui::MenuItem(TCHAR_TO_UTF8(*TypeName), nullptr, bListed))
			{
				if (bListed)
				{
					LoadTypeFilter.Remove(Type);
				}
				else
				{
					LoadTypeFilter.Add(Type);
				}
			}

			ImGui::PopItemFlag();
		}

		ImGui::EndMenu();
	}

	ImGui::SetNextItemSpan();
	LoadSearchFilter.Draw();

	ImGui::EndMenuBar();
}

void UTBDebugWindow_Memory::DrawLoadTable(const TArray<FTBDebugLoadEntry>& InLoads, float InHeight)
{
	if (!ImGui::BeginTable("##LoadsTable", 6, ListTableFlags, ImVec2(0.0f, InHeight)))
	{
		return;
	}

	ImGui::TableSetupColumn("Package", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.5f);
	ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 0.08f);
	ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 0.1f);
	ImGui::TableSetupColumn("Load Time", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_PreferSortDescending, 0.1f);
	ImGui::TableSetupColumn("Frame", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_PreferSortDescending, 0.1f);
	ImGui::TableSetupColumn("Started", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort, 0.12f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	const FString SearchString = LoadSearchFilter.ToString();

	TArray<const FTBDebugLoadEntry*> VisibleLoads;
	VisibleLoads.Reserve(InLoads.Num());
	for (const FTBDebugLoadEntry& Load : InLoads)
	{
		if (LoadTypeFilter.Contains(Load.Type) && (SearchString.IsEmpty() || Load.PackageName.Contains(SearchString)))
		{
			VisibleLoads.Add(&Load);
		}
	}

	// New loads are added all the time, so sort them every frame.
	bool bForceSort = true;
	bool bAscending = false;
	const int32 SortColumn = UpdateTableSort(bForceSort, bAscending);
	VisibleLoads.StableSort([SortColumn, bAscending] (const FTBDebugLoadEntry& First, const FTBDebugLoadEntry& Second)
	{
		double Order = 0.0;
		switch (SortColumn)
		{
			case 0: // Sort by package name
			{
				Order = First.PackageName.Compare(Second.PackageName);
				break;
			}
			case 1: // Sort by type
			{
				Order = static_cast<int32>(First.Type) - static_cast<int32>(Second.Type);
				break;
			}
			case 2: // Sort by state
			{
				Order = static_cast<int32>(First.State) - static_cast<int32>(Second.State);
				break;
			}
			case 3: // Sort by load time
			{
				Order = First.LoadTime - Second.LoadTime;
				break;
			}
			case 4: // Sort by frame
			{
				Order = static_cast<double>(First.FrameNumber) - static_cast<double>(Second.FrameNumber);
				break;
			}
			default: // Sort by how long ago the load started
			{
				Order = Second.StartTime - First.StartTime;
				break;
			}
		}

		return bAscending ? Order < 0.0 : Order > 0.0;
	});

	const double CurrentTime = FPlatformTime::Seconds() - GStartTime;

	ImGuiListClipper Clipper;
	Clipper.Begin(VisibleLoads.Num());
	while (Clipper.Step())
	{
		for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
		{
			const FTBDebugLoadEntry& Load = *VisibleLoads[RowIdx];
			IMGUI_ID_SCOPE(static_cast<int32>(Load.ID));

			ImGui::TableNextRowFirstColumn();

			const bool bSelected = SelectedLoadID.IsSet() && SelectedLoadID.GetValue() == Load.ID;
			if (ImGui::Selectable("##LoadSelectable", bSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap))
			{
				SelectedLoadID = bSelected ? TOptional<uint32>() : Load.ID;
			}

			if (ImGui::BeginPopupContextItem("##LoadMenu"))
			{
				DrawLoadMenu(Load);
				ImGui::EndPopup();
			}

			ImGui::SameLine();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*Load.PackageName));

			if (ImGui::TableNextColumn())
			{
				ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ToImVec4(GetLoadTypeColor(Load.Type)));
				FTBDebugWidgetLibrary::DrawEnumText(Load.Type);
				ImGui::PopStyleColor();
			}

			if (ImGui::TableNextColumn())
			{
				FTBDebugWidgetLibrary::DrawEnumText(Load.State);
			}

			if (ImGui::TableNextColumn() && Load.State == ETBDebugLoadState::Loaded)
			{
				ImGui::Text("%.2f ms", Load.LoadTime * 1000.0f);
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::Text("%llu", Load.FrameNumber);
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::Text("%.1f (s) ago", CurrentTime - Load.StartTime);
			}
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Memory::DrawLoadDetails(const FTBDebugLoadEntry& InLoad) const
{
	if (ImGui::BeginTable("##LoadDetailsTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		FTBDebugWidgetLibrary::DrawDetailsRow("Package", InLoad.PackageName);

		FTBDebugWidgetLibrary::BeginDetailsRow("Thread");
		ImGui::TextUnformatted(TCHAR_TO_UTF8(*FThreadManager::GetThreadName(InLoad.ThreadID)));

		ImGui::EndTable();
	}

	if (!InLoad.BlueprintCallStack.IsEmpty())
	{
		ImGui::SeparatorText("Blueprint Call Stack");

		TArray<FString> BlueprintFunctions;
		InLoad.BlueprintCallStack.ParseIntoArrayLines(BlueprintFunctions);
		for (const FString& BlueprintFunction : BlueprintFunctions)
		{
			ImGui::TextSelectable("%s", TCHAR_TO_UTF8(*BlueprintFunction.TrimStartAndEnd()));
		}
	}

	ImGui::SeparatorText("Call Stack");
	for (const FString& Function : GetLoadCallStack(InLoad))
	{
		ImGui::TextSelectable("%s", TCHAR_TO_UTF8(*Function));
	}
}

void UTBDebugWindow_Memory::BuildMeshList()
{
	MeshEntries.Empty();
	bSortMeshList = true;

	for (TObjectIterator<UStaticMesh> MeshIt; MeshIt; ++MeshIt)
	{
		UStaticMesh* const Mesh = *MeshIt;

		FTBDebugMeshEntry& MeshEntry = MeshEntries.AddDefaulted_GetRef();
		MeshEntry.ItemName = Mesh->GetName();
		MeshEntry.ClassName = "Static Mesh";
		MeshEntry.MeshWeak = Mesh;
		MeshEntry.NumLODs = Mesh->GetNumLODs();
		MeshEntry.NumTriangles = MeshEntry.NumLODs > 0 ? Mesh->GetNumTriangles(0) : 0;
		MeshEntry.Size = Mesh->GetResourceSizeBytes(EResourceSizeMode::Exclusive);
		MeshEntry.bNanite = Mesh->HasValidNaniteData();
	}

	for (TObjectIterator<USkeletalMesh> MeshIt; MeshIt; ++MeshIt)
	{
		USkeletalMesh* const Mesh = *MeshIt;
		const FSkeletalMeshRenderData* const RenderData = Mesh->GetResourceForRendering();

		FTBDebugMeshEntry& MeshEntry = MeshEntries.AddDefaulted_GetRef();
		MeshEntry.ItemName = Mesh->GetName();
		MeshEntry.ClassName = "Skeletal Mesh";
		MeshEntry.MeshWeak = Mesh;
		MeshEntry.NumLODs = Mesh->GetLODNum();
		MeshEntry.NumTriangles = RenderData && !RenderData->LODRenderData.IsEmpty() ? static_cast<int32>(RenderData->LODRenderData[0].GetTotalFaces()) : 0;
		MeshEntry.Size = Mesh->GetResourceSizeBytes(EResourceSizeMode::Exclusive);
		MeshEntry.bNanite = RenderData && RenderData->HasValidNaniteData();
	}
}

void UTBDebugWindow_Memory::SortMeshListByColumn(const int32 InColumn, bool bAscending)
{
	MeshEntries.Sort([InColumn, bAscending] (const FTBDebugMeshEntry& First, const FTBDebugMeshEntry& Second)
	{
		int64 Order = 0;
		switch (InColumn)
		{
			case 1: // Sort by type
			{
				Order = First.ClassName.Compare(Second.ClassName);
				break;
			}
			case 2: // Sort by number of LODs
			{
				Order = First.NumLODs - Second.NumLODs;
				break;
			}
			case 3: // Sort by triangles
			{
				Order = First.NumTriangles - Second.NumTriangles;
				break;
			}
			case 4: // Sort by size
			{
				Order = First.Size - Second.Size;
				break;
			}
			case 5: // Sort by nanite
			{
				Order = static_cast<int64>(First.bNanite) - static_cast<int64>(Second.bNanite);
				break;
			}
			default: // Sort by mesh name
			{
				Order = First.ItemName.Compare(Second.ItemName);
				break;
			}
		}

		if (Order == 0)
		{
			return First.ItemName < Second.ItemName;
		}

		return bAscending ? Order < 0 : Order > 0;
	});
}
