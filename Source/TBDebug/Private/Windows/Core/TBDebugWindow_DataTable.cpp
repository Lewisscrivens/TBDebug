// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Core/TBDebugWindow_DataTable.h"

#include <Engine/DataTable.h>

void UTBDebugWindow_DataTable::DrawWindowTabs()
{
	const UDataTable* const DataTable = GetTypedObject<UDataTable>();
	if (IsValid(DataTable) && ImGui::BeginTabItem("Table"))
	{
		DataTableWidget.bReadOnlyMode = bReadObjectOnly;
		DataTableWidget.Draw(DataTable, SearchString);
		ImGui::EndTabItem();
	}

	Super::DrawWindowTabs();
}

UClass* UTBDebugWindow_DataTable::GetObjectClassType() const
{
	return UDataTable::StaticClass();
}
