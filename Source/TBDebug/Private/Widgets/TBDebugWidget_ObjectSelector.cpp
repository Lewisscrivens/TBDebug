// Copyright Lewis Scrivens. All Rights Reserved.

#include "Widgets/TBDebugWidget_ObjectSelector.h"

#include <Engine/World.h>
#include <GameFramework/Pawn.h>
#include <GameFramework/PlayerController.h>

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
THIRD_PARTY_INCLUDES_END

#include <Fonts/IconsFontAwesome.h>

#include "Library/TBDebugDrawLibrary.h"
#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"

#pragma region Object Selector

void FTBDebugWidget_ObjectSelector::Draw()
{
	UObject* Object = GetSelectedObject();
	
	ImGui::SetNextItemSpan();
	if (SelectorType == ETBSelectorType::PresetList)
	{
		if (FTBDebugWidgetLibrary::DrawObjectComboBox(Object, PresetObjectList))
		{
			SetSelectedObject(Object);
		}
	}
	else
	{
		if (FTBDebugWidgetLibrary::DrawObjectComboBox(Object, ObjectFilter))
		{
			SetSelectedObject(Object);
		}
	}

	if (bDrawSelection)
	{
		FTBDebugDrawLibrary::TryDrawObjectBounds(SelectedObject.Get(), FColor::Blue);
	}
}

const TArray<UObject*>& FTBDebugWidget_ObjectSelector::GetObjectList() const
{
	switch (SelectorType)
	{
		case ETBSelectorType::PresetList:
		{
			return PresetObjectList;
		}
		default: break;
	}

	if (!ObjectFilter.IsValid())
	{
		return PresetObjectList;
	}
	
	return FTBDebugLibrary::GetObjects(ObjectFilter);
}

void FTBDebugWidget_ObjectSelector::SetObjectClassType(const TSubclassOf<UObject>& InObjectClassType)
{
	ObjectFilter.ClassType = InObjectClassType;
	SelectorType = ETBSelectorType::TypeList;
}

void FTBDebugWidget_ObjectSelector::SetPresetObjectList(const TArray<UObject*>& InObjectList)
{
	PresetObjectList = InObjectList;
	SelectorType = ETBSelectorType::PresetList;
}

UObject* FTBDebugWidget_ObjectSelector::GetSelectedObject() const
{
	return SelectedObject.Get();
}

void FTBDebugWidget_ObjectSelector::SetSelectedObject(UObject* ObjectToSelect)
{
	if (SelectedObject == ObjectToSelect)
	{
		return;
	}

	UObject* const LastSelectedObject = SelectedObject.Get();
	if (IsValid(ObjectToSelect) && ObjectToSelect->IsA(ObjectFilter.ClassType) &&
		(ObjectToSelect->IsTemplate() || IsValid(ObjectToSelect->GetWorld())))
	{
		SelectedObject = ObjectToSelect;
	}
	else
	{
		SelectedObject = nullptr;
	}
	
	OnObjectSelectedEvent.Broadcast(LastSelectedObject, SelectedObject.Get());
}

void FTBDebugWidget_ObjectSelector::ClearSelection()
{
	SetSelectedObject(nullptr);
}

void FTBDebugWidget_ObjectSelector::SetDrawSelectionEnabled(bool bEnable)
{
	bDrawSelection = bEnable;
}

void FTBDebugWidget_ObjectSelector::SetObjectFilter(const ETBObjectFilterType InFilter)
{
	ObjectFilter.FilterType = InFilter;
}

#pragma endregion 

#pragma region Actor Selector

void FTBDebugWidget_ActorSelector::Draw()
{
	if (bDrawSelectionButton)
	{
		if (ImGui::Button(ICON_FA_ARROW_POINTER "###Select", ImVec2(ImGui::GetFrameHeight(), 0.0f)))
		{
			ToggleSelectionMode();
		}
		ImGui::HoveredTooltip("Pick an actor in the viewport");
		
		ImGui::SameLine();
	}
	
	Super::Draw();
}

void FTBDebugWidget_ActorSelector::SetObjectClassType(const TSubclassOf<UObject>& InObjectClassType)
{
	if (!ensureMsgf(IsValid(InObjectClassType) && InObjectClassType->IsChildOf(AActor::StaticClass()), TEXT("Should be an Actor type?!")))
	{
		return;
	}
	
	Super::SetObjectClassType(InObjectClassType);
}

void FTBDebugWidget_ActorSelector::SetPresetObjectList(const TArray<UObject*>& InObjectList)
{
	for (const UObject* const Object : InObjectList)
	{
		if (!ensureMsgf(IsValid(Object) && Object->IsA(AActor::StaticClass()), TEXT("Object list contains non Actor type?!")))
		{
			return;
		}
	}
	
	Super::SetPresetObjectList(InObjectList);
}

void FTBDebugWidget_ActorSelector::SetDrawSelectionButton(bool bDraw)
{
	bDrawSelectionButton = bDraw;
}

AActor* FTBDebugWidget_ActorSelector::GetSelectedActor() const
{
	return GetSelectedObject<AActor>();
}

void FTBDebugWidget_ActorSelector::ToggleSelectionMode()
{
	if (!bSelecting)
	{
		bSelecting = FTBDebugLibrary::TryEnterSelectionMode(ObjectFilter, FTBDebugSelectionEvent::CreateLambda([this] (AActor* SelectedActor)
		{
			// There is no actor when selecting is canceled, so keep the current selection.
			if (IsValid(SelectedActor))
			{
				SetSelectedObject(SelectedActor);
			}

			bSelecting = false;
		}));
		
		return;
	}
	
	FTBDebugLibrary::ExitSelectionMode();
}

bool FTBDebugWidget_ActorSelector::IsSelectionActive() const
{
	return bSelecting;
}

#pragma endregion 

#pragma region Pawn Selector

void FTBDebugWidget_PawnSelector::SetObjectClassType(const TSubclassOf<UObject>& InObjectClassType)
{
	if (!ensureMsgf(IsValid(InObjectClassType) && InObjectClassType->IsChildOf(APawn::StaticClass()), TEXT("Should be a Pawn type?!")))
	{
		return;
	}
	
	Super::SetObjectClassType(InObjectClassType);
}

void FTBDebugWidget_PawnSelector::SetPresetObjectList(const TArray<UObject*>& InObjectList)
{
	for (const UObject* const Object : InObjectList)
	{
		if (!ensureMsgf(IsValid(Object) && Object->IsA(APawn::StaticClass()), TEXT("Object list contains non Pawn type?!")))
		{
			return;
		}
	}
	
	Super::SetPresetObjectList(InObjectList);
}

APawn* FTBDebugWidget_PawnSelector::GetSelectedPawn() const
{
	return GetSelectedObject<APawn>();
}

APlayerController* FTBDebugWidget_PawnSelector::GetSelectedPlayerController() const
{
	const APawn* const SelectedPawn = GetSelectedPawn();
	if (!IsValid(SelectedPawn))
	{
		return nullptr;
	}

	return SelectedPawn->GetController<APlayerController>();
}

APlayerState* FTBDebugWidget_PawnSelector::GetSelectedPlayerState() const
{
	const APawn* const SelectedPawn = GetSelectedPawn();
	if (!IsValid(SelectedPawn))
	{
		return nullptr;
	}

	return SelectedPawn->GetPlayerState();
}

ULocalPlayer* FTBDebugWidget_PawnSelector::GetSelectedLocalPlayer() const
{
	const APlayerController* const PlayerController = GetSelectedPlayerController();
	if (!IsValid(PlayerController))
	{
		return nullptr;
	}

	return PlayerController->GetLocalPlayer();
}

#pragma endregion
