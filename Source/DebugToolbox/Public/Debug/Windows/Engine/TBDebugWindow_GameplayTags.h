// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Widgets/TBDebugSearchBar.h"

#include "TBDebugWindow_GameplayTags.generated.h"

/// @brief Debug Window that renders the list of registered gameplay tags.
/// This is akin to the gameplay tags manager in project settings.
UCLASS()
class DEBUGTOOLBOX_API UTBDebugWindow_GameplayTags : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_GameplayTags();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

private:

	FTBDebugSearchBar SearchFilter;
};