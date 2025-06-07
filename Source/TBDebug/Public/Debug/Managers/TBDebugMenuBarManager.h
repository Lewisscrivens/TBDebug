// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include <StructUtils/InstancedStruct.h>

#include "Debug/Types/TBDebugMenuTypes.h"
#include "Debug/Types/TBDebugTraceTypes.h"
#include "Debug/Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugMenuBarManager.generated.h"

class UTBDebugWindow_Base;

UCLASS(Config = "TBDebug")
class TBDEBUG_API UTBDebugMenuBarManager : public UObject
{
	GENERATED_BODY()

public:

	/// @brief Register initial debug windows derived from UTBDebugWindow.
	void Initialize();

	/// @brief Ran after all other management classes have been initialized.
	void PostInitialize();

	/// @brief Called from the debug subsystem to draw the menu bar while active and not hidden.
	void Draw();
	
	/// @brief Draw a search box along the right side of the menu bar.
	void DrawSearchBox();

	/// @brief Called from the debug subsystem to draw the menu bar while active.
	void Tick();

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

protected:
	
	/// @brief Registered categories.
	UPROPERTY(Transient)
	TMap<FString, FTBDebugMenuCategory> MenuCategories;

	/// @brief Cached registered menu items for search bar.
	/// @note This avoids expensive collection of items from categories and subcategories.
	UPROPERTY(Transient)
	TArray<FInstancedStruct> SearchBarItems;
	
	/// Options for the unreal trace recording when activated.
	UPROPERTY(Config)
	FTBDebugTraceSettings TraceSettings;

	/// Toolbar search box.
	FTBDebugWidget_SearchBar MenuBarSearchBar;
};

template <typename T UE_REQUIRES_DEFINITION(TIsDerivedFrom<T, FTBDebugMenuItem_Base>::Value)>
void UTBDebugMenuBarManager::RegisterMenuItem(const T& InMenuItem)
{
	RegisterMenuItem(FInstancedStruct::Make(InMenuItem));
}