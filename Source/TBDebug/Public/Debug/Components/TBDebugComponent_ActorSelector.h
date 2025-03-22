// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "TBDebugComponent_ObjectSelector.h"

#include "TBDebugComponent_ActorSelector.generated.h"

/// TODO: This whole selection components needs a refactor.
/// TODO: Will be replaced with selection context in the TBDebugSubsystem for select via mouse.
/// TODO: This component will be replaced with a TBDebugWidget_ActorSelector with a TBDebugWidget_ObjectSelector parent.
/// TODO: Doesn't really need to be a UObject.
/// TODO: Also debug components in general are going to be removed and can be registered to a window instead.

/// @brief ImGui debug component for selecting actors in the world.
/// @note See UTBDebugComponent_ObjectSelector for more details.
UCLASS()
class TBDEBUG_API UTBDebugComponent_ActorSelector : public UTBDebugComponent_ObjectSelector
{
	GENERATED_BODY()
	
public:

	UTBDebugComponent_ActorSelector();
	
	/// Begin UTBDebugComponent_Base Override
	virtual void Draw() override;
	virtual void Tick() override;
	virtual void OnDebugStateChanged(bool bEnabled) override;
	/// End UTBDebugComponent_Base Override

	/// Begin UTBDebugComponent_ObjectSelector Override
	virtual void SetObjectClassType(const TSubclassOf<UObject>& InObjectClassType) override;
	virtual void SetPresetObjectList(const TArray<UObject*>& InObjectList) override;
	/// End UTBDebugComponent_ObjectSelector Override

	/// @brief Enable/Disable the selection mode.
	void SetSelectorEnabled(bool bEnable);

	/// @brief Should the selection button be drawn?
	void SetDrawSelectionButton(bool bDraw);
	
	/// @brief Get the selected object cast to an actor.
	AActor* GetSelectedActor() const;

	/// @brief Toggle between activation/deactivation of the selection mode.
	void ToggleSelectionMode();
	
	/// @brief Activate the selection mode.
	void ActivateSelectionMode();

	/// @brief Deactivate the selection mode.
	void DeactivateSelectionMode();
	
protected:

	/// @breif Returns a list of actors for the selector trace to ignore.
	virtual TArray<AActor*> GetSelectionIgnoredActors();
	
	bool bSelectorEnabled = true;
	bool bDrawSelectionButton = true;

private:

	bool bSelecting = false;
};