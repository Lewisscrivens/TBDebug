// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Widgets/TBDebugSearchBar.h"

#include "TBDebugWindow_Theme.generated.h"

/// @brief Debug Window to allow easy manipulation and saving/loading of ImGui themes.
/// This is a replacement to the default ImGui theme editor.
UCLASS()
class DEBUGTOOLBOX_API UTBDebugWindow_Theme : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Theme();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	virtual void OnWindowRemoved() override;
	/// End UTBDebugWindow Override

protected:
	
	void DrawOptions();
	void DrawSearchBar();
	void DrawSizes();
	void DrawColors();

	FTBDebugSearchBar SearchFilter;
	char NewThemeName[256] = "";
};