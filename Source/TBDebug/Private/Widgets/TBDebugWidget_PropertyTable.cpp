// Copyright Lewis Scrivens. All Rights Reserved.

#include "Widgets/TBDebugWidget_PropertyTable.h"

#include <StructUtils/InstancedStruct.h>
#include <HAL/IConsoleManager.h>
#include <HAL/PlatformApplicationMisc.h>
#include <UObject/MetaData.h>
#include <UObject/Package.h>

THIRD_PARTY_INCLUDES_START
#include <imgui_internal.h>
THIRD_PARTY_INCLUDES_END

#include <Fonts/IconsFontAwesome.h>

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugPropertyLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Managers/TBDebugWatchManager.h"

static int32 MaxObjectsToBuildPerFrame = 16;
static FAutoConsoleVariableRef CVarObjectTableMaxObjectsToBuildPerFrame(
	TEXT("TB.Debug.ObjectTable.MaxObjectsToBuildPerFrame"),
	MaxObjectsToBuildPerFrame,
	TEXT("This is the max number of objects to build and populate child nodes for per frame.\n")
	TEXT("NOTE: Avoid putting this too high as it will cause frame stalling! Recommended range is 1-32.\n"),
	ECVF_Default);

static int32 MaxObjectsToSearchPerFrame = 16;
static FAutoConsoleVariableRef CVarObjectTableMaxObjectsToSearchPerFrame(
	TEXT("TB.Debug.ObjectTable.MaxObjectsToSearchPerFrame"),
	MaxObjectsToSearchPerFrame,
	TEXT("This is the max number of objects to search per frame.\n")
	TEXT("NOTE: Avoid putting this too high as it will cause frame stalling! Recommended range is 1-32.\n"),
	ECVF_Default);

#if WITH_METADATA
constexpr bool bHasMetaData = true;
constexpr ImGuiTableColumnFlags MetaDataColumnFlags = ImGuiTableColumnFlags_WidthFixed;
#else
constexpr bool bHasMetaData = false;
constexpr ImGuiTableColumnFlags MetaDataColumnFlags = ImGuiTableColumnFlags_Disabled;
#endif

FTBDebugWidget_PropertyTable::FTBDebugWidget_PropertyTable()
{
	RootNode = MakeShared<FNode>("Root", TotalNodeCount++, nullptr);
}

void FTBDebugWidget_PropertyTable::Clear()
{
	PendingDeleteNodes.Empty();
	PendingDeleteElementNodes.Empty();
	PendingObjectNodes.Empty();
	PendingSearchNodes.Empty();
	TotalNodeCount = 0;
	bSingleItem = false;

	if (RootNode.IsValid())
	{
		RootNode->RemoveChildNodes();
	}
}

bool FTBDebugWidget_PropertyTable::IsEmpty() const
{
	return !RootNode.IsValid() || !RootNode->HasChildren();
}

void FTBDebugWidget_PropertyTable::SetColumnFlags(ETBPropertyTreeColumnFlags InColumnFlags)
{
	ColumnMask = InColumnFlags;
	bColumnsPendingUpdate = true;
}

bool FTBDebugWidget_PropertyTable::IsColumnEnabled(ETBPropertyTreeColumnFlags InColumnFlags) const
{
	return EnumHasAnyFlags(ColumnMask, InColumnFlags);
}

void FTBDebugWidget_PropertyTable::OpenAllTreeNodes()
{
	SetTreeNodeState_Recursive(RootNode, true);
}

void FTBDebugWidget_PropertyTable::CloseAllTreeNodes()
{
	SetTreeNodeState_Recursive(RootNode, false);
}

void FTBDebugWidget_PropertyTable::SetTreeNodeState_Recursive(TSharedPtr<FNode> InNode, bool bOpenState)
{
	if (!InNode.IsValid() || !InNode->HasChildren())
	{
		return;
	}

	if (ShouldDrawAsTreeNode(InNode))
	{
		if (bOpenState)
		{
			InNode->Flags |= ETBPropertyTreeNodeFlags::Open;
		}
		else
		{
			InNode->RemoveFlags(ETBPropertyTreeNodeFlags::Open);
		}
	}
	
	for (TSharedPtr<FNode> ChildNode : InNode->ChildNodes)
	{
		if (ChildNode.IsValid())
		{
			SetTreeNodeState_Recursive(ChildNode, bOpenState);
		}
	}
}

void FTBDebugWidget_PropertyTable::SetObject(UObject* InObject)
{
	Clear();
	
	if (IsValid(InObject))
	{
		PendingObjectNodes.Add(FPendingObjectNode(RootNode.ToWeakPtr(), InObject));
		bSingleItem = true;
	}
}

void FTBDebugWidget_PropertyTable::SetObjects(const TArray<UObject*>& InObjects)
{
	Clear();
	
	for (int32 NodeIdx = InObjects.Num() - 1; NodeIdx >= 0; NodeIdx--)
	{
		if (!IsValid(InObjects[NodeIdx]))
		{
			continue;
		}
			
		PendingObjectNodes.Add(FPendingObjectNode(RootNode.ToWeakPtr(), InObjects[NodeIdx]));
	}
}

void FTBDebugWidget_PropertyTable::SetStruct(const UScriptStruct* InStruct, void* InStructMemory)
{
	Clear();
	
	if (!InStruct || !InStructMemory)
	{
		return;
	}
	
	const FTBStructInfo StructInfo = FTBDebugPropertyLibrary::GetStructInfo(InStruct, InStructMemory);
	for (const FProperty* const Property : StructInfo.Properties)
	{
		if (!Property)
		{
			continue;
		}
		
		AddPropertyNode(RootNode, Property, StructInfo.StructMemory);
	}
}

void FTBDebugWidget_PropertyTable::SetStructs(const UScriptStruct* InStruct, TArray<void*> InStructMemory)
{
	Clear();

	if (!InStruct)
	{
		return;
	}

	for (void* const StructMemory : InStructMemory)
	{
		if (!StructMemory)
		{
			continue;
		}

		const FTBStructInfo StructInfo = FTBDebugPropertyLibrary::GetStructInfo(InStruct, StructMemory);
		for (const FProperty* const Property : StructInfo.Properties)
		{
			if (!Property)
			{
				continue;
			}

			AddPropertyNode(RootNode, Property, StructInfo.StructMemory);
		}
	}
}

void FTBDebugWidget_PropertyTable::SetStruct(FInstancedStruct& InStruct)
{
	Clear();

	if (!InStruct.IsValid())
	{
		return;
	}
	
	for (TFieldIterator<FProperty> It(InStruct.GetScriptStruct()); It; ++It)
	{
		const FProperty* const Property = *It;
		if (!Property)
		{
			continue;
		}
			
		AddPropertyNode(RootNode, Property, InStruct.GetMutableMemory());
	}
}

void FTBDebugWidget_PropertyTable::SetStructs(TArray<FInstancedStruct>& InStructs)
{
	Clear();

	for (FInstancedStruct& InStruct : InStructs)
	{
		if (!InStruct.IsValid())
		{
			continue;
		}

		for (TFieldIterator<FProperty> It(InStruct.GetScriptStruct()); It; ++It)
		{
			const FProperty* const Property = *It;
			if (!Property)
			{
				continue;
			}
			
			AddPropertyNode(RootNode, Property, InStruct.GetMutableMemory());
		}
	}
}

void FTBDebugWidget_PropertyTable::SetProperty(const FProperty* InProperty, void* InContainer)
{
	Clear();
	
	if (InProperty && InContainer)
	{
		AddPropertyNode(RootNode, InProperty, InContainer);
	}
}

void FTBDebugWidget_PropertyTable::SetProperties(const TArray<const FProperty*>& InProperties, void* InContainer)
{
	Clear();

	for (const FProperty* const Property : InProperties)
	{
		if (!Property)
		{
			continue;
		}

		AddPropertyNode(RootNode, Property, InContainer);
	}
}

void FTBDebugWidget_PropertyTable::UpdateSearchString(const FString& InSearchString)
{
	SearchStrings.Empty();
	FString SearchString = InSearchString;
	SearchString.TrimStartAndEndInline();
	SearchString.ParseIntoArray(SearchStrings, TEXT(" "), true);
	Search();
}

void FTBDebugWidget_PropertyTable::Search()
{
	PendingSearchNodes.Empty();
	
	// Add all root nodes to the pending search list.
	for (int32 NodeIdx = RootNode->ChildNodes.Num() - 1; NodeIdx >= 0; NodeIdx--)
	{
		TSharedPtr<FNode> ChildNode = RootNode->ChildNodes[NodeIdx];
		if (!ChildNode.IsValid())
		{
			continue;
		}
		
		PendingSearchNodes.Add(ChildNode->AsWeak());
		
		// Hide nodes until they have been searched. If the search was cleared, every node is about to be shown anyway.
		if (!SearchStrings.IsEmpty())
		{
			ChildNode->Flags |= ETBPropertyTreeNodeFlags::Hidden;
		}
	}
}

void FTBDebugWidget_PropertyTable::ClearSearchString()
{
	SearchStrings.Empty();
	
	// Re-run the (now empty) search so nodes hidden by the 
	// previous search become visible again.
	Search();
}

#pragma region Tree Building Logic

bool FTBDebugWidget_PropertyTable::IsPendingBuild() const
{
	return !PendingObjectNodes.IsEmpty();
}

bool FTBDebugWidget_PropertyTable::IsPendingSearch() const
{
	return !PendingSearchNodes.IsEmpty();
}

bool FTBDebugWidget_PropertyTable::BuildNodes(bool bBuildAllNodes)
{
	if (PendingObjectNodes.IsEmpty())
	{
		return false;
	}

	if (bBuildAllNodes)
	{
		while (!PendingObjectNodes.IsEmpty())
		{
			BuildObjectNode(PendingObjectNodes.Pop());
		}
		
		return false;
	}
	
	// End tree traversal if we have reached the limit of built nodes for this frame.
	// This is a pseudo-lazy way of updating and preventing infinite loops and long frame times during tree building.
	int32 ObjectsTraversed = 0;
	while (ObjectsTraversed < MaxObjectsToBuildPerFrame && IsPendingBuild())
	{
		if (BuildObjectNode(PendingObjectNodes.Pop()))
		{
			ObjectsTraversed++;
		}
	}
	
	return true;
}

