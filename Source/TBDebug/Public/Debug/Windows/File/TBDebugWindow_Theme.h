// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugWindow_Theme.generated.h"

/// @brief Allows easy manipulation and saving/loading of ImGui themes.
/// This is a replacement to the default ImGui theme editor.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Theme : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Theme();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	virtual void OnWindowRemoved() override;
	/// End UTBDebugWindow Override

protected:

	/// @brief Draw options tab for the theme editor.
	void DrawOptions();

	/// @brief Draw sizes tab for each size option in ImGuiStyle.
	void DrawSizes();

	/// @brief Draw colors tab for each color option in ImGuiStyle.
	void DrawColors();

	FTBDebugWidget_SearchBar SearchFilter;
	
	char NewThemeName[256] = "";
};