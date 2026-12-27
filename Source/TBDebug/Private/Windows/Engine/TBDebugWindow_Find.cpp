// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Find.h"

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Find::UTBDebugWindow_Find()
{
	WindowSettings.WindowTitle = "Find";
	WindowSettings.MenuTitle = "Find";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Tree view of all actors / components / properties.";
	WindowSettings.WindowSize = FVector2D(800.0, 600.0);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
	WindowSettings.bAllowMultipleInstances = false;
	
	PropertyTable.bUpdateTreeStateOnSearch = bSearchExpandsTree;
	PropertyTable.SetColumnFlags(ETBPropertyTreeColumnFlags::Default);
}

void UTBDebugWindow_Find::OnWindowCreated()
{
	Super::OnWindowCreated();
	
	LoadConfig();
	PropertyTable.MaxObjectDepth = MaxObjectDepth;
	PropertyTable.bUpdateTreeStateOnSearch = bSearchExpandsTree;

	RefreshList();
	
	SearchFilter.OnSearchUpdatedEvent.AddLambda([this]
	{
		PropertyTable.UpdateSearchString(SearchFilter.ToString());
	});
}

void UTBDebugWindow_Find::OnWorldInitialized(UWorld* InWorld)
{
	RefreshList();
}

void UTBDebugWindow_Find::OnWorldDestroy(UWorld* InWorld)
{
	PropertyTable.Clear();
}

void UTBDebugWindow_Find::RefreshList()
{
	const TArray<UObject*>& ObjectList = FTBDebugLibrary::GetObjects(ObjectFilter, true);
	PropertyTable.SetObjects(ObjectList);
}

void UTBDebugWindow_Find::DrawWindowContents()
{
	if (ImGui::BeginMenuBar())
	{
		if (ImGui::BeginMenu("Options"))
		{
			if (ImGui::BeginTable("##FindOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);

				ImGui::TableNextRowFirstColumn();
				ImGui::TextAligned("Class Type");
				ImGui::TableNextColumn();
				{
					IMGUI_ID_SCOPE("##ClassTypeCombo");
					ImGui::SetNextItemWidth(150.0f);
					UClass* ClassType = ObjectFilter.ClassType;
					if (FTBDebugWidgetLibrary::DrawClassComboBox(ClassType, UObject::StaticClass()))
					{
						ObjectFilter.ClassType = ClassType;
						RefreshList();
					}
				}
				
				ImGui::TableNextRowFirstColumn();
				ImGui::TextAligned("Filter Type");
				ImGui::TableNextColumn();
				{
					IMGUI_ID_SCOPE("##FilterTypeCombo");
					ImGui::SetNextItemWidth(150.0f);
					if (FTBDebugWidgetLibrary::DrawEnumComboBox(ObjectFilter.FilterType))
					{
						RefreshList();
					}
				}

				ImGui::TableNextRowFirstColumn();
				ImGui::TextAligned("Max Object Depth");
				ImGui::TableNextColumn();
				{
					ImGui::SetNextItemSpan();
					if (ImGui::DragInt("##TreeDepthScalar", &MaxObjectDepth, 4.0f, 0, 8))
					{
						PropertyTable.MaxObjectDepth = MaxObjectDepth;
						RefreshList();
						SaveConfig();
					}

					ImGui::HoveredTooltip("Max depth of sub-objects. \nWARNING: This will/can cause low FPS when set to a high value!");
				}

				ImGui::EndTable();
			}

			ImGui::AlignTextToFramePadding();
			if (ImGui::MenuItem("Search Expands Tree", nullptr, &bSearchExpandsTree))
			{
				PropertyTable.bUpdateTreeStateOnSearch = bSearchExpandsTree;
				PropertyTable.Search();
				SaveConfig();
			}

			ImGui::HoveredTooltip("If true search will expand tree results. \nWARNING: This will/can cause low FPS when set to a high value!");

			ImGui::AlignTextToFramePadding();
			if (ImGui::MenuItem("Refresh"))
			{
				RefreshList();
			}

			ImGui::HoveredTooltip("Refresh entire tree.");

			ImGui::EndMenu();
		}

		ImGui::SameLine();
		ImGui::Dummy(ImVec2(1.0f, 0.0f));
		ImGui::SameLine();
		
		ImGui::SetNextItemSpan();
		SearchFilter.Draw();

		ImGui::EndMenuBar();
	}
	
	PropertyTable.Draw();
}
