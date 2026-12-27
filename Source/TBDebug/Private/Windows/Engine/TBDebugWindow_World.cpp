// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_World.h"

#include <Components/ActorComponent.h>
#include <Components/InstancedStaticMeshComponent.h>
#include <Components/PrimitiveComponent.h>
#include <Components/SkeletalMeshComponent.h>
#include <Engine/Engine.h>
#include <Engine/Level.h>
#include <Engine/LevelStreaming.h>
#include <EngineUtils.h>
#include <GameFramework/Pawn.h>
#include <GameFramework/WorldSettings.h>
#include <Misc/DefinePrivateMemberPtr.h>
#include <Misc/PackageName.h>
#include <PhysicsEngine/BodyInstance.h>
#include <PhysicsEngine/BodySetup.h>
#include <PhysicsEngine/PhysicsConstraintComponent.h>
#include <PhysicsEngine/PhysicsSettings.h>
#include <TimerManager.h>
#include <UObject/UObjectGlobals.h>
#include <UObject/UObjectIterator.h>
#include <WorldPartition/WorldPartition.h>
#include <WorldPartition/WorldPartitionLevelStreamingDynamic.h>
#include <WorldPartition/WorldPartitionRuntimeCell.h>
#include <WorldPartition/WorldPartitionRuntimeHash.h>
#include <WorldPartition/WorldPartitionStreamingSource.h>
#include <WorldPartition/WorldPartitionSubsystem.h>

#include "Library/TBDebugDrawLibrary.h"
#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Utils/TBDebugUtils.h"

/// The engine can only write its timers to the log, so they are read from the private list it keeps.
UE_DEFINE_PRIVATE_MEMBER_PTR(TSparseArray<FTimerData>, GTBDebugTimers, FTimerManager, Timers);

/// @brief Returns the primary tick of an actor or component, null for anything else.
static FTickFunction* GetPrimaryTickFunction(UObject* InObject)
{
	AActor* const Actor = Cast<AActor>(InObject);
	if (IsValid(Actor))
	{
		return &Actor->PrimaryActorTick;
	}

	UActorComponent* const Component = Cast<UActorComponent>(InObject);
	if (IsValid(Component))
	{
		return &Component->PrimaryComponentTick;
	}

	return nullptr;
}

/// @brief Returns the state of a tick in the given world.
static ETBDebugTickState GetTickState(const FTickFunction& InTickFunction, const UWorld* InWorld)
{
	if (!InTickFunction.IsTickFunctionEnabled())
	{
		return ETBDebugTickState::Disabled;
	}

	if (!InTickFunction.IsTickFunctionRegistered())
	{
		return ETBDebugTickState::NotRegistered;
	}

	if (IsValid(InWorld) && InWorld->IsPaused() && !InTickFunction.bTickEvenWhenPaused)
	{
		return ETBDebugTickState::Paused;
	}

	return ETBDebugTickState::Ticking;
}

/// @brief Returns the text color of a tick state.
static FColor GetTickStateColor(ETBDebugTickState InState)
{
	switch (InState)
	{
		case ETBDebugTickState::Ticking: return FColor(90, 210, 110);
		case ETBDebugTickState::Disabled: return FColor(255, 90, 90);
		case ETBDebugTickState::Paused: return FColor(255, 190, 60);
		default: return FColor(150, 150, 150);
	}
}

/// @brief Draw the number of items in each state on the current line.
template<typename EnumType>
static void DrawStateCounts(const TArray<int32>& InStateCounts, FColor (*InGetStateColor)(EnumType))
{
	for (int32 StateIdx = 0; StateIdx < InStateCounts.Num(); ++StateIdx)
	{
		const EnumType State = static_cast<EnumType>(StateIdx);
		ImGui::SameLine();
		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ToImVec4(InGetStateColor(State)));
		FTBDebugWidgetLibrary::DrawEnumText(State);
		ImGui::SameLine();
		ImGui::Text("%d", InStateCounts[StateIdx]);
		ImGui::PopStyleColor();
	}
}

/// @brief Returns how a physics body moves.
static ETBDebugBodyState GetBodyState(const FBodyInstance& InBody)
{
	if (InBody.IsInstanceSimulatingPhysics())
	{
		return InBody.IsInstanceAwake() ? ETBDebugBodyState::Awake : ETBDebugBodyState::Asleep;
	}

	return InBody.IsDynamic() ? ETBDebugBodyState::Kinematic : ETBDebugBodyState::Static;
}

/// @brief Returns the text color of a body state.
static FColor GetBodyStateColor(ETBDebugBodyState InState)
{
	switch (InState)
	{
		case ETBDebugBodyState::Awake: return FColor(90, 210, 110);
		case ETBDebugBodyState::Asleep: return FColor(110, 170, 255);
		case ETBDebugBodyState::Kinematic: return FColor(255, 190, 60);
		default: return FColor(150, 150, 150);
	}
}

/// @brief Find the body of an entry in the physics tab.
/// @returns Null if its component is gone or no longer has the body.
static FBodyInstance* FindBody(const FTBDebugBodyEntry& InEntry)
{
	UPrimitiveComponent* const Component = InEntry.ComponentWeak.Get();
	if (!IsValid(Component))
	{
		return nullptr;
	}

	FBodyInstance* Body = nullptr;
	const USkeletalMeshComponent* const SkeletalMesh = Cast<USkeletalMeshComponent>(Component);
	const UInstancedStaticMeshComponent* const InstancedMesh = Cast<UInstancedStaticMeshComponent>(Component);
	if (IsValid(SkeletalMesh))
	{
		Body = SkeletalMesh->Bodies.IsValidIndex(InEntry.BodyIdx) ? SkeletalMesh->Bodies[InEntry.BodyIdx] : nullptr;
	}
	else if (IsValid(InstancedMesh))
	{
		const TArray<FBodyInstance*>& InstanceBodies = InstancedMesh->GetInstanceBodies();
		Body = InstanceBodies.IsValidIndex(InEntry.BodyIdx) ? InstanceBodies[InEntry.BodyIdx] : nullptr;
	}
	else
	{
		Body = &Component->BodyInstance;
	}

	return Body && Body->IsValidBodyInstance() ? Body : nullptr;
}

/// @brief Returns the text color of a timer state.
static FColor GetTimerStateColor(ETBDebugTimerState InState)
{
	switch (InState)
	{
		case ETBDebugTimerState::Running: return FColor(90, 210, 110);
		case ETBDebugTimerState::Paused: return FColor(255, 190, 60);
		default: return FColor(150, 150, 150);
	}
}

/// @brief Get the function a timer calls and the object it calls it on.
/// @param OutObject Null if the function is not called on a UObject.
static void GetTimerFunction(FTimerUnifiedDelegate& InDelegate, FString& OutFunctionName, UObject*& OutObject)
{
	OutFunctionName = "None";
	OutObject = nullptr;

	FTimerDynamicDelegate* const DynamicDelegate = InDelegate.VariantDelegate.TryGet<FTimerDynamicDelegate>();
	if (DynamicDelegate)
	{
		OutFunctionName = DynamicDelegate->GetFunctionName().ToString();
		OutObject = DynamicDelegate->GetUObject();
		return;
	}

	const FTimerDelegate* const NativeDelegate = InDelegate.VariantDelegate.TryGet<FTimerDelegate>();
	if (!NativeDelegate)
	{
		if (InDelegate.VariantDelegate.IsType<FTimerFunction>())
		{
			OutFunctionName = "Lambda";
		}

		return;
	}

	OutObject = NativeDelegate->GetUObject();

	const uint64 ProgramCounter = NativeDelegate->GetBoundProgramCounterForTimerManager();
	if (ProgramCounter != 0)
	{
		OutFunctionName = FTBDebugLibrary::GetFunctionName(ProgramCounter);

		// Virtual functions are called through a stub that is shared between classes, so we can't get the real name.
		if (OutFunctionName.Contains(TEXT("`vcall'")))
		{
			OutFunctionName = "Virtual Function";
		}

		return;
	}

	FName BoundFunctionName = NAME_None;
#if USE_DELEGATE_TRYGETBOUNDFUNCTIONNAME
	BoundFunctionName = NativeDelegate->TryGetBoundFunctionName();
#endif
	OutFunctionName = BoundFunctionName.IsNone() ? FString("Lambda") : BoundFunctionName.ToString();
}

FTBDebugPhysicsStep::FTBDebugPhysicsStep(const UPhysicsSettings& InSettings)
	: bSubstepping(InSettings.bSubstepping)
	, MaxSubstepDeltaTime(InSettings.MaxSubstepDeltaTime)
	, MaxSubsteps(InSettings.MaxSubsteps)
	, MaxPhysicsDeltaTime(InSettings.MaxPhysicsDeltaTime)
{
}

void FTBDebugPhysicsStep::Apply(UPhysicsSettings& OutSettings) const
{
	OutSettings.bSubstepping = bSubstepping;
	OutSettings.MaxSubstepDeltaTime = MaxSubstepDeltaTime;
	OutSettings.MaxSubsteps = MaxSubsteps;
	OutSettings.MaxPhysicsDeltaTime = MaxPhysicsDeltaTime;
}

/// @brief Get the color a world partition cell is drawn in, which is gray until it is loaded.
static FColor GetCellStatusColor(EStreamingStatus InStatus)
{
	switch (InStatus)
	{
		case LEVEL_Unloaded: return FColor(75, 75, 80);
		case LEVEL_UnloadedButStillAround: return FColor(75, 75, 80);
		case LEVEL_Visible: return FColor(60, 150, 75);
		case LEVEL_Loaded: return FColor(60, 110, 170);
		case LEVEL_FailedToLoad: return FColor(180, 60, 60);
		default: return FColor(200, 150, 50);
	}
}

/// @brief Draw the bounds of a world partition cell in the world, with lines thick enough to see from a few cells away.
static void DrawCellBounds(const UWorld* InWorld, const UWorldPartitionRuntimeCell* InCell, const FLinearColor& InColor)
{
	const FBox CellBounds = InCell->GetContentBounds().IsValid ? InCell->GetContentBounds() : InCell->GetCellBounds();
	const float LineThickness = FMath::Max(5.0f, static_cast<float>(CellBounds.GetExtent().GetMax() * 0.004));
	FTBDebugDrawLibrary::DrawWireBox(InWorld, CellBounds.GetCenter(), CellBounds.GetExtent(), FQuat::Identity, { .Color = InColor, .Thickness = LineThickness });
}

/// @brief Top-down view of the world partition cells, where they can be loaded, unloaded and teleported to.
class FTBDebugPartitionGrid : public IWorldPartitionStreamingSourceProvider
{

public:

	virtual ~FTBDebugPartitionGrid();

	/// Begin IWorldPartitionStreamingSourceProvider Override
	virtual bool GetStreamingSources(TArray<FWorldPartitionStreamingSource>& OutStreamingSources) const override;
	/// End IWorldPartitionStreamingSourceProvider Override

	/// @brief Draw the options and the cells, filling the window.
	void Draw(UWorld* InWorld, UWorldPartition* InWorldPartition);

private:

	/// @brief A square of the grid. It can have more than one cell, as data layers and height can put several in the same place.
	struct FSquare
	{
		FBox2D Bounds = FBox2D(ForceInit);
		FName GridName = NAME_None;
		int32 Level = 0;
		EStreamingStatus Status = LEVEL_Unloaded;
		TArray<const UWorldPartitionRuntimeCell*> Cells;
	};

	/// @brief Clear every chosen cell and let world partition stream as normal.
	void Reset();

	/// @brief Find the squares to draw, with the biggest first so smaller ones are drawn over them.
	void BuildSquares(const UWorldPartition* InWorldPartition);

	void DrawMenuBar(const UWorldPartition* InWorldPartition);
	void DrawSquares(UWorld* InWorld, const UWorldPartition* InWorldPartition);
	
	/// @brief Get the screen position of a world X and Y on the grid.
	/// @param InCanvasCenter Screen position of the middle of the grid.
	/// @param InScale Size of a world unit in pixels.
	FVector2D GetCanvasPosition(const FVector2D& InLocation, const FVector2D& InCanvasCenter, double InScale) const;

	void DrawContextMenu(const UWorldPartition* InWorldPartition);
	void DrawSquareTooltip(const FSquare& InSquare) const;

	/// @brief Draw what each color means in the menu bar.
	static void DrawLegend();

	/// @brief Keep cells loaded until they are unloaded here, or this window is closed.
	void LoadCells(const TArray<const UWorldPartitionRuntimeCell*>& InCells);

	/// @brief Unload cells. If the players are keeping one of them loaded, this also stops them from loading any cells.
	void UnloadCells(const UWorldPartition* InWorldPartition, const TArray<const UWorldPartitionRuntimeCell*>& InCells);

	/// @brief Set if only the chosen cells should be loaded. Starts with the cells that are loaded now.
	void SetOnlyChosenCells(const UWorldPartition* InWorldPartition, bool bEnabled);

	/// @brief Teleport the local player to the ground once the cells around it are loaded.
	void StartTeleport(const UWorldPartition* InWorldPartition, const FVector2D& InLocation);
	void UpdateTeleport(const UWorld* InWorld);

	/// @brief Update the streaming sources for the chosen cells. Any other sources are ignored if only the chosen cells should be loaded.
	void UpdateSources();

	/// @brief Get a location inside a cell to load it from, which loads as few of the other cells as possible.
	FVector FindSourceLocation(const UWorldPartitionRuntimeCell* InCell) const;

	/// @brief Get the cells that some streaming sources load.
	static TSet<TWeakObjectPtr<const UWorldPartitionRuntimeCell>> FindSourceCells(const UWorldPartition* InWorldPartition, const TArray<FWorldPartitionStreamingSource>& InSources);

	/// @brief Get the streaming sources that were not added by this window, such as the players.
	static TArray<FWorldPartitionStreamingSource> GetOtherSources(const UWorldPartition* InWorldPartition);

	/// @brief Returns true if world partition loads cells from streaming sources, false otherwise.
	/// @note A server only does this when server streaming is enabled.
	static bool CanStreamCells(const UWorldPartition* InWorldPartition);

