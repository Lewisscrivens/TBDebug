// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/Core/TBDebugWindow_Object.h"
#include "Widgets/TBDebugWidget_DataTable.h"

#include "TBDebugWindow_DataTable.generated.h"

/// @brief Object window for data tables, which adds a tab showing the table's rows as a grid.
UCLASS()
class TBDEBUG_API UTBDebugWindow_DataTable : public UTBDebugWindow_Object
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow_Object Override
	virtual void DrawWindowTabs() override;
	virtual UClass* GetObjectClassType() const override;
	/// End UTBDebugWindow_Object Override

protected:

	/// Shows the rows of the table, filtered by the window's search bar.
	FTBDebugWidget_DataTable DataTableWidget;
};
