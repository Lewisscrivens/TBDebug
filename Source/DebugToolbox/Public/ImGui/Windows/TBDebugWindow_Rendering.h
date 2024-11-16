// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "ImGui/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Rendering.generated.h"

/// @brief Debug window that allows adjustment of the Scalability settings via ImGui.
UCLASS()
class DEBUGTOOLBOX_API UTBDebugWindow_Rendering : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Rendering();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override
};