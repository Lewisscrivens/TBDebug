// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <StructUtils/InstancedStruct.h>

#include "Types/TBDebugTypes.h"

#include "TBDebugMenuTypes.generated.h"

class UTBDebugWindow_Base;

DECLARE_DELEGATE(FTBDebugMenuEvent);
DECLARE_DELEGATE_RetVal(bool, FTBDebugMenuIsActiveEvent);

USTRUCT()
struct TBDEBUG_API FTBDebugMenuItem_Base
{
	GENERATED_BODY()

	typedef int ImGuiSelectableFlags;
	
	FTBDebugMenuItem_Base() = default;
	FTBDebugMenuItem_Base(const FString& InItemName, const FString& InCategoryName, const int32 InPriority = 100, 
		bool bIsSearchable = true)
		: Name(InItemName)
		, CategoryName(InCategoryName)
		, Priority(InPriority)
		, bSearchable(bIsSearchable)
	{}
	
	virtual ~FTBDebugMenuItem_Base() = default;
	
	/// @brief Draw this item in the menu.
	/// @returns True if the item was selected. False if not.
	virtual bool DrawItem();

	/// @brief Execute this item's functionality.
	virtual void ExecItem() {}
	
	/// @brief Is the current item active? Inactive items are not drawn, and a menu without active items is hidden.
	virtual bool IsItemActive() const;

	/// @brief Binding option for determining if this item is active.
	FTBDebugMenuIsActiveEvent& OnIsActive();

	/// @brief Draw the item's tooltip.
	/// @returns True if the tooltip is being shown. False if not.
	void DrawTooltip();
	
	/// @brief Set the tooltip shown when hovering over this menu item.
	/// @param InTooltip Tooltip string set for this menu item.
	void SetTooltip(const FString& InTooltip);
	
	FString Name = "";
	FString CategoryName = "";

	/// Tooltip shown when hovering over this menu item.
	TOptional<FString> MenuItemTooltip = TOptional<FString>();
	
	/// Priority is the ordering of the item where higher priority means higher to the top of the list.
	/// For example, the item with priority 0 would be below the item with priority 1 in the menu list.
	/// When items are added, they are first sorted alphabetically, then by their priorities.
	int32 Priority = 100;

	/// Can this type be searched in the main debug search bar?
	bool bSearchable = true;
	
protected:
	
	/// Optional check for whether the item is active, the item is always active when unbound.
	FTBDebugMenuIsActiveEvent IsActiveEvent;
};

/// @brief This item will draw a button that, when pressed, calls a given command.
USTRUCT()
struct TBDEBUG_API FTBDebugMenuItem_Command : public FTBDebugMenuItem_Base
{
	GENERATED_BODY()

	FTBDebugMenuItem_Command() = default;
	FTBDebugMenuItem_Command(const FString& InItemName, const FString& InCategoryName, const FString& InCommand,
		const int32 InPriority = 100, bool bIsSearchable = true)
		: FTBDebugMenuItem_Base(InItemName, InCategoryName, InPriority, bIsSearchable)
		, Command(InCommand)
	{}
	
	/// Begin FTBDebugMenuItem_Base Override
	virtual void ExecItem() override;
	/// End FTBDebugMenuItem_Base Override
	
	FString Command;
};

/// @brief This item will draw a button that, when pressed, opens an instance of the DebugWindowClass.
USTRUCT()
struct TBDEBUG_API FTBDebugMenuItem_Window : public FTBDebugMenuItem_Base
{
	GENERATED_BODY()

	FTBDebugMenuItem_Window() = default;
	FTBDebugMenuItem_Window(const FString& InItemName, const FString& InCategoryName, const TSubclassOf<UTBDebugWindow_Base>& InDebugWindowClass,
		const int32 InPriority = 100, bool bIsSearchable = true)
		: FTBDebugMenuItem_Base(InItemName, InCategoryName, InPriority, bIsSearchable)
		, DebugWindowClass(InDebugWindowClass)
	{}

	/// Begin FTBDebugMenuItem_Base Override
	virtual void ExecItem() override;
	virtual bool IsItemActive() const override;
	/// End FTBDebugMenuItem_Base Override

	/// Window class to open a UTBDebugWindow_Base instance for when this item is pressed.
	UPROPERTY(Transient)
	TSubclassOf<UTBDebugWindow_Base> DebugWindowClass = nullptr;
};

/// @brief This item will draw a button that, when pressed, opens an instance of the TBDebugWindow_Custom class with a given draw function.
USTRUCT()
struct TBDEBUG_API FTBDebugMenuItem_CustomWindow : public FTBDebugMenuItem_Window
{
	GENERATED_BODY()

	FTBDebugMenuItem_CustomWindow() = default;
	FTBDebugMenuItem_CustomWindow(const FTBDebugWindowSettings& InWindowSettings, bool bIsSearchable = true);
	
	/// Begin FTBDebugMenuItem_Base Override
	virtual void ExecItem() override;
	/// End FTBDebugMenuItem_Base Override

	FTBDebugWindowSettings WindowSettings;

	/// @brief Called to draw the contents of this custom window.
	FTBDebugWindowEvent& OnDraw();
	
protected:
	
