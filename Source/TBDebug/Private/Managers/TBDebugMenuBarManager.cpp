// Copyright Lewis Scrivens. All Rights Reserved.

#include "Managers/TBDebugMenuBarManager.h"

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
THIRD_PARTY_INCLUDES_END

#include "Subsystems/TBDebugSubsystem.h"
#include "Managers/TBDebugWindowManager.h"
#include "Library/TBDebugLibrary.h"
#include "Windows/TBDebugWindow_Base.h"
#include "TBDebugUserSettings.h"

void UTBDebugMenuBarManager::Initialize()
{
	// Register default menu commands.
	FTBDebugMenuItem_Command ExitCommandMenuItem = FTBDebugMenuItem_Command("Exit", "File", "TB.Debug.Show", 0);
	ExitCommandMenuItem.SetTooltip("Closes the debug toolbar");
	RegisterMenuItem(ExitCommandMenuItem);
	
	// Call to PostInitialize once the debug system has been fully initialized.
	UTBDebugSubsystem* const DebugSubsystem = GetTypedOuter<UTBDebugSubsystem>();
	if (ensureMsgf(IsValid(DebugSubsystem), TEXT("Menu bar expects the debug system as it's outer! Will not build menu bar!")))
	{
		DebugSubsystem->OnInitialized().AddUObject(this, &UTBDebugMenuBarManager::PostInitialize);
		DebugSubsystem->OnDebugStateChanged().AddUObject(this, &UTBDebugMenuBarManager::OnDebugStateChanged);
	}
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
			RegisterWindowMenuItem(DebugWindowClass);
		}
	}

	LoadConfig();
	
#if UE_TRACE_ENABLED && WITH_TRACE_UTILITIES
	TraceSettings.Initialize();
#endif
	
	RebuildSearchBar();
}

void UTBDebugMenuBarManager::Draw()
{
	if (ImGui::BeginMainMenuBar())
	{
		for (TPair<FString, FTBDebugMenuCategory>& CategoryPair : MenuCategories)
		{
			FTBDebugMenuCategory& Category = CategoryPair.Value;
			if (!Category.HasActiveItems())
			{
				continue;
			}
			
			if (ImGui::BeginMenu(TCHAR_TO_UTF8(*Category.Name)))
			{
				Category.DrawItems();
				ImGui::EndMenu();
			}
		}

#if UE_TRACE_ENABLED && WITH_TRACE_UTILITIES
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
	
	ImGui::SetNextItemSpan();
	if (const FTBSearchResult Result = SearchBar.Draw(); Result.HasPressedIndex())
	{
		if (MenuItems.IsValidIndex(Result.PressedIndex))
		{
			FTBDebugMenuItem_Base& MenuItem = MenuItems[Result.PressedIndex].GetMutable<FTBDebugMenuItem_Base>();
			MenuItem.ExecItem();
		}
	}
}

void UTBDebugMenuBarManager::OnDebugStateChanged(bool bState)
{
	const UTBDebugSubsystem* const DebugSubsystem = GetTypedOuter<UTBDebugSubsystem>();
	const UTBDebugUserSettings* const UserSettings = IsValid(DebugSubsystem) ? DebugSubsystem->GetUserSettings() : nullptr;
	if (bState && IsValid(UserSettings) && UserSettings->bFocusSearchOnOpen)
	{
		SearchBar.Focus();
	}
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
		
		MenuItems.Add(InMenuItem);
		MenuItems.Sort([] (const FInstancedStruct& First, const FInstancedStruct& Second)
		{
			const FTBDebugMenuItem_Base& FirstItem = First.Get<FTBDebugMenuItem_Base>();
			const FTBDebugMenuItem_Base& SecondItem = Second.Get<FTBDebugMenuItem_Base>();
			return FirstItem.Name < SecondItem.Name;
		});
	}

	RebuildSearchBar();
}

bool UTBDebugMenuBarManager::UnregisterMenuItem(const FString& InCategoryName, const FString& InItemName)
{
	FTBDebugMenuCategory& MenuCategory = FindOrAddCategory(InCategoryName);
	const bool bRemoved = MenuCategory.Items.Remove(InItemName) > 0;

	MenuItems.RemoveAll([&InCategoryName, &InItemName] (const FInstancedStruct& InItem)
	{
		const FTBDebugMenuItem_Base* const MenuItem = InItem.GetPtr<FTBDebugMenuItem_Base>();
		return MenuItem && MenuItem->Name == InItemName && MenuItem->CategoryName == InCategoryName;
	});

	// Don't leave an empty top level menu behind.
	if (MenuCategory.Items.IsEmpty() && MenuCategories.Contains(InCategoryName))
	{
		MenuCategories.Remove(InCategoryName);
	}

	RebuildSearchBar();
	return bRemoved;
}

void UTBDebugMenuBarManager::RegisterWindowMenuItem(TSubclassOf<UTBDebugWindow_Base> InWindowClass)
{
	if (!IsValid(InWindowClass))
	{
		return;
	}
 
	const UTBDebugWindow_Base* const DebugWindowCDO = GetValid(Cast<UTBDebugWindow_Base>(InWindowClass->GetDefaultObject()));
	if (!IsValid(DebugWindowCDO))
	{
		return;
	}
 
	const FTBDebugWindowSettings& WindowSettings = DebugWindowCDO->GetWindowSettings();
	if (!WindowSettings.bRegisterInMenuBar)
	{
		return;
	}
 
	FTBDebugMenuItem_Window WindowMenuItem = FTBDebugMenuItem_Window(WindowSettings.MenuTitle, WindowSettings.MenuCategory,
		InWindowClass, WindowSettings.MenuPriority);
 
	if (WindowSettings.MenuTooltip.IsSet())
	{
		WindowMenuItem.SetTooltip(WindowSettings.MenuTooltip.GetValue());
	}
 
	RegisterMenuItem(WindowMenuItem);
}

void UTBDebugMenuBarManager::RebuildSearchBar()
{
	TArray<FTBSearchDropDownItem> SearchDropDownItems;
	for (int32 i = 0; i < MenuItems.Num(); ++i)
	{
		const FInstancedStruct& Item = MenuItems[i];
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

	SearchBar.DropDownItems = MoveTemp(SearchDropDownItems);
}