	/// @brief Get a streaming source that is like a player's, at the location to teleport to.
	static FWorldPartitionStreamingSource MakeTeleportSource(const FVector2D& InLocation);

	TArray<const UWorldPartitionRuntimeCell*> GetSelectedCells() const;
	void SelectSquare(const FSquare& InSquare);
	bool IsSquareSelected(const FSquare& InSquare) const;
	void ResetView();

	static inline const FName SourceName = "TBDebugPartitionGrid";

	TWeakObjectPtr<UWorld> WorldWeak = nullptr;

	/// Squares to draw, which are rebuilt every frame.
	TArray<FSquare> Squares;
	TArray<FName> GridNames;
	FBox GridBounds = FBox(ForceInit);

	TSet<TWeakObjectPtr<const UWorldPartitionRuntimeCell>> SelectedCells;

	/// Cells that this window keeps loaded.
	TSet<TWeakObjectPtr<const UWorldPartitionRuntimeCell>> LoadedCells;
	TArray<FWorldPartitionStreamingSource> Sources;

	/// Filter that was set before ours, so that we can put it back.
	UWorldPartitionSubsystem::FWorldPartitionStreamingSourceProviderFilter PreviousFilter;
	bool bOnlyChosenCells = false;
	bool bFilterSet = false;

	/// Location the player is teleported to once it has loaded.
	TOptional<FVector2D> TeleportLocation;

	/// Time the teleport was requested.
	double TeleportStartTime = 0.0;

	/// World location in the middle of the view.
	FVector2D ViewCenter = FVector2D::ZeroVector;

	/// How far the view is zoomed in, where every cell fits in the view at 1.
	double Zoom = 1.0;
	bool bViewSet = false;

	FVector2D SelectionStart = FVector2D::ZeroVector;
	FVector2D MenuLocation = FVector2D::ZeroVector;
	bool bSelecting = false;

	TSet<FName> HiddenGrids;
	bool bShowHLODs = false;
	bool bDrawPlayers = true;
	bool bLocalPlayerOnly = true;
	bool bDrawPlayerNames = true;
	bool bDrawStreamingSources = false;
	bool bDrawSelection = true;
};

FTBDebugPartitionGrid::~FTBDebugPartitionGrid()
{
	Reset();
}

bool FTBDebugPartitionGrid::GetStreamingSources(TArray<FWorldPartitionStreamingSource>& OutStreamingSources) const
{
	OutStreamingSources.Append(Sources);
	return !Sources.IsEmpty();
}

void FTBDebugPartitionGrid::Draw(UWorld* InWorld, UWorldPartition* InWorldPartition)
{
	if (WorldWeak != InWorld)
	{
		Reset();
		WorldWeak = InWorld;
		bViewSet = false;
	}

	BuildSquares(InWorldPartition);
	UpdateTeleport(InWorld);
	DrawMenuBar(InWorldPartition);

	if (!GridBounds.IsValid)
	{
		ImGui::TextDisabled("World partition has no cells that are streamed by location.");
		return;
	}

	if (!bViewSet)
	{
		ResetView();
		bViewSet = true;
	}

	DrawSquares(InWorld, InWorldPartition);
}

void FTBDebugPartitionGrid::Reset()
{
	Squares.Empty();
	SelectedCells.Empty();
	LoadedCells.Empty();
	TeleportLocation.Reset();
	bOnlyChosenCells = false;
	bSelecting = false;
	UpdateSources();
}

void FTBDebugPartitionGrid::BuildSquares(const UWorldPartition* InWorldPartition)
{
	Squares.Empty();
	GridNames.Empty();
	GridBounds = FBox(ForceInit);

	const UWorldPartitionRuntimeHash* const RuntimeHash = InWorldPartition->RuntimeHash;
	if (!IsValid(RuntimeHash))
	{
		return;
	}

	TMap<TTuple<FName, FVector2D, FVector2D>, int32> SquareIndices;
	RuntimeHash->ForEachStreamingCells([this, &SquareIndices] (const UWorldPartitionRuntimeCell* InCell)
	{
		// Skip cells that are always loaded, as they cover the whole world and can't be changed.
		if (!IsValid(InCell) || !IsValid(InCell->RuntimeCellData) || InCell->IsAlwaysLoaded() || !InCell->IsSpatiallyLoaded() || (InCell->GetIsHLOD() && !bShowHLODs))
		{
			return true;
		}

		const FBox CellBounds = InCell->GetCellBounds();
		if (!CellBounds.IsValid)
		{
			return true;
		}

		const FName GridName = InCell->RuntimeCellData->GridName;
		GridNames.AddUnique(GridName);
		GridBounds += CellBounds;
		if (HiddenGrids.Contains(GridName))
		{
			return true;
		}

		const FBox2D SquareBounds(FVector2D(CellBounds.Min), FVector2D(CellBounds.Max));
		const TTuple<FName, FVector2D, FVector2D> SquareKey(GridName, SquareBounds.Min, SquareBounds.Max);
		int32* SquareIdx = SquareIndices.Find(SquareKey);
		if (!SquareIdx)
		{
			SquareIdx = &SquareIndices.Add(SquareKey, Squares.Num());
			Squares.Add({ .Bounds = SquareBounds, .GridName = GridName, .Level = InCell->RuntimeCellData->HierarchicalLevel });
		}

		// If a square has more than one cell, show the most important status of them.
		auto GetStatusRank = [] (EStreamingStatus InStatus)
		{
			switch (InStatus)
			{
				case LEVEL_Unloaded: return 0;
				case LEVEL_UnloadedButStillAround: return 0;
				case LEVEL_Loaded: return 1;
				case LEVEL_Visible: return 2;
				case LEVEL_FailedToLoad: return 4;
				default: return 3;
			}
		};

		FSquare& Square = Squares[*SquareIdx];
		const EStreamingStatus CellStatus = InCell->GetStreamingStatus();
		if (GetStatusRank(CellStatus) > GetStatusRank(Square.Status))
		{
			Square.Status = CellStatus;
		}

		Square.Cells.Add(InCell);
		return true;
	});

	Squares.StableSort([] (const FSquare& First, const FSquare& Second)
	{
		return First.Bounds.GetArea() > Second.Bounds.GetArea();
	});
}

void FTBDebugPartitionGrid::DrawMenuBar(const UWorldPartition* InWorldPartition)
{
	if (!ImGui::BeginMenuBar())
	{
		return;
	}

	const bool bCanStreamCells = CanStreamCells(InWorldPartition);
	if (ImGui::BeginMenu("Options"))
	{
		ImGui::MenuItem("Draw Players", nullptr, &bDrawPlayers);
		if (bDrawPlayers)
		{
			ImGui::MenuItem("Local Player Only", nullptr, &bLocalPlayerOnly);
			ImGui::MenuItem("Draw Player Names", nullptr, &bDrawPlayerNames);
		}

		ImGui::MenuItem("Draw Streaming Sources", nullptr, &bDrawStreamingSources);
		ImGui::HoveredTooltip("Mark where world partition loads cells around.");

		ImGui::MenuItem("Draw Selection", nullptr, &bDrawSelection);
		ImGui::HoveredTooltip("Draw the bounds of the selected and hovered cells in the world.");

		ImGui::MenuItem("Show HLODs", nullptr, &bShowHLODs);

		if (GridNames.Num() > 1 && ImGui::BeginMenu("Grids"))
		{
			for (const FName GridName : GridNames)
			{
				bool bShowGrid = !HiddenGrids.Contains(GridName);
				if (!ImGui::MenuItem(TCHAR_TO_UTF8(*GridName.ToString()), nullptr, &bShowGrid))
				{
					continue;
				}

				if (bShowGrid)
				{
					HiddenGrids.Remove(GridName);
				}
				else
				{
					HiddenGrids.Add(GridName);
				}
			}

			ImGui::EndMenu();
		}

		if (bCanStreamCells)
		{
			ImGui::Separator();

			bool bOnlyChosen = bOnlyChosenCells;
			if (ImGui::MenuItem("Only Load Chosen Cells", nullptr, &bOnlyChosen))
			{
				SetOnlyChosenCells(InWorldPartition, bOnlyChosen);
			}
			ImGui::HoveredTooltip("Stop loading cells around the players, so only the ones loaded here change. It starts from what is loaded now.");

			if (bOnlyChosenCells || !LoadedCells.IsEmpty())
			{
				if (ImGui::MenuItem("Reset Chosen Cells"))
				{
					SetOnlyChosenCells(InWorldPartition, false);
				}
				ImGui::HoveredTooltip("Go back to what world partition loads by itself.");
			}
		}

		ImGui::Separator();

		const APawn* const LocalPawn = FTBDebugLibrary::GetLocalPawn();
		if (IsValid(LocalPawn) && ImGui::MenuItem("Go To My Player"))
		{
			ViewCenter = FVector2D(LocalPawn->GetActorLocation());
		}

		if (ImGui::MenuItem("Reset View"))
		{
			ResetView();
		}

		ImGui::EndMenu();
	}

	DrawLegend();

	const TArray<const UWorldPartitionRuntimeCell*> Selected = GetSelectedCells();
	if (bCanStreamCells && !Selected.IsEmpty())
	{
		if (ImGui::MenuItem("Load"))
		{
			LoadCells(Selected);
		}

		if (ImGui::MenuItem("Unload"))
		{
			UnloadCells(InWorldPartition, Selected);
		}
	}

	ImGui::EndMenuBar();
}

