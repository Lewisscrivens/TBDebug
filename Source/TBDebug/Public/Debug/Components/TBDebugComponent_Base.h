// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include "TBDebugComponent_Base.generated.h"

/// TODO: Concidering a move to instanced structs instead of UObjects.

UCLASS()
class TBDEBUG_API UTBDebugComponent_Base : public UObject
{
	GENERATED_BODY()
	
public:
	
	/// @brief Tick this ImGui component.
	/// @note Called when debug is enabled.
	virtual void Tick() {}

	/// @brief Draw/Render this ImGui component.
	/// @note Called when debug is enabled and the window is not hidden.
	/// @note It is up to the window using this component to draw it otherwise it
	/// will be drawn in the order the window registers its debug components.
	virtual void Draw() {}

	/// @brief Called when the debugger is enabled / disabled.
	virtual void OnDebugStateChanged(bool bEnabled) {}

	/// @brief Enable/Disable the tick function of this ImGui component.
	/// @note When enabled the window will tick this function while debug is enabled.
	void SetTickEnabled(bool bEnabled);

	/// @brief Returns if the tick is enabled/disabled.
	bool IsTickEnabled() const;

protected:

	bool bTickEnabled = false;
};