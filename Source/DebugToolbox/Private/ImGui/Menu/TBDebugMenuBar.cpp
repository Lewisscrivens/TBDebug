// Copyright Lewis Scrivens. All Rights Reserved.

#include "ImGui/Menu/TBDebugMenuBar.h"

#include <imgui.h>

#include "ImGui/Windows/TBDebugWindow_Base.h"

void UTBDebugMenuBar::Initialize()
{
	// Initializes context. Some things won't work if context has never been created previously on first use.
	const ImGui::FScopedContext ScopedContext;

	// Register default menu commands.
	FTBDebugMenuItem_Command ExitCommandMenuItem = FTBDebugMenuItem_Command("Exit", "File", "Toolbox.Debug", 0);
	ExitCommandMenuItem.SetTooltip("Closes the debug toolbar");
	RegisterMenuItem(ExitCommandMenuItem);

	// Register debug windows.
	TArray<UClass*> DebugWindowClasses;
	GetDerivedClasses(UTBDebugWindow_Base::StaticClass(), DebugWindowClasses, true);
	if (!DebugWindowClasses.IsEmpty())
	{
		for (UClass* const DebugWindowClass : DebugWindowClasses)
		{
			if (!IsValid(DebugWindowClass) || DebugWindowClass->HasAnyClassFlags(CLASS_Abstract))
			{
				continue;
			}

			UTBDebugWindow_Base* const DefaultWindow = Cast<UTBDebugWindow_Base>(DebugWindowClass->GetDefaultObject());
			if (IsValid(DefaultWindow))
			{
				const FTBDebugWindowSettings& WindowSettings = DefaultWindow->GetWindowSettings();
				FTBDebugMenuItem_Window WindowMenuItem = FTBDebugMenuItem_Window(WindowSettings.MenuTitle, WindowSettings.MenuCategory,
					DebugWindowClass, WindowSettings.MenuPriority);

				if (WindowSettings.MenuTooltip.IsSet())
				{
					WindowMenuItem.SetTooltip(WindowSettings.MenuTooltip.GetValue());
				}
				
				RegisterMenuItem(WindowMenuItem);
			}
		}
	}
}

void UTBDebugMenuBar::Draw()
{
	if (ImGui::BeginMainMenuBar())
	{
		for (TPair<FString, FTBDebugMenuCategory>& CategoryPair : MenuCategories)
		{
			FTBDebugMenuCategory& Category = CategoryPair.Value;
			if (ImGui::BeginMenu(TCHAR_TO_ANSI(*Category.Name)))
			{
				Category.DrawItems();
				ImGui::EndMenu();
			}
		}

		DrawSearchBox();
		ImGui::EndMainMenuBar();
	}
}

void UTBDebugMenuBar::DrawSearchBox()
{
	ImGui::PushID(GetUniqueID());
	ON_SCOPE_EXIT
	{
		ImGui::PopID();
	};

	TArray<FTBSearchDropDownItem> SearchDropDownItems;
	for (int32 i = 0; i < SearchBarItems.Num(); ++i)
	{
		const FInstancedStruct& Item = SearchBarItems[i];
		if (!Item.IsValid())
		{
			continue;
		}
		
		const FTBDebugMenuItem_Base& MenuItem = Item.Get<FTBDebugMenuItem_Base>();
		if (!MenuItem.IsItemActive())
		{
			continue;
		}

		SearchDropDownItems.Push(FTBSearchDropDownItem(MenuItem.Name, i, MenuItem.MenuItemTooltip));
	}
	
	const float WidthAvailable = ImGui::GetContentRegionAvail().x;
	constexpr float SearchBarWidth = 300.0f;
	if (WidthAvailable > SearchBarWidth)
	{
		ImGui::Dummy(ImVec2(WidthAvailable - SearchBarWidth, 0.0f));
	}

	ImGui::SetNextItemWidth(SearchBarWidth);
	FTBSearchBoxResult Result = MenuBarSearchBar.Draw(FTBSearchBoxDropDownParams(SearchDropDownItems));
	if (Result.PressedIndex.IsSet())
	{
		const int32 PressedIndex = Result.PressedIndex.GetValue();
		if (SearchBarItems.IsValidIndex(PressedIndex))
		{
			FTBDebugMenuItem_Base& MenuItem = SearchBarItems[PressedIndex].GetMutable<FTBDebugMenuItem_Base>();
			MenuItem.ExecItem();
		}
	}
}

void UTBDebugMenuBar::Tick()
{
	//...
}

FTBDebugMenuCategory& UTBDebugMenuBar::FindOrAddCategory(const FString& CategoryString)
{
	// Find main category and its subcategories.
	FString TopLevelCategoryName = "Uncategorized";
	TArray<FString> SubCategoryNames = {};
	if (!CategoryString.IsEmpty())
	{
		TArray<FString> Categories;
		CategoryString.ParseIntoArray(Categories, L".", true);
		TopLevelCategoryName = Categories[0];
		Categories.RemoveAt(0);
		if (!Categories.IsEmpty())
		{
			SubCategoryNames.Append(Categories);
		}
	}

	FTBDebugMenuCategory* Category = nullptr;
	if (!MenuCategories.Contains(TopLevelCategoryName))
	{
		Category = &MenuCategories.Add(TopLevelCategoryName, FTBDebugMenuCategory(TopLevelCategoryName));
	}
	else
	{
		Category = MenuCategories.Find(TopLevelCategoryName);
	}

	ensureMsgf(Category, TEXT("Cannot find or create top level category?!"));
	if (SubCategoryNames.IsEmpty())
	{
		return *Category;
	}

	// Traverse or create the subcategory tree.
	for (const FString& SubCategoryName : SubCategoryNames)
	{
		if (Category->Items.Contains(SubCategoryName))
		{
			FInstancedStruct* Item = Category->Items.Find(SubCategoryName);
			if (Item->IsValid() && Item->GetScriptStruct() == FTBDebugMenuItem_SubCategory::StaticStruct())
			{
				Category = &Item->GetMutablePtr<FTBDebugMenuItem_SubCategory>()->SubMenuCategory;
				continue;
			}

			// Category item will replace existing registered items by the same name!
			Category->Items.Remove(SubCategoryName);
		}
		
		Category->Items.Add(SubCategoryName, FInstancedStruct::Make(FTBDebugMenuItem_SubCategory(SubCategoryName, Category->Name)));
		Category->Sort();
		Category = &Category->Items.Find(SubCategoryName)->GetMutablePtr<FTBDebugMenuItem_SubCategory>()->SubMenuCategory;
	}

	return *Category;
}

void UTBDebugMenuBar::RegisterMenuItem(const FInstancedStruct& Item)
{
	const FTBDebugMenuItem_Base* const BaseItem = Item.GetPtr<FTBDebugMenuItem_Base>();
	if (!ensureMsgf(BaseItem, TEXT("Invalid type menu item!")))
	{
		return;
	}
	
	FTBDebugMenuCategory& MenuCategory = FindOrAddCategory(BaseItem->CategoryName);
	if (!MenuCategory.Items.Contains(BaseItem->Name))
	{
		MenuCategory.Items.Add(BaseItem->Name, Item);
		MenuCategory.Sort();
		
		SearchBarItems.Add(Item);
		SearchBarItems.Sort([](const FInstancedStruct& First, const FInstancedStruct& Second)
		{
			const FTBDebugMenuItem_Base& FirstItem = First.Get<FTBDebugMenuItem_Base>();
			const FTBDebugMenuItem_Base& SecondItem = Second.Get<FTBDebugMenuItem_Base>();
			return FirstItem.Name < SecondItem.Name;
		});
	}
}