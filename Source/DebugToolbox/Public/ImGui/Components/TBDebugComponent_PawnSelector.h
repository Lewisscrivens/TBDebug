// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "TBDebugComponent_ActorSelector.h"

#include "TBDebugComponent_PawnSelector.generated.h"

class APawn;
class APlayerController;
class APlayerState;
class ULocalPlayer;

/// @brief ImGui debug component for selecting pawns/characters in the world.
/// @note See UTBDebugComponent_ObjectSelector for more details.
UCLASS()
class DEBUGTOOLBOX_API UTBDebugComponent_PawnSelector : public UTBDebugComponent_ActorSelector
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
	template<typename T = APlayerController, TEMPLATE_REQUIRES(TIsDerivedFrom<T, APlayerController>::Value)>
	T* GetSelectedPlayerController() const;

	/// @brief Get the selected pawns player state cast to a given type.
	template<typename T = APlayerState, TEMPLATE_REQUIRES(TIsDerivedFrom<T, APlayerState>::Value)>
	T* GetSelectedPlayerState() const;

	/// @brief Get the selected pawns local player cast to a given type.
	template<typename T = ULocalPlayer, TEMPLATE_REQUIRES(TIsDerivedFrom<T, ULocalPlayer>::Value)>
	T* GetSelectedLocalPlayer() const;
};

template <typename T, typename TEnableIf<TIsDerivedFrom<T, APlayerController>::Value, int>::type>
T* UTBDebugComponent_PawnSelector::GetSelectedPlayerController() const
{
	return Cast<T>(GetSelectedPlayerController());
}

template <typename T, typename TEnableIf<TIsDerivedFrom<T, APlayerState>::Value, int>::type>
T* UTBDebugComponent_PawnSelector::GetSelectedPlayerState() const
{
	return Cast<T>(GetSelectedPlayerState());
}

template <typename T, typename TEnableIf<TIsDerivedFrom<T, ULocalPlayer>::Value, int>::type>
T* UTBDebugComponent_PawnSelector::GetSelectedLocalPlayer() const
{
	return Cast<T>(GetSelectedLocalPlayer());
}