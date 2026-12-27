// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Graph.h"

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Managers/TBDebugWatchManager.h"

UTBDebugWindow_Graph::UTBDebugWindow_Graph()
{
	WindowSettings.WindowTitle = "Graph";
	WindowSettings.MenuTitle = "Graph";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Plot registered values and watched properties over time";
	WindowSettings.WindowSize = FVector2D(750.0, 400.0);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
}

void UTBDebugWindow_Graph::DrawWindowContents()
{
	UTBDebugGraphManager* const GraphManager = FTBDebugLibrary::GetGraphManager();
	if (!IsValid(GraphManager))
	{
		return;
	}

	if (!Graph.IsValid())
	{
		Graph = MakeShared<FTBDebugGraph>();
	}

	if (ImGui::BeginMenuBar())
	{
		if (ImGui::BeginMenu("Graphs"))
		{
			auto DrawGraphItem = [this, GraphManager] (const FString& InGraphName)
			{
				if (ImGui::Selectable(TCHAR_TO_UTF8(*InGraphName), Graph->Name == InGraphName))
				{
					const TSharedPtr<FTBDebugGraph> LoadedGraph = GraphManager->LoadGraph(InGraphName, GetWorld());
					if (LoadedGraph.IsValid())
					{
						Graph = LoadedGraph;
					}
				}
			};

			for (const FString& Category : GraphManager->GetRegisteredGraphCategories())
			{
				if (ImGui::BeginMenu(TCHAR_TO_UTF8(*Category)))
				{
					for (const FString& GraphName : GraphManager->GetRegisteredGraphNames(Category))
					{
						DrawGraphItem(GraphName);
					}

					ImGui::EndMenu();
				}
			}

			const TArray<FString> CustomGraphNames = GraphManager->GetCustomGraphNames();
			if (!CustomGraphNames.IsEmpty())
			{
				if (ImGui::BeginMenu("Custom"))
				{
					for (const FString& GraphName : CustomGraphNames)
					{
						DrawGraphItem(GraphName);

						if (ImGui::BeginPopupContextItem())
						{
							if (ImGui::Selectable("Delete"))
							{
								GraphManager->DeleteCustomGraph(GraphName);
							}

							ImGui::EndPopup();
						}
					}

					ImGui::EndMenu();
				}
				
				if (ImGui::BeginPopupContextItem("##CustomGraphsMenu"))
				{
					if (ImGui::Selectable("Delete All"))
					{
						GraphManager->ClearCustomGraphs();
					}

					ImGui::EndPopup();
				}
			}

			ImGui::Separator();

			if (ImGui::MenuItem("Reset"))
			{
				Graph = MakeShared<FTBDebugGraph>();
			}

			ImGui::HoveredTooltip("Reset graph view.");
			
			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Save"))
		{
			if (ImGui::MenuItem("New"))
			{
				Graph = MakeShared<FTBDebugGraph>();
			}

			ImGui::HoveredTooltip("Start an empty graph.");

			ImGui::Separator();

			ImGui::SetNextItemWidth(200.0f);
			ImGui::InputTextWithHint("##GraphNameInput", "Graph Name...", NewGraphName, IM_ARRAYSIZE(NewGraphName));
			ImGui::SameLine();

			{
				IMGUI_DISABLE_CONDITION_SCOPE(Graph->Entries.IsEmpty());

				if (ImGui::Button("Save"))
				{
					// If no name was typed, keep the name that the graph was loaded or last saved with.
					const FString TypedName = FString(UTF8_TO_TCHAR(NewGraphName)).TrimStartAndEnd();
					if (!TypedName.IsEmpty())
					{
						Graph->Name = TypedName;
					}

					GraphManager->SaveCustomGraph(Graph.ToSharedRef());
					NewGraphName[0] = 0;
					ImGui::CloseCurrentPopup();
				}
			}

			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Add"))
		{
			if (ImGui::BeginMenu("Sources"))
			{
				ImGui::SetNextItemSpan();
				SourceSearchFilter.Draw();

				for (const FTBDebugGraphSource& Source : GraphManager->GetGraphSources())
				{
					const FString SourceName = Source.Name.ToString();
					if (SourceSearchFilter.IsSearchActive() && !SourceName.Contains(SourceSearchFilter.ToString()))
					{
						continue;
					}

					const bool bAdded = Graph->Entries.ContainsByPredicate([&Source] (const FTBDebugGraphEntry& Entry)
					{
						return Entry.SourceName == Source.Name;
					});

					if (ImGui::MenuItem(TCHAR_TO_UTF8(*SourceName), nullptr, false, !bAdded))
					{
						// Add the entry in place, as copying one loses the memory reserved for its samples.
						FTBDebugGraphEntry& NewEntry = Graph->Entries.AddDefaulted_GetRef();
						NewEntry.SourceName = Source.Name;
						NewEntry.DisplayName = SourceName;
						NewEntry.Unit = Source.Unit;
					}
				}

				ImGui::EndMenu();
			}

			const UTBDebugWatchManager* const WatchManager = FTBDebugLibrary::GetWatchManager();
			const bool bHasPlottableWatch = IsValid(WatchManager) && WatchManager->GetWatchProperties().ContainsByPredicate(
					[] (const FTBDebugWatchProperty& Watch)
			{
				return !UTBDebugGraphManager::GetPlottableProperties(Watch).IsEmpty();
			});

			if (bHasPlottableWatch && ImGui::BeginMenu("Watches"))
			{
				ImGui::SetNextItemSpan();
				WatchSearchFilter.Draw();

				const TArray<FTBDebugWatchProperty>& Watches = WatchManager->GetWatchProperties();
				for (int32 i = 0; i < Watches.Num(); ++i)
				{
					const FTBDebugWatchProperty& Watch = Watches[i];

					const FString WatchName = UTBDebugGraphManager::GetPropertyDisplayName(Watch);
					if (WatchSearchFilter.IsSearchActive() && !WatchName.Contains(WatchSearchFilter.ToString()))
					{
						continue;
					}

					// Numbers are drawn as one line. Vectors and rotators get a line for each of their components.
					const TArray<FTBDebugWatchProperty> LineProperties = UTBDebugGraphManager::GetPlottableProperties(Watch);
					if (LineProperties.IsEmpty())
					{
						continue;
					}

					const TArray<FTBDebugWatchProperty> NewProperties = LineProperties.FilterByPredicate(
							[this] (const FTBDebugWatchProperty& LineProperty)
					{
						return !Graph->Entries.ContainsByPredicate([&LineProperty] (const FTBDebugGraphEntry& Entry)
						{
							return Entry.SourceName.IsNone() && Entry.Property.OwnerWeak == LineProperty.OwnerWeak
								&& Entry.Property.PropertyPath == LineProperty.PropertyPath;
						});
					});

					IMGUI_ID_SCOPE(i);

					if (ImGui::MenuItem(TCHAR_TO_UTF8(*WatchName), nullptr, false, !NewProperties.IsEmpty()))
					{
						for (const FTBDebugWatchProperty& NewProperty : NewProperties)
						{
							FTBDebugGraphEntry& NewEntry = Graph->Entries.AddDefaulted_GetRef();
							NewEntry.Property = NewProperty;
							NewEntry.DisplayName = UTBDebugGraphManager::GetPropertyDisplayName(NewProperty);
						}
					}
				}

				ImGui::EndMenu();
			}

			ImGui::EndMenu();
		}

		ImGui::EndMenuBar();
	}

	FTBDebugWidgetLibrary::DrawGraph(*Graph);
}