bool FTBDebugWidget_PropertyTable::BuildObjectNode(const FPendingObjectNode& InPendingNode)
{
	if (!ensureMsgf(InPendingNode.IsValid(), TEXT("Invalid node encountered during tree building!")))
	{
		return false;
	}
		
	TSharedPtr<FNode> ParentNode = InPendingNode.ParentNode.Pin();
	UObject* const Object = InPendingNode.Object.Get();
		
	const FString NodeName = InPendingNode.CustomName.IsEmpty() ? FTBDebugLibrary::GetObjectNameWithContext(Object, 
		ETBNameContextLevel::Partial) : InPendingNode.CustomName;
	
	TSharedPtr<FNode> NewNode = MakeShared<FNode>(NodeName, TotalNodeCount++, ParentNode);
	NewNode->SizeBites = Object->GetResourceSizeBytes(EResourceSizeMode::EstimatedTotal);
	NewNode->SetNodeValue(TWeakObjectPtr<UObject>(Object));
	ParentNode->AddChildNode(NewNode);
	
	PopulateObjectNode(NewNode, Object);
	
	if (!SearchStrings.IsEmpty())
	{
		PendingSearchNodes.Add(NewNode->AsWeak());
	}
	
	return true;
}

bool FTBDebugWidget_PropertyTable::SearchNodes(bool bSearchAllNodes)
{
	if (PendingSearchNodes.IsEmpty())
	{
		return false;
	}

	if (bSearchAllNodes)
	{
		for (int32 i = 0; i < PendingSearchNodes.Num(); i++)
		{
			TSharedPtr<FNode> SearchingNode = PendingSearchNodes[i].Pin();
			if (SearchingNode.IsValid())
			{
				SearchNode_Recursive(SearchingNode);
			}
		}
		
		PendingSearchNodes.Empty();
		return false;
	}

	// End tree depth search if we have reached the limit of searched objects for this frame.
	// This is a pseudo-lazy way of updating and preventing infinite loops and long frame times during tree search.
	int32 ObjectsSearched = 0;
	while (ObjectsSearched < MaxObjectsToSearchPerFrame && IsPendingSearch())
	{
		TWeakPtr<FNode> SearchingNode = PendingSearchNodes.Pop();
		if (SearchingNode.IsValid())
		{
			SearchNode_Recursive(SearchingNode.Pin());
			ObjectsSearched++;
		}
	}

	return true;
}

bool FTBDebugWidget_PropertyTable::SearchNode_Recursive(TSharedPtr<FNode> InSearchNode)
{
	// If search string is empty, show all nodes
	if (SearchStrings.IsEmpty())
	{
		if (bUpdateTreeStateOnSearch)
		{
			// Close node on search reset
			InSearchNode->RemoveFlags(ETBPropertyTreeNodeFlags::Open);
		}
		
		InSearchNode->RemoveFlags(ETBPropertyTreeNodeFlags::Hidden);
		
		for (TSharedPtr<FNode>& ChildNode : InSearchNode->ChildNodes)
		{
			UnhideAllNodes(ChildNode);
		}
		
		return true;
	}
	
	// A single object has no row of its own, so matching it would only show all of its properties.
	// This avoids the issue where in an object window the property tabs search bar doesn't work if 
	// searching something similar to the objects name.
	const bool bHasRow = !bSingleItem || InSearchNode->ParentNode.Pin() != RootNode;
	
	// Check if this node matches the search string
	bool bPassedFilter = bHasRow && PassesSearchFilter(InSearchNode->Name);
	
	// If the name does not already pass the filter, check the type.
	if (bHasRow && !bPassedFilter)
	{
		TArray<FString> TypeStrings;
		if (InSearchNode->IsObjectNode())
		{
			const UObject* const Object = InSearchNode->GetObject();
			if (IsValid(Object))
			{
				TypeStrings.Add(FTBDebugLibrary::GetClassName(Object->GetClass()));
			}
		}
		else if (InSearchNode->IsPropertyNode())
		{
			TypeStrings = GetPropertyTypeStrings(InSearchNode->GetPropertyPair());
		}
		
		bPassedFilter = PassesSearchFilters(TypeStrings);
	}
	
	// If this node matches, show all descendants
	if (bPassedFilter)
	{
		InSearchNode->RemoveFlags(ETBPropertyTreeNodeFlags::Hidden);

		for (TSharedPtr<FNode>& ChildNode : InSearchNode->ChildNodes)
		{
			UnhideAllNodes(ChildNode);
		}
		
		return true;
	}
	
 	// Recursively search children
	bool bAnyChildVisible = false;
	for (TSharedPtr<FNode>& ChildNode : InSearchNode->ChildNodes)
	{
		if (SearchNode_Recursive(ChildNode))
		{
			bAnyChildVisible = true;
		}
	}

	// The node is visible if it matches or any child is visible
	if (bAnyChildVisible)
	{
		if (bUpdateTreeStateOnSearch && ShouldDrawAsTreeNode(InSearchNode))
		{
			// Open node on search pass.
			InSearchNode->Flags |= ETBPropertyTreeNodeFlags::Open;
		}
		
		InSearchNode->RemoveFlags(ETBPropertyTreeNodeFlags::Hidden);
		return true;
	}

	if (bUpdateTreeStateOnSearch)
	{
		InSearchNode->RemoveFlags(ETBPropertyTreeNodeFlags::Open);
	}

	InSearchNode->Flags |= ETBPropertyTreeNodeFlags::Hidden;
	return false;
}

