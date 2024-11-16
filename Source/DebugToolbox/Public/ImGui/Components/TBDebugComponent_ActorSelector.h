// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "TBDebugComponent_ObjectSelector.h"

#include "TBDebugComponent_ActorSelector.generated.h"

/// @brief ImGui debug component for selecting actors in the world.
/// @note See UTBDebugComponent_ObjectSelector for more details.
UCLASS()
class DEBUGTOOLBOX_API UTBDebugComponent_ActorSelector : public UTBDebugComponent_ObjectSelector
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

	/// @brief Get the selected object cast to an actor.
	AActor* GetSelectedActor() const;
	
protected:

	/// @brief Enable/Disable the selection mode when the select button is pressed.
	void SetSelectionModeEnabled(bool bEnabled);

	/// @breif Returns a list of actors for the selector trace to ignore.
	virtual TArray<AActor*> GetSelectionIgnoredActors();
	
	bool bSelectorEnabled = true;

private:

	bool bSelecting = false;
};