	/// Called to draw the window from TBDebugWindow_Custom.
	FTBDebugWindowEvent DrawEvent;
};

/// @brief Draw a button with a callback event if pressed.
USTRUCT()
struct TBDEBUG_API FTBDebugMenuItem_Button : public FTBDebugMenuItem_Base
{
	GENERATED_BODY()
	
	FTBDebugMenuItem_Button() = default;
	FTBDebugMenuItem_Button(const FString& InItemName, const FString& InCategoryName, const int32 InPriority = 100, bool bIsSearchable = false)
		: FTBDebugMenuItem_Base(InItemName, InCategoryName, InPriority, bIsSearchable)
	{}
	
	/// Begin FTBDebugMenuItem_Base Override
	virtual void ExecItem() override;
	/// End FTBDebugMenuItem_Base Override
	
	/// @brief Called when the button is pressed.
	FTBDebugMenuEvent& OnButtonPressed();
	
protected:
	
	/// Called on button pressed.
	FTBDebugMenuEvent CallbackEvent;
};

/// @brief Draw an option button that will flip the value of a boolean.
USTRUCT()
struct TBDEBUG_API FTBDebugMenuItem_Config : public FTBDebugMenuItem_Base
{
	GENERATED_BODY()
	
	FTBDebugMenuItem_Config() = default;
	FTBDebugMenuItem_Config(const FString& InItemName, const FString& InCategoryName, bool* InConfigValue, const int32 InPriority = 100, bool bIsSearchable = false)
		: FTBDebugMenuItem_Base(InItemName, InCategoryName, InPriority, bIsSearchable)
		, ConfigValue(InConfigValue)
	{}
	
	/// Begin FTBDebugMenuItem_Base Override
	virtual bool DrawItem() override;
	/// End FTBDebugMenuItem_Base Override
	
protected:
	
	bool* ConfigValue = nullptr;
};

/// @brief Allows custom widgets to be registered into the menu bar to be drawn in a pop-out menu.
USTRUCT()
struct TBDEBUG_API FTBDebugMenuItem_Custom : public FTBDebugMenuItem_Base
{
	GENERATED_BODY()
	
	FTBDebugMenuItem_Custom() = default;
	FTBDebugMenuItem_Custom(const FString& InItemName, const FString& InCategoryName,  const int32 InPriority = 100, bool bIsSearchable = false)
		: FTBDebugMenuItem_Base(InItemName, InCategoryName, InPriority, bIsSearchable)
	{}
	
	/// Begin FTBDebugMenuItem_Base Override
	virtual bool DrawItem() override;
	/// End FTBDebugMenuItem_Base Override

	/// @brief Called to draw the menu item in the menu bar.
	FTBDebugMenuEvent& OnDraw();
	
protected:

	/// Called to draw the menu item in the menu bar.
	FTBDebugMenuEvent DrawEvent;
};

USTRUCT()
struct TBDEBUG_API FTBDebugMenuCategory
{
	GENERATED_BODY()
	
	FTBDebugMenuCategory() = default;
	FTBDebugMenuCategory(const FString& InCategoryName)
		: Name(InCategoryName)
	{}

	virtual ~FTBDebugMenuCategory() = default;
	
	/// @brief Draw the debug menu items in this category.
	virtual void DrawItems();

	/// @brief Returns true if any item in this category is active, menus without active items are hidden.
	bool HasActiveItems() const;
	
	/// @brief First sort items alphabetically, then by item priority. 
	void Sort();

	/// @brief Find a list of struct items by struct type from the Items map.
	template<typename T>
	TMap<FString, T&> GetItemsByType();
	
	FString Name = "";
	
	TMap<FString, FInstancedStruct> Items;
};

template<typename T>
TMap<FString, T&> FTBDebugMenuCategory::GetItemsByType()
{
	if (Items.IsEmpty())
	{
		return {};
	}

	TMap<FString, T&> FoundItems = {};
	for (TPair<FString, FInstancedStruct>& ItemPair : Items)
	{
		FInstancedStruct& Item = ItemPair.Value;
		if (!Item.IsValid())
		{
			continue;
		}

		if (Item.GetScriptStruct() == T::StaticStruct())
		{
			FoundItems.Add(ItemPair.Key, Item.GetMutable<T>());
		}
	}

	return FoundItems;
}

/// @brief This item will draw a subcategory list if items within a menu list.
USTRUCT()
struct TBDEBUG_API FTBDebugMenuItem_SubCategory : public FTBDebugMenuItem_Base
{
	GENERATED_BODY()

	FTBDebugMenuItem_SubCategory() = default;
	FTBDebugMenuItem_SubCategory(const FString& InItemName, const FString& InCategoryName, const int32 InPriority = 100)
		: FTBDebugMenuItem_Base(InItemName, InCategoryName, InPriority)
	{}
	
	/// Begin FTBDebugMenuItem_Base Override
	virtual bool DrawItem() override final;
	virtual bool IsItemActive() const override;
	/// End FTBDebugMenuItem_Base Override
	
	UPROPERTY(Transient)
	FTBDebugMenuCategory SubMenuCategory;
};
