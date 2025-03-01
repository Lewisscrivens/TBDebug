// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_Actor.h"

#include <imgui.h>

#include "Debug/Components/TBDebugComponent_ActorSelector.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Actor::UTBDebugWindow_Actor()
{
	WindowSettings.WindowTitle = "Actor";
	WindowSettings.MenuTitle = "Actor";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.WindowSize = FVector2D(600.0f, 600.0f);
	WindowSettings.MenuTooltip = "Actor details panel";
	WindowSettings.bAllowMultipleInstances = true;
}

void UTBDebugWindow_Actor::OnWindowCreated()
{
	ActorSelector = NewObject<UTBDebugComponent_ActorSelector>();
	ActorSelector->SetObjectClassType(AActor::StaticClass());
	RegisterDebugComponent(ActorSelector);
}

void UTBDebugWindow_Actor::DrawWindowContents()
{
	ActorSelector->Draw();
	ImGui::Separator();
	
	AActor* const Actor = ActorSelector->GetSelectedActor();
	if (!IsValid(Actor))
	{
		ImGui::Text("Select an actor...");
		return;
	}
	
	FTBDebugWidgetLibrary::DrawActorHierarchyPanel(Actor, SelectedComponent);
	if (IsValid(SelectedComponent))
	{
		FTBDebugWidgetLibrary::DrawComponentDetailsPanel(SelectedComponent, SearchFilter, bReadActorOnly);
	}
	else
	{
		FTBDebugWidgetLibrary::DrawActorDetailsPanel(Actor, SearchFilter, bReadActorOnly);
	}
}

void UTBDebugWindow_Actor::SetActorSelection(AActor* SelectedActor, bool bReadOnly)
{
	if (IsValid(ActorSelector))
	{
		ActorSelector->SetSelectedObject(SelectedActor);
		bReadActorOnly = bReadOnly;
		return;
	}

	ClearActorSelection();
}

void UTBDebugWindow_Actor::ClearActorSelection()
{
	if (IsValid(ActorSelector))
	{
		ActorSelector->ClearSelection();
	}
}