bool FTBDebugWidget_PropertyTable::PassesSearchFilter(const FString& InString)
{
	for (const FString& SearchString : SearchStrings)
	{
		if (InString.Contains(SearchString, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}

	return false;
}

bool FTBDebugWidget_PropertyTable::PassesSearchFilters(const TArray<FString>& InStrings)
{
	for (const FString& TestString : InStrings)
	{
		if (PassesSearchFilter(TestString))
		{
			return true;
		}
	}

	return false;
}

TArray<FString> FTBDebugWidget_PropertyTable::GetPropertyTypeStrings(const FPropertyPair& InPropertyPair) const
{
	const FProperty* const Property = InPropertyPair.Key;
	if (!Property)
	{
		return {};
	}

	TArray<FString> PropertyTypeStrings;
	PropertyTypeStrings.Add(Property->GetCPPType());
	
	if (Property->IsA(FStructProperty::StaticClass()))
	{
		const FStructProperty* const StructProperty = CastField<FStructProperty>(Property);
		check(StructProperty);
		
		if (StructProperty->Struct == FInstancedStruct::StaticStruct())
		{
			void* const StructMemory = StructProperty->ContainerPtrToValuePtr<void>(InPropertyPair.Value);
			if (FInstancedStruct* const InstancedStruct = static_cast<FInstancedStruct*>(StructMemory))
			{
				if (InstancedStruct->IsValid())
				{
					PropertyTypeStrings.Add(InstancedStruct->GetScriptStruct()->GetStructCPPName());
				}
			}
		}
	}
	else if (Property->IsA(FArrayProperty::StaticClass()))
	{
		const FArrayProperty* const ArrayProperty = CastField<FArrayProperty>(Property);
		check(ArrayProperty);
		check(ArrayProperty->Inner);
		PropertyTypeStrings.Add(ArrayProperty->Inner->GetCPPType());
	}
	else if (Property->IsA(FSetProperty::StaticClass()))
	{
		const FSetProperty* const SetProperty = CastField<FSetProperty>(Property);
		check(SetProperty);
		check(SetProperty->ElementProp);
		PropertyTypeStrings.Add(SetProperty->ElementProp->GetCPPType());
	}
	else if (Property->IsA(FMapProperty::StaticClass()))
	{
		const FMapProperty* const MapProperty = CastField<FMapProperty>(Property);
		check(MapProperty);
		check(MapProperty->KeyProp);
		check(MapProperty->ValueProp);
		PropertyTypeStrings.Add(MapProperty->KeyProp->GetCPPType());
		PropertyTypeStrings.Add(MapProperty->ValueProp->GetCPPType());
	}

	return PropertyTypeStrings;
}

void FTBDebugWidget_PropertyTable::UnhideAllNodes(TSharedPtr<FNode> InNode)
{
	if (!InNode.IsValid())
	{
		return;
	}

	InNode->RemoveFlags(ETBPropertyTreeNodeFlags::Open);
	InNode->RemoveFlags(ETBPropertyTreeNodeFlags::Hidden);
	
	for (TSharedPtr<FNode>& Child : InNode->ChildNodes)
	{
		UnhideAllNodes(Child);
	}
}

void FTBDebugWidget_PropertyTable::PopulateNode_Recursive(TSharedPtr<FNode> InNode, TArray<const FProperty*>& Properties, void* InContainer)
{
	if (!ensureAlwaysMsgf(InNode.IsValid(), TEXT("Trying to populate invalid node!")))
	{
		return;
	}
	
	Properties.Sort([] (const FProperty& First, const FProperty& Second)
	{
		return First.GetName() < Second.GetName();
	});
	
	for (const FProperty* const Property : Properties)
	{
		if (!Property)
		{
			continue;
		}

		AddPropertyNode(InNode, Property, InContainer);
	}
	
	InNode->Flags |= ETBPropertyTreeNodeFlags::Populated;
}

TSharedPtr<FTBDebugWidget_PropertyTable::FNode> FTBDebugWidget_PropertyTable::AddPropertyNode(TSharedPtr<FNode> InParentNode, const FProperty* Property, void* InContainer, const FString& InCustomName)
{
	const FString PropertyName = InCustomName.IsEmpty() ? FTBDebugPropertyLibrary::GetPropertyDisplayName(Property) : InCustomName;
	
	// Don't traverse into object nodes if we are an element within the array.
	// I could support this, BUT I prefer to have the dropdown menu within the array as the tree view can get messy at that level.
	if (!bListScope)
	{
		if (Property->IsA(FObjectProperty::StaticClass()) && !Property->IsA(FClassProperty::StaticClass()))
		{
			const FObjectProperty* const ObjectProperty = CastField<FObjectProperty>(Property);
			check(ObjectProperty);

			// If we have not yet reached the object max tree depth, create tree node for the object and its subproperties.
			// Otherwise, render the object as a regular property.
			if (InParentNode->Depth <= MaxObjectDepth)
			{
				if (UObject* const SubObject = GetValid(ObjectProperty->GetPropertyValue_InContainer(InContainer)))
				{
					if (!SubObject->IsAsset())
					{
						// Mark object child nodes as pending tree build.
						PendingObjectNodes.AddUnique(FPendingObjectNode(InParentNode.ToWeakPtr(), SubObject, PropertyName));
						return nullptr;
					}
				}
			}
		}
	}
	
	const uint32 TreeID = CanBeTreeNode(Property) ? TotalNodeCount++ : 0;
	TSharedPtr<FNode> NewNode = MakeShared<FNode>(PropertyName, TreeID, InParentNode);
	NewNode->SetNodeValue(FPropertyPair(Property, InContainer));
	NewNode->SizeBites = Property->GetSize();
	InParentNode->AddChildNode(NewNode);
	
	if (const FStructProperty* const StructProperty = CastField<FStructProperty>(Property))
	{
		NewNode->Flags |= ETBPropertyTreeNodeFlags::Struct;
		PopulateStructNode(NewNode, StructProperty, InContainer);
	}
	else if (const FArrayProperty* const ArrayProperty = CastField<FArrayProperty>(Property))
	{
		NewNode->Flags |= ETBPropertyTreeNodeFlags::Array;
		PopulateArrayNode(NewNode, ArrayProperty, InContainer);
	}
	else if (const FSetProperty* const SetProperty = CastField<FSetProperty>(Property))
	{
		NewNode->Flags |= ETBPropertyTreeNodeFlags::Set;
		PopulateSetNode(NewNode, SetProperty, InContainer);
	}
	else if (const FMapProperty* const MapProperty = CastField<FMapProperty>(Property))
	{
		NewNode->Flags |= ETBPropertyTreeNodeFlags::Map;
		PopulateMapNode(NewNode, MapProperty, InContainer);
	}

	NewNode->LayoutSignature = GetLayoutSignature(*NewNode);
	return NewNode;
}

TSharedPtr<FTBDebugWidget_PropertyTable::FNode> FTBDebugWidget_PropertyTable::AddDecorativeNode(TSharedPtr<FNode> InParentNode, const FString& InName)
{
	TSharedPtr<FNode> NewNode = MakeShared<FNode>(InName, TotalNodeCount++, InParentNode);
	NewNode->Flags |= ETBPropertyTreeNodeFlags::Decorative;
	InParentNode->AddChildNode(NewNode);
	return NewNode;
}

void FTBDebugWidget_PropertyTable::DeleteNode(TSharedPtr<FNode> InNode)
{
	if (!InNode.IsValid())
	{
		return;
	}

	if (bDrawingTree)
	{
		PendingDeleteNodes.AddUnique(InNode);
	}
	else
	{
		InNode->DeleteNode();
	}
}

void FTBDebugWidget_PropertyTable::PopulateObjectNode(TSharedPtr<FNode> InNode, UObject* InObject)
{
	if (!ensureMsgf(IsValid(InObject), TEXT("Trying to populate invalid object node?!")))
	{
		return;
	}
	
	UClass* const ObjectClass = InObject->GetClass();
	if (!ensureAlwaysMsgf(IsValid(ObjectClass), TEXT("Object has invalid class?!")))
	{
		return;
	}
	
	TArray<const FProperty*> Properties;
	for (TFieldIterator<FProperty> It(ObjectClass); It; ++It)
	{
		FProperty* const Property = *It;
		if (!Property)
		{
			continue;
		}

		Properties.Add(Property);
	}

	PopulateNode_Recursive(InNode, Properties, InObject);
}

void FTBDebugWidget_PropertyTable::PopulateStructNode(TSharedPtr<FNode> InNode, const FStructProperty* InStructProperty, void* InContainer)
{
	if (!ensureMsgf(InStructProperty, TEXT("Trying to populate invalid struct node?!")))
	{
		return;
	}
	
	if (!IsValid(InStructProperty->Struct))
	{
		return;
	}

	FTBStructInfo StructInfo = FTBDebugPropertyLibrary::GetStructInfo(InStructProperty, InContainer);
	if (StructInfo.IsValid() && !StructInfo.Properties.IsEmpty())
	{
		PopulateNode_Recursive(InNode, StructInfo.Properties, StructInfo.StructMemory);
	}
}

void FTBDebugWidget_PropertyTable::PopulateArrayNode(TSharedPtr<FNode> InNode, const FArrayProperty* InArrayProperty, void* InContainer)
{
	if (!ensureMsgf(InArrayProperty, TEXT("Trying to populate invalid array node?!")))
	{
		return;
	}
	
	check(InArrayProperty->Inner);
	FScriptArrayHelper ArrayHelper = FScriptArrayHelper(InArrayProperty, InArrayProperty->ContainerPtrToValuePtr<void>(InContainer));
	if (ArrayHelper.Num() <= 0)
	{
		return;
	}

	TGuardValue<bool> ListScope(bListScope, true);

	for (int32 i = 0; i < ArrayHelper.Num(); i++)
	{
		if (!ArrayHelper.IsValidIndex(i))
		{
			continue;
		}
		
		void* const ValuePtr = ArrayHelper.GetRawPtr(i);
		check(ValuePtr);
		
		const FString ElementName = FString::Printf(TEXT("Index [%i]"), i);
		TSharedPtr<FNode> ElementNode = AddPropertyNode(InNode, InArrayProperty->Inner, ValuePtr, ElementName);
		ElementNode->Flags |= ETBPropertyTreeNodeFlags::ListElement;
	}
}

void FTBDebugWidget_PropertyTable::PopulateSetNode(TSharedPtr<FNode> InNode, const FSetProperty* InSetProperty, void* InContainer)
{
	if (!ensureMsgf(InSetProperty, TEXT("Trying to populate invalid set node?!")))
	{
		return;
	}
	
	check(InSetProperty->ElementProp);
	FScriptSetHelper SetHelper = FScriptSetHelper(InSetProperty, InSetProperty->ContainerPtrToValuePtr<void>(InContainer));
	if (SetHelper.Num() <= 0)
	{
		return;
	}

	TGuardValue<bool> ListScope(bListScope, true);

	for (FScriptSetHelper::FIterator It = SetHelper.CreateIterator(); It; ++It)
	{
		void* const ElementPtr = SetHelper.GetElementPtr(It);
		check(ElementPtr);
		
		const FString ElementName = FString::Printf(TEXT("Index [%i]"), It.GetLogicalIndex());
		TSharedPtr<FNode> ElementNode = AddPropertyNode(InNode, InSetProperty->ElementProp, ElementPtr, ElementName);
		ElementNode->Flags |= ETBPropertyTreeNodeFlags::ListElement;
	}
}

void FTBDebugWidget_PropertyTable::PopulateMapNode(TSharedPtr<FNode> InNode, const FMapProperty* InMapProperty, void* InContainer)
{
	if (!ensureMsgf(InMapProperty, TEXT("Trying to populate invalid map node?!")))
	{
		return;
	}
	
	check(InMapProperty->KeyProp);
	check(InMapProperty->ValueProp);
	FScriptMapHelper MapHelper = FScriptMapHelper(InMapProperty, InMapProperty->ContainerPtrToValuePtr<void>(InContainer));
	if (MapHelper.Num() <= 0)
	{
		return;
	}

	TGuardValue<bool> ListScope(bListScope, true);
	
	for (FScriptMapHelper::FIterator It = MapHelper.CreateIterator(); It; ++It)
	{
		void* const PairPtr = MapHelper.GetPairPtr(It);
		check(PairPtr);

		const FString ElementName = FString::Printf(TEXT("Index [%i]"), It.GetLogicalIndex());
		TSharedPtr<FNode> IndexNode = AddDecorativeNode(InNode, ElementName);
		IndexNode->Flags |= ETBPropertyTreeNodeFlags::ListElement;
		
		AddPropertyNode(IndexNode, InMapProperty->KeyProp, PairPtr, "Key");
		AddPropertyNode(IndexNode, InMapProperty->ValueProp, PairPtr, "Value");
	}
}

void FTBDebugWidget_PropertyTable::RepopulateNode(TSharedPtr<FNode> InNode)
{
	if (!InNode.IsValid() || !InNode->IsPropertyNode())
	{
		return;
	}

	const FPropertyPair PropertyPair = InNode->GetPropertyPair();
	if (!PropertyPair.Key || !PropertyPair.Value)
	{
		return;
	}

	InNode->RemoveChildNodes();

	// List elements are cached without their object sub-trees, so do the same when re-caching one of them.
	bool bInListElement = false;
	for (TSharedPtr<FNode> Node = InNode; Node.IsValid(); Node = Node->ParentNode.Pin())
	{
		if (Node->HasFlags(ETBPropertyTreeNodeFlags::ListElement))
		{
			bInListElement = true;
			break;
		}
	}

	TGuardValue<bool> ListScope(bListScope, bListScope || bInListElement);

	if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Struct))
	{
		PopulateStructNode(InNode, CastField<FStructProperty>(PropertyPair.Key), PropertyPair.Value);
	}
	else if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Array))
	{
		PopulateArrayNode(InNode, CastField<FArrayProperty>(PropertyPair.Key), PropertyPair.Value);
	}
	else if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Set))
	{
		PopulateSetNode(InNode, CastField<FSetProperty>(PropertyPair.Key), PropertyPair.Value);
	}
	else if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Map))
	{
		PopulateMapNode(InNode, CastField<FMapProperty>(PropertyPair.Key), PropertyPair.Value);
	}

	InNode->LayoutSignature = GetLayoutSignature(*InNode);
}

void FTBDebugWidget_PropertyTable::ValidateNode(TSharedPtr<FNode> InNode)
{
	if (!InNode.IsValid() || !InNode->IsPropertyNode())
	{
		return;
	}

	if (!InNode->HasAnyFlags(ETBPropertyTreeNodeFlags::Struct | ETBPropertyTreeNodeFlags::Array | ETBPropertyTreeNodeFlags::Set | ETBPropertyTreeNodeFlags::Map))
	{
		return;
	}

	// The parent of this node has already been checked, so the memory it's stored in is safe to read.
	if (GetLayoutSignature(*InNode) != InNode->LayoutSignature)
	{
		RepopulateNode(InNode);
	}
}

uint32 FTBDebugWidget_PropertyTable::GetLayoutSignature(const FNode& InNode)
{
	const FPropertyPair* const PropertyPair = InNode.NodeValue.TryGet<FPropertyPair>();
	if (!PropertyPair || !PropertyPair->Key || !PropertyPair->Value)
	{
		return 0;
	}

	const FProperty* const Property = PropertyPair->Key;
	void* const Container = PropertyPair->Value;

	if (const FArrayProperty* const ArrayProperty = CastField<FArrayProperty>(Property))
	{
		// Check if the array was reallocated, or if elements were added or removed.
		FScriptArrayHelper ArrayHelper = FScriptArrayHelper(ArrayProperty, ArrayProperty->ContainerPtrToValuePtr<void>(Container));
		const void* const DataPtr = ArrayHelper.Num() > 0 ? ArrayHelper.GetRawPtr(0) : nullptr;
		return HashCombine(GetTypeHash(ArrayHelper.Num()), PointerHash(DataPtr));
	}

	if (const FSetProperty* const SetProperty = CastField<FSetProperty>(Property))
	{
		// Sets and maps can have gaps between their elements, so we also need to check which slots are in use.
		FScriptSetHelper SetHelper = FScriptSetHelper(SetProperty, SetProperty->ContainerPtrToValuePtr<void>(Container));
		uint32 Signature = HashCombine(GetTypeHash(SetHelper.Num()), GetTypeHash(SetHelper.GetMaxIndex()));
		for (FScriptSetHelper::FIterator It = SetHelper.CreateIterator(); It; ++It)
		{
			Signature = HashCombine(Signature, PointerHash(SetHelper.GetElementPtr(It)));
		}

		return Signature;
	}

	if (const FMapProperty* const MapProperty = CastField<FMapProperty>(Property))
	{
		FScriptMapHelper MapHelper = FScriptMapHelper(MapProperty, MapProperty->ContainerPtrToValuePtr<void>(Container));
		uint32 Signature = HashCombine(GetTypeHash(MapHelper.Num()), GetTypeHash(MapHelper.GetMaxIndex()));
		for (FScriptMapHelper::FIterator It = MapHelper.CreateIterator(); It; ++It)
		{
			Signature = HashCombine(Signature, PointerHash(MapHelper.GetPairPtr(It)));
		}

		return Signature;
	}

	if (const FStructProperty* const StructProperty = CastField<FStructProperty>(Property))
	{
		// Only instanced structs can change what they hold. Any other struct moves with its owner.
		if (StructProperty->Struct == FInstancedStruct::StaticStruct())
		{
			const FInstancedStruct* const InstancedStruct = StructProperty->ContainerPtrToValuePtr<FInstancedStruct>(Container);
			return HashCombine(PointerHash(InstancedStruct->GetScriptStruct()), PointerHash(InstancedStruct->GetMemory()));
		}
	}

	return 0;
}

void FTBDebugWidget_PropertyTable::FNode::AddChildNode(TSharedPtr<FNode> InChildNode)
{
	if (InChildNode.IsValid())
	{
		InChildNode->ParentNode = AsShared().ToWeakPtr();
		ChildNodes.Add(InChildNode);
	}
}

void FTBDebugWidget_PropertyTable::FNode::RemoveChildNode(TSharedPtr<FNode> InChildNode)
{
	if (!InChildNode.IsValid())
	{
		return;
	}

	ChildNodes.Remove(InChildNode);
}

void FTBDebugWidget_PropertyTable::FNode::RemoveChildNodes()
{
	ChildNodes.Reset();
}

void FTBDebugWidget_PropertyTable::FNode::DeleteNode()
{
	if (TSharedPtr<FNode> PinnedParent = ParentNode.Pin())
	{
		PinnedParent->RemoveChildNode(AsShared());
	}
}

TSharedPtr<FTBDebugWidget_PropertyTable::FNode> FTBDebugWidget_PropertyTable::FNode::GetOutermostNode()
{
	TSharedPtr<FNode> Node = AsShared();
	while (Node.IsValid() && Node->ParentNode.IsValid())
	{
		Node = Node->ParentNode.Pin();
	}

	return Node;
}

bool FTBDebugWidget_PropertyTable::FPendingObjectNode::IsValid() const
{
	return ParentNode.IsValid() && Object.IsValid();
}

#pragma endregion

#pragma region Draw Logic

void FTBDebugWidget_PropertyTable::Draw(bool bBuildDuringDraw)
{
	TGuardValue<bool> DrawScope(bDrawingTree, true);
	
	// If we have pending nodes to be built, start building tree nodes for this frame.
	if (bBuildDuringDraw && IsPendingBuild())
	{
		BuildNodes();
	}

	if (IsPendingSearch())
	{
		SearchNodes();
	}
	
	if (IsEmpty())
	{
		ImGui::Text("No objects found...");
		return;
	}
	
	constexpr ImGuiTableFlags TableFlags = ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_PadOuterX 
		| ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Hideable;
	
	if (ImGui::BeginTable("##FindTable", 5, TableFlags))
	{
		// TableSetColumnEnabled does nothing on the first frame of a new table, so set the starting columns using a flag.
		auto GetColumnFlags = [this] (ETBPropertyTreeColumnFlags InColumn, ImGuiTableColumnFlags InFlags)
		{
			return IsColumnEnabled(InColumn) ? InFlags : InFlags | ImGuiTableColumnFlags_DefaultHide;
		};

		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide);
		ImGui::TableSetupColumn("Type", GetColumnFlags(ETBPropertyTreeColumnFlags::Type, ImGuiTableColumnFlags_WidthStretch));
		ImGui::TableSetupColumn("Value", GetColumnFlags(ETBPropertyTreeColumnFlags::Value, ImGuiTableColumnFlags_WidthStretch));
		ImGui::TableSetupColumn("Meta Data", GetColumnFlags(ETBPropertyTreeColumnFlags::MetaData, MetaDataColumnFlags));
		ImGui::TableSetupColumn("Size", GetColumnFlags(ETBPropertyTreeColumnFlags::Size, ImGuiTableColumnFlags_WidthFixed));

		if (bColumnsPendingUpdate)
		{
			ImGui::TableSetColumnEnabled(1, EnumHasAllFlags(ColumnMask, ETBPropertyTreeColumnFlags::Type));
			ImGui::TableSetColumnEnabled(2, EnumHasAllFlags(ColumnMask, ETBPropertyTreeColumnFlags::Value));
			ImGui::TableSetColumnEnabled(3, bHasMetaData && EnumHasAllFlags(ColumnMask, ETBPropertyTreeColumnFlags::MetaData));
			ImGui::TableSetColumnEnabled(4, EnumHasAllFlags(ColumnMask, ETBPropertyTreeColumnFlags::Size));
			bColumnsPendingUpdate = false;
		}
		
		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableHeadersRow(); 
		DrawTableRows();
		
		ImGui::EndTable();
	}

	// Removing an element moves the memory used by the rows after it, so wait until every row has been drawn.
	if (!PendingDeleteElementNodes.IsEmpty())
	{
		for (TSharedPtr<FNode> Node : PendingDeleteElementNodes)
		{
			if (Node.IsValid() && Node->ParentNode.IsValid())
			{
				DeleteElementProperty(Node);
			}
		}

		PendingDeleteElementNodes.Reset();
	}

	if (!PendingDeleteNodes.IsEmpty())
	{
		for (TSharedPtr<FNode> Node : PendingDeleteNodes)
		{
			if (Node.IsValid())
			{
				Node->DeleteNode();
			}
		}

		PendingDeleteNodes.Reset();
	}
}

void FTBDebugWidget_PropertyTable::DrawTableRows()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(FTBDebugWidget_PropertyTable_DrawTableRows)

	// When viewing a single object, skip its row and start from its properties.
	const TSharedPtr<FNode> StartNode = bSingleItem ? RootNode->ChildNodes[0] : RootNode;
	if (!StartNode.IsValid())
	{
		return;
	}

	DrawStack.Reset();
	DrawStack.Add({ .ParentNode = StartNode, .ChildIdx = 0 });
	
	// We don't know the row count yet, since it depends on which tree nodes are open.
	// Start the clipper with INT_MAX, then give it the real count once we have gone through every node.
	ImGuiListClipper Clipper;
	Clipper.Begin(INT_MAX);
	while (Clipper.Step())
	{
		// Data views take up several rows, so the last one drawn could reach into this range.
		if (Clipper.UserIndex > Clipper.DisplayStart)
		{
			Clipper.SeekCursorForItem(Clipper.UserIndex);
		}

		while (Clipper.UserIndex < Clipper.DisplayEnd && !DrawStack.IsEmpty())
		{
			DrawNextNode(Clipper);
		}
	}

	// Go through the rest of the tree without drawing it, so that the scrollbar covers the whole table.
	// The clipper has ended here, so DisplayStart and DisplayEnd are both INT_MAX.
	while (!DrawStack.IsEmpty())
	{
		DrawNextNode(Clipper);
	}

	Clipper.SeekCursorForItem(Clipper.UserIndex);
}

void FTBDebugWidget_PropertyTable::DrawNextNode(ImGuiListClipper& Clipper)
{
	FDrawLevel& Level = DrawStack.Last();

	// Draw the data view in place of the struct's properties.
	const bool bDataView = HasDataView(Level.ParentNode) && !Level.ParentNode->HasFlags(ETBPropertyTreeNodeFlags::PropertyView);
	const int32 NumChildren = bDataView ? 1 : Level.ParentNode->ChildNodes.Num();
	if (Level.ChildIdx >= NumChildren)
	{
		// There are no more children on this level, so go back up to the parent.
		DrawStack.Pop();

		// The first level doesn't have a tree node to close.
		if (!DrawStack.IsEmpty())
		{
			ImGui::TreePop();
			ImGui::PopID();
		}

		return;
	}

	if (bDataView)
	{
		++Level.ChildIdx;
		DrawDataView(Level.ParentNode, Clipper);
		return;
	}

	const TSharedPtr<FNode> Node = Level.ParentNode->ChildNodes[Level.ChildIdx++];
	if (!Node.IsValid() || Node->HasAnyFlags(ETBPropertyTreeNodeFlags::Hidden))
	{
		return;
	}

	// If the object has been destroyed, remove its row and everything beneath it.
	// Check every row for this, as an object's row can be out of view while its properties are still being drawn.
	if (Node->IsObjectNode() && !IsValid(Node->GetObject()))
	{
		DeleteNode(Node);
		return;
	}

	const bool bIsRowVisible = Clipper.UserIndex >= Clipper.DisplayStart && Clipper.UserIndex < Clipper.DisplayEnd;
	Clipper.UserIndex++;

	// Rows cache the address of their value, so re-cache any node whose memory has moved before drawing it.
	// Closed nodes that are out of view can wait until they're needed.
	if (bIsRowVisible || Node->HasFlags(ETBPropertyTreeNodeFlags::Open))
	{
		ValidateNode(Node);
	}

	if (!ShouldDrawAsTreeNode(Node))
	{
		if (bIsRowVisible)
		{
			ImGui::TableNextRowFirstColumn();
			ImGui::TableSetBgColorByDepth();
			DrawPropertyNode(Node);
		}

		return;
	}

	// Keep the tree node's ID pushed for its children, even if the row itself is clipped.
	// Otherwise, the IDs of the children would change while scrolling.
	ImGui::PushID(Node->TreeID);

	bool bTreeNodeOpen = false;
	if (bIsRowVisible)
	{
		ImGui::TableNextRowFirstColumn();
		ImGui::TableSetBgColorByDepth();
		
		UpdateTreeNodeState(Node);
		bTreeNodeOpen = DrawTreeNode(Node);
		UpdateTreeImGuiState(Node);
	}
	else if (Node->HasFlags(ETBPropertyTreeNodeFlags::Open))
	{
		// This row is clipped, so push the same indent and ID that the tree node would have.
		ImGui::TreePush(TCHAR_TO_UTF8(*Node->Name));
		bTreeNodeOpen = true;
	}

	if (bTreeNodeOpen)
	{
		DrawStack.Add({ .ParentNode = Node, .ChildIdx = 0 });
	}
	else
	{
		ImGui::PopID();
	}
}

bool FTBDebugWidget_PropertyTable::DrawTreeNode(TSharedPtr<FNode> InNode)
{
	if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Decorative))
	{
		return DrawDecorativeTreeNode(InNode);
	}
	
	if (InNode->IsObjectNode())
	{
		return DrawObjectTreeNode(InNode);
	}
	
	const FPropertyPair& PropertyPair = InNode->GetPropertyPair();
	const FProperty* const Property = PropertyPair.Key;
	void* const ContainerMemory = PropertyPair.Value;
	if (!Property || !ContainerMemory)
	{
		InvalidateNode(InNode);
		return false;
	}
	
	if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Struct))
	{
		return DrawStructTreeNode(InNode, PropertyPair);
	}

	if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Array))
	{
		return DrawArrayTreeNode(InNode, PropertyPair);
	}

	if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Set))
	{
		return DrawSetTreeNode(InNode, PropertyPair);
	}

	if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Map))
	{
		return DrawMapTreeNode(InNode, PropertyPair);
	}

	return false;
}

bool FTBDebugWidget_PropertyTable::DrawObjectTreeNode(TSharedPtr<FNode> InNode)
{
	UObject* const Object = InNode->GetObject();
	if (!IsValid(Object))
	{
		InvalidateNode(InNode);
		return false;
	}
	
	ImGui::SetNextItemStorageID(InNode->TreeID);
	ImGui::AlignTextToFramePadding();
	const bool bObjectNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_UTF8(*InNode->Name), ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAllColumns);

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Open"))
		{
			FTBDebugLibrary::OpenObjectWindow(Object, bReadOnlyMode);
		}
		
		ImGui::HoveredTooltip("Open an object window for this object.");
		
		if (ImGui::Selectable("Copy Path"))
		{
			FPlatformApplicationMisc::ClipboardCopy(*Object->GetPathName());
		}
		
		ImGui::HoveredTooltip("Copy the path of this object to the clipboard.");
		
		ImGui::EndPopup();
	}
	
	if (ImGui::TableNextColumn())
	{
		ImGui::TextAligned(TCHAR_TO_UTF8(*FTBDebugLibrary::GetClassName(Object->GetClass())));
	}
	
	if (ImGui::TableNextColumn())
	{
		if (InNode->HasFlags(ETBPropertyTreeNodeFlags::ListElement))
		{
			DrawElementNode(InNode, FString::Printf(TEXT("[%i]"), InNode->NumChildren()));
		}
		else
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadOnlyMode);
			ImGui::TextAligned("[%i]", InNode->NumChildren());
		}
	}

	if (ImGui::TableNextColumn())
	{
#if WITH_METADATA
		DrawObjectMetaData(Object);
#endif
	}
	
	if (ImGui::TableNextColumn())
	{
		ImGui::AlignTextToFramePadding();
		FTBDebugWidgetLibrary::DrawMemoryText(InNode->SizeBites);
	}
	
	return bObjectNodeOpen;
}

bool FTBDebugWidget_PropertyTable::DrawDecorativeTreeNode(TSharedPtr<FNode> InNode)
{
	ImGui::SetNextItemStorageID(InNode->TreeID);
	ImGui::AlignTextToFramePadding();
	
	const bool bTreeNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_UTF8(*InNode->Name), ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAllColumns);
	
	ImGui::TableNextColumn();
	ImGui::TableNextColumn();
	if (InNode->HasFlags(ETBPropertyTreeNodeFlags::ListElement))
	{
		DrawElementNode(InNode, FString::Printf(TEXT("[%i]"), InNode->NumChildren()));
	}
	else
	{
		IMGUI_DISABLE_CONDITION_SCOPE(bReadOnlyMode);
		ImGui::TextAligned("[%i]", InNode->NumChildren());
	}

	return bTreeNodeOpen;
}

bool FTBDebugWidget_PropertyTable::DrawStructTreeNode(TSharedPtr<FNode> InNode, const FPropertyPair& InPropertyPair)
{
	const FStructProperty* const StructProperty = CastField<FStructProperty>(InPropertyPair.Key);
	check(StructProperty);
	
	const FTBStructInfo StructInfo = FTBDebugPropertyLibrary::GetStructInfo(StructProperty, InPropertyPair.Value);
	if (!StructInfo.IsValid())
	{
		InvalidateNode(InNode);
		return false;
	}
	
	ImGui::SetNextItemStorageID(InNode->TreeID);
	ImGui::AlignTextToFramePadding();
	const bool bStructNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_UTF8(*InNode->Name), ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAllColumns);

	if (ImGui::BeginPopupContextItem())
	{
		if (HasDataView(InNode))
		{
			const bool bPropertyView = InNode->HasFlags(ETBPropertyTreeNodeFlags::PropertyView);
			if (ImGui::Selectable(bPropertyView ? "Data View" : "Property View"))
			{
				InNode->Flags ^= ETBPropertyTreeNodeFlags::PropertyView;
			}

			ImGui::HoveredTooltip("%s", bPropertyView ? "Show custom visualization for this struct data." : "Show the properties of the struct.");
		}

		DrawWatchMenuItem(InNode);

		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadOnlyMode);

			if (ImGui::Selectable("Clear Value"))
			{
				if (StructProperty->Struct == FInstancedStruct::StaticStruct())
				{
					// In the case we're dealing with an instanced struct, we want to clear the instance structs data entirely.
					StructProperty->Struct->DestroyStruct(StructProperty->ContainerPtrToValuePtr<void>(InPropertyPair.Value));
					StructProperty->Struct->InitializeDefaultValue(static_cast<uint8*>(StructProperty->ContainerPtrToValuePtr<void>(InPropertyPair.Value)));

					// When we clear an instanced struct, we can be sure that all children got invalidated.
					InNode->RemoveChildNodes();
				}
				else
				{
					StructInfo.StructType->DestroyStruct(StructInfo.StructMemory);
					StructInfo.StructType->InitializeDefaultValue(static_cast<uint8*>(StructInfo.StructMemory));
				}
			}
		}

		ImGui::EndPopup();
	}
	
	ImGui::TableNextColumn();
	ImGui::TextAligned(TCHAR_TO_UTF8(*StructInfo.StructType->GetStructCPPName()));

	ImGui::TableNextColumn();
	ImGui::SetNextItemSpan();
	if (InNode->HasFlags(ETBPropertyTreeNodeFlags::ListElement))
	{
		if (FTBDebugPropertyLibrary::StructSupportsInlineView(StructInfo.StructType))
		{
			DrawElementPropertyNode(InNode, InPropertyPair);
		}
		else
		{
			DrawElementNode(InNode, FString::Printf(TEXT("[%i]"), InNode->NumChildren()));
		}
	}
	else
	{
		if (FTBDebugPropertyLibrary::StructSupportsInlineView(StructInfo.StructType))
		{
			if (FTBDebugPropertyLibrary::DrawStructProperty(StructProperty, InPropertyPair.Value, bReadOnlyMode))
			{
				RehashOwningLists(InNode);
			}
		}
		else
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadOnlyMode);
			ImGui::TextAligned("[%i]", InNode->NumChildren());
		}
	}

	ImGui::TableNextColumn();
#if WITH_METADATA
	DrawPropertyMetaData(StructProperty);
#endif
	
	ImGui::TableNextColumn();
	ImGui::AlignTextToFramePadding();
	FTBDebugWidgetLibrary::DrawMemoryText(InNode->SizeBites);
	
	return bStructNodeOpen;
}

bool FTBDebugWidget_PropertyTable::DrawArrayTreeNode(TSharedPtr<FNode> InNode, const FPropertyPair& InPropertyPair)
{
	const FArrayProperty* const ArrayProperty = CastField<FArrayProperty>(InPropertyPair.Key);
	check(ArrayProperty);
	check(ArrayProperty->Inner);

	if (IsUnsupportedElementType(ArrayProperty->Inner))
	{
		ImGui::TextAligned("Unsupported Element Type!");
		return false;
	}
	
	FScriptArrayHelper ArrayHelper = FScriptArrayHelper(ArrayProperty, ArrayProperty->ContainerPtrToValuePtr<void>(InPropertyPair.Value));
	
	ImGui::SetNextItemStorageID(InNode->TreeID);
	ImGui::AlignTextToFramePadding();
	const bool bArrayNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_UTF8(*InNode->Name), ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAllColumns);
	
	ImGui::TableNextColumn();
	ImGui::TextAligned(TCHAR_TO_UTF8(*FString::Printf(TEXT("TArray<%s>"), *ArrayProperty->Inner->GetCPPType())));
		
	ImGui::TableNextColumn();
	ImGui::SetNextItemSpan();
	FTBDebugWidgetLibrary::DrawArrayControls(ArrayHelper, bReadOnlyMode);

	// If the array has changed from our current cached state, re-populate it immediately during this step.
	if (ArrayHelper.Num() != InNode->NumChildren())
	{
		RepopulateNode(InNode);
	}
	
	ImGui::TableNextColumn();
#if WITH_METADATA
	DrawPropertyMetaData(ArrayProperty);
#endif

	ImGui::TableNextColumn();
	ImGui::AlignTextToFramePadding();
	FTBDebugWidgetLibrary::DrawMemoryText(InNode->SizeBites);

	return bArrayNodeOpen;
}

bool FTBDebugWidget_PropertyTable::DrawSetTreeNode(TSharedPtr<FNode> InNode, const FPropertyPair& InPropertyPair)
{
	const FSetProperty* const SetProperty = CastField<FSetProperty>(InPropertyPair.Key);
	check(SetProperty);
	check(SetProperty->ElementProp);

	if (IsUnsupportedElementType(SetProperty->ElementProp))
	{
		ImGui::TextAligned("Unsupported Element Type!");
		return false;
	}

	FScriptSetHelper SetHelper = FScriptSetHelper(SetProperty, SetProperty->ContainerPtrToValuePtr<void>(InPropertyPair.Value));
	
	ImGui::SetNextItemStorageID(InNode->TreeID);
	ImGui::AlignTextToFramePadding();
	const bool bSetNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_UTF8(*InNode->Name), ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAllColumns);
	
	ImGui::TableNextColumn();
	ImGui::TextAligned(TCHAR_TO_UTF8(*FString::Printf(TEXT("TSet<%s>"), *SetProperty->ElementProp->GetCPPType())));
		
	ImGui::TableNextColumn();
	ImGui::SetNextItemSpan();
	FTBDebugWidgetLibrary::DrawSetControls(SetHelper, bReadOnlyMode);

	// If the set has changed from our current cached state, re-populate it immediately during this step.
	if (SetHelper.Num() != InNode->NumChildren())
	{
		RepopulateNode(InNode);
	}
	
	ImGui::TableNextColumn();
#if WITH_METADATA
	DrawPropertyMetaData(SetProperty);
#endif

	ImGui::TableNextColumn();
	ImGui::AlignTextToFramePadding();
	FTBDebugWidgetLibrary::DrawMemoryText(InNode->SizeBites);

	return bSetNodeOpen;
}

bool FTBDebugWidget_PropertyTable::DrawMapTreeNode(TSharedPtr<FNode> InNode, const FPropertyPair& InPropertyPair)
{
	const FMapProperty* const MapProperty = CastField<FMapProperty>(InPropertyPair.Key);
	check(MapProperty);
	check(MapProperty->KeyProp);
	check(MapProperty->ValueProp);

	if (IsUnsupportedElementType(MapProperty->KeyProp) || IsUnsupportedElementType(MapProperty->ValueProp))
	{
		ImGui::TextAligned("Unsupported Key/Value Type!");
		return false;
	}

	FScriptMapHelper MapHelper = FScriptMapHelper(MapProperty, MapProperty->ContainerPtrToValuePtr<void>(InPropertyPair.Value));
	
	ImGui::SetNextItemStorageID(InNode->TreeID);
	ImGui::AlignTextToFramePadding();
	const bool bMapNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_UTF8(*InNode->Name), ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAllColumns);
	
	ImGui::TableNextColumn();
	ImGui::TextAligned(TCHAR_TO_UTF8(*FString::Printf(TEXT("TMap<%s, %s>"), *MapProperty->KeyProp->GetCPPType(),
		*MapProperty->ValueProp->GetCPPType())));

	ImGui::TableNextColumn();
	ImGui::SetNextItemSpan();
	FTBDebugWidgetLibrary::DrawMapControls(MapHelper, bReadOnlyMode);

	// If the map has changed from our current cached state, re-populate it immediately during this step.
	if (MapHelper.Num() != InNode->NumChildren())
	{
		RepopulateNode(InNode);
	}
	
	ImGui::TableNextColumn();
#if WITH_METADATA
	DrawPropertyMetaData(MapProperty);
#endif

	ImGui::TableNextColumn();
	ImGui::AlignTextToFramePadding();
	FTBDebugWidgetLibrary::DrawMemoryText(InNode->SizeBites);

	return bMapNodeOpen;
}

void FTBDebugWidget_PropertyTable::DrawPropertyNode(TSharedPtr<FNode> InNode)
{
	if (!InNode->IsPropertyNode())
	{
		InvalidateNode(InNode);
		return;
	}

	const FPropertyPair& PropertyPair = InNode->GetPropertyPair();
	const FProperty* const Property = PropertyPair.Key;
	void* const ContainerMemory = PropertyPair.Value;
	if (!Property || !ContainerMemory)
	{
		InvalidateNode(InNode);
		return;
	}
	
	ImGui::AlignTextToTreeNode();
	ImGui::TextAligned(TCHAR_TO_UTF8(*InNode->Name));
	DrawPropertyContextMenu(InNode);
	
	ImGui::TableNextColumn();
	if (InNode->HasFlags(ETBPropertyTreeNodeFlags::ListElement))
	{
		ImGui::TextAligned(TCHAR_TO_UTF8(*Property->GetCPPType()));
		
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		DrawElementPropertyNode(InNode, PropertyPair);
	}
	else
	{
		// Since empty arrays, maps and sets can come through here if they are empty.
		// We need to handle drawing their controls so we can add properties back if we wish to.
		if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Array))
		{
			const FArrayProperty* const ArrayProperty = CastField<FArrayProperty>(Property);
			check(ArrayProperty);
			check(ArrayProperty->Inner);
			FScriptArrayHelper ArrayHelper = FScriptArrayHelper(ArrayProperty, ArrayProperty->ContainerPtrToValuePtr<void>(ContainerMemory));
			ImGui::TextAligned(TCHAR_TO_UTF8(*FString::Printf(TEXT("TArray<%s>"), *ArrayProperty->Inner->GetCPPType())));
			
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			FTBDebugWidgetLibrary::DrawArrayControls(ArrayHelper, bReadOnlyMode);

			// If the array has changed from our current cached state, re-populate it immediately during this step.
			if (ArrayHelper.Num() != InNode->NumChildren())
			{
				RepopulateNode(InNode);
			}
		}
		else if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Set))
		{
			const FSetProperty* const SetProperty = CastField<FSetProperty>(Property);
			check(SetProperty);
			check(SetProperty->ElementProp);
			FScriptSetHelper SetHelper = FScriptSetHelper(SetProperty, SetProperty->ContainerPtrToValuePtr<void>(ContainerMemory));
			ImGui::TextAligned(TCHAR_TO_UTF8(*FString::Printf(TEXT("TSet<%s>"), *SetProperty->ElementProp->GetCPPType())));
			
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			FTBDebugWidgetLibrary::DrawSetControls(SetHelper, bReadOnlyMode);

			// If the set has been modified since we last cached the state, re-populate it immediately during this step.
			if (SetHelper.Num() != InNode->NumChildren())
			{
				RepopulateNode(InNode);
			}
		}
		else if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Map))
		{
			const FMapProperty* const MapProperty = CastField<FMapProperty>(Property);
			check(MapProperty);
			check(MapProperty->KeyProp);
			check(MapProperty->ValueProp);
			FScriptMapHelper MapHelper = FScriptMapHelper(MapProperty, MapProperty->ContainerPtrToValuePtr<void>(ContainerMemory));
			ImGui::TextAligned(TCHAR_TO_UTF8(*FString::Printf(TEXT("TMap<%s, %s>"), *MapProperty->KeyProp->GetCPPType(),
				*MapProperty->ValueProp->GetCPPType())));
			
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			FTBDebugWidgetLibrary::DrawMapControls(MapHelper, bReadOnlyMode);

			// If the map has changed from our current cached state, re-populate it immediately during this step.
			if (MapHelper.Num() != InNode->NumChildren())
			{
				RepopulateNode(InNode);
			}
		}
		else
		{
			ImGui::TextAligned(TCHAR_TO_UTF8(*Property->GetCPPType()));
		
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			if (FTBDebugPropertyLibrary::DrawProperty(Property, ContainerMemory, InNode->GetOwningObject(), bReadOnlyMode))
			{
				RehashOwningLists(InNode);

				if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Struct))
				{
					// If we have modified a struct property, validate the child nodes.
					RepopulateNode(InNode);
				}
			}
		}
	}
	
	ImGui::TableNextColumn();
#if WITH_METADATA
	DrawPropertyMetaData(Property);
#endif

	ImGui::TableNextColumn();
	ImGui::AlignTextToFramePadding();
	FTBDebugWidgetLibrary::DrawMemoryText(InNode->SizeBites);
}

void FTBDebugWidget_PropertyTable::DrawPropertyContextMenu(TSharedPtr<FNode> InNode)
{
	// Value rows all have a tree ID of zero, so use the node itself as the ID.
	IMGUI_ID_SCOPE(InNode.Get());
	if (!ImGui::BeginPopupContextItem("##PropertyContextMenu"))
	{
		return;
	}

	if (ImGui::Selectable("Copy Value"))
	{
		const FPropertyPair& PropertyPair = InNode->GetPropertyPair();

		FString ValueText;
		PropertyPair.Key->ExportTextItem_InContainer(ValueText, PropertyPair.Value, nullptr, InNode->GetOwningObject(), PPF_None);
		FPlatformApplicationMisc::ClipboardCopy(*ValueText);
	}

	if (ImGui::Selectable("Copy Path"))
	{
		FPlatformApplicationMisc::ClipboardCopy(*GetNodePath(InNode));
	}

	DrawWatchMenuItem(InNode);

	ImGui::EndPopup();
}

void FTBDebugWidget_PropertyTable::DrawWatchMenuItem(TSharedPtr<FNode> InNode)
{
	UTBDebugWatchManager* const WatchManager = FTBDebugLibrary::GetWatchManager();
	if (!IsValid(WatchManager))
	{
		return;
	}

	FTBDebugWatchProperty Watch;
	Watch.OwnerWeak = InNode->GetOwningObject();
	Watch.PropertyPath = GetNodePath(InNode);

	// Only show this if the path resolves to the same property.
	const FProperty* WatchProperty = nullptr;
	void* WatchContainer = nullptr;
	const bool bCanWatch = UTBDebugWatchManager::ResolveWatchProperty(Watch, WatchProperty, WatchContainer)
		&& WatchProperty == InNode->GetPropertyPair().Key;

	if (bCanWatch && ImGui::Selectable("Watch"))
	{
		WatchManager->AddWatchProperty(Watch.OwnerWeak.Get(), Watch.PropertyPath);
	}

	if (bCanWatch && ImGui::Selectable("Watch & Record"))
	{
		WatchManager->AddWatchProperty(Watch.OwnerWeak.Get(), Watch.PropertyPath, true);
	}
}

FString FTBDebugWidget_PropertyTable::GetNodePath(TSharedPtr<FNode> InNode) const
{
	FString Path;
	for (TSharedPtr<FNode> Node = InNode; Node.IsValid() && Node != RootNode && !Node->IsObjectNode(); Node = Node->ParentNode.Pin())
	{
		// Watches need the internal name of the property, which is different from the one drawn for Blueprint structs.
		const FProperty* const Property = Node->IsPropertyNode() ? Node->GetPropertyPair().Key : nullptr;
		const bool bNamedByProperty = Property && Node->Name == FTBDebugPropertyLibrary::GetPropertyDisplayName(Property);
		const FString NodeName = bNamedByProperty ? Property->GetNameCPP() : Node->Name;
		Path = Path.IsEmpty() ? NodeName : FString::Printf(TEXT("%s.%s"), *NodeName, *Path);
	}

	return Path;
}

#if WITH_METADATA
void FTBDebugWidget_PropertyTable::DrawPropertyMetaData(const FProperty* InProperty)
{
	DrawMetaData(InProperty->GetMetaDataMap());
}

void FTBDebugWidget_PropertyTable::DrawObjectMetaData(const UObject* InObject)
{
	UClass* const ObjectClass = InObject->GetClass();
	if (!IsValid(ObjectClass))
	{
		return;
	}

	UPackage* const Package = ObjectClass->GetOutermost();
	check(Package);

	FMetaData& MetaData = Package->GetMetaData();
	DrawMetaData(MetaData.ObjectMetaDataMap.Find(ObjectClass));
}

void FTBDebugWidget_PropertyTable::DrawMetaData(const TMap<FName, FString>* const InMetaDataMap)
{
	if (!InMetaDataMap || InMetaDataMap->IsEmpty())
	{
		return;
	}
	
	IMGUI_ID_SCOPE(ImGui::TableGetRowIndex());

	const float ButtonWidth = ImGui::CalcTextSize(ICON_FA_MAGNIFYING_GLASS).x + ImGui::GetStyle().FramePadding.x * 2.0f;
	const float SpareWidth = ImGui::GetContentRegionAvail().x - ButtonWidth;
	ImGui::SetCursorPosX(ImGui::GetCursorPosX() + FMath::Max(SpareWidth / 2.0f, 0.0f));
	if (ImGui::TextButton(ICON_FA_MAGNIFYING_GLASS))
	{
		ImGui::OpenPopup("##MetaDataMenu");
	}

	if (ImGui::BeginPopupContextItem("##MetaDataMenu"))
	{
		if (ImGui::Selectable("Copy All"))
		{
			FString MetaDataText;
			for (const TPair<FName, FString>& MetaDataPair : *InMetaDataMap)
			{
				MetaDataText += FString::Printf(TEXT("%s = %s\n"), *MetaDataPair.Key.ToString(), *MetaDataPair.Value);
			}

			FPlatformApplicationMisc::ClipboardCopy(*MetaDataText);
		}

		for (const TPair<FName, FString>& MetaDataPair : *InMetaDataMap)
		{
			// Some metadata only has a name, so there is no value to copy.
			if (!MetaDataPair.Value.IsEmpty() && ImGui::Selectable(ImGui::FormatTemp("Copy %s", TCHAR_TO_UTF8(*MetaDataPair.Key.ToString()))))
			{
				FPlatformApplicationMisc::ClipboardCopy(*MetaDataPair.Value);
			}
		}

		ImGui::EndPopup();
	}

	if (ImGui::IsItemHovered())
	{
		if (ImGui::BeginTooltipEx(ImGuiTooltipFlags_None, ImGuiWindowFlags_NoFocusOnAppearing))
		{
			if (ImGui::BeginTable("##MetaDataTable", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_BordersInnerH))
			{
				ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
				
				for (const TPair<FName, FString>& MetaDataPair : *InMetaDataMap)
				{
					ImGui::TableNextRowFirstColumn();
					ImGui::TextAligned("%s", TCHAR_TO_UTF8(*MetaDataPair.Key.ToString()));

					ImGui::TableNextColumn();
					ImGui::TextAligned("%s", TCHAR_TO_UTF8(*MetaDataPair.Value));
				}

				ImGui::EndTable();
			}

			ImGui::EndTooltip();
		}
	}
}
#endif

void FTBDebugWidget_PropertyTable::UpdateTreeNodeState(TSharedPtr<FNode> InNode)
{
	if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Open))
	{
		if (ImGui::GetStateStorage()->GetInt(InNode->TreeID) != 1)
		{
			ImGui::GetStateStorage()->SetInt(InNode->TreeID, 1);
		}
	}
	else if (ImGui::GetStateStorage()->GetInt(InNode->TreeID) != 0)
	{
		ImGui::GetStateStorage()->SetInt(InNode->TreeID, 0);
	}
}

void FTBDebugWidget_PropertyTable::UpdateTreeImGuiState(TSharedPtr<FNode> InNode)
{
	if (ImGui::GetStateStorage()->GetInt(InNode->TreeID) == 1)
	{
		if (!InNode->HasFlags(ETBPropertyTreeNodeFlags::Open))
		{
			InNode->Flags |= ETBPropertyTreeNodeFlags::Open;
		}
	}
	else if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Open))
	{
		InNode->RemoveFlags(ETBPropertyTreeNodeFlags::Open);
	}
}

void FTBDebugWidget_PropertyTable::DrawElementNode(TSharedPtr<FNode> InNode, const FString& OptionalText)
{
	ImGui::PushStyleVarY(ImGuiStyleVar_CellPadding, 0.0f);
	{
		if (ImGui::BeginTable("##ElementTable", 2, ImGuiTableFlags_SizingStretchSame))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);

			ImGui::TableNextRowFirstColumn();
			ImGui::SetNextItemSpan();

			{
				IMGUI_DISABLE_CONDITION_SCOPE(bReadOnlyMode);
				ImGui::TextAligned(TCHAR_TO_UTF8(*OptionalText));
			}

			ImGui::TableNextColumn();
			{
				IMGUI_DISABLE_CONDITION_SCOPE(bReadOnlyMode);
				if (ImGui::TextButton(ICON_FA_TRASH_CAN))
				{
					// The element is removed once every row has been drawn. See Draw.
					PendingDeleteElementNodes.AddUnique(InNode);
				}
			}
			ImGui::HoveredTooltip("Removes this element.");
		
			ImGui::EndTable();
		}
	}
	ImGui::PopStyleVar();
}

void FTBDebugWidget_PropertyTable::DrawElementPropertyNode(TSharedPtr<FNode> InNode, const FPropertyPair& InPropertyPair)
{
	ImGui::PushStyleVarY(ImGuiStyleVar_CellPadding, 0.0f);
	{
		if (ImGui::BeginTable("##PropertyElementTable", 2, ImGuiTableFlags_SizingStretchSame))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);

			ImGui::TableNextRowFirstColumn();
			ImGui::SetNextItemSpan();
			if (FTBDebugPropertyLibrary::DrawProperty(InPropertyPair.Key, InPropertyPair.Value, InNode->GetOwningObject(), bReadOnlyMode))
			{
				RehashOwningLists(InNode);
			}
			
			ImGui::TableNextColumn();
			{
				IMGUI_DISABLE_CONDITION_SCOPE(bReadOnlyMode);
				if (ImGui::TextButton(ICON_FA_TRASH_CAN))
				{
					// The element is removed once every row has been drawn. See Draw.
					PendingDeleteElementNodes.AddUnique(InNode);
				}
			}
			ImGui::HoveredTooltip("Removes this element.");

			ImGui::EndTable();
		}
	}
	ImGui::PopStyleVar();
}

void FTBDebugWidget_PropertyTable::DeleteElementProperty(TSharedPtr<FNode> InNode)
{
	check(InNode->ParentNode.IsValid());

	TSharedPtr<FNode> ParentNode = InNode->ParentNode.Pin();
	check(ParentNode->HasAnyFlags(ETBPropertyTreeNodeFlags::Array | ETBPropertyTreeNodeFlags::Set | ETBPropertyTreeNodeFlags::Map));
	
	const FPropertyPair& ListPropertyPair = ParentNode->GetPropertyPair();
	if (!ensureAlwaysMsgf(ListPropertyPair.Key && ListPropertyPair.Value, TEXT("List property/memory has been lost! Deleting node for next frame!")))
	{
		return;
	}

	const int32 ElementIndex = ParentNode->ChildNodes.IndexOfByKey(InNode);
	if (ElementIndex == INDEX_NONE)
	{
		return;
	}

	if (ListPropertyPair.Key->IsA(FArrayProperty::StaticClass()))
	{
		const FArrayProperty* const ArrayProperty = CastField<FArrayProperty>(ListPropertyPair.Key);
		check(ArrayProperty);

		FScriptArrayHelper ArrayHelper = FScriptArrayHelper(ArrayProperty, ArrayProperty->ContainerPtrToValuePtr<void>(ListPropertyPair.Value));
		if (ArrayHelper.IsValidIndex(ElementIndex))
		{
			ArrayHelper.RemoveValues(ElementIndex);
		}
		
		// The remaining elements have moved, so re-cache them from the array.
		RepopulateNode(ParentNode);
		return;
	}

	if (ListPropertyPair.Key->IsA(FSetProperty::StaticClass()))
	{
		const FSetProperty* const SetProperty = CastField<FSetProperty>(ListPropertyPair.Key);
		check(SetProperty);
		
		FScriptSetHelper SetHelper = FScriptSetHelper(SetProperty, SetProperty->ContainerPtrToValuePtr<void>(ListPropertyPair.Value));
		const int32 InternalIndex = SetHelper.FindInternalIndex(ElementIndex);
		if (SetHelper.IsValidIndex(InternalIndex))
		{
			SetHelper.RemoveAt(InternalIndex);
			SetHelper.Rehash();	
		}
		
		RepopulateNode(ParentNode);
		return;
	}

	if (ListPropertyPair.Key->IsA(FMapProperty::StaticClass()))
	{
		const FMapProperty* const MapProperty = CastField<FMapProperty>(ListPropertyPair.Key);
		check(MapProperty);
		
		FScriptMapHelper MapHelper = FScriptMapHelper(MapProperty, MapProperty->ContainerPtrToValuePtr<void>(ListPropertyPair.Value));
		const int32 InternalIndex = MapHelper.FindInternalIndex(ElementIndex);
		if (MapHelper.IsValidIndex(InternalIndex))
		{
			MapHelper.RemoveAt(InternalIndex);
			MapHelper.Rehash();	
		}
		
		RepopulateNode(ParentNode);
	}
}

void FTBDebugWidget_PropertyTable::RehashOwningLists(TSharedPtr<FNode> InNode)
{
	if (!InNode.IsValid())
	{
		return;
	}

	// Sets and maps find their elements by hash, so editing one in place would break any lookups for it.
	// Rehash the list to fix this. It doesn't move any of the elements.
	for (TSharedPtr<FNode> Node = InNode->ParentNode.Pin(); Node.IsValid(); Node = Node->ParentNode.Pin())
	{
		// Stop at the first object, as anything above it belongs to a different object.
		if (!Node->IsPropertyNode())
		{
			break;
		}

		const FPropertyPair& PropertyPair = Node->GetPropertyPair();
		if (!PropertyPair.Key || !PropertyPair.Value)
		{
			continue;
		}

		if (Node->HasFlags(ETBPropertyTreeNodeFlags::Set))
		{
			if (const FSetProperty* const SetProperty = CastField<FSetProperty>(PropertyPair.Key))
			{
				FScriptSetHelper SetHelper = FScriptSetHelper(SetProperty, SetProperty->ContainerPtrToValuePtr<void>(PropertyPair.Value));
				SetHelper.Rehash();
			}
		}
		else if (Node->HasFlags(ETBPropertyTreeNodeFlags::Map))
		{
			if (const FMapProperty* const MapProperty = CastField<FMapProperty>(PropertyPair.Key))
			{
				FScriptMapHelper MapHelper = FScriptMapHelper(MapProperty, MapProperty->ContainerPtrToValuePtr<void>(PropertyPair.Value));
				MapHelper.Rehash();
			}
		}
	}
}

bool FTBDebugWidget_PropertyTable::ShouldDrawAsTreeNode(TSharedPtr<FNode> InNode) const
{
	// Decorative nodes are assumed to always be tree nodes.
	if (InNode->HasFlags(ETBPropertyTreeNodeFlags::Decorative))
	{
		return true;
	}
	
	// Object nodes are always tree nodes, object properties will be rendered as properties.
	// This is decided during node population when building the tree.
	if (InNode->IsObjectNode())
	{
		return true;
	}
	
	if (!InNode->IsPropertyNode())
	{
		return false;
	}
	
	const FProperty* const Property = InNode->GetPropertyPair().Key;
	if (!ensureAlwaysMsgf(Property, TEXT("Property value/data has been lost! This shouldn't happen!")))
	{
		return false;
	}
	
	if (!InNode->HasChildren())
	{
		return false;
	}

	return CanBeTreeNode(Property);
}

bool FTBDebugWidget_PropertyTable::IsUnsupportedElementType(const FProperty* InProperty) const
{
	return InProperty->IsA(FArrayProperty::StaticClass())
		|| InProperty->IsA(FSetProperty::StaticClass())
		|| InProperty->IsA(FMapProperty::StaticClass());
}

bool FTBDebugWidget_PropertyTable::CanBeTreeNode(const FProperty* InProperty) const
{
	return InProperty->IsA(FStructProperty::StaticClass()) 
		|| InProperty->IsA(FArrayProperty::StaticClass())
		|| InProperty->IsA(FSetProperty::StaticClass())
		|| InProperty->IsA(FMapProperty::StaticClass())
		|| InProperty->IsA(FMulticastDelegateProperty::StaticClass());
}

bool FTBDebugWidget_PropertyTable::HasDataView(TSharedPtr<FNode> InNode)
{
	if (!InNode->IsPropertyNode() || !InNode->HasFlags(ETBPropertyTreeNodeFlags::Struct))
	{
		return false;
	}

	const FStructProperty* const StructProperty = CastField<FStructProperty>(InNode->GetPropertyPair().Key);
	return StructProperty && FTBDebugWidgetLibrary::HasStructDataView(StructProperty->Struct);
}

void FTBDebugWidget_PropertyTable::DrawDataView(TSharedPtr<FNode> InNode, ImGuiListClipper& Clipper)
{
	const FPropertyPair& PropertyPair = InNode->GetPropertyPair();
	const FStructProperty* const StructProperty = CastField<FStructProperty>(PropertyPair.Key);
	if (!StructProperty || !PropertyPair.Value)
	{
		return;
	}

	// The clipper needs every row to be the same height, so count a tall view as several rows.
	const void* const StructMemory = StructProperty->ContainerPtrToValuePtr<void>(PropertyPair.Value);
	const int32 NumViewRows = FTBDebugWidgetLibrary::GetStructDataViewRows(StructProperty->Struct, StructMemory);

	const int32 FirstRow = Clipper.UserIndex;
	Clipper.UserIndex += NumViewRows;
	if (FirstRow >= Clipper.DisplayEnd || Clipper.UserIndex <= Clipper.DisplayStart)
	{
		return;
	}

	// Always draw from the first row of the view, as the top of it could be scrolled out of sight.
	const float RowHeight = NumViewRows * Clipper.ItemsHeight;
	Clipper.SeekCursorForItem(FirstRow);
	ImGui::TableNextRow(ImGuiTableRowFlags_None, RowHeight);
	ImGui::TableNextColumn();
	ImGui::TableSetBgColorByDepth();

	// Draw across every column, the same way ImGui does for a selectable.
	ImGui::TablePushBackgroundChannel();
	{
		const ImVec2 CellPadding = ImGui::GetStyle().CellPadding;
		const float ViewWidth = ImGui::GetCurrentTable()->WorkRect.Max.x - ImGui::GetCursorScreenPos().x - CellPadding.x;
		FTBDebugWidgetLibrary::DrawStructDataView(StructProperty->Struct, StructMemory, ImVec2(ViewWidth, RowHeight - CellPadding.y * 2.0f));
	}
	ImGui::TablePopBackgroundChannel();
}

void FTBDebugWidget_PropertyTable::InvalidateNode(TSharedPtr<FNode> InNode)
{
	ImGui::AlignTextToTreeNode();
	ImGui::TextAligned("Invalid row/node! Removing...");
	DeleteNode(InNode);
}

#pragma endregion
