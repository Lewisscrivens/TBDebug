// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Managers/TBDebugGraphManager.h"
#include "Widgets/TBDebugWidget_SearchBar.h"
#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Graph.generated.h"

/// @brief Plots registered values and watched properties over time.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Graph : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Graph();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

private:

	/// Graph the window shows, shared with the graph manager while it always samples.
	TSharedPtr<FTBDebugGraph> Graph;

	/// Name typed into the save menu for the graph to be saved as.
	char NewGraphName[256] = "";

	/// Filters the sources listed in the add menu by name.
	FTBDebugWidget_SearchBar SourceSearchFilter;

	/// Filters the watches listed in the add menu by name.
	FTBDebugWidget_SearchBar WatchSearchFilter;
};