void FTBDebugPartitionGrid::DrawSquares(UWorld* InWorld, const UWorldPartition* InWorldPartition)
{
	constexpr float MinCanvasSize = 64.0f;
	const ImVec2 Available = ImGui::GetContentRegionAvail();
	const ImVec2 CanvasSize(FMath::Max(Available.x, MinCanvasSize), FMath::Max(Available.y, MinCanvasSize));
	const ImVec2 CanvasMin = ImGui::GetCursorScreenPos();
	const ImVec2 CanvasMax(CanvasMin.x + CanvasSize.x, CanvasMin.y + CanvasSize.y);
	const ImVec2 CanvasCenter((CanvasMin.x + CanvasMax.x) * 0.5f, (CanvasMin.y + CanvasMax.y) * 0.5f);

	ImGui::InvisibleButton("##PartitionCanvas", CanvasSize, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
	const bool bCanvasHovered = ImGui::IsItemHovered();
	const bool bCanvasPressed = ImGui::IsItemActivated();

	const FVector GridSize = GridBounds.GetSize();
	const double FitScale = FMath::Min(CanvasSize.x / FMath::Max(GridSize.Y, 1.0), CanvasSize.y / FMath::Max(GridSize.X, 1.0)) * 0.95;
	const double Scale = FitScale * Zoom;

	const ImGuiIO& IO = ImGui::GetIO();
	const FVector2D MouseOffset((CanvasCenter.y - IO.MousePos.y) / Scale, (IO.MousePos.x - CanvasCenter.x) / Scale);
	const FVector2D MouseLocation = ViewCenter + MouseOffset;

	// Get the last one, as it's the smallest and is drawn on top.
	const int32 HoveredIdx = bCanvasHovered ? Squares.FindLastByPredicate([&MouseLocation] (const FSquare& InSquare)
	{
		return InSquare.Bounds.IsInside(MouseLocation);
	}) : INDEX_NONE;

	if (bCanvasPressed && ImGui::IsMouseDown(ImGuiMouseButton_Left))
	{
		bSelecting = true;
		SelectionStart = MouseLocation;
	}

	const bool bBoxSelecting = bSelecting && ImGui::IsMouseDragPastThreshold(ImGuiMouseButton_Left);
	const FBox2D SelectionBox(FVector2D::Min(SelectionStart, MouseLocation), FVector2D::Max(SelectionStart, MouseLocation));

	ImDrawList* const DrawList = ImGui::GetWindowDrawList();
	DrawList->PushClipRect(CanvasMin, CanvasMax, true);

	for (int32 SquareIdx = 0; SquareIdx < Squares.Num(); ++SquareIdx)
	{
		const FSquare& Square = Squares[SquareIdx];
		const ImVec2 SquareMin = GetCanvasPosition(FVector2D(Square.Bounds.Max.X, Square.Bounds.Min.Y), CanvasCenter, Scale);
		const ImVec2 SquareMax = GetCanvasPosition(FVector2D(Square.Bounds.Min.X, Square.Bounds.Max.Y), CanvasCenter, Scale);
		if (!ImGui::IsRectVisible(SquareMin, SquareMax))
		{
			continue;
		}

		// Leave a gap between the squares, unless they're too small for one.
		const float Gap = SquareMax.x - SquareMin.x > 6.0f ? 1.0f : 0.0f;
		const ImVec2 ButtonMin(SquareMin.x + Gap, SquareMin.y + Gap);
		const ImVec2 ButtonMax(SquareMax.x - Gap, SquareMax.y - Gap);

		const bool bHighlighted = bBoxSelecting ? SelectionBox.Intersect(Square.Bounds) : SquareIdx == HoveredIdx;
		DrawList->AddRectFilled(ButtonMin, ButtonMax, ImGui::ToImU32(GetCellStatusColor(Square.Status)), ImGui::GetStyle().FrameRounding);
		if (bHighlighted)
		{
			DrawList->AddRectFilled(ButtonMin, ButtonMax, IM_COL32(255, 255, 255, 50), ImGui::GetStyle().FrameRounding);
		}

		const bool bKeptLoaded = Square.Cells.ContainsByPredicate([this] (const UWorldPartitionRuntimeCell* InCell)
		{
			return LoadedCells.Contains(InCell);
		});

		const bool bSelected = IsSquareSelected(Square);
		if (bSelected || bKeptLoaded)
		{
			DrawList->AddRect(ButtonMin, ButtonMax, bSelected ? IM_COL32(255, 255, 255, 255) : 
				IM_COL32(255, 210, 90, 255), ImGui::GetStyle().FrameRounding, 2.0f);
		}
		
		const FVector2D SquareSize = Square.Bounds.GetSize();
		const char* const SquareLabel = ImGui::FormatTemp("%d, %d", FMath::FloorToInt32(Square.Bounds.GetCenter().X / SquareSize.X), 
			FMath::FloorToInt32(Square.Bounds.GetCenter().Y / SquareSize.Y));
		const ImVec2 LabelSize = ImGui::CalcTextSize(SquareLabel);
		if (LabelSize.x + 8.0f < ButtonMax.x - ButtonMin.x && LabelSize.y + 8.0f < ButtonMax.y - ButtonMin.y)
		{
			DrawList->AddText(ImVec2(ButtonMin.x + 4.0f, ButtonMin.y + 4.0f), IM_COL32(255, 255, 255, 170), SquareLabel);
		}

		if (bDrawSelection && (bSelected || bHighlighted))
		{
			for (const UWorldPartitionRuntimeCell* const Cell : Square.Cells)
			{
				DrawCellBounds(InWorld, Cell, bHighlighted ? FLinearColor::Yellow : FLinearColor::White);
			}
		}
	}

	if (bDrawStreamingSources)
	{
		constexpr float MarkerSize = 5.0f;
		for (const FWorldPartitionStreamingSource& StreamingSource : InWorldPartition->GetStreamingSources())
		{
			// Skip our own sources, as they're only used to load the chosen cells.
			if (StreamingSource.Name == SourceName)
			{
				continue;
			}

			const ImVec2 MarkerPosition = GetCanvasPosition(FVector2D(StreamingSource.Location), CanvasCenter, Scale);
			DrawList->AddNgonFilled(MarkerPosition, MarkerSize, IM_COL32(200, 120, 255, 255), 4);
			DrawList->AddText(ImVec2(MarkerPosition.x + MarkerSize * 2.0f, MarkerPosition.y), 
				IM_COL32(200, 120, 255, 255), TCHAR_TO_UTF8(*StreamingSource.Name.ToString()));
		}
	}

	if (bDrawPlayers)
	{
		const APawn* const LocalPawn = FTBDebugLibrary::GetLocalPawn();
		for (TActorIterator<APawn> PawnIt(InWorld); PawnIt; ++PawnIt)
		{
			if (!bLocalPlayerOnly || *PawnIt == LocalPawn)
			{
				FTBDebugWidgetLibrary::DrawPawnMarker(*PawnIt, GetCanvasPosition(FVector2D(PawnIt->GetActorLocation()), CanvasCenter, Scale), bDrawPlayerNames);
			}
		}
	}

	if (bBoxSelecting)
	{
		const ImVec2 BoxMin = GetCanvasPosition(FVector2D(SelectionBox.Max.X, SelectionBox.Min.Y), CanvasCenter, Scale);
		const ImVec2 BoxMax = GetCanvasPosition(FVector2D(SelectionBox.Min.X, SelectionBox.Max.Y), CanvasCenter, Scale);
		DrawList->AddRectFilled(BoxMin, BoxMax, IM_COL32(255, 255, 255, 25));
		DrawList->AddRect(BoxMin, BoxMax, IM_COL32(255, 255, 255, 200));
	}

	DrawList->PopClipRect();
	DrawList->AddRect(CanvasMin, CanvasMax, ImGui::GetColorU32(ImGuiCol_Border));

	DrawContextMenu(InWorldPartition);

	if (bSelecting && !ImGui::IsMouseDown(ImGuiMouseButton_Left))
	{
		// Holding Ctrl adds to the selection, or removes a square that is already selected.
		if (!IO.KeyCtrl)
		{
			SelectedCells.Empty();
		}

		for (int32 SquareIdx = 0; SquareIdx < Squares.Num(); ++SquareIdx)
		{
			const FSquare& Square = Squares[SquareIdx];
			if (bBoxSelecting && SelectionBox.Intersect(Square.Bounds))
			{
				SelectSquare(Square);
			}
			else if (!bBoxSelecting && SquareIdx == HoveredIdx && IsSquareSelected(Square))
			{
				for (const UWorldPartitionRuntimeCell* const Cell : Square.Cells)
				{
					SelectedCells.Remove(Cell);
				}
			}
			else if (!bBoxSelecting && SquareIdx == HoveredIdx)
			{
				SelectSquare(Square);
			}
		}

		bSelecting = false;
	}

	if (!bCanvasHovered)
	{
		return;
	}

	if (Squares.IsValidIndex(HoveredIdx) && !bSelecting)
	{
		DrawSquareTooltip(Squares[HoveredIdx]);
	}

	// Only open the menu if the mouse wasn't dragged, as a right drag pans the view.
	if (ImGui::IsMouseReleased(ImGuiMouseButton_Right) && !ImGui::IsMouseDragPastThreshold(ImGuiMouseButton_Right))
	{
		if (Squares.IsValidIndex(HoveredIdx) && !IsSquareSelected(Squares[HoveredIdx]))
		{
			SelectedCells.Empty();
			SelectSquare(Squares[HoveredIdx]);
		}

		MenuLocation = MouseLocation;
		ImGui::OpenPopup("##PartitionContextMenu");
	}

	if (IO.MouseWheel != 0.0f)
	{
		// Zoom around the cursor, so that the point under it stays where it is.
		Zoom = FMath::Clamp(Zoom * (IO.MouseWheel > 0.0f ? 1.25 : 0.8), 0.5, 128.0);
		ViewCenter = MouseLocation - MouseOffset * (Scale / (FitScale * Zoom));
	}

	if (ImGui::IsMouseDragging(ImGuiMouseButton_Right))
	{
		ViewCenter += FVector2D(IO.MouseDelta.y / Scale, -IO.MouseDelta.x / Scale);
	}
}

FVector2D FTBDebugPartitionGrid::GetCanvasPosition(const FVector2D& InLocation, const FVector2D& InCanvasCenter, double InScale) const
{
	// The top is world +X and the right is world +Y, the same as in the Map window.
	return InCanvasCenter + FVector2D(InLocation.Y - ViewCenter.Y, ViewCenter.X - InLocation.X) * InScale;
}

void FTBDebugPartitionGrid::DrawContextMenu(const UWorldPartition* InWorldPartition)
{
	if (!ImGui::BeginPopup("##PartitionContextMenu"))
	{
		return;
	}

	const TArray<const UWorldPartitionRuntimeCell*> Selected = GetSelectedCells();
	ImGui::TextDisabled("X %.0f  Y %.0f", MenuLocation.X, MenuLocation.Y);

	if (!Selected.IsEmpty() && CanStreamCells(InWorldPartition))
	{
		if (ImGui::Selectable(ImGui::FormatTemp("Load %d Cells###Load", Selected.Num())))
		{
			LoadCells(Selected);
		}

		if (ImGui::Selectable(ImGui::FormatTemp("Unload %d Cells###Unload", Selected.Num())))
		{
			UnloadCells(InWorldPartition, Selected);
		}
		ImGui::HoveredTooltip("If a player is what keeps one loaded, this turns on Only Load Chosen Cells.");
	}

	if (ImGui::Selectable("Teleport Here"))
	{
		StartTeleport(InWorldPartition, MenuLocation);
	}
	ImGui::HoveredTooltip("Loads the cells around it first, then teleports to the ground.");

	if (!Selected.IsEmpty() && ImGui::BeginMenu("Open Cell"))
	{
		for (const UWorldPartitionRuntimeCell* const Cell : Selected)
		{
			IMGUI_ID_SCOPE(Cell);
			if (ImGui::MenuItem(TCHAR_TO_UTF8(*Cell->GetDebugName())))
			{
				FTBDebugLibrary::OpenObjectWindow(const_cast<UWorldPartitionRuntimeCell*>(Cell), true);
			}
		}

		ImGui::EndMenu();
	}

	ImGui::EndPopup();
}

void FTBDebugPartitionGrid::DrawSquareTooltip(const FSquare& InSquare) const
{
	if (!ImGui::BeginTooltip())
	{
		return;
	}

	ImGui::Text("%s, level %d", TCHAR_TO_UTF8(*InSquare.GridName.ToString()), InSquare.Level);
	for (const UWorldPartitionRuntimeCell* const Cell : InSquare.Cells)
	{
		ImGui::Separator();
		ImGui::TextUnformatted(TCHAR_TO_UTF8(*Cell->GetDebugName()));
		ImGui::Text("%s%s", TCHAR_TO_UTF8(ULevelStreaming::GetLevelStreamingStatusDisplayName(Cell->GetStreamingStatus())), LoadedCells.Contains(Cell) ? ", kept loaded from here" : "");

		TArray<FString> DataLayerNames;
		for (const UDataLayerInstance* const DataLayer : Cell->GetDataLayerInstances())
		{
			if (IsValid(DataLayer))
			{
				DataLayerNames.Add(DataLayer->GetDataLayerShortName());
			}
		}

		// These cells only load while their data layers are active.
		if (!DataLayerNames.IsEmpty())
		{
			ImGui::Text("Data layers: %s", TCHAR_TO_UTF8(*FString::Join(DataLayerNames, TEXT(", "))));
		}
	}

	ImGui::EndTooltip();
}

void FTBDebugPartitionGrid::DrawLegend()
{
	static const TArray<TPair<EStreamingStatus, FString>> LegendEntries =
	{
		{ LEVEL_Unloaded, "Unloaded" },
		{ LEVEL_Loading, "Changing" },
		{ LEVEL_Loaded, "Loaded" },
		{ LEVEL_Visible, "Active" },
		{ LEVEL_FailedToLoad, "Failed" }
	};

	for (const TPair<EStreamingStatus, FString>& LegendEntry : LegendEntries)
	{
		ImGui::TextColored(ImGui::ToImVec4(GetCellStatusColor(LegendEntry.Key)), ICON_FA_SQUARE);
		ImGui::SameLine(0.0f, 4.0f);
		ImGui::TextUnformatted(TCHAR_TO_UTF8(*LegendEntry.Value));
	}
}

void FTBDebugPartitionGrid::LoadCells(const TArray<const UWorldPartitionRuntimeCell*>& InCells)
{
	for (const UWorldPartitionRuntimeCell* const Cell : InCells)
	{
		LoadedCells.Add(Cell);
	}

	UpdateSources();
}

void FTBDebugPartitionGrid::UnloadCells(const UWorldPartition* InWorldPartition, const TArray<const UWorldPartitionRuntimeCell*>& InCells)
{
	if (!bOnlyChosenCells)
	{
		const TSet<TWeakObjectPtr<const UWorldPartitionRuntimeCell>> OtherCells = FindSourceCells(InWorldPartition, GetOtherSources(InWorldPartition));
		const bool bLoadedByOthers = InCells.ContainsByPredicate([&OtherCells] (const UWorldPartitionRuntimeCell* InCell)
		{
			return OtherCells.Contains(InCell);
		});

		if (bLoadedByOthers)
		{
			SetOnlyChosenCells(InWorldPartition, true);
		}
	}

	for (const UWorldPartitionRuntimeCell* const Cell : InCells)
	{
		LoadedCells.Remove(Cell);
	}

	UpdateSources();
}

void FTBDebugPartitionGrid::SetOnlyChosenCells(const UWorldPartition* InWorldPartition, bool bEnabled)
{
	if (bEnabled)
	{
		LoadedCells.Append(FindSourceCells(InWorldPartition, GetOtherSources(InWorldPartition)));
	}
	else
	{
		LoadedCells.Empty();
	}

	bOnlyChosenCells = bEnabled;
	UpdateSources();
}

void FTBDebugPartitionGrid::StartTeleport(const UWorldPartition* InWorldPartition, const FVector2D& InLocation)
{
	TeleportLocation = InLocation;
	TeleportStartTime = FPlatformTime::Seconds();

	// The player won't load anything around them after teleporting, so choose these cells as well.
	if (bOnlyChosenCells)
	{
		LoadedCells.Append(FindSourceCells(InWorldPartition, { MakeTeleportSource(InLocation) }));
	}

	UpdateSources();
}

void FTBDebugPartitionGrid::UpdateTeleport(const UWorld* InWorld)
{
	if (!TeleportLocation.IsSet())
	{
		return;
	}

	constexpr double MaxTeleportWait = 15.0;
	const UWorldPartitionSubsystem* const PartitionSubsystem = UWorld::GetSubsystem<UWorldPartitionSubsystem>(InWorld);
	const bool bTimedOut = FPlatformTime::Seconds() - TeleportStartTime > MaxTeleportWait;
	if (!bTimedOut && IsValid(PartitionSubsystem) && !PartitionSubsystem->IsStreamingCompleted(this))
	{
		return;
	}

	constexpr double TraceMargin = 1000.0;
	FTBDebugLibrary::TeleportLocalPlayerToGround(InWorld, TeleportLocation.GetValue(), GridBounds.Max.Z + TraceMargin);
	TeleportLocation.Reset();
	UpdateSources();
}

void FTBDebugPartitionGrid::UpdateSources()
{
	Sources.Empty();
	for (const TWeakObjectPtr<const UWorldPartitionRuntimeCell>& CellWeak : LoadedCells)
	{
		const UWorldPartitionRuntimeCell* const Cell = CellWeak.Get();
		if (!IsValid(Cell) || !IsValid(Cell->RuntimeCellData))
		{
			continue;
		}

		FStreamingSourceShape SourceShape;
		SourceShape.bUseGridLoadingRange = false;
		SourceShape.Radius = 1.0f;

		FWorldPartitionStreamingSource& Source = Sources.AddDefaulted_GetRef();
		Source.Name = SourceName;
		Source.Location = FindSourceLocation(Cell);
		Source.TargetGrids.Add(Cell->RuntimeCellData->GridName);
		Source.Shapes.Add(SourceShape);
	}

	if (TeleportLocation.IsSet())
	{
		Sources.Add(MakeTeleportSource(TeleportLocation.GetValue()));
	}

	UWorldPartitionSubsystem* const PartitionSubsystem = UWorld::GetSubsystem<UWorldPartitionSubsystem>(WorldWeak.Get());
	if (!IsValid(PartitionSubsystem))
	{
		PreviousFilter.Unbind();
		bFilterSet = false;
		return;
	}

	const bool bHasSources = !Sources.IsEmpty();
	if (bHasSources != PartitionSubsystem->IsStreamingSourceProviderRegistered(this))
	{
		if (bHasSources)
		{
			PartitionSubsystem->RegisterStreamingSourceProvider(this);
		}
		else
		{
			PartitionSubsystem->UnregisterStreamingSourceProvider(this);
		}
	}

	if (bOnlyChosenCells == bFilterSet)
	{
		return;
	}

	UWorldPartitionSubsystem::FWorldPartitionStreamingSourceProviderFilter& Filter = PartitionSubsystem->OnIsStreamingSourceProviderFiltered();
	if (bOnlyChosenCells)
	{
		PreviousFilter = Filter;
		Filter.BindLambda([this] (const IWorldPartitionStreamingSourceProvider* InProvider)
		{
			return InProvider != this;
		});
	}
	else
	{
		Filter = PreviousFilter;
		PreviousFilter.Unbind();
	}

	bFilterSet = bOnlyChosenCells;
}

FVector FTBDebugPartitionGrid::FindSourceLocation(const UWorldPartitionRuntimeCell* InCell) const
{
	// Get the area that every type of partition would find this cell with, as they each check a different bounds.
	const FBox CellBounds = InCell->GetCellBounds();
	FBox SourceBounds = CellBounds;
	for (const FBox& Bounds : { InCell->GetStreamingBounds(), InCell->GetContentBounds() })
	{
		if (Bounds.IsValid && SourceBounds.Intersect(Bounds))
		{
			SourceBounds = SourceBounds.Overlap(Bounds);
		}
	}

	// Cells of other sizes in the same place would load too, so find the location with the fewest of them.
	const FBox2D CellSquare(FVector2D(CellBounds.Min), FVector2D(CellBounds.Max));
	auto IsUnwantedSquare = [this, InCell, &CellSquare] (const FSquare& InSquare)
	{
		return InSquare.GridName == InCell->RuntimeCellData->GridName && !(InSquare.Bounds == CellSquare) && !InSquare.Cells.ContainsByPredicate([this] (const UWorldPartitionRuntimeCell* InOtherCell)
		{
			return LoadedCells.Contains(InOtherCell);
		});
	};

	// Use thirds and sixths, as they're never on the edge of a smaller cell. Those are always half the size.
	constexpr double Fractions[] = { 1.0 / 3.0, 2.0 / 3.0, 1.0 / 6.0, 5.0 / 6.0 };
	FVector BestLocation = SourceBounds.GetCenter();
	int32 BestNumUnwanted = MAX_int32;
	for (const double FractionX : Fractions)
	{
		for (const double FractionY : Fractions)
		{
			const FVector Location = SourceBounds.Min + SourceBounds.GetSize() * FVector(FractionX, FractionY, 0.5);
			int32 NumUnwanted = 0;
			for (const FSquare& Square : Squares)
			{
				NumUnwanted += Square.Bounds.IsInside(FVector2D(Location)) && IsUnwantedSquare(Square) ? 1 : 0;
			}

			if (NumUnwanted < BestNumUnwanted)
			{
				BestNumUnwanted = NumUnwanted;
				BestLocation = Location;
			}
		}
	}

	return BestLocation;
}

TSet<TWeakObjectPtr<const UWorldPartitionRuntimeCell>> FTBDebugPartitionGrid::FindSourceCells(const UWorldPartition* InWorldPartition, const TArray<FWorldPartitionStreamingSource>& InSources)
{
	TSet<TWeakObjectPtr<const UWorldPartitionRuntimeCell>> FoundCells;
	const UWorldPartitionRuntimeHash* const RuntimeHash = InWorldPartition->RuntimeHash;
	if (!IsValid(RuntimeHash) || InSources.IsEmpty())
	{
		return FoundCells;
	}

	RuntimeHash->ForEachStreamingCellsSources(InSources, [&FoundCells] (const UWorldPartitionRuntimeCell* InCell, EStreamingSourceTargetState InTargetState)
	{
		if (IsValid(InCell) && !InCell->IsAlwaysLoaded() && InCell->IsSpatiallyLoaded())
		{
			FoundCells.Add(InCell);
		}

		return true;
	});

	return FoundCells;
}

TArray<FWorldPartitionStreamingSource> FTBDebugPartitionGrid::GetOtherSources(const UWorldPartition* InWorldPartition)
{
	return InWorldPartition->GetStreamingSources().FilterByPredicate([] (const FWorldPartitionStreamingSource& InSource)
	{
		return InSource.Name != SourceName;
	});
}

bool FTBDebugPartitionGrid::CanStreamCells(const UWorldPartition* InWorldPartition)
{
	return InWorldPartition->IsStreamingEnabled() && (!InWorldPartition->IsServer() || InWorldPartition->IsServerStreamingEnabled());
}

FWorldPartitionStreamingSource FTBDebugPartitionGrid::MakeTeleportSource(const FVector2D& InLocation)
{
	const APawn* const LocalPawn = FTBDebugLibrary::GetLocalPawn();

	FWorldPartitionStreamingSource Source;
	Source.Name = SourceName;
	Source.Location = FVector(InLocation, IsValid(LocalPawn) ? LocalPawn->GetActorLocation().Z : 0.0);
	return Source;
}

TArray<const UWorldPartitionRuntimeCell*> FTBDebugPartitionGrid::GetSelectedCells() const
{
	TArray<const UWorldPartitionRuntimeCell*> Selected;
	for (const TWeakObjectPtr<const UWorldPartitionRuntimeCell>& CellWeak : SelectedCells)
	{
		if (CellWeak.IsValid())
		{
			Selected.Add(CellWeak.Get());
		}
	}

	return Selected;
}

void FTBDebugPartitionGrid::SelectSquare(const FSquare& InSquare)
{
	for (const UWorldPartitionRuntimeCell* const Cell : InSquare.Cells)
	{
		SelectedCells.Add(Cell);
	}
}

bool FTBDebugPartitionGrid::IsSquareSelected(const FSquare& InSquare) const
{
	return InSquare.Cells.ContainsByPredicate([this] (const UWorldPartitionRuntimeCell* InCell)
	{
		return SelectedCells.Contains(InCell);
	});
}

void FTBDebugPartitionGrid::ResetView()
{
	ViewCenter = FVector2D(GridBounds.GetCenter());
	Zoom = 1.0;
}

UTBDebugWindow_World::UTBDebugWindow_World()
{
	WindowSettings.WindowTitle = "World";
	WindowSettings.MenuTitle = "World";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "World view window including actors, streamed levels etc.";
	WindowSettings.WindowSize = FVector2D(750.0, 450.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_World::OnWindowCreated()
{
	SearchFilter.OnSearchUpdatedEvent.AddUObject(this, &ThisClass::BuildOutlinerList);
	FCoreUObjectDelegates::GetPostGarbageCollect().AddUObject(this, &ThisClass::HandlePostGarbageCollect);
	BuildOutlinerList();
}

void UTBDebugWindow_World::OnWindowRemoved()
{
	SearchFilter.OnSearchUpdatedEvent.RemoveAll(this);
	FCoreUObjectDelegates::GetPostGarbageCollect().RemoveAll(this);
	PartitionGrid.Reset();

	// These are the project's settings, so put them back or they would stay changed after play ends.
	if (OriginalPhysicsStep.IsSet())
	{
		OriginalPhysicsStep->Apply(*UPhysicsSettings::Get());
		OriginalPhysicsStep.Reset();
	}

	Super::OnWindowRemoved();
}

void UTBDebugWindow_World::OnWorldInitialized(UWorld* InWorld)
{
	BuildOutlinerList();
}

void UTBDebugWindow_World::OnWorldDestroy(UWorld* InWorld)
{
	// Cleanup any world entry data from the current world being destroyed.
	WorldEntries.RemoveAll([] (const FTBDebugWorldEntry& InEntry)
	{
		return !InEntry.ActorWeak.IsValid();
	});
}

void UTBDebugWindow_World::DrawWindowContents()
{
	if (ImGui::BeginTabBar("##WorldTabs"))
	{
		UWorld* const CurrentWorld = GetWorld();
		if (ImGui::BeginTabItem("Outliner"))
		{
			if (ImGui::BeginChild("##OutlinerChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
			{
				DrawWorldOutlinerTab();
			}
			
			ImGui::EndChild();
			ImGui::EndTabItem();
		}

		if (IsValid(CurrentWorld))
		{
			if (ImGui::BeginTabItem("Levels"))
			{
				DrawLevelsTab(CurrentWorld);
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Ticks"))
			{
				if (ImGui::BeginChild("##TicksChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
				{
					DrawTicksTab(CurrentWorld);
				}

				ImGui::EndChild();
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Physics"))
			{
				if (ImGui::BeginChild("##PhysicsChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
				{
					DrawPhysicsTab(CurrentWorld);
				}

				ImGui::EndChild();
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Timers"))
			{
				if (ImGui::BeginChild("##TimersChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
				{
					DrawTimersTab(CurrentWorld);
				}

				ImGui::EndChild();
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Objects"))
			{
				if (ImGui::BeginChild("##ObjectsChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
				{
					DrawObjectsTab();
				}

				ImGui::EndChild();
				ImGui::EndTabItem();
			}

			UWorldPartition* const WorldPartition = CurrentWorld->GetWorldPartition();
			if (IsValid(WorldPartition))
			{
				if (ImGui::BeginTabItem("World Partition"))
				{
					DrawWorldPartitionTab(CurrentWorld, WorldPartition);
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("World Partition Grid"))
				{
					if (!PartitionGrid.IsValid())
					{
						PartitionGrid = MakeShared<FTBDebugPartitionGrid>();
					}

					if (ImGui::BeginChild("##PartitionGridChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoScrollWithMouse))
					{
						PartitionGrid->Draw(CurrentWorld, WorldPartition);
					}

					ImGui::EndChild();
					ImGui::EndTabItem();
				}
			}
		}
		
		ImGui::EndTabBar();
	}
}

void UTBDebugWindow_World::DrawWorldOutlinerTab()
{
	if (ImGui::BeginMenuBar())
	{
		ImGui::AlignTextToFramePadding();
		if (ImGui::MenuItem(ICON_FA_ARROWS_ROTATE "###RefreshOutlinerList"))
		{
			BuildOutlinerList();
		}
		
		if (ImGui::BeginMenu("Options"))
		{
			if (ImGui::BeginTable("##OutlinerOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
			
				ImGui::TableNextRowFirstColumn();

				ImGui::TextAligned("Filter Type");
				ImGui::TableNextColumn();

				ImGui::SetNextItemWidth(100.0f);
				if (FTBDebugWidgetLibrary::DrawEnumComboBox(ObjectFilter.FilterType))
				{
					BuildOutlinerList();
				}

				ImGui::EndTable();
			}

			ImGui::AlignTextToFramePadding();
			ImGui::MenuItem("Draw Hovered", nullptr, &bDrawHovered);

			ImGui::EndMenu();
		}
	
		ImGui::SameLine();
		ImGui::Dummy(ImVec2(1.0f, 0.0f));
		ImGui::SameLine();
		
		ImGui::SetNextItemSpan();
		SearchFilter.Draw();

		ImGui::EndMenuBar();
	}
	
	if (WorldEntries.IsEmpty())
	{
		ImGui::Text("No actors found...");
		return;
	}

	if (ImGui::BeginTable("##OutlinerTable", 3, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Sortable))
	{
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.6f);
		ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 0.2f);
		ImGui::TableSetupColumn("Level", ImGuiTableColumnFlags_WidthStretch, 0.2f);

		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableHeadersRow();

		if (ImGuiTableSortSpecs* Sorting = ImGui::TableGetSortSpecs())
		{
			if (Sorting->Specs && (Sorting->SpecsDirty || bSortOutlinerList))
			{
				SortOutlinerListByColumn(Sorting->Specs->ColumnIndex, Sorting->Specs->SortDirection == ImGuiSortDirection_Ascending);
				Sorting->SpecsDirty = false;
				bSortOutlinerList = false;
			}
		}
		
		TArray<int32> RowsPendingRemoval;
		
		ImGuiListClipper Clipper;
		Clipper.Begin(WorldEntries.Num());
		while (Clipper.Step())
		{
			for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
			{
				ImGui::TableNextRowFirstColumn();
				ImGui::TableRowHighlightOnHovered();

				const FTBDebugWorldEntry& OutlinerEntry = WorldEntries[RowIdx];
				AActor* const Actor = OutlinerEntry.ActorWeak.Get();
				if (!IsValid(Actor))
				{
					ImGui::TextUnformatted("Invalid Entry! (Refresh list)");
					continue;
				}
				
				IMGUI_ID_SCOPE(RowIdx);

				{
					bool bNotHidden = !OutlinerEntry.ActorWeak->IsHidden();
					if (ImGui::CheckboxButton(ICON_FA_EYE, bNotHidden))
					{
						Actor->SetActorHiddenInGame(!bNotHidden);
					}

					ImGui::SameLine();

					ImGui::TextUnformatted(TCHAR_TO_UTF8(*OutlinerEntry.ItemName));
					if (bDrawHovered && ImGui::IsItemHovered())
					{
						FTBDebugDrawLibrary::DrawActor(GetWorld(), Actor, { .Thickness = 3.0f });
					}
				}
				
				if (ImGui::TableNextColumn())
				{
					const UClass* const ActorClass = Actor->GetClass();
					const FString ActorType = IsValid(ActorClass) ? ActorClass->GetName() : "Null Type";
					ImGui::TextUnformatted(TCHAR_TO_UTF8(*ActorType));
				}

				if (ImGui::TableNextColumn())
				{
					ImGui::TextUnformatted(TCHAR_TO_UTF8(*FTBDebugLibrary::GetOwningLevelName(Actor)));
				}

				if (ImGui::TableRowBeginPopupContextItem("##OutlinerItemMenu"))
				{
					if (ImGui::Selectable("Open"))
					{
						FTBDebugLibrary::OpenObjectWindow(Actor);
					}

					if (ImGui::Selectable("Destroy"))
					{
						RowsPendingRemoval.Add(RowIdx);
					}
				
					ImGui::EndPopup();
				}
			}
		}
		
		for (const int32 RowIdx : RowsPendingRemoval)
		{
			if (WorldEntries.IsValidIndex(RowIdx))
			{
				if (WorldEntries[RowIdx].ActorWeak.IsValid())
				{
					WorldEntries[RowIdx].ActorWeak->Destroy();
				}

				WorldEntries.RemoveAt(RowIdx);
			}
		}
		
		ImGui::EndTable();
	}
}

void UTBDebugWindow_World::DrawLevelsTab(UWorld* InWorld)
{
	const bool bHasStreamingLevels = !InWorld->GetStreamingLevels().IsEmpty();
	const float TableHeight = bHasStreamingLevels ? ImGui::GetContentRegionAvail().y * 0.5f : -ImGui::GetFrameHeightWithSpacing();

	ImGui::SeparatorText("Loaded Levels");

	if (ImGui::BeginTable("##LoadedLevelsTable", 3, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable
		| ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY, ImVec2(0.0f, TableHeight)))
	{
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.6f);
		ImGui::TableSetupColumn("Actors", ImGuiTableColumnFlags_WidthStretch, 0.2f);
		ImGui::TableSetupColumn("Visible", ImGuiTableColumnFlags_WidthStretch, 0.2f);

		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableHeadersRow();

		const TArray<ULevel*>& Levels = InWorld->GetLevels();
		for (int32 RowIdx = 0; RowIdx < Levels.Num(); ++RowIdx)
		{
			ULevel* const Level = Levels[RowIdx];
			if (!IsValid(Level))
			{
				continue;
			}

			IMGUI_ID_SCOPE(RowIdx);

			const FString LevelName = FPackageName::GetShortName(Level->GetOutermost()->GetName());

			ImGui::TableNextRowFirstColumn();
			ImGui::TableRowHighlightOnHovered();
			ImGui::Text("%s%s", TCHAR_TO_UTF8(*LevelName), Level->IsPersistentLevel() ? " (Persistent)" : "");

			ImGui::TableNextColumn();
			ImGui::Text("%d", Level->Actors.Num());

			ImGui::TableNextColumn();
			ImGui::TextUnformatted(Level->bIsVisible ? "Yes" : "No");

			if (ImGui::TableRowBeginPopupContextItem("##LoadedLevelItemMenu"))
			{
				if (ImGui::Selectable("Open"))
				{
					FTBDebugLibrary::OpenObjectWindow(Level);
				}

				ImGui::EndPopup();
			}
		}

		ImGui::EndTable();
	}

	if (!bHasStreamingLevels)
	{
		ImGui::TextDisabled("This world has no streaming levels.");
		return;
	}

	ImGui::SeparatorText("Streaming Levels");
	DrawLevelStreamingTab(InWorld);
}

void UTBDebugWindow_World::DrawLevelStreamingTab(UWorld* InWorld)
{
	if (ImGui::BeginTable("##OutlinerTable", 3, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable
		| ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY))
	{
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("Asset", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 0.2f);
		
		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableHeadersRow();

		const TArray<ULevelStreaming*>& StreamedLevels = InWorld->GetStreamingLevels();
		for (int32 RowIdx = 0; RowIdx < StreamedLevels.Num(); ++RowIdx)
		{
			ULevelStreaming* const StreamedLevel = StreamedLevels[RowIdx];
			if (!IsValid(StreamedLevel))
			{
				continue;
			}

			IMGUI_ID_SCOPE(RowIdx);
			
			ImGui::TableNextRowFirstColumn();
			ImGui::TableRowHighlightOnHovered();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*StreamedLevel->GetName()));

			ImGui::TableNextColumn();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*StreamedLevel->GetWorldAsset().GetAssetName()));
			
			ImGui::TableNextColumn();
			FTBDebugWidgetLibrary::DrawEnumText(StreamedLevel->GetLevelStreamingState());
			
			if (ImGui::TableRowBeginPopupContextItem("##LevelStreamingItemMenu"))
			{
				if (ImGui::Selectable("Open"))
				{
					FTBDebugLibrary::OpenObjectWindow(StreamedLevel);
				}
				
				// Crash Fix: World partition keeps its own list of loaded levels, and asserts if one was changed without it.
				if (StreamedLevel->IsA<UWorldPartitionLevelStreamingDynamic>())
				{
					ImGui::TextDisabled("Loaded and unloaded by world partition.");
					ImGui::EndPopup();
					continue;
				}

				switch (StreamedLevel->GetLevelStreamingState())
				{
					case ELevelStreamingState::Removed:
					case ELevelStreamingState::Unloaded:
					case ELevelStreamingState::FailedToLoad:
					{
						if (ImGui::Selectable("Load"))
						{
							StreamedLevel->SetShouldBeLoaded(true);
							StreamedLevel->SetShouldBeVisible(true);
							InWorld->FlushLevelStreaming(EFlushLevelStreamingType::Full);
						}
						
						break;
					}
					case ELevelStreamingState::Loading:
					case ELevelStreamingState::LoadedNotVisible:
					case ELevelStreamingState::MakingVisible:
					case ELevelStreamingState::LoadedVisible:
					case ELevelStreamingState::MakingInvisible:
					{
						const bool bIsVisible = StreamedLevel->IsLevelVisible();	
						if (ImGui::Selectable(bIsVisible ? "Hide" : "Show"))
						{
							StreamedLevel->SetShouldBeVisible(!bIsVisible);
							InWorld->FlushLevelStreaming(EFlushLevelStreamingType::Visibility);
						}
							
						if (ImGui::Selectable("Unload"))
						{
							StreamedLevel->SetShouldBeLoaded(false);
							StreamedLevel->SetShouldBeVisible(false);
							InWorld->FlushLevelStreaming(EFlushLevelStreamingType::Full);
						}
					}
					default: break;
				}

				ImGui::EndPopup();
			}
		}
		
		ImGui::EndTable();
	}
}

void UTBDebugWindow_World::DrawWorldPartitionTab(const UWorld* InWorld, UWorldPartition* InWorldPartition)
{
	TArray<const UWorldPartitionRuntimeCell*> Cells;
	int32 NumLoadedCells = 0;
	int32 NumActivatedCells = 0;

	const UWorldPartitionRuntimeHash* const RuntimeHash = InWorldPartition->RuntimeHash;
	if (IsValid(RuntimeHash))
	{
		RuntimeHash->ForEachStreamingCells([&Cells, &NumLoadedCells, &NumActivatedCells] (const UWorldPartitionRuntimeCell* InCell)
		{
			if (!IsValid(InCell))
			{
				return true;
			}

			const EWorldPartitionRuntimeCellState CellState = InCell->GetCurrentState();
			NumLoadedCells += CellState == EWorldPartitionRuntimeCellState::Loaded ? 1 : 0;
			NumActivatedCells += CellState == EWorldPartitionRuntimeCellState::Activated ? 1 : 0;

			Cells.Add(InCell);
			return true;
		});
	}

	if (ImGui::BeginChild("##WorldPartitionChild"))
	{
		if (ImGui::BeginTable("##PartitionSummaryTable", 2, ImGuiTableFlags_SizingStretchSame))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

			ImGui::TableNextRowFirstColumn();
			ImGui::TextUnformatted("Streaming Enabled");
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(InWorldPartition->IsStreamingEnabled() ? "Yes" : "No");

			ImGui::TableNextRowFirstColumn();
			ImGui::TextUnformatted("Streaming Performance");
			ImGui::TableNextColumn();
			FTBDebugWidgetLibrary::DrawEnumText(InWorldPartition->GetStreamingPerformance());

			ImGui::TableNextRowFirstColumn();
			ImGui::TextUnformatted("Cells (Activated / Loaded / Total)");
			ImGui::TableNextColumn();
			ImGui::Text("%d / %d / %d", NumActivatedCells, NumLoadedCells, Cells.Num());

			ImGui::TableNextRowFirstColumn();
			ImGui::TextUnformatted("Draw Activated Cells");
			ImGui::TableNextColumn();
			ImGui::Checkbox("##DrawActivatedCells", &bDrawActivatedCells);

			ImGui::EndTable();
		}

		if (ImGui::TreeNodeEx("Streaming Sources", ImGuiTreeNodeFlags_Framed))
		{
			IMGUI_UNINDENT_SCOPE();

			const TArray<FWorldPartitionStreamingSource>& StreamingSources = InWorldPartition->GetStreamingSources();
			if (StreamingSources.IsEmpty())
			{
				ImGui::TextDisabled("None");
			}
			else if (ImGui::BeginTable("##StreamingSourcesTable", 3, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_RowBg))
			{
				ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.4f);
				ImGui::TableSetupColumn("Location", ImGuiTableColumnFlags_WidthStretch, 0.4f);
				ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 0.2f);
				ImGui::TableHeadersRow();

				for (const FWorldPartitionStreamingSource& StreamingSource : StreamingSources)
				{
					ImGui::TableNextRowFirstColumn();
					ImGui::TextUnformatted(TCHAR_TO_UTF8(*StreamingSource.Name.ToString()));

					ImGui::TableNextColumn();
					ImGui::TextUnformatted(TCHAR_TO_UTF8(*StreamingSource.Location.ToCompactString()));

					ImGui::TableNextColumn();
					FTBDebugWidgetLibrary::DrawEnumText(StreamingSource.TargetState);
				}

				ImGui::EndTable();
			}

			ImGui::TreePop();
		}

		if (ImGui::TreeNodeEx("Cells", ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed))
		{
			IMGUI_UNINDENT_SCOPE();
			DrawWorldPartitionCells(InWorld, Cells);
			ImGui::TreePop();
		}
	}

	ImGui::EndChild();

	if (bDrawActivatedCells)
	{
		for (const UWorldPartitionRuntimeCell* const Cell : Cells)
		{
			if (Cell->GetCurrentState() == EWorldPartitionRuntimeCellState::Activated)
			{
				const FBox CellBounds = Cell->GetCellBounds();
				FTBDebugDrawLibrary::DrawWireBox(InWorld, CellBounds.GetCenter(), CellBounds.GetExtent(), FQuat::Identity, { .Color = FLinearColor::Green, .Thickness = 2.0f });
			}
		}
	}
}

void UTBDebugWindow_World::DrawWorldPartitionCells(const UWorld* InWorld, const TArray<const UWorldPartitionRuntimeCell*>& InCells)
{
	ImGui::SetNextItemSpan();
	CellSearchFilter.Draw();

	const FString CellSearchString = CellSearchFilter.ToString();

	TArray<const UWorldPartitionRuntimeCell*> FilteredCells;
	for (const UWorldPartitionRuntimeCell* const Cell : InCells)
	{
		if (CellSearchString.IsEmpty() || Cell->GetDebugName().Contains(CellSearchString))
		{
			FilteredCells.Add(Cell);
		}
	}

	const float TableHeight = FMath::Max(ImGui::GetContentRegionAvail().y, 200.0f);
	if (!ImGui::BeginTable("##CellsTable", 4, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable
		| ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY, ImVec2(0.0f, TableHeight)))
	{
		return;
	}

	ImGui::TableSetupColumn("Cell", ImGuiTableColumnFlags_WidthStretch, 0.5f);
	ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 0.2f);
	ImGui::TableSetupColumn("Flags", ImGuiTableColumnFlags_WidthStretch, 0.2f);
	ImGui::TableSetupColumn("Data Layers", ImGuiTableColumnFlags_WidthStretch, 0.1f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	ImGuiListClipper Clipper;
	Clipper.Begin(FilteredCells.Num());
	while (Clipper.Step())
	{
		for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
		{
			const UWorldPartitionRuntimeCell* const Cell = FilteredCells[RowIdx];
			const EWorldPartitionRuntimeCellState CellState = Cell->GetCurrentState();

			IMGUI_ID_SCOPE(RowIdx);

			ImGui::TableNextRowFirstColumn();
			ImGui::TableRowHighlightOnHovered();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*Cell->GetDebugName()));

			if (ImGui::IsItemHovered())
			{
				DrawCellBounds(InWorld, Cell, FLinearColor::Yellow);
			}

			ImGui::TableNextColumn();
			FTBDebugWidgetLibrary::DrawEnumText(CellState);

			ImGui::TableNextColumn();
			ImGui::Text("%s%s", Cell->IsAlwaysLoaded() ? "[AlwaysLoaded] " : "", Cell->GetIsHLOD() ? "[HLOD]" : "");

			ImGui::TableNextColumn();
			ImGui::Text("%d", Cell->GetDataLayers().Num());
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_World::DrawTicksTab(UWorld* InWorld)
{
	if (TickWorldWeak != InWorld)
	{
		BuildTickList(InWorld);
	}

	if (ImGui::BeginMenuBar())
	{
		if (ImGui::MenuItem(ICON_FA_ARROWS_ROTATE "###RefreshTicks"))
		{
			BuildTickList(InWorld);
		}

		ImGui::HoveredTooltip("Refresh");

		ImGui::SameLine();
		ImGui::Dummy(ImVec2(1.0f, 0.0f));
		ImGui::SameLine();

		ImGui::SetNextItemSpan();
		TickSearchFilter.Draw();

		ImGui::EndMenuBar();
	}

	TArray<int32> StateCounts;
	StateCounts.SetNumZeroed(StaticEnum<ETBDebugTickState>()->NumEnums() - 1);
	for (const FTBDebugTickEntry& TickEntry : TickEntries)
	{
		const FTickFunction* const TickFunction = GetPrimaryTickFunction(TickEntry.ObjectWeak.Get());
		if (TickFunction)
		{
			++StateCounts[static_cast<int32>(GetTickState(*TickFunction, InWorld))];
		}
	}

	ImGui::Text("%d ticks:", TickEntries.Num());
	DrawStateCounts(StateCounts, &GetTickStateColor);

	if (ImGui::BeginTable("##TicksTable", 5, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Sortable))
	{
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.4f);
		ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 0.2f);
		ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 0.12f);
		ImGui::TableSetupColumn("Group", ImGuiTableColumnFlags_WidthStretch, 0.13f);
		ImGui::TableSetupColumn("Interval", ImGuiTableColumnFlags_WidthStretch, 0.15f);

		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableHeadersRow();

		if (ImGuiTableSortSpecs* Sorting = ImGui::TableGetSortSpecs())
		{
			if (Sorting->Specs && (Sorting->SpecsDirty || bSortTickList))
			{
				SortTickListByColumn(Sorting->Specs->ColumnIndex, Sorting->Specs->SortDirection == ImGuiSortDirection_Ascending);
				Sorting->SpecsDirty = false;
				bSortTickList = false;
			}
		}

		const FString TickSearchString = TickSearchFilter.ToString();

		TArray<int32> VisibleRows;
		VisibleRows.Reserve(TickEntries.Num());
		for (int32 EntryIdx = 0; EntryIdx < TickEntries.Num(); ++EntryIdx)
		{
			const FTBDebugTickEntry& TickEntry = TickEntries[EntryIdx];
			if (!TickEntry.ObjectWeak.IsValid())
			{
				continue;
			}

			if (TickSearchString.IsEmpty() || TickEntry.ItemName.Contains(TickSearchString) || TickEntry.ClassName.Contains(TickSearchString))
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
				ImGui::TableNextRowFirstColumn();
				ImGui::TableRowHighlightOnHovered();

				const FTBDebugTickEntry& TickEntry = TickEntries[VisibleRows[RowIdx]];
				UObject* const Object = TickEntry.ObjectWeak.Get();
				FTickFunction* const TickFunction = GetPrimaryTickFunction(Object);
				if (TickFunction == nullptr)
				{
					continue;
				}

				IMGUI_ID_SCOPE(VisibleRows[RowIdx]);

				bool bTickEnabled = TickFunction->IsTickFunctionEnabled();
				if (ImGui::Checkbox("##TickEnabled", &bTickEnabled))
				{
					TickFunction->SetTickFunctionEnable(bTickEnabled);
				}

				ImGui::HoveredTooltip("Enable or disable this tick.");
				ImGui::SameLine();
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*TickEntry.ItemName));

				if (ImGui::TableNextColumn())
				{
					ImGui::TextAligned("%s", TCHAR_TO_UTF8(*TickEntry.ClassName));
				}

				if (ImGui::TableNextColumn())
				{
					const ETBDebugTickState State = GetTickState(*TickFunction, InWorld);
					ImGui::AlignTextToFramePadding();
					ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ToImVec4(GetTickStateColor(State)));
					FTBDebugWidgetLibrary::DrawEnumText(State);
					ImGui::PopStyleColor();
				}

				if (ImGui::TableNextColumn())
				{
					ImGui::AlignTextToFramePadding();
					FTBDebugWidgetLibrary::DrawEnumText(TickFunction->TickGroup);
				}

				if (ImGui::TableNextColumn())
				{
					if (TickFunction->TickInterval > 0.0f)
					{
						ImGui::TextAligned("%.3fs (%.1f Hz)", TickFunction->TickInterval, 1.0f / TickFunction->TickInterval);
					}
					else
					{
						ImGui::AlignTextToFramePadding();
						ImGui::TextDisabled("Every frame");
					}
				}

				if (ImGui::TableRowBeginPopupContextItem("##TickItemMenu"))
				{
					if (ImGui::Selectable("Open"))
					{
						FTBDebugLibrary::OpenObjectWindow(Object);
					}

					ImGui::EndPopup();
				}
			}
		}

		ImGui::EndTable();
	}
}

void UTBDebugWindow_World::DrawPhysicsTab(UWorld* InWorld)
{
	constexpr double UpdateInterval = 1.0;
	if (BodyWorldWeak != InWorld || FPlatformTime::Seconds() - GStartTime - LastBodyUpdateTime > UpdateInterval)
	{
		BuildBodyList(InWorld);
	}

	if (ImGui::BeginMenuBar())
	{
		DrawBodyStateMenu();

		ImGui::SetNextItemSpan();
		BodySearchFilter.Draw();

		ImGui::EndMenuBar();
	}

	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	const float BodiesHeight = AvailableHeight * BodiesHeightRatio;
	if (ImGui::BeginChild("##PhysicsSettings", ImVec2(0.0f, AvailableHeight - BodiesHeight - ImGui::GetStyle().ItemSpacing.y)))
	{
		DrawPhysicsSettings(InWorld);
	}

	ImGui::EndChild();

	ImGui::VerticalSplitter("##BodiesSplitter", AvailableHeight, BodiesHeightRatio);

	if (ImGui::BeginChild("##Bodies"))
	{
		int32 NumBodies = 0;
		for (const int32 StateCount : BodyStateCounts)
		{
			NumBodies += StateCount;
		}

		ImGui::Text("%d bodies:", NumBodies);
		DrawStateCounts(BodyStateCounts, &GetBodyStateColor);
		DrawBodyTable(InWorld);
	}

	ImGui::EndChild();
}

void UTBDebugWindow_World::DrawBodyStateMenu()
{
	if (!ImGui::BeginMenu("Filter"))
	{
		return;
	}

	for (int32 StateIdx = 0; StateIdx < BodyStateCounts.Num(); ++StateIdx)
	{
		const ETBDebugBodyState State = static_cast<ETBDebugBodyState>(StateIdx);
		const FString StateName = StaticEnum<ETBDebugBodyState>()->GetAuthoredNameStringByValue(StateIdx);
		const bool bListed = BodyStateFilter.Contains(State);

		ImGui::PushItemFlag(ImGuiItemFlags_AutoClosePopups, false);
		if (ImGui::MenuItem(ImGui::FormatTemp("%s [%d]###%d", TCHAR_TO_UTF8(*StateName), BodyStateCounts[StateIdx], StateIdx), nullptr, bListed))
		{
			if (bListed)
			{
				BodyStateFilter.Remove(State);
			}
			else
			{
				BodyStateFilter.Add(State);
			}

			// List them again with the new filter.
			BodyWorldWeak = nullptr;
		}

		ImGui::PopItemFlag();
	}

	ImGui::EndMenu();
}

void UTBDebugWindow_World::DrawPhysicsSettings(const UWorld* InWorld)
{
	const AWorldSettings* const WorldSettings = InWorld->GetWorldSettings();
	UPhysicsSettings* const PhysicsSettings = UPhysicsSettings::Get();
	if (!IsValid(WorldSettings) || !IsValid(PhysicsSettings) || !ImGui::BeginTable("##PhysicsSettingsTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return;
	}

	FString SimulationText = "Running";
	if (!InWorld->bShouldSimulatePhysics)
	{
		SimulationText = "Off";
	}
	else if (InWorld->IsPaused())
	{
		SimulationText = "Paused";
	}

	FTBDebugWidgetLibrary::BeginDetailsRow("Simulation");
	ImGui::TextUnformatted(TCHAR_TO_UTF8(*SimulationText));

	FTBDebugWidgetLibrary::BeginDetailsRow("Constraints");
	ImGui::Text("%d", NumConstraints);

	// This is only read when the physics scene is created, so we can't change it here.
	FTBDebugWidgetLibrary::BeginDetailsRow("Async Physics");
	if (PhysicsSettings->bTickPhysicsAsync)
	{
		ImGui::Text("%.1f ms steps", PhysicsSettings->AsyncFixedTimeStepSize * 1000.0f);
	}
	else
	{
		ImGui::TextUnformatted("Off");
	}

	FTBDebugWidgetLibrary::BeginDetailsRow("Gravity");
	if (ImGui::Button(ICON_FA_ROTATE_LEFT "###ResetGravity"))
	{
		FTBDebugLibrary::SetGravity(InWorld, WorldSettings->bGlobalGravitySet ? WorldSettings->GlobalGravityZ : PhysicsSettings->DefaultGravityZ);
	}
	ImGui::HoveredTooltip("Reset");
	ImGui::SameLine();
	ImGui::SetNextItemSpan();

	// Clients have to wait for the server to change this, so keep our own value while it's being dragged.
	float Gravity = DraggedGravity.Get(InWorld->GetGravityZ());
	if (ImGui::DragFloat("##Gravity", &Gravity, 5.0f, -10000.0f, 10000.0f, "%.0f cm/s^2", ImGuiSliderFlags_AlwaysClamp))
	{
		FTBDebugLibrary::SetGravity(InWorld, Gravity);
	}

	DraggedGravity = ImGui::IsItemActive() ? Gravity : TOptional<float>();

	const FTBDebugPhysicsStep CurrentStep(*PhysicsSettings);
	FTBDebugPhysicsStep NewStep = CurrentStep;
	bool bStepModified = false;

	FTBDebugWidgetLibrary::BeginDetailsRow("Substepping");
	{
		IMGUI_DISABLE_CONDITION_SCOPE(!OriginalPhysicsStep.IsSet());
		if (ImGui::Button(ICON_FA_ROTATE_LEFT "###ResetPhysicsStep"))
		{
			NewStep = OriginalPhysicsStep.GetValue();
			bStepModified = true;
		}
	}
	ImGui::HoveredTooltip("Reset the time step to the project's settings, which also happens when this window closes.");

	ImGui::SameLine();
	bStepModified |= ImGui::Checkbox("##Substepping", &NewStep.bSubstepping);

	// Use the same ranges as the engine's settings.
	auto DrawDeltaTime = [&bStepModified] (const char* InID, float& OutDeltaTime)
	{
		float Milliseconds = OutDeltaTime * 1000.0f;
		ImGui::SetNextItemSpan();
		if (ImGui::DragFloat(InID, &Milliseconds, 0.1f, 1.3f, 1000.0f, "%.1f ms", ImGuiSliderFlags_AlwaysClamp))
		{
			OutDeltaTime = Milliseconds / 1000.0f;
			bStepModified = true;
		}
	};

	if (CurrentStep.bSubstepping)
	{
		FTBDebugWidgetLibrary::BeginDetailsRow("Max Substep Delta Time");
		DrawDeltaTime("##MaxSubstepDeltaTime", NewStep.MaxSubstepDeltaTime);

		FTBDebugWidgetLibrary::BeginDetailsRow("Max Substeps");
		ImGui::SetNextItemSpan();
		bStepModified |= ImGui::DragInt("##MaxSubsteps", &NewStep.MaxSubsteps, 0.1f, 1, 16, "%d", ImGuiSliderFlags_AlwaysClamp);
		ImGui::HoveredTooltip("Physics runs slower than the game when a frame needs more steps than this.");
	}
	else
	{
		FTBDebugWidgetLibrary::BeginDetailsRow("Max Physics Delta Time");
		DrawDeltaTime("##MaxPhysicsDeltaTime", NewStep.MaxPhysicsDeltaTime);
		ImGui::HoveredTooltip("Physics runs slower than the game when a frame takes longer than this.");
	}

	if (bStepModified)
	{
		if (!OriginalPhysicsStep.IsSet())
		{
			OriginalPhysicsStep = CurrentStep;
		}

		NewStep.Apply(*PhysicsSettings);
	}

	ImGui::EndTable();
}

void UTBDebugWindow_World::DrawBodyTable(const UWorld* InWorld)
{
	if (!ImGui::BeginTable("##BodiesTable", 4, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Sortable))
	{
		return;
	}

	ImGui::TableSetupColumn("Body", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.55f);
	ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 0.15f);
	ImGui::TableSetupColumn("Mass", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_PreferSortDescending, 0.15f);
	ImGui::TableSetupColumn("Speed", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_PreferSortDescending, 0.15f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	if (ImGuiTableSortSpecs* Sorting = ImGui::TableGetSortSpecs())
	{
		if (Sorting->Specs && (Sorting->SpecsDirty || bSortBodyList))
		{
			SortBodyListByColumn(Sorting->Specs->ColumnIndex, Sorting->Specs->SortDirection == ImGuiSortDirection_Ascending);
			Sorting->SpecsDirty = false;
			bSortBodyList = false;
		}
	}

	const FString BodySearchString = BodySearchFilter.ToString();

	TArray<int32> VisibleRows;
	VisibleRows.Reserve(BodyEntries.Num());
	for (int32 EntryIdx = 0; EntryIdx < BodyEntries.Num(); ++EntryIdx)
	{
		if (FindBody(BodyEntries[EntryIdx]) && (BodySearchString.IsEmpty() || BodyEntries[EntryIdx].ItemName.Contains(BodySearchString)))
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
			const FTBDebugBodyEntry& BodyEntry = BodyEntries[VisibleRows[RowIdx]];
			UPrimitiveComponent* const Component = BodyEntry.ComponentWeak.Get();
			FBodyInstance* const Body = FindBody(BodyEntry);

			// The list can be rebuilt while a menu is open, so use the body as the ID instead of the row.
			IMGUI_ID_SCOPE(Body);

			ImGui::TableNextRowFirstColumn();
			ImGui::TableRowHighlightOnHovered();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*BodyEntry.ItemName));
			if (ImGui::IsItemHovered() && !FTBDebugDrawLibrary::DrawPrimitiveComponentCollision(InWorld, Component))
			{
				FTBDebugDrawLibrary::DrawPrimitiveComponent(InWorld, Component);
			}

			const ETBDebugBodyState State = GetBodyState(*Body);
			if (ImGui::TableNextColumn())
			{
				ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ToImVec4(GetBodyStateColor(State)));
				FTBDebugWidgetLibrary::DrawEnumText(State);
				ImGui::PopStyleColor();
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::Text("%.1f kg", Body->GetBodyMass());
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::Text("%.0f cm/s", Body->GetUnrealWorldVelocity().Size());
			}

			if (ImGui::TableRowBeginPopupContextItem("##BodyMenu"))
			{
				if (ImGui::Selectable("Open"))
				{
					FTBDebugLibrary::OpenObjectWindow(Component);
				}

				if (State == ETBDebugBodyState::Asleep && ImGui::Selectable("Wake"))
				{
					Body->WakeInstance();
				}

				if (State == ETBDebugBodyState::Awake && ImGui::Selectable("Put To Sleep"))
				{
					Body->PutInstanceToSleep();
				}

				ImGui::EndPopup();
			}
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_World::DrawTimersTab(UWorld* InWorld)
{
	BuildTimerList(InWorld);

	if (ImGui::BeginMenuBar())
	{
		ImGui::SetNextItemSpan();
		TimerSearchFilter.Draw();

		ImGui::EndMenuBar();
	}

	TArray<int32> StateCounts;
	StateCounts.SetNumZeroed(StaticEnum<ETBDebugTimerState>()->NumEnums() - 1);
	for (const FTBDebugTimerEntry& TimerEntry : TimerEntries)
	{
		++StateCounts[static_cast<int32>(TimerEntry.State)];
	}

	ImGui::Text("%d timers:", TimerEntries.Num());
	DrawStateCounts(StateCounts, &GetTimerStateColor);

	if (!ImGui::BeginTable("##TimersTable", 6, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Sortable))
	{
		return;
	}

	ImGui::TableSetupColumn("Function", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.35f);
	ImGui::TableSetupColumn("Object", ImGuiTableColumnFlags_WidthStretch, 0.25f);
	ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 0.1f);
	ImGui::TableSetupColumn("Time Left", ImGuiTableColumnFlags_WidthStretch, 0.12f);
	ImGui::TableSetupColumn("Rate", ImGuiTableColumnFlags_WidthStretch, 0.1f);
	ImGui::TableSetupColumn("Looping", ImGuiTableColumnFlags_WidthStretch, 0.08f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	// The timers are listed again every frame, so always sort them.
	const ImGuiTableSortSpecs* const Sorting = ImGui::TableGetSortSpecs();
	if (Sorting && Sorting->Specs)
	{
		SortTimerListByColumn(Sorting->Specs->ColumnIndex, Sorting->Specs->SortDirection == ImGuiSortDirection_Ascending);
	}

	const FString TimerSearchString = TimerSearchFilter.ToString();

	TArray<int32> VisibleRows;
	VisibleRows.Reserve(TimerEntries.Num());
	for (int32 EntryIdx = 0; EntryIdx < TimerEntries.Num(); ++EntryIdx)
	{
		const FTBDebugTimerEntry& TimerEntry = TimerEntries[EntryIdx];
		if (TimerSearchString.IsEmpty() || TimerEntry.FunctionName.Contains(TimerSearchString) || TimerEntry.ObjectName.Contains(TimerSearchString))
		{
			VisibleRows.Add(EntryIdx);
		}
	}

	FTimerManager& TimerManager = InWorld->GetTimerManager();

	ImGuiListClipper Clipper;
	Clipper.Begin(VisibleRows.Num());
	while (Clipper.Step())
	{
		for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
		{
			FTBDebugTimerEntry& TimerEntry = TimerEntries[VisibleRows[RowIdx]];
			IMGUI_ID_SCOPE(static_cast<int32>(GetTypeHash(TimerEntry.Handle)));

			ImGui::TableNextRowFirstColumn();
			ImGui::TableRowHighlightOnHovered();

			if (ImGui::Button(TimerEntry.bPaused ? ICON_FA_PLAY "###PauseTimer" : ICON_FA_PAUSE "###PauseTimer"))
			{
				if (TimerEntry.bPaused)
				{
					TimerManager.UnPauseTimer(TimerEntry.Handle);
				}
				else
				{
					TimerManager.PauseTimer(TimerEntry.Handle);
				}
			}
			ImGui::HoveredTooltip("%s", TimerEntry.bPaused ? "Resume" : "Pause");
			ImGui::SameLine();
			ImGui::TextAligned("%s", TCHAR_TO_UTF8(*TimerEntry.FunctionName));

			if (ImGui::TableNextColumn())
			{
				FTBDebugWidgetLibrary::DrawObjectButton(TimerEntry.ObjectWeak.Get());
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::AlignTextToFramePadding();
				ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ToImVec4(GetTimerStateColor(TimerEntry.State)));
				FTBDebugWidgetLibrary::DrawEnumText(TimerEntry.State);
				ImGui::PopStyleColor();
			}

			if (ImGui::TableNextColumn())
			{
				const float Progress = TimerEntry.Rate > 0.0f ? FMath::Clamp(1.0f - TimerEntry.TimeLeft / TimerEntry.Rate, 0.0f, 1.0f) : 0.0f;
				ImGui::ProgressBar(Progress, ImVec2(-FLT_MIN, 0.0f), ImGui::FormatTemp("%.2f s", TimerEntry.TimeLeft));
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextAligned("%.3f s", TimerEntry.Rate);
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextAligned("%s", TimerEntry.bLooping ? "Yes" : "No");
			}

			if (ImGui::TableRowBeginPopupContextItem("##TimerMenu"))
			{
				if (ImGui::Selectable("Clear"))
				{
					TimerManager.ClearTimer(TimerEntry.Handle);
				}
				ImGui::HoveredTooltip("Stop the timer for good, without it firing.");

				ImGui::EndPopup();
			}
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_World::DrawObjectsTab()
{
	if (ObjectEntries.IsEmpty())
	{
		BuildObjectList();
	}

	if (ImGui::BeginMenuBar())
	{
		if (ImGui::MenuItem(ICON_FA_ARROWS_ROTATE "###RefreshObjects"))
		{
			BuildObjectList();
		}

		ImGui::HoveredTooltip("Refresh");

		if (ImGui::MenuItem(ICON_FA_TRASH_CAN "###CollectGarbage", nullptr, false, !bCollectRequested))
		{
			// This runs at the end of the world's tick, as we can't destroy objects while windows are drawing them.
			GEngine->ForceGarbageCollection(true);
			bCollectRequested = true;
		}

		ImGui::HoveredTooltip("Collect Garbage");

		ImGui::SameLine();
		ImGui::Dummy(ImVec2(1.0f, 0.0f));
		ImGui::SameLine();

		ImGui::SetNextItemSpan();
		ObjectSearchFilter.Draw();

		ImGui::EndMenuBar();
	}

	ImGui::Text("%d objects in %d classes", ObjectTotalCount, ObjectEntries.Num());

	// Check this before drawing the table, as the selection can change while it's being drawn.
	const bool bDrawSelectedClass = SelectedClassWeak.IsValid();
	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	const float SelectedClassHeight = bDrawSelectedClass ? AvailableHeight * SelectedClassHeightRatio : 0.0f;
	DrawObjectClassTable(AvailableHeight - SelectedClassHeight);
	if (bDrawSelectedClass)
	{
		ImGui::VerticalSplitter("##SelectedClassSplitter", AvailableHeight, SelectedClassHeightRatio);

		if (ImGui::BeginChild("##SelectedClassObjects"))
		{
			DrawSelectedClassObjects();
		}

		ImGui::EndChild();
	}
}

void UTBDebugWindow_World::DrawObjectClassTable(float InHeight)
{
	if (!ImGui::BeginTable("##ObjectsTable", 4, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Sortable, ImVec2(0.0f, InHeight)))
	{
		return;
	}

	ImGui::TableSetupColumn("Class", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.4f);
	ImGui::TableSetupColumn("Count", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_PreferSortDescending | ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.2f);
	ImGui::TableSetupColumn("Instance Size", ImGuiTableColumnFlags_PreferSortDescending | ImGuiTableColumnFlags_WidthStretch, 0.2f);
	ImGui::TableSetupColumn("Resource Size", ImGuiTableColumnFlags_PreferSortDescending | ImGuiTableColumnFlags_WidthStretch, 0.2f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	if (ImGuiTableSortSpecs* Sorting = ImGui::TableGetSortSpecs())
	{
		if (Sorting->Specs && (Sorting->SpecsDirty || bSortObjectList))
		{
			SortObjectListByColumn(Sorting->Specs->ColumnIndex, Sorting->Specs->SortDirection == ImGuiSortDirection_Ascending);
			Sorting->SpecsDirty = false;
			bSortObjectList = false;
		}
	}

	const FString ObjectSearchString = ObjectSearchFilter.ToString();

	TArray<int32> VisibleRows;
	VisibleRows.Reserve(ObjectEntries.Num());
	for (int32 EntryIdx = 0; EntryIdx < ObjectEntries.Num(); ++EntryIdx)
	{
		if (ObjectSearchString.IsEmpty() || ObjectEntries[EntryIdx].ClassName.Contains(ObjectSearchString))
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
			const FTBDebugObjectCountEntry& ObjectEntry = ObjectEntries[VisibleRows[RowIdx]];

			IMGUI_ID_SCOPE(VisibleRows[RowIdx]);

			ImGui::TableNextRowFirstColumn();

			const bool bSelected = SelectedClassWeak.IsValid() && SelectedClassWeak == ObjectEntry.ClassWeak;
			if (ImGui::Selectable("##ClassSelectable", bSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap))
			{
				SelectedClassWeak = bSelected ? nullptr : ObjectEntry.ClassWeak;
				BuildSelectedClassObjects();
			}

			ImGui::SameLine();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*ObjectEntry.ClassName));

			ImGui::TableNextColumn();
			ImGui::Text("%d", ObjectEntry.Count);

			if (ImGui::TableNextColumn())
			{
				FTBDebugWidgetLibrary::DrawMemoryText(ObjectEntry.InstanceSize);
			}

			if (ImGui::TableNextColumn())
			{
				FTBDebugWidgetLibrary::DrawMemoryText(ObjectEntry.ResourceSize);
			}
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_World::DrawSelectedClassObjects()
{
	ImGui::SetNextItemSpan();
	SelectedClassSearchFilter.Draw();

	if (!ImGui::BeginTable("##SelectedClassObjectsTable", 3, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Sortable))
	{
		return;
	}

	ImGui::TableSetupColumn("Object", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.35f);
	ImGui::TableSetupColumn("Path", ImGuiTableColumnFlags_WidthStretch, 0.5f);
	ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_PreferSortDescending | ImGuiTableColumnFlags_WidthStretch, 0.15f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	if (ImGuiTableSortSpecs* Sorting = ImGui::TableGetSortSpecs())
	{
		if (Sorting->Specs && (Sorting->SpecsDirty || bSortSelectedClassObjects))
		{
			SortSelectedClassObjectsByColumn(Sorting->Specs->ColumnIndex, Sorting->Specs->SortDirection == ImGuiSortDirection_Ascending);
			Sorting->SpecsDirty = false;
			bSortSelectedClassObjects = false;
		}
	}

	const FString SelectedClassSearchString = SelectedClassSearchFilter.ToString();

	TArray<int32> VisibleRows;
	VisibleRows.Reserve(SelectedClassObjects.Num());
	for (int32 EntryIdx = 0; EntryIdx < SelectedClassObjects.Num(); ++EntryIdx)
	{
		const FTBDebugObjectEntry& ObjectEntry = SelectedClassObjects[EntryIdx];
		if (!ObjectEntry.ObjectWeak.IsValid())
		{
			continue;
		}

		// The path ends with the object's name, so this searches both.
		if (SelectedClassSearchString.IsEmpty() || ObjectEntry.PathName.Contains(SelectedClassSearchString))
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
			const FTBDebugObjectEntry& ObjectEntry = SelectedClassObjects[VisibleRows[RowIdx]];
			UObject* const Object = ObjectEntry.ObjectWeak.Get();

			IMGUI_ID_SCOPE(VisibleRows[RowIdx]);

			ImGui::TableNextRowFirstColumn();
			ImGui::TableRowHighlightOnHovered();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*ObjectEntry.ItemName));

			if (ImGui::TableNextColumn())
			{
				ImGui::TextDisabled("%s", TCHAR_TO_UTF8(*ObjectEntry.PathName));
			}

			if (ImGui::TableNextColumn())
			{
				FTBDebugWidgetLibrary::DrawMemoryText(ObjectEntry.Size);
			}

			if (IsValid(Object) && ImGui::TableRowBeginPopupContextItem("##SelectedClassObjectMenu"))
			{
				if (ImGui::Selectable("Open Object"))
				{
					FTBDebugLibrary::OpenObjectWindow(Object);
				}

				if (Object->IsAsset() && ImGui::Selectable("Open Asset"))
				{
					FTBDebugLibrary::OpenAssetWindow(FAssetData(Object));
				}

				if (ImGui::Selectable("Copy Path"))
				{
					ImGui::SetClipboardText(TCHAR_TO_UTF8(*ObjectEntry.PathName));
				}

				ImGui::EndPopup();
			}
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_World::BuildOutlinerList()
{
	WorldEntries.Empty();
	SearchString = SearchFilter.ToString();
	bSortOutlinerList = true;
	
	const bool bSearchActive = !SearchString.IsEmpty();
	const TArray<UObject*> ActorObjects = FTBDebugLibrary::GetObjects(ObjectFilter, true);
	
	for (UObject* const Object : ActorObjects)
	{
		AActor* const Actor = Cast<AActor>(Object);
		if (!IsValid(Actor))
		{
			continue;
		}
		
		if (WorldEntries.Contains(Actor))
		{
			continue;
		}

		FString ItemName;
		if (ObjectFilter.FilterType == ETBObjectFilterType::Local)
		{
			ItemName = Actor->GetName();
		}
		else
		{
			ItemName = FTBDebugLibrary::GetObjectNameWithContext(Actor, ETBNameContextLevel::Partial);
		}
		
		if (bSearchActive && !ItemName.Contains(SearchString))
		{
			continue;
		}

		WorldEntries.Add(FTBDebugWorldEntry(ItemName, Actor));
	}
}

void UTBDebugWindow_World::SortOutlinerListByColumn(const int32 InColumn, bool bAscending)
{
	WorldEntries.Sort([InColumn, bAscending] (const FTBDebugWorldEntry& First, const FTBDebugWorldEntry& Second)
	{
		switch (InColumn)
		{
			case 0:	// Sort by actor name
			{
				const FString FirstName = First.ItemName;
				const FString SecondName = Second.ItemName;
				if (bAscending)
				{
					return FirstName < SecondName;
				}
	
				return FirstName > SecondName;
			}
			case 1: // Sort by actor type
			{
				const FString FirstType = First.ActorWeak.IsValid() ? First.ActorWeak->GetClass()->GetName() : "Null Type";
				const FString SecondType = Second.ActorWeak.IsValid() ? Second.ActorWeak->GetClass()->GetName() : "Null Type";
				if (bAscending)
				{
					return FirstType < SecondType;
				}
	
				return FirstType > SecondType;
			}
			case 2: // Sort by owning level name
			{
				const FString FirstLevelName = FTBDebugLibrary::GetOwningLevelName(First.ActorWeak.Get());
				const FString SecondLevelName = FTBDebugLibrary::GetOwningLevelName(Second.ActorWeak.Get());
				if (bAscending)
				{
					return FirstLevelName < SecondLevelName;
				}
	
				return FirstLevelName > SecondLevelName;
			}
			default: break;
		}
	
		return false;
	});
}

void UTBDebugWindow_World::BuildTickList(UWorld* InWorld)
{
	TickEntries.Empty();
	TickWorldWeak = InWorld;
	bSortTickList = true;

	for (TActorIterator<AActor> ActorIt(InWorld); ActorIt; ++ActorIt)
	{
		AActor* const Actor = *ActorIt;
		const FString ActorName = Actor->GetName();

		if (Actor->PrimaryActorTick.bCanEverTick)
		{
			TickEntries.Add({ .ItemName = ActorName, .ClassName = Actor->GetClass()->GetName(), .ObjectWeak = Actor });
		}

		for (UActorComponent* const Component : Actor->GetComponents())
		{
			if (!IsValid(Component) || !Component->PrimaryComponentTick.bCanEverTick)
			{
				continue;
			}

			const FString ComponentName = FString::Printf(TEXT("%s.%s"), *ActorName, *Component->GetName());
			TickEntries.Add({ .ItemName = ComponentName, .ClassName = Component->GetClass()->GetName(), .ObjectWeak = Component });
		}
	}
}

void UTBDebugWindow_World::SortTickListByColumn(const int32 InColumn, bool bAscending)
{
	const UWorld* const TickWorld = TickWorldWeak.Get();

	TickEntries.Sort([InColumn, bAscending, TickWorld] (const FTBDebugTickEntry& First, const FTBDebugTickEntry& Second)
	{
		const FTickFunction* const FirstTick = GetPrimaryTickFunction(First.ObjectWeak.Get());
		const FTickFunction* const SecondTick = GetPrimaryTickFunction(Second.ObjectWeak.Get());
		if (FirstTick == nullptr || SecondTick == nullptr)
		{
			return FirstTick != nullptr;
		}

		int32 Order = 0;
		switch (InColumn)
		{
			case 1: // Sort by class name
			{
				Order = First.ClassName.Compare(Second.ClassName);
				break;
			}
			case 2: // Sort by tick state
			{
				Order = static_cast<int32>(GetTickState(*FirstTick, TickWorld)) - static_cast<int32>(GetTickState(*SecondTick, TickWorld));
				break;
			}
			case 3: // Sort by tick group
			{
				Order = static_cast<int32>(FirstTick->TickGroup.GetValue()) - static_cast<int32>(SecondTick->TickGroup.GetValue());
				break;
			}
			case 4: // Sort by tick interval
			{
				Order = static_cast<int32>(FMath::Sign(FirstTick->TickInterval - SecondTick->TickInterval));
				break;
			}
			default: // Sort by name
			{
				Order = First.ItemName.Compare(Second.ItemName);
				break;
			}
		}

		return bAscending ? Order < 0 : Order > 0;
	});
}

void UTBDebugWindow_World::BuildBodyList(const UWorld* InWorld)
{
	BodyEntries.Empty();
	BodyWorldWeak = InWorld;
	BodyStateCounts.Init(0, StaticEnum<ETBDebugBodyState>()->NumEnums() - 1);
	NumConstraints = 0;
	LastBodyUpdateTime = FPlatformTime::Seconds() - GStartTime;
	bSortBodyList = true;

	auto AddBody = [this] (UPrimitiveComponent* const InComponent, const FBodyInstance* const InBody, int32 InBodyIdx)
	{
		if (!InBody || !InBody->IsValidBodyInstance())
		{
			return;
		}

		// Getting the rest is slow for every static body in a large level, so only do it for the ones we list.
		const ETBDebugBodyState State = GetBodyState(*InBody);
		++BodyStateCounts[static_cast<int32>(State)];
		if (!BodyStateFilter.Contains(State))
		{
			return;
		}

		FString ItemName = FString::Printf(TEXT("%s.%s"), *GetNameSafe(InComponent->GetOwner()), *InComponent->GetName());
		if (InBodyIdx != INDEX_NONE)
		{
			const UBodySetup* const BodySetup = InBody->GetBodySetup();
			const bool bHasBone = IsValid(BodySetup) && !BodySetup->BoneName.IsNone();
			ItemName += bHasBone ? FString::Printf(TEXT(".%s"), *BodySetup->BoneName.ToString()) : FString::Printf(TEXT("[%i]"), InBodyIdx);
		}

		BodyEntries.Add({
			.ItemName = ItemName,
			.ComponentWeak = InComponent,
			.BodyIdx = InBodyIdx,
			.State = State,
			.Mass = InBody->GetBodyMass(),
			.Speed = InBody->GetUnrealWorldVelocity().Size() });
	};

	for (TObjectIterator<UPrimitiveComponent> ComponentIt; ComponentIt; ++ComponentIt)
	{
		UPrimitiveComponent* const Component = *ComponentIt;
		if (Component->GetWorld() != InWorld || !Component->IsPhysicsStateCreated())
		{
			continue;
		}

		const USkeletalMeshComponent* const SkeletalMesh = Cast<USkeletalMeshComponent>(Component);
		const UInstancedStaticMeshComponent* const InstancedMesh = Cast<UInstancedStaticMeshComponent>(Component);
		if (IsValid(SkeletalMesh))
		{
			NumConstraints += SkeletalMesh->Constraints.Num();
			for (int32 BodyIdx = 0; BodyIdx < SkeletalMesh->Bodies.Num(); ++BodyIdx)
			{
				AddBody(Component, SkeletalMesh->Bodies[BodyIdx], BodyIdx);
			}
		}
		else if (IsValid(InstancedMesh))
		{
			const TArray<FBodyInstance*>& InstanceBodies = InstancedMesh->GetInstanceBodies();
			for (int32 BodyIdx = 0; BodyIdx < InstanceBodies.Num(); ++BodyIdx)
			{
				AddBody(Component, InstanceBodies[BodyIdx], BodyIdx);
			}
		}
		else
		{
			AddBody(Component, &Component->BodyInstance, INDEX_NONE);
		}
	}

	for (TObjectIterator<UPhysicsConstraintComponent> ConstraintIt; ConstraintIt; ++ConstraintIt)
	{
		NumConstraints += ConstraintIt->GetWorld() == InWorld ? 1 : 0;
	}
}

void UTBDebugWindow_World::SortBodyListByColumn(const int32 InColumn, bool bAscending)
{
	BodyEntries.StableSort([InColumn, bAscending] (const FTBDebugBodyEntry& First, const FTBDebugBodyEntry& Second)
	{
		double Order = 0.0;
		switch (InColumn)
		{
			case 1: // Sort by state
			{
				Order = static_cast<int32>(First.State) - static_cast<int32>(Second.State);
				break;
			}
			case 2: // Sort by mass
			{
				Order = First.Mass - Second.Mass;
				break;
			}
			case 3: // Sort by speed
			{
				Order = First.Speed - Second.Speed;
				break;
			}
			default: // Sort by name
			{
				Order = First.ItemName.Compare(Second.ItemName);
				break;
			}
		}

		return bAscending ? Order < 0.0 : Order > 0.0;
	});
}

void UTBDebugWindow_World::BuildTimerList(const UWorld* InWorld)
{
	TimerEntries.Empty();

	FTimerManager& TimerManager = InWorld->GetTimerManager();
	for (FTimerData& Timer : TimerManager.*GTBDebugTimers)
	{
		// Skip cleared timers, as they stay in the list until they would have fired.
		if (!TimerManager.TimerExists(Timer.Handle))
		{
			continue;
		}

		FTBDebugTimerEntry& TimerEntry = TimerEntries.AddDefaulted_GetRef();
		TimerEntry.Handle = Timer.Handle;
		TimerEntry.TimeLeft = FMath::Max(TimerManager.GetTimerRemaining(Timer.Handle), 0.0f);
		TimerEntry.Rate = Timer.Rate;
		TimerEntry.bLooping = Timer.bLoop;
		TimerEntry.bPaused = TimerManager.IsTimerPaused(Timer.Handle);

		if (TimerEntry.bPaused || InWorld->IsPaused())
		{
			TimerEntry.State = ETBDebugTimerState::Paused;
		}
		else if (TimerManager.IsTimerPending(Timer.Handle))
		{
			TimerEntry.State = ETBDebugTimerState::Pending;
		}

		UObject* Object = nullptr;
		GetTimerFunction(Timer.TimerDelegate, TimerEntry.FunctionName, Object);
		TimerEntry.ObjectWeak = Object;
		TimerEntry.ObjectName = GetNameSafe(Object);
	}
}

void UTBDebugWindow_World::SortTimerListByColumn(const int32 InColumn, bool bAscending)
{
	TimerEntries.StableSort([InColumn, bAscending] (const FTBDebugTimerEntry& First, const FTBDebugTimerEntry& Second)
	{
		double Order = 0.0;
		switch (InColumn)
		{
			case 1: // Sort by object name
			{
				Order = First.ObjectName.Compare(Second.ObjectName);
				break;
			}
			case 2: // Sort by state
			{
				Order = static_cast<int32>(First.State) - static_cast<int32>(Second.State);
				break;
			}
			case 3: // Sort by time left
			{
				Order = First.TimeLeft - Second.TimeLeft;
				break;
			}
			case 4: // Sort by rate
			{
				Order = First.Rate - Second.Rate;
				break;
			}
			case 5: // Sort by looping
			{
				Order = static_cast<int32>(First.bLooping) - static_cast<int32>(Second.bLooping);
				break;
			}
			default: // Sort by function name
			{
				Order = First.FunctionName.Compare(Second.FunctionName);
				break;
			}
		}

		return bAscending ? Order < 0.0 : Order > 0.0;
	});
}

void UTBDebugWindow_World::BuildObjectList()
{
	ObjectEntries.Empty();
	ObjectTotalCount = 0;
	bSortObjectList = true;

	// Class default objects are skipped by the iterator.
	TMap<UClass*, int32> ClassEntryIndices;
	for (TObjectIterator<UObject> ObjectIt; ObjectIt; ++ObjectIt)
	{
		UClass* const ObjectClass = ObjectIt->GetClass();

		int32& EntryIdx = ClassEntryIndices.FindOrAdd(ObjectClass, INDEX_NONE);
		if (EntryIdx == INDEX_NONE)
		{
			EntryIdx = ObjectEntries.Add({ .ClassName = ObjectClass->GetName(), .ClassWeak = ObjectClass });
		}

		FTBDebugObjectCountEntry& ObjectEntry = ObjectEntries[EntryIdx];
		++ObjectEntry.Count;
		ObjectEntry.InstanceSize += ObjectClass->GetStructureSize();

		// Use exclusive, so that data shared between objects is only counted for its owner.
		ObjectEntry.ResourceSize += ObjectIt->GetResourceSizeBytes(EResourceSizeMode::Exclusive);
		++ObjectTotalCount;
	}

	BuildSelectedClassObjects();
}

void UTBDebugWindow_World::BuildSelectedClassObjects()
{
	SelectedClassObjects.Empty();
	bSortSelectedClassObjects = true;

	const UClass* const SelectedClass = SelectedClassWeak.Get();
	if (!IsValid(SelectedClass))
	{
		return;
	}

	// Only get this class, as any classes that derive from it have their own row.
	TArray<UObject*> Objects;
	GetObjectsOfClass(SelectedClass, Objects, false);

	SelectedClassObjects.Reserve(Objects.Num());
	for (UObject* const Object : Objects)
	{
		const int64 ObjectSize = SelectedClass->GetStructureSize() + Object->GetResourceSizeBytes(EResourceSizeMode::Exclusive);
		SelectedClassObjects.Add({ .ItemName = Object->GetName(), .PathName = Object->GetPathName(), .ObjectWeak = Object, .Size = ObjectSize });
	}
}

void UTBDebugWindow_World::SortObjectListByColumn(const int32 InColumn, bool bAscending)
{
	ObjectEntries.Sort([InColumn, bAscending] (const FTBDebugObjectCountEntry& First, const FTBDebugObjectCountEntry& Second)
	{
		int64 Order = 0;
		switch (InColumn)
		{
			case 1: // Sort by count
			{
				Order = First.Count - Second.Count;
				break;
			}
			case 2: // Sort by instance size
			{
				Order = First.InstanceSize - Second.InstanceSize;
				break;
			}
			case 3: // Sort by resource size
			{
				Order = First.ResourceSize - Second.ResourceSize;
				break;
			}
			default: // Sort by class name
			{
				Order = First.ClassName.Compare(Second.ClassName);
				break;
			}
		}

		if (Order == 0)
		{
			return First.ClassName < Second.ClassName;
		}

		return bAscending ? Order < 0 : Order > 0;
	});
}

void UTBDebugWindow_World::SortSelectedClassObjectsByColumn(const int32 InColumn, bool bAscending)
{
	SelectedClassObjects.Sort([InColumn, bAscending] (const FTBDebugObjectEntry& First, const FTBDebugObjectEntry& Second)
	{
		int64 Order = 0;
		switch (InColumn)
		{
			case 1: // Sort by path
			{
				Order = First.PathName.Compare(Second.PathName);
				break;
			}
			case 2: // Sort by size
			{
				Order = First.Size - Second.Size;
				break;
			}
			default: // Sort by object name
			{
				Order = First.ItemName.Compare(Second.ItemName);
				break;
			}
		}

		if (Order == 0)
		{
			return First.PathName < Second.PathName;
		}

		return bAscending ? Order < 0 : Order > 0;
	});
}

void UTBDebugWindow_World::HandlePostGarbageCollect()
{
	if (bCollectRequested)
	{
		bCollectRequested = false;
		BuildObjectList();
	}
}
