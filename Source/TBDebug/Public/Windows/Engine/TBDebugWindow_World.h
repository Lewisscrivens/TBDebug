// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Engine/TimerHandle.h>

#include "Windows/TBDebugWindow_Base.h"

#include "Types/TBDebugTypes.h"
#include "Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugWindow_World.generated.h"

class AActor;
class UPhysicsSettings;
class UPrimitiveComponent;
class UWorldPartition;
class UWorldPartitionRuntimeCell;

class FTBDebugPartitionGrid;

USTRUCT()
struct FTBDebugWorldEntry
{
	GENERATED_BODY()

	FTBDebugWorldEntry() = default;
	FTBDebugWorldEntry(const FString& InName, AActor* InActor)
		: ItemName(InName)
		, ActorWeak(InActor)
	{}

	bool operator==(const TWeakObjectPtr<AActor>& Other) const
	{
		return ActorWeak == Other;
	}
	
	bool operator!=(const TWeakObjectPtr<AActor>& Other) const
	{
		return ActorWeak != Other;
	}
	
	FString ItemName = "";
	TWeakObjectPtr<AActor> ActorWeak = nullptr;
};

inline uint32 GetTypeHash(const FTBDebugWorldEntry& InEntry)
{
	uint32 Hash = GetTypeHash(InEntry.ActorWeak);
	return Hash;
}

/// @brief The state of an actor or component tick shown in the tick tab.
UENUM()
enum class ETBDebugTickState : uint8
{
	Ticking, 		/// Enabled and registered.
	Disabled, 		/// Can tick but is disabled.
	Paused, 		/// Enabled, but the world is paused, and it does not tick when paused.
	NotRegistered 	/// Enabled but not registered, so it never ticks.
};

/// @brief An actor or component tick listed in the tick tab.
struct FTBDebugTickEntry
{
	FString ItemName = "";
	FString ClassName = "";
	TWeakObjectPtr<UObject> ObjectWeak = nullptr;
};

/// @brief How a body shown in the physics tab moves.
UENUM()
enum class ETBDebugBodyState : uint8
{
	Awake, 		/// Simulated by physics.
	Asleep, 	/// Simulated by physics, but at rest until something disturbs it.
	Kinematic, 	/// Moved by code or animation, and pushes simulated bodies.
	Static 		/// Never moves.
};

/// @brief A physics body listed in the physics tab.
struct FTBDebugBodyEntry
{
	FString ItemName = "";
	TWeakObjectPtr<UPrimitiveComponent> ComponentWeak = nullptr;

	/// Index of the body in its component, INDEX_NONE when it is the only one.
	int32 BodyIdx = INDEX_NONE;

	/// The body as it was when the list was built, which is what the list is sorted by.
	ETBDebugBodyState State = ETBDebugBodyState::Static;
	float Mass = 0.0f;
	double Speed = 0.0;
};

/// @brief The time step settings of the project's physics.
struct FTBDebugPhysicsStep
{
	FTBDebugPhysicsStep() = default;
	explicit FTBDebugPhysicsStep(const UPhysicsSettings& InSettings);

	/// @brief Write the time step to the project's settings, which physics reads every frame.
	void Apply(UPhysicsSettings& OutSettings) const;

	bool bSubstepping = false;
	float MaxSubstepDeltaTime = 0.0f;
	int32 MaxSubsteps = 1;

	/// Longest frame that is simulated in full without substepping.
	float MaxPhysicsDeltaTime = 0.0f;
};

/// @brief The state of a timer shown in the timers tab.
UENUM()
enum class ETBDebugTimerState : uint8
{
	Running, 	/// Counting down.
	Paused, 	/// Paused, or the world is.
	Pending 	/// Set since the timers last ticked, so it is not counting down yet.
};

/// @brief A timer listed in the timers tab.
struct FTBDebugTimerEntry
{
	FString FunctionName = "";
	FString ObjectName = "";
	TWeakObjectPtr<UObject> ObjectWeak = nullptr;
	FTimerHandle Handle = FTimerHandle();

	ETBDebugTimerState State = ETBDebugTimerState::Running;

	/// Seconds until the timer fires.
	float TimeLeft = 0.0f;

	/// Seconds between each time the timer fires.
	float Rate = 0.0f;

	bool bLooping = false;

	/// True if the timer itself is paused, no matter if the world is.
	bool bPaused = false;
};

/// @brief A class with the number of its live objects and the memory they use, listed in the objects tab.
struct FTBDebugObjectCountEntry
{
	FString ClassName = "";
	TWeakObjectPtr<UClass> ClassWeak = nullptr;
	int32 Count = 0;

	/// Bytes used by the objects.
	int64 InstanceSize = 0;

	/// Bytes the objects report for the data they hold, like pixels or vertices.
	int64 ResourceSize = 0;
};

/// @brief A live object of the class selected in the objects tab.
struct FTBDebugObjectEntry
{
	FString ItemName = "";
	FString PathName = "";
	TWeakObjectPtr<UObject> ObjectWeak = nullptr;

	/// Bytes used by the object and its data.
	int64 Size = 0;
};

/// @brief Offers a detailed view of the main game world, streamed levels, and world-partition if enabled.
UCLASS()
class TBDEBUG_API UTBDebugWindow_World : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_World();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Sort by columns.
	/// @param InColumn Column to sort.
	/// @param bAscending If true items are sorted in ascending order, false will result in descending order.
	/// @note 0 == Actor name | 1 == Actor Type | 2 == Owning Level Name
	void SortOutlinerListByColumn(const int32 InColumn, bool bAscending);
	
protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void OnWindowRemoved() override;
	virtual void OnWorldInitialized(UWorld* InWorld) override;
	virtual void OnWorldDestroy(UWorld* InWorld) override;
	/// End UTBDebugWindow Override

	/// @brief Draw tools that mirror the engine outliner tab showing a breakdown of streamed levels and actors in the scene.
	void DrawWorldOutlinerTab();

	/// @brief Draw a tab listing the loaded levels, followed by the streamed levels.
	void DrawLevelsTab(UWorld* InWorld);

	/// @brief Draw a tab with controls for viewing and editing streamed levels.
	void DrawLevelStreamingTab(UWorld* InWorld);

	/// @brief Draw tools that mirror the engine world partition editor.
	void DrawWorldPartitionTab(const UWorld* InWorld, UWorldPartition* InWorldPartition);

	/// @brief Draw the searchable table of world partition runtime cells.
	/// @param InWorld The world to draw hovered cell bounds in.
	/// @param InCells The runtime cells to list.
	void DrawWorldPartitionCells(const UWorld* InWorld, const TArray<const UWorldPartitionRuntimeCell*>& InCells);

	/// @brief Draw a tab listing every actor and component tick with its state, group and rate.
	void DrawTicksTab(UWorld* InWorld);

	/// @brief Will clear then populate the tick entries with the world actor and component ticks.
	void BuildTickList(UWorld* InWorld);

	/// @brief Sort the tick entries by a column of the tick table.
	/// @note 0 == Name | 1 == Type | 2 == State | 3 == Group | 4 == Interval
	void SortTickListByColumn(const int32 InColumn, bool bAscending);

	/// @brief Draw a tab with the physics settings of the world and its bodies.
	void DrawPhysicsTab(UWorld* InWorld);

	/// @brief Draw the menu that picks which bodies are listed by their state.
	void DrawBodyStateMenu();

	/// @brief Draw the state of the physics simulation and the settings that can be changed while playing.
	void DrawPhysicsSettings(const UWorld* InWorld);

	/// @brief Draw the table of physics bodies.
	void DrawBodyTable(const UWorld* InWorld);

	/// @brief Will clear then populate the body entries with the bodies that pass the state filter, and count all of them.
	void BuildBodyList(const UWorld* InWorld);

	/// @brief Sort the body entries by a column of the body table.
	/// @note 0 == Body | 1 == State | 2 == Mass | 3 == Speed
	void SortBodyListByColumn(const int32 InColumn, bool bAscending);

	/// @brief Draw a tab listing every timer with the time it has left.
	void DrawTimersTab(UWorld* InWorld);

	/// @brief Will clear then populate the timer entries with the timers of the world.
	void BuildTimerList(const UWorld* InWorld);

	/// @brief Sort the timer entries by a column of the timer table.
	/// @note 0 == Function | 1 == Object | 2 == State | 3 == Time Left | 4 == Rate | 5 == Looping
	void SortTimerListByColumn(const int32 InColumn, bool bAscending);

	/// @brief Draw a tab listing every class with its number of live objects, and the objects of the selected class.
	void DrawObjectsTab();

	/// @brief Draw the table of every class with its number of live objects.
	void DrawObjectClassTable(float InHeight);

	/// @brief Draw the searchable table of the selected class's objects.
	void DrawSelectedClassObjects();

	/// @brief Will clear then populate the object entries with the live objects of every class.
	void BuildObjectList();

	/// @brief Will clear then populate the selected class's objects.
	void BuildSelectedClassObjects();

	/// @brief Sort the object entries by a column of the objects table.
	/// @note Column Key: 0 == Class | 1 == Count | 2 == Instance Size | 3 == Resource Size
	void SortObjectListByColumn(const int32 InColumn, bool bAscending);

	/// @brief Sort the selected class's objects by a column of their table.
	/// @note Column Key: 0 == Object | 1 == Path | 2 == Size
	void SortSelectedClassObjectsByColumn(const int32 InColumn, bool bAscending);

	/// @brief Refresh the object list once a garbage collection asked for by the objects tab has finished.
	void HandlePostGarbageCollect();
	
	/// @brief Will clear and populate the outliner entries with the current worlds actors.
	void BuildOutlinerList();

