// Copyright Lewis Scrivens. All Rights Reserved.

#include "ImGui/Components/TBDebugComponent_PawnSelector.h"

void UTBDebugComponent_PawnSelector::SetObjectClassType(const TSubclassOf<UObject>& InObjectClassType)
{
	if (!ensureMsgf(IsValid(InObjectClassType) && InObjectClassType->IsChildOf(APawn::StaticClass()), TEXT("Should be a Pawn type?!")))
	{
		return;
	}
	
	UTBDebugComponent_ObjectSelector::SetObjectClassType(InObjectClassType);
}

void UTBDebugComponent_PawnSelector::SetPresetObjectList(const TArray<UObject*>& InObjectList)
{
	for (const UObject* const Object : InObjectList)
	{
		if (!ensureMsgf(IsValid(Object) && Object->IsA(APawn::StaticClass()), TEXT("Object list contains non Pawn type?!")))
		{
			return;
		}
	}
	
	UTBDebugComponent_ObjectSelector::SetPresetObjectList(InObjectList);
}

APawn* UTBDebugComponent_PawnSelector::GetSelectedPawn() const
{
	return GetSelectedObject<APawn>();
}

APlayerController* UTBDebugComponent_PawnSelector::GetSelectedPlayerController() const
{
	const APawn* const SelectedPawn = GetSelectedPawn();
	if (!IsValid(SelectedPawn))
	{
		return nullptr;
	}

	return SelectedPawn->GetController<APlayerController>();
}

APlayerState* UTBDebugComponent_PawnSelector::GetSelectedPlayerState() const
{
	const APawn* const SelectedPawn = GetSelectedPawn();
	if (!IsValid(SelectedPawn))
	{
		return nullptr;
	}

	return SelectedPawn->GetPlayerState();
}

ULocalPlayer* UTBDebugComponent_PawnSelector::GetSelectedLocalPlayer() const
{
	const APlayerController* const PlayerController = GetSelectedPlayerController();
	if (!IsValid(PlayerController))
	{
		return nullptr;
	}

	return PlayerController->GetLocalPlayer();
}