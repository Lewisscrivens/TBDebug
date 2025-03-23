// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_Outliner.h"

#include <EngineUtils.h>

#include "Debug/Library/TBDebugDrawLibrary.h"
#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Outliner::UTBDebugWindow_Outliner()
{
	WindowSettings.WindowTitle = "Outliner";
	WindowSettings.MenuTitle = "Outliner";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "List of all actors in the world";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
}

void UTBDebugWindow_Outliner::OnWindowCreated()
{
	RefreshOutlinerList();
}

void UTBDebugWindow_Outliner::DrawMenuBar()
{
	if (ImGui::BeginMenuBar())
	{
		if (ImGui::BeginMenu("Options"))
		{
			if (ImGui::BeginTable("##OutlinerOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
			
				ImGui::TableNextRowFirstColumn();

#if WITH_EDITOR
				ImGui::TextAligned("Filter:");
				ImGui::TableNextColumn();

				ImGui::SetNextItemWidth(100.0f);
				if (FTBDebugWidgetLibrary::DrawEnumComboBox(ObjectFilter))
				{
					RefreshOutlinerList();
				}

				ImGui::TableNextRowFirstColumn();
#endif
			
				ImGui::TextAligned("Draw Hovered:");
				ImGui::TableNextColumn();
				ImGui::Checkbox("##DrawHovered", &bDrawHovered);
			
				ImGui::TableNextRowFirstColumn();
			
				ImGui::AlignTextToFramePadding();
				if (ImGui::Selectable("Refresh", false, ImGuiSelectableFlags_SpanAllColumns))
				{
					RefreshOutlinerList();
				}

				ImGui::EndTable();
			}
		
			ImGui::EndMenu();
		}
	
		ImGui::SameLine();
		ImGui::Dummy(ImVec2(1.0f, 0.0f));
		ImGui::SameLine();
		
		ImGui::SetNextItemSpan();
		SearchFilter.Draw();

		ImGui::EndMenuBar();
	}
}

void UTBDebugWindow_Outliner::DrawWindowContents()
{
	DrawMenuBar();
	
	const FString SearchString = SearchFilter.ToString();
	const bool bSearchFilterActive = SearchFilter.IsSearchActive();

	if (OutlinerEntries.IsEmpty())
	{
		ImGui::Text("World has no actors?!");
		return;
	}
	
	if (ImGui::BeginTable("##OutlinerTable", 4, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoResize);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoResize);

		TArray<AActor*> ActorsPendingRemoval;
		for (const FTBDebugOutlinerEntry& OutlinerEntry : OutlinerEntries)
		{
			if (!OutlinerEntry.ActorWeak.IsValid())
			{
				continue;
			}

			if (bSearchFilterActive && !OutlinerEntry.ItemName.Contains(SearchString))
			{
				continue;
			}
			
			ImGui::TableNextRowFirstColumn();
			
			IMGUI_ID_SCOPE(OutlinerEntry.ActorWeak->GetUniqueID());

			bool bNotHidden = !OutlinerEntry.ActorWeak->IsHidden();
			if (ImGui::CheckboxButton(ICON_FA_EYE, bNotHidden))
			{
				OutlinerEntry.ActorWeak->SetActorHiddenInGame(!bNotHidden);
			}

			ImGui::TableNextColumn();
			ImGui::TextUnformatted(TCHAR_TO_ANSI(*OutlinerEntry.ItemName));
			if (bDrawHovered && ImGui::IsItemHovered())
			{
				FTBDebugDrawLibrary::DrawActor(GetWorld(), OutlinerEntry.ActorWeak.Get(), { .Thickness = 3.0f });
			}

			if (ImGui::BeginPopupContextItem("##OutlinerItemMenu"))
			{
				if (ImGui::Selectable("View"))
				{
					FTBDebugLibrary::OpenActorWindow(OutlinerEntry.ActorWeak.Get());
				}

				if (ImGui::Selectable("Remove"))
				{
					ActorsPendingRemoval.Add(OutlinerEntry.ActorWeak.Get());
				}
				
				ImGui::EndPopup();
			}

			ImGui::TableNextColumn();
			const UClass* const ActorClass = OutlinerEntry.ActorWeak->GetClass();
			const FString ActorType = IsValid(ActorClass) ? ActorClass->GetName() : "Null Type";
			ImGui::TextUnformatted(TCHAR_TO_ANSI(*ActorType));

			ImGui::TableNextColumn();
			FTBDebugWidgetLibrary::DrawActorButton(OutlinerEntry.ActorWeak.Get());
		}

		for (AActor* const ActorToRemove : ActorsPendingRemoval)
		{
			if (IsValid(ActorToRemove))
			{
				ActorToRemove->Destroy();
			}
		}
		
		ImGui::EndTable();
	}
}

void UTBDebugWindow_Outliner::RefreshOutlinerList()
{
	OutlinerEntries.Empty();

	const TArray<AActor*> Actors = FTBDebugLibrary::GetTypedObjectList<AActor>(ObjectFilter);
	for (AActor* const Actor : Actors)
	{
		if (!IsValid(Actor))
		{
			continue;
		}
		
		if (OutlinerEntries.Contains(Actor))
		{
			continue;
		}

		FTBDebugOutlinerEntry OutlinerEntry;

		if (ObjectFilter == ETBObjectFilter::Current)
		{
			OutlinerEntry.ItemName = Actor->GetName();
		}
		else
		{
			OutlinerEntry.ItemName = FTBDebugLibrary::GetObjectNameWithContext(Actor, ETBNameContextLevel::Partial);
		}
		
		OutlinerEntry.ActorWeak = Actor;
		OutlinerEntries.Add(OutlinerEntry);
	}
}