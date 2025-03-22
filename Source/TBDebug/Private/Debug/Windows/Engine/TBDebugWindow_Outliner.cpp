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
				ImGui::TextAligned("WorldType:");
				ImGui::TableNextColumn();

				ImGui::SetNextItemWidth(100.0f);
				if (FTBDebugWidgetLibrary::DrawEnumComboBox(WorldType))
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
	
#if WITH_EDITOR
	if (WorldType == ETBDebugWorldOutlinerType::Server)
	{
		RefreshOutlinerList_Server();
		return;
	}
#endif
	
	UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return;
	}
	
	for (TActorIterator<AActor> It(CurrentWorld, AActor::StaticClass()); It; ++It)
	{
		AActor* const Actor = *It;
		if (!IsValid(Actor) || Actor->GetClass()->HasAnyClassFlags(CLASS_Abstract))
		{
			continue;
		}
		
		if (OutlinerEntries.Contains(Actor))
		{
			continue;
		}

		FTBDebugOutlinerEntry OutlinerEntry;
		OutlinerEntry.ItemName = Actor->GetName();
		OutlinerEntry.ActorWeak = Actor;
		OutlinerEntries.Add(OutlinerEntry);
	}

	OutlinerEntries.Sort([](const FTBDebugOutlinerEntry& First, const FTBDebugOutlinerEntry& Second)
	{
		return First.ItemName < Second.ItemName;
	});
}

#if WITH_EDITOR
void UTBDebugWindow_Outliner::RefreshOutlinerList_Server()
{
	UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return;
	}
	
	for (TObjectIterator<UObject> It; It; ++It)
	{
		UObject* const Object = *It;
		if (!IsValid(Object) || !Object->IsA(AActor::StaticClass()) || Object->GetClass()->HasAnyClassFlags(CLASS_Abstract))
		{
			continue;
		}

		const UWorld* const ObjectWorld = Object->GetWorld();
		if (!IsValid(ObjectWorld))
		{
			continue;
		}

		if (ObjectWorld->WorldType != EWorldType::Game && ObjectWorld->WorldType != EWorldType::PIE)
		{
			continue;
		}

		if (ObjectWorld->GetNetMode() != NM_DedicatedServer || ObjectWorld == CurrentWorld)
		{
			continue;
		}

		AActor* const IsActor = Cast<AActor>(Object);
		if (!IsValid(IsActor))
		{
			continue;
		}
		
		if (OutlinerEntries.Contains(IsActor))
		{
			continue;
		}
		
		FTBDebugOutlinerEntry OutlinerEntry;
		OutlinerEntry.ItemName = IsActor->GetName();
		OutlinerEntry.ActorWeak = IsActor;
		OutlinerEntries.Add(OutlinerEntry);
	}
}
#endif