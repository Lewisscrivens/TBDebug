// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/TBDebugWindow_Base.h"

#include "Widgets/TBDebugWidget_SearchBar.h"
#include "Widgets/TBDebugWidget_PropertyTable.h"

#include "TBDebugWindow_Find.generated.h"

/// @brief World search tree view to find properties and objects
/// currently in the active worlds context. 
UCLASS(Config = "TBDebugUser")
class UTBDebugWindow_Find : public UTBDebugWindow_Base
{
	GENERATED_BODY()
	
public:

	UTBDebugWindow_Find();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Re-cache the object list from WorldContextFilter & ViewType.
	void RefreshList();
	
protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void OnWorldInitialized(UWorld* InWorld) override;
	virtual void OnWorldDestroy(UWorld* InWorld) override;
	/// End UTBDebugWindow Override

private:
	
	FTBDebugObjectFilter ObjectFilter = FTBDebugObjectFilter::DefaultActorFilter;

	/// Max number of sub-objects objects we draw as expandable tree nodes in the PropertyTable.
	UPROPERTY(Config)
	int32 MaxObjectDepth = 0;

	/// Do tree nodes open based of search results.
	UPROPERTY(Config)
	bool bSearchExpandsTree = true;
	
	FTBDebugWidget_SearchBar SearchFilter;
	FTBDebugWidget_PropertyTable PropertyTable;
};
