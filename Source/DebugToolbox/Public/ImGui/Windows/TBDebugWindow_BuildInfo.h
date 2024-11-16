// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "ImGui/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_BuildInfo.generated.h"

/// @brief Debug Window used to show current build info like CL number, Build date etc.
UCLASS()
class DEBUGTOOLBOX_API UTBDebugWindow_BuildInfo : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_BuildInfo();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override
};