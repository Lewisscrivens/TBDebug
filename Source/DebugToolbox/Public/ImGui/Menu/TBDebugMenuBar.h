// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include <InstancedStruct.h>

#include "ImGui/Menu/TBMenuDataTypes.h"
#include "ImGui/Utils/TBDebugSearchBar.h"

#include "TBDebugMenuBar.generated.h"

class UTBDebugWindow_Base;

UCLASS()
class DEBUGTOOLBOX_API UTBDebugMenuBar : public UObject
{
	GENERATED_BODY()

public:

	/// @brief Register initial debug windows derived from UTBDebugWindow.
	void Initialize();

	/// @brief Called from the debug subsystem to draw the menu bar while active and not hidden.
	void Draw();

	/// @brief Draw a search box along the right side of the menu bar.
	void DrawSearchBox();

	/// @brief Called from the debug subsystem to draw the menu bar while active.
	void Tick();

	/// @brief Finds or adds a category based on the category string.
	FTBDebugMenuCategory& FindOrAddCategory(const FString& CategoryString);
	
	/// @brief Add menu item to the menu bar.
	/// @note Types of FTBDebugMenuItem_Base
	void RegisterMenuItem(const FInstancedStruct& Item);

	/// @brief Add menu item to the menu bar.
	/// @note Types of FTBDebugMenuItem_Base
	template<typename T>
	void RegisterMenuItem(const T& Item);

protected:

	/// @brief Registered categories.
	UPROPERTY(Transient)
	TMap<FString, FTBDebugMenuCategory> MenuCategories;

	/// @brief Cached registered menu items for search bar.
	/// @note This avoids expensive collection of items from categories and subcategories.
	UPROPERTY(Transient)
	TArray<FInstancedStruct> SearchBarItems;
	
	FTBDebugSearchBar MenuBarSearchBar;
};

/// @Tip Instanced structs need direct type struct memory references to correctly support polymorphism.
template <typename T>
void UTBDebugMenuBar::RegisterMenuItem(const T& Item)
{
	RegisterMenuItem(FInstancedStruct::Make(Item));
}