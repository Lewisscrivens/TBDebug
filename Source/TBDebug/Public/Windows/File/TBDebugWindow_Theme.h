// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/TBDebugWindow_Base.h"

#include "Widgets/TBDebugWidget_SearchBar.h"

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
	/// End UTBDebugWindow Override

protected:
	
	/// Begin UTBDebugWindow Override
	virtual void OnWindowRemoved() override;
	/// End UTBDebugWindow Override

	/// @brief Draw the management tab for the theme editor.
	void DrawManageTab();

	/// @brief Draw the options tab for each size option in ImGuiStyle.
	void DrawOptionsTab();

	/// @brief Draw a colors tab for each color option in ImGuiStyle.
	void DrawColorsTab();

	FTBDebugWidget_SearchBar SearchFilter;
	
	char NewThemeName[256] = "";
};
