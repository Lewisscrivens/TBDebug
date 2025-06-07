// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Managers/TBDebugMenuBarManager.h"

#include <imgui.h>

#include "Debug/Managers/TBDebugWindowManager.h"
#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"
#include "Debug/Windows/TBDebugWindow_Base.h"

void UTBDebugMenuBarManager::Initialize()
{
	// Register default menu commands.
	FTBDebugMenuItem_Command ExitCommandMenuItem = FTBDebugMenuItem_Command("Exit", "File", "Toolbox.Debug", 0);
	ExitCommandMenuItem.SetTooltip("Closes the debug toolbar");
	RegisterMenuItem(ExitCommandMenuItem);
}

void UTBDebugMenuBarManager::PostInitialize()
{
	UTBDebugWindowManager* const WindowManager = FTBDebugLibrary::GetWindowManager();
	if (!ensureMsgf(IsValid(WindowManager), TEXT("No window manager to register debug window menu items?!")))
	{
		return;
	}

	// Register debug window menu items.
	const TArray<TSubclassOf<UTBDebugWindow_Base>>& DebugWindowClasses = WindowManager->GetRegisteredDebugWindows();
	if (!DebugWindowClasses.IsEmpty())
	{
		for (UClass* const DebugWindowClass : DebugWindowClasses)
		{
			if (!IsValid(DebugWindowClass))
			{
				continue;
			}
			
			if (UTBDebugWindow_Base* const DebugWindowCDO = GetValid(Cast<UTBDebugWindow_Base>(DebugWindowClass->GetDefaultObject())))
			{
				const FTBDebugWindowSettings& WindowSettings = DebugWindowCDO->GetWindowSettings();
				if (!WindowSettings.bRegisterInMenuBar)
				{
					continue;
				}
				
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

	LoadConfig();
	TraceSettings.Initialize();
}

void UTBDebugMenuBarManager::Draw()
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

#if WITH_TRACE_UTILITIES && UE_TRACE_ENABLED
		const bool bIsTracing = UE::Trace::IsTracing();
		if (bIsTracing)
		{
			ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ToImVec4(FColor::Red));
		}
		
		const bool bTraceMenuOpen = ImGui::BeginMenu("Trace");
		if (bIsTracing)
		{
			ImGui::PopStyleColor();
		}
		
		if (bTraceMenuOpen)
		{
			if (TraceSettings.Draw())
			{
				SaveConfig();
			}
			
			ImGui::EndMenu();
		}
#endif
		
		DrawSearchBox();
		ImGui::EndMainMenuBar();
	}
}

void UTBDebugMenuBarManager::DrawSearchBox()
{
	IMGUI_ID_SCOPE(GetUniqueID());

	const float WidthAvailable = ImGui::GetContentRegionAvail().x;
	if (WidthAvailable <= 0.0f)
	{
		return;
	}

	constexpr float SearchBarRightOffset = 300.0f;
	if (WidthAvailable > SearchBarRightOffset)
	{
		ImGui::Dummy(ImVec2(WidthAvailable - SearchBarRightOffset, 0.0f));
	}
	
	TArray<FTBSearchDropDownItem> SearchDropDownItems;
	for (int32 i = 0; i < SearchBarItems.Num(); ++i)
	{
		const FInstancedStruct& Item = SearchBarItems[i];
		if (!Item.IsValid())
		{
			continue;
		}
		
		const FTBDebugMenuItem_Base& MenuItem = Item.Get<FTBDebugMenuItem_Base>();
		if (!MenuItem.IsItemActive() || !MenuItem.bSearchable)
		{
			continue;
		}

		SearchDropDownItems.Push(FTBSearchDropDownItem(MenuItem.Name, i, MenuItem.MenuItemTooltip));
	}

	ImGui::SetNextItemSpan();
	if (FTBSearchResult Result = MenuBarSearchBar.Draw(FTBSearchBoxDropDownParams(SearchDropDownItems)); Result.HasPressedIndex())
	{
		if (SearchBarItems.IsValidIndex(Result.PressedIndex))
		{
			FTBDebugMenuItem_Base& MenuItem = SearchBarItems[Result.PressedIndex].GetMutable<FTBDebugMenuItem_Base>();
			MenuItem.ExecItem();
		}
	}
}

void UTBDebugMenuBarManager::Tick()
{
	//...
}

FTBDebugMenuCategory& UTBDebugMenuBarManager::FindOrAddCategory(const FString& InCategoryName)
{
	// Find main category and its subcategories.
	FString TopLevelCategoryName = "Uncategorized";
	TArray<FString> SubCategoryNames = {};
	if (!InCategoryName.IsEmpty())
	{
		TArray<FString> Categories;
		InCategoryName.ParseIntoArray(Categories, L".", true);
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

void UTBDebugMenuBarManager::RegisterMenuItem(const FInstancedStruct& InMenuItem)
{
	const FTBDebugMenuItem_Base* const BaseItem = InMenuItem.GetPtr<FTBDebugMenuItem_Base>();
	if (!ensureMsgf(BaseItem, TEXT("Invalid typed menu item! Must be a type of FTBDebugMenuItem_Base!")))
	{
		return;
	}
	
	FTBDebugMenuCategory& MenuCategory = FindOrAddCategory(BaseItem->CategoryName);
	if (!MenuCategory.Items.Contains(BaseItem->Name))
	{
		MenuCategory.Items.Add(BaseItem->Name, InMenuItem);
		MenuCategory.Sort();
		
		SearchBarItems.Add(InMenuItem);
		SearchBarItems.Sort([](const FInstancedStruct& First, const FInstancedStruct& Second)
		{
			const FTBDebugMenuItem_Base& FirstItem = First.Get<FTBDebugMenuItem_Base>();
			const FTBDebugMenuItem_Base& SecondItem = Second.Get<FTBDebugMenuItem_Base>();
			return FirstItem.Name < SecondItem.Name;
		});
	}
}