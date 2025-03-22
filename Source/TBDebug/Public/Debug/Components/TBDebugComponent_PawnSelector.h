// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "TBDebugComponent_ActorSelector.h"

#include "TBDebugComponent_PawnSelector.generated.h"

/// TODO: This whole selection components needs a refactor.
/// TODO: Will be replaced with selection context in the TBDebugSubsystem for select via mouse.
/// TODO: This component will be replaced with a TBDebugWidget_PawnSelector with a TBDebugWidget_ObjectSelector parent.
/// TODO: Doesn't really need to be a UObject.
/// TODO: Also debug components in general are going to be removed and can be registered to a window instead.

class APawn;
class APlayerController;
class APlayerState;
class ULocalPlayer;

/// @brief ImGui debug component for selecting pawns/characters in the world.
/// @note See UTBDebugComponent_ObjectSelector for more details.
UCLASS()
class TBDEBUG_API UTBDebugComponent_PawnSelector : public UTBDebugComponent_ActorSelector
{
	GENERATED_BODY()
	
public:
	
	/// Begin UTBDebugComponent_ActorSelector Override
	virtual void SetObjectClassType(const TSubclassOf<UObject>& InObjectClassType) override;
	virtual void SetPresetObjectList(const TArray<UObject*>& InObjectList) override;
	/// End UTBDebugComponent_ActorSelector Override
	
	/// @brief Get the selected object cast to a pawn.
	APawn* GetSelectedPawn() const;

	/// @brief Get the selected pawns player controller.
	APlayerController* GetSelectedPlayerController() const;

	/// @brief Get the selected pawns player state.
	APlayerState* GetSelectedPlayerState() const;
	
	/// @brief Get the selected pawns local player.
	ULocalPlayer* GetSelectedLocalPlayer() const;

	/// @brief Get the selected pawns player controller cast to a given type.
	template <typename T = APlayerController UE_REQUIRES(TIsDerivedFrom<T, APlayerController>::Value)>
	T* GetSelectedPlayerController() const;

	/// @brief Get the selected pawns player state cast to a given type.
	template <typename T = APlayerState UE_REQUIRES(TIsDerivedFrom<T, APlayerState>::Value)>
	T* GetSelectedPlayerState() const;

	/// @brief Get the selected pawns local player cast to a given type.
	template <typename T = ULocalPlayer UE_REQUIRES(TIsDerivedFrom<T, ULocalPlayer>::Value)>
	T* GetSelectedLocalPlayer() const;
};

template <typename T UE_REQUIRES_DEFINITION(TIsDerivedFrom<T, APlayerController>::Value)>
FORCEINLINE T* UTBDebugComponent_PawnSelector::GetSelectedPlayerController() const
{
	return Cast<T>(GetSelectedPlayerController());
}

template <typename T UE_REQUIRES_DEFINITION(TIsDerivedFrom<T, APlayerState>::Value)>
FORCEINLINE T* UTBDebugComponent_PawnSelector::GetSelectedPlayerState() const
{
	return Cast<T>(GetSelectedPlayerState());
}

template <typename T UE_REQUIRES_DEFINITION(TIsDerivedFrom<T, ULocalPlayer>::Value)>
FORCEINLINE T* UTBDebugComponent_PawnSelector::GetSelectedLocalPlayer() const
{
	return Cast<T>(GetSelectedLocalPlayer());
}