// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Widgets/TBDebugWidget_SearchBar.h"
#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Watch.generated.h"

class UTBDebugWatchManager;

struct FTBDebugWatchHistory;

/// @brief Lists the watched properties and their current values.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Watch : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Watch();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:

	/// @brief Draw the options, and the menus to add, load and save watches.
	void DrawMenuBar(UTBDebugWatchManager* InWatchManager);

	/// @brief Draw the table of watched properties.
	void DrawWatchTable(UTBDebugWatchManager* InWatchManager);

	/// @brief Draw every actor as a menu of its properties, to pick one to watch.
	void DrawAddMenu(UTBDebugWatchManager* InWatchManager);

	/// @brief Draw a menu for each property of an object or struct, where objects and structs hold a menu of their own.
	/// @param InOwner Object that is watched when a property is picked.
	/// @param InStruct Type of the memory in InContainer.
	/// @param InPathPrefix Path from the owner to InContainer with a dot at the end, empty when it is the owner.
	/// @param InDepth Number of menus above this one.
	void DrawPropertyMenus_Recursive(UTBDebugWatchManager* InWatchManager, UObject* InOwner, const UStruct* InStruct, const void* InContainer, const FString& InPathPrefix, int32 InDepth);

	/// @brief Begin a menu that scrolls once it is too tall, where everything up to its search bar stays in place.
	static bool BeginScrollingMenu(const char* InLabel);

	/// @brief Draw the search bar of a scrolling menu.
	/// @note EndMenuSearch must be called once the items under it are drawn.
	/// @returns The text to filter the items by.
	FString BeginMenuSearch(int32 InDepth);

	/// @brief End the items that were drawn under a menu's search bar.
	static void EndMenuSearch();

	/// @brief Open a window with the values that were recorded for a watch.
	static void OpenHistoryWindow(const TSharedPtr<FTBDebugWatchHistory>& InHistory);

private:

	/// Most menus that can be opened from each other in the add menu.
	static constexpr int32 MaxMenuDepth = 12;

	/// Search bar of each open menu.
	FTBDebugWidget_SearchBar MenuSearchFilters[MaxMenuDepth];

	/// @brief An actor in the add menu.
	struct FActorEntry
	{
		FString Name = "";
		TWeakObjectPtr<AActor> ActorWeak = nullptr;
	};

	/// Actors in the world when the add menu was opened.
	TArray<FActorEntry> ActorEntries;

	/// Name typed into the save menu for the group the watches are saved as.
	char NewGroupName[256] = "";

	/// If true, the values are drawn as text instead of widgets that can be edited.
	bool bReadOnly = false;
};
