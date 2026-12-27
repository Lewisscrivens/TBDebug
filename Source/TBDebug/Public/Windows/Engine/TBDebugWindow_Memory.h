// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Engine/TextureDefines.h>
#include <PixelFormat.h>

#include "Managers/TBDebugLoadManager.h"
#include "Widgets/TBDebugWidget_SearchBar.h"
#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Memory.generated.h"

class UTexture;

/// @brief A loaded texture listed in the textures tab.
struct FTBDebugTextureEntry
{
	FString ItemName = "";
	TWeakObjectPtr<UTexture> TextureWeak = nullptr;

	FIntPoint Size = FIntPoint::ZeroValue;
	EPixelFormat Format = PF_Unknown;
	TextureGroup Group = TEXTUREGROUP_World;

	int32 NumResidentMips = 0;
	int32 NumMips = 0;

	/// Size of the loaded mips in bytes.
	int64 ResidentSize = 0;

	/// Size of every mip in bytes.
	int64 FullSize = 0;

	bool bStreaming = false;
};

/// @brief How much of the texture pool a texture group uses.
struct FTBDebugTextureGroupUsage
{
	TextureGroup Group = TEXTUREGROUP_World;
	int64 Size = 0;
	int32 NumTextures = 0;
};

/// @brief A buffer or texture on the GPU, listed in the GPU resources tab.
struct FTBDebugGPUResourceEntry
{
	FString ItemName = "";
	FString OwnerName = "";
	FString TypeName = "";
	FString FlagsText = "";
	int64 Size = 0;

	bool bRenderTarget = false;
	bool bStreaming = false;
	bool bTransient = false;
};

/// @brief A loaded static or skeletal mesh listed in the meshes tab.
struct FTBDebugMeshEntry
{
	FString ItemName = "";
	FString ClassName = "";
	TWeakObjectPtr<UObject> MeshWeak = nullptr;

	int32 NumLODs = 0;

	/// Number of triangles in the most detailed LOD.
	int32 NumTriangles = 0;

	int64 Size = 0;
	bool bNanite = false;
};

/// @brief Shows system, graphics and texture memory over time, what the textures, GPU resources and meshes use, and what is loaded.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Memory : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Memory();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:

	/// @brief Draw the memory totals above the memory graph.
	void DrawOverviewTab();

	/// @brief Draw the memory used by the process and the system, and the garbage collector's state.
	void DrawSystemMemory();

	/// @brief Draw the memory of the graphics card and its textures.
	void DrawGraphicsMemory();

	/// @brief Draw the table of loaded textures.
	void DrawTexturesTab();

	/// @brief Draw a bar of how full the texture pool is, split by texture group.
	void DrawTexturePoolBar();

	/// @brief Draw the menu that picks which texture groups are listed.
	void DrawTextureGroupMenu();

	/// @brief Draw the totals and table of GPU resources.
	void DrawGPUResourcesTab();

	/// @brief Draw how the GPU memory is split between types and categories of resource.
	void DrawGPUResourceTotals();

	/// @brief Draw the table of loaded meshes.
	void DrawMeshesTab();

	/// @brief Draw the packages that were loaded, with what asked for the selected one below them.
	void DrawLoadingTab();

	/// @brief Draw the controls of the recording, and the menus of the loading tab.
	void DrawLoadingMenuBar(UTBDebugLoadManager* InLoadManager);

	/// @brief Draw the table of recorded loads.
	void DrawLoadTable(const TArray<FTBDebugLoadEntry>& InLoads, float InHeight);

	/// @brief Draw everything known about a load, with its call stacks.
	void DrawLoadDetails(const FTBDebugLoadEntry& InLoad) const;

	/// @brief Will clear then populate the texture entries with the loaded textures, and what each group uses of the pool.
	void BuildTextureList();

	/// @brief Will clear then populate the GPU resource entries with the resources the RHI tracks.
	void BuildGPUResourceList();

	/// @brief Will clear then populate the mesh entries with the loaded static and skeletal meshes.
	void BuildMeshList();

	/// @brief Sort the texture entries by a column of the textures table.
	/// @note Column Key: 0 == Texture | 1 == Size | 2 == Format | 3 == Group | 4 == Mips | 5 == Resident | 6 == All Mips | 7 == Streaming
	void SortTextureListByColumn(const int32 InColumn, bool bAscending);

	/// @brief Sort the GPU resource entries by a column of the GPU resources table.
	/// @note Column Key: 0 == Name | 1 == Owner | 2 == Type | 3 == Size | 4 == Flags
	void SortGPUResourceListByColumn(const int32 InColumn, bool bAscending);

	/// @brief Sort the mesh entries by a column of the meshes table.
	/// @note Column Key: 0 == Mesh | 1 == Type | 2 == LODs | 3 == Triangles | 4 == Size | 5 == Nanite
	void SortMeshListByColumn(const int32 InColumn, bool bAscending);

	TArray<FTBDebugTextureEntry> TextureEntries;
	FTBDebugWidget_SearchBar TextureSearchFilter;
	bool bSortTextureList = false;

	/// Groups with textures in the pool, largest first.
	TArray<FTBDebugTextureGroupUsage> TextureGroupUsages;

	/// How much of the texture pool is used in bytes.
	int64 TexturePoolUsedSize = 0;

	/// Size of the texture pool in bytes, zero when it has no limit.
	int64 TexturePoolSize = 0;

	/// Texture groups that are listed, all groups when empty.
	TSet<TextureGroup> TextureGroupFilter;

	TArray<FTBDebugGPUResourceEntry> GPUResourceEntries;
	FTBDebugWidget_SearchBar GPUResourceSearchFilter;
	bool bSortGPUResourceList = false;

	TArray<FTBDebugMeshEntry> MeshEntries;
	FTBDebugWidget_SearchBar MeshSearchFilter;
	bool bSortMeshList = false;

	FTBDebugWidget_SearchBar LoadSearchFilter;

	/// Types of load that are listed.
	TSet<ETBDebugLoadType> LoadTypeFilter = { ETBDebugLoadType::Sync, ETBDebugLoadType::Async };

	/// ID of the load whose details are shown.
	TOptional<uint32> SelectedLoadID = TOptional<uint32>();

	/// Share of the height given to the details of the selected load.
	float LoadDetailsHeightRatio = 0.45f;

	/// Share of the height given to the graph in the overview tab.
	float GraphHeightRatio = 0.4f;
};