#pragma region Outliner
	
	UPROPERTY(Transient)
	TArray<FTBDebugWorldEntry> WorldEntries;
	
	FTBDebugWidget_SearchBar SearchFilter;
	FString SearchString;
	bool bDrawHovered = false;
	bool bSortOutlinerList = false;

	FTBDebugObjectFilter ObjectFilter = FTBDebugObjectFilter::DefaultActorFilter;

#pragma endregion 

#pragma region WorldPartition

	FTBDebugWidget_SearchBar CellSearchFilter;
	bool bDrawActivatedCells = false;

	/// Grid tab with the cells chosen in it, created the first time the tab is drawn.
	TSharedPtr<FTBDebugPartitionGrid> PartitionGrid = nullptr;

#pragma endregion

#pragma region Ticks

	TArray<FTBDebugTickEntry> TickEntries;
	TWeakObjectPtr<UWorld> TickWorldWeak = nullptr;

	FTBDebugWidget_SearchBar TickSearchFilter;
	bool bSortTickList = false;

#pragma endregion

#pragma region Physics

	TArray<FTBDebugBodyEntry> BodyEntries;
	TWeakObjectPtr<const UWorld> BodyWorldWeak = nullptr;

	/// Number of bodies in each state, listed or not.
	TArray<int32> BodyStateCounts;
	int32 NumConstraints = 0;

	/// Time the bodies were last listed, in seconds since the engine started.
	double LastBodyUpdateTime = 0.0;

	/// States of the bodies that are listed.
	TSet<ETBDebugBodyState> BodyStateFilter = { ETBDebugBodyState::Awake, ETBDebugBodyState::Asleep };

	FTBDebugWidget_SearchBar BodySearchFilter;
	bool bSortBodyList = false;

	/// Gravity while it is being dragged.
	TOptional<float> DraggedGravity = TOptional<float>();

	/// Share of the height given to the bodies.
	float BodiesHeightRatio = 0.6f;

	/// The project's own time step, set once it is changed here.
	TOptional<FTBDebugPhysicsStep> OriginalPhysicsStep = TOptional<FTBDebugPhysicsStep>();

#pragma endregion

#pragma region Timers

	TArray<FTBDebugTimerEntry> TimerEntries;
	FTBDebugWidget_SearchBar TimerSearchFilter;

#pragma endregion

#pragma region Objects

	TArray<FTBDebugObjectCountEntry> ObjectEntries;
	FTBDebugWidget_SearchBar ObjectSearchFilter;
	int32 ObjectTotalCount = 0;
	bool bSortObjectList = false;
	bool bCollectRequested = false;

	TWeakObjectPtr<UClass> SelectedClassWeak = nullptr;
	TArray<FTBDebugObjectEntry> SelectedClassObjects;
	FTBDebugWidget_SearchBar SelectedClassSearchFilter;
	bool bSortSelectedClassObjects = false;

	/// Share of the height given to the objects of the selected class.
	float SelectedClassHeightRatio = 0.4f;

#pragma endregion
};
