// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include <StructUtils/InstancedStruct.h>

#include "Types/TBDebugMenuTypes.h"
#include "Types/TBDebugTraceTypes.h"
#include "Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugMenuBarManager.generated.h"

class UTBDebugWindow_Base;

UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugMenuBarManager : public UObject
{
	GENERATED_BODY()

	friend class UTBDebugSubsystem;
	
protected:

	/// @brief Register default menu commands.
	void Initialize();

	/// @brief Build the menu bar structure once the debug system has been fully initialized.
	void PostInitialize();

	/// @brief Called from the debug subsystem to draw the menu bar while active and not hidden.
	void Draw();
	
	/// @brief Draw a search box along the right side of the menu bar.
	void DrawSearchBox();
	
	/// @brief Asks for the search box to be focused when the debugger is opened.
	void OnDebugStateChanged(bool bState);
	
public:
	
	/// @brief Finds or adds a category based on the category string.
	/// @param InCategoryName The category name to find or add.
	FTBDebugMenuCategory& FindOrAddCategory(const FString& InCategoryName);
	
	/// @brief Add menu item to the menu bar.
	/// @param InMenuItem Menu item to register, must be a type of FTBDebugMenuItem_Base!
	void RegisterMenuItem(const FInstancedStruct& InMenuItem);

	/// @brief Add menu item to the menu bar.
	/// @param InMenuItem Menu item to register of type FTBDebugMenuItem_Base.
	template<typename T UE_REQUIRES(TIsDerivedFrom<T, FTBDebugMenuItem_Base>::Value)>
	void RegisterMenuItem(const T& InMenuItem);

	/// @brief Remove a previously registered menu item.
	/// @note Modules registering items that capture their own code (e.g. lambdas) should unregister them when shutting down.
	/// @param InCategoryName Category the item was registered with.
	/// @param InItemName Name of the item.
	/// @returns True if an item was removed.
	bool UnregisterMenuItem(const FString& InCategoryName, const FString& InItemName);
	
protected:
	
	/// @brief Register a menu item for the given debug window class if its settings allow it.
	void RegisterWindowMenuItem(TSubclassOf<UTBDebugWindow_Base> InWindowClass);
	
	/// @brief Rebuild the contents of the search bar based off the registered menu items.
	void RebuildSearchBar();
	
	/// @brief Registered categories.
	UPROPERTY(Transient)
	TMap<FString, FTBDebugMenuCategory> MenuCategories;

	/// @brief Cached registered menu items in a single list to avoid the complexity
	/// of traversing category and subcategory tree's to list out all menu items.
	UPROPERTY(Transient)
	TArray<FInstancedStruct> MenuItems;
	
	/// Options for the unreal trace recording when activated.
	UPROPERTY(Config)
	FTBDebugTraceSettings TraceSettings;

	/// Toolbar search box.
	FTBDebugWidget_SearchBar SearchBar;
};

template<typename T UE_REQUIRES_DEFINITION(TIsDerivedFrom<T, FTBDebugMenuItem_Base>::Value)>
void UTBDebugMenuBarManager::RegisterMenuItem(const T& InMenuItem)
{
	RegisterMenuItem(FInstancedStruct::Make(InMenuItem));
}
