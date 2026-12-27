// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <StructUtils/InstancedStruct.h>

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
THIRD_PARTY_INCLUDES_END

#include "Utils/TBDebugTemplateUtils.h"

struct FTBDebugObjectFilter;
struct FTBDebugWidget_SearchBar;

/// @brief The columns of the property table.
enum class ETBPropertyTreeColumnFlags : uint8
{
	Name		= 1 << 1,	/// Draw the Property name in the table tree. THIS IS ALWAYS ACTIVE
	Type		= 1 << 2,	/// Draw Property CPP type in the table tree.
	Value		= 1 << 3,	/// Draw Property value in the table tree.
	MetaData	= 1 << 4,	/// Draw Property metadata in the table tree.
	Size		= 1 << 5,	/// Draw Property disk size in the table tree.

	Empty		= 0,										/// Empty mask.
	All			= Name | Type | Value | MetaData | Size,	/// Draw all categories
	Default		= Name | Type | Value,						/// Draw name, value and type categories.
	Minimal		= Name | Value,								/// Draw Just the name and value categories.
};

ENUM_CLASS_FLAGS(ETBPropertyTreeColumnFlags)

/// @brief What a node of the property table is, and the state it is in.
enum class ETBPropertyTreeNodeFlags : uint16
{
	None			= 0,
	Populated		= 1 << 1,	/// Has been populated.
	Struct			= 1 << 2,	/// A structure node.
	Decorative		= 1 << 3,	/// A decorative empty tree node.
	Array			= 1 << 4,	/// An array node.
	Map				= 1 << 5,	/// A map node.
	Set				= 1 << 6,	/// A set node.
	ListElement		= 1 << 7,	/// An element node within a list (Array/Map/Set)
	Hidden			= 1 << 8,	/// Hidden from being drawn in the list.
	Open			= 1 << 9,	/// Tree node open/closed state.
	PropertyView	= 1 << 10,	/// Struct with a data view that is showing its properties instead.
};

ENUM_CLASS_FLAGS(ETBPropertyTreeNodeFlags)

/// @brief Property table implementation for high-performance rendering of a very large list of objects and property chains.
/// @note Supports max object count per frame / build nodes call to progressively build the list over time.
/// @note Supports nested tree, drawn unreal properties allowing a very detailed condensed view of an object.
/// @note Is making use of the ListClipper, otherwise rendering a large tree would not be possible.
/// @note Refer to its usage in the Find window or the Object base window for more details on its usage.
struct TBDEBUG_API FTBDebugWidget_PropertyTable
{
	typedef TPair<const FProperty*, void*> FPropertyPair;

	/// @brief Initialise an empty property table tree.
	FTBDebugWidget_PropertyTable();
	
	/// @brief Clear the tree nodes under the root node.
	void Clear();

	/// @brief Returns true if the property tree is empty and has no nodes. False otherwise.
	bool IsEmpty() const;

	/// @brief Set what flags are enabled on the table.
	void SetColumnFlags(ETBPropertyTreeColumnFlags InColumnFlags);

	/// @brief Returns true if a given column is enabled, false otherwise.
	bool IsColumnEnabled(ETBPropertyTreeColumnFlags InColumnFlags) const;

	/// @brief Opens all tree nodes.
	void OpenAllTreeNodes();

	/// @brief Closes all tree nodes.
	void CloseAllTreeNodes();
	
	/// @brief Populate the property table with a given objects subproperties.
	/// @param InObject The object with properties to populate the tree with.
	/// @note This will clear the current table.
	void SetObject(UObject* InObject);
	
	/// @brief Populate the property table with the given objects and their subproperties.
	/// @param InObjects The objects with properties to populate the tree with.
	/// @note This will clear the current table.
	void SetObjects(const TArray<UObject*>& InObjects);

	/// @brief Populate the property table with the given struct and its subproperties.
	/// @param InStruct The type of struct.
	/// @param InStructMemory The containing memory for the struct.
	/// @note This will clear the current table.
	void SetStruct(const UScriptStruct* InStruct, void* InStructMemory);

	/// @brief Populate the property table with structs and their subproperties.
	/// @param InStruct The type of struct.
	/// @param InStructMemory The containing memory for the structs.
	/// @note This will clear the current table.
	void SetStructs(const UScriptStruct* InStruct, TArray<void*> InStructMemory);

	/// @brief Populate the property table with the given instanced structs subproperties.
	/// @param InStruct The instanced struct with properties to populate the tree with.
	/// @note This will clear the current table.
	void SetStruct(FInstancedStruct& InStruct);

	/// @brief Populate the property table with the given instanced structs and their subproperties.
	/// @param InStructs The list of instanced struct with properties to populate the tree with.
	/// @note This will clear the current table.
	void SetStructs(TArray<FInstancedStruct>& InStructs);
	
	/// @brief Populate the property table with the given struct and its subproperties.
	/// @param InStruct The struct data.
	/// @note This will clear the current table.
	template<TBDebugTemplateUtils::HasStaticStruct T>
	void SetStruct(T* InStruct);

	/// @brief Populate the property table with structs and their subproperties.
	/// @param InStruct The list of struct data.
	/// @note This will clear the current table.
	template<TBDebugTemplateUtils::HasStaticStruct T>
	void SetStructs(const TArray<T*>& InStruct);
	
	/// @brief Populate the property table with the given properties subproperties.
	/// @param InProperty The property to populate the tree with.
	/// @param InContainer The containing memory for the property.
	/// @note This will clear the current table.
	void SetProperty(const FProperty* InProperty, void* InContainer);
	
	/// @brief Populate the property table with the given properties and their subproperties.
	/// @param InProperties The properties to populate the tree with.
	/// @param InContainer The containing memory for the properties.
	/// @note This will clear the current table.
	void SetProperties(const TArray<const FProperty*>& InProperties, void* InContainer);
	
	/// @brief Update the search filter for the tree and refresh the tree.
	/// @param InSearchString The search filter which tree nodes must pass to be rendered.
	void UpdateSearchString(const FString& InSearchString);

	/// @brief Mark the entire list for a new search against the current SearchStrings.
	void Search();

	/// @brief Clear the search filter and refresh the tree so every node is visible again.
	void ClearSearchString();

	/// @brief True if the tree is pending being built / not fully build yet.
	/// @note Use in conjunction with BuildNextFrame.
	bool IsPendingBuild() const;

	/// @brief True if the tree is pending nodes to be depth-first searched.
	bool IsPendingSearch() const;
	
	/// @brief Progressively build a number of objects into the tree.
	/// @param bBuildAllNodes Build all nodes in one sweep. DO NOT DO THIS if you have a large tree / max object depth, it will stall the game until building has finished.
	/// @returns False when no further traversal is needed. (Finished building the tree)
	bool BuildNodes(bool bBuildAllNodes = false);
	
	/// @brief Progressibely run a depth first search on all pending search nodes to update their visibility state within the tree.
	/// @param bSearchAllNodes Search all nodes in one sweep. @note DO NOT DO THIS if you have a large tree / max object depth, it will stall the game until the search it finished.
	/// @returns False when all nodes have been searched. (Finished searching the tree)
	bool SearchNodes(bool bSearchAllNodes = false);
	
	/// @brief Draw property table with all properties under the RootNode.
	/// @param bBuildDuringDraw The tree will build nodes progressively as it is being drawn, this includes updating to any search flags etc.
	/// @note Categories for the table can be set during initialization OR updated at runtime via the ColumnFlags.
	void Draw(bool bBuildDuringDraw = true);
	
protected:
	
	/// @brief Table row node.
	/// @note This is structured to cache object/property nodes over time to reduce the cost of immediate mode rendering via ImGui.
	/// @note This also allows the use of the ListClipper, massively reducing the cost of rendering a tree of scale.
	struct FNode : TSharedFromThis<FNode>
	{
		FNode() {}
		FNode(FString InName, uint32 InTreeID, TSharedPtr<FNode> InParentNode)
			: Name(InName)
			, TreeID(InTreeID)
			, ParentNode(InParentNode)
		{
			if (InParentNode.IsValid())
			{
				Depth = InParentNode->Depth + 1;
			}
		}
	
		void AddChildNode(TSharedPtr<FNode> InChildNode);
		void RemoveChildNode(TSharedPtr<FNode> InChildNode);
		void RemoveChildNodes();
		void DeleteNode();
		TSharedPtr<FNode> GetOutermostNode();

		uint32 NumChildren() const
		{
			return ChildNodes.Num();
		}

		bool HasChildren() const
		{
			return NumChildren() != 0;
		}

		bool HasFlags(ETBPropertyTreeNodeFlags InFlags) const
		{
			return EnumHasAllFlags(Flags, InFlags);
		}

		bool HasAnyFlags(ETBPropertyTreeNodeFlags InFlags) const
		{
			return EnumHasAnyFlags(Flags, InFlags);
		}
		
		void RemoveFlags(ETBPropertyTreeNodeFlags InFlags)
		{
			EnumRemoveFlags(Flags, InFlags);
		}
		
		bool IsObjectNode() const
		{
			return NodeValue.IsType<TWeakObjectPtr<UObject>>();
		}
		
		bool IsPropertyNode() const
		{
			return NodeValue.IsType<FPropertyPair>();
		}

		/// @returns The object this node shows, or null once that object has been destroyed.
		UObject* GetObject()
		{
			return NodeValue.TryGet<TWeakObjectPtr<UObject>>()->Get();
		}

		/// @returns The object whose memory this node reads: its own for an object node, otherwise the nearest object above it.
		UObject* GetOwningObject()
		{
			if (IsObjectNode())
			{
				return GetObject();
			}

			const TSharedPtr<FNode> Parent = ParentNode.Pin();
			return Parent.IsValid() ? Parent->GetOwningObject() : nullptr;
		}
		
		FPropertyPair& GetPropertyPair()
		{
			return *NodeValue.TryGet<FPropertyPair>();
		}

		template<typename T>
		void SetNodeValue(T Value)
		{
			NodeValue.Set<T>(Value);
		}
		
		FString Name;
		
		/// Unique ID for this node within the table, used for ImGui IDs and tree open state storage.
		uint32 TreeID = 0;
		
		int32 Depth = 0;
		SIZE_T SizeBites = 0;

		/// Describes the memory this node's child nodes point into, so a move of that memory can be noticed.
		/// @see GetLayoutSignature
		uint32 LayoutSignature = 0;
		
		TWeakPtr<FNode> ParentNode = nullptr;
		TArray<TSharedPtr<FNode>> ChildNodes;

		/// @note If this variant is not set, the undefined behavior
		/// defaults to this node being a tree node.
		/// The object is held weakly, since a node can outlive the object it shows.
		TVariant<FPropertyPair, TWeakObjectPtr<UObject>> NodeValue;

		ETBPropertyTreeNodeFlags Flags = static_cast<ETBPropertyTreeNodeFlags>(0);
	};

	/// @brief Type for storing pending object nodes for later recursion / caching.
	/// @note This is only done for objects since they are the most expensive and can introduce infinite loops.
	struct FPendingObjectNode
	{
		explicit FPendingObjectNode(TWeakPtr<FNode> InParentNode, TWeakObjectPtr<UObject> InObject, const FString& InCustomName = "")
			: ParentNode(InParentNode)
			, Object(InObject)
			, CustomName(InCustomName)
		{}

		bool IsValid() const;

		FORCEINLINE bool operator==(const FPendingObjectNode& Other) const
		{
			return ParentNode == Other.ParentNode && Object == Other.Object;
		}
		
		TWeakPtr<FNode> ParentNode = nullptr;
		TWeakObjectPtr<UObject> Object = nullptr;
		FString CustomName;
	};

	/// @brief One level of the tree walk used while drawing: a parent node and the next of its children to visit.
	/// @note The walk keeps a stack of these instead of recursing, so it can stop and carry on between list clipper steps.
	struct FDrawLevel
	{
		/// The node whose children are being walked.
		TSharedPtr<FNode> ParentNode = nullptr;

		/// Index of the next child to visit.
		int32 ChildIdx = 0;
	};
	
	/// @brief Recursive function to open or close all tree nodes.
	/// @param InNode The node and its children to open/close tree nodes for.
	/// @param bOpenState Open or close the tree nodes?
	void SetTreeNodeState_Recursive(TSharedPtr<FNode> InNode, bool bOpenState);

	/// @brief Build a tree node from a given pending object node.
	bool BuildObjectNode(const FPendingObjectNode& InPendingNode);
	
	/// @brief Perform a depth-first search given the current SearchString and update visibility of nodes.
	/// @note If the current SearchString is empty, reset all nodes to visible by default.
	/// @returns True if this node should be visible, false otherwise.
	bool SearchNode_Recursive(TSharedPtr<FNode> InSearchNode);

	/// @brief Perform a filter check on the given string against any search strings
	/// @param InString The string to filter against.
	/// @returns True if ANY SearchStrings are contained within the given string.
	bool PassesSearchFilter(const FString& InString);

	/// @brief Perform a filter check on the given strings against any search strings
	/// @param InStrings The strings to filter against.
	/// @returns True if ANY SearchStrings are contained within the given strings.
	bool PassesSearchFilters(const TArray<FString>& InStrings);

	/// @brief Returns a list of strings relating to a given property type.
	TArray<FString> GetPropertyTypeStrings(const FPropertyPair& InPropertyPair) const;

	/// @brief Unhide given node and all child nodes recursively.
	void UnhideAllNodes(TSharedPtr<FNode> InNode);
	
	/// @brief Populate a node with subproperties.
	/// @param InNode The node to populate.
	/// @param Properties List of subproperties to populate InNode with.
	/// @param InContainer Container memory for each of the properties.
	void PopulateNode_Recursive(TSharedPtr<FNode> InNode, TArray<const FProperty*>& Properties, void* InContainer);
	
	/// @brief Add a child node to the given parent node for a property.
	/// @param InParentNode The parent node to the child node being created.
	/// @param InProperty The Property the node is being created for.
	/// @param InContainer Container memory for the property.
	/// @param InCustomName Custom node name for the child node.
	/// @returns The node created, if NULL the node is pending.
	TSharedPtr<FNode> AddPropertyNode(TSharedPtr<FNode> InParentNode, const FProperty* InProperty, void* InContainer, const FString& InCustomName = "");

	/// @brief Add a decorative empty child node to the given parent node.
	/// @note These nodes are for adding empty tree elements that can have their depth and ID tracked.
	/// @param InParentNode The parent node to the child node being created.
	/// @param InName The name of the node.
	/// @returns The node created.
	TSharedPtr<FNode> AddDecorativeNode(TSharedPtr<FNode> InParentNode, const FString& InName);

	/// @brief Deletes a node from it's parent.
	/// @param InNode The node to be deleted.
	/// @note The node will be marked pending delete if we are actively drawing the tree.
	/// It will be deleted immediately otherwise.
	void DeleteNode(TSharedPtr<FNode> InNode);
	
	/// @brief Populate an object node.
	/// @param InNode The node to populate.
	/// @param InObject The object for the given node.
	void PopulateObjectNode(TSharedPtr<FNode> InNode, UObject* InObject);

	/// @brief Populate a struct property node with structure sub-properties.
	/// @param InNode The node to populate.
	/// @param InStructProperty The struct property for the given node.
	/// @param InContainer Container memory for the struct property node.
	void PopulateStructNode(TSharedPtr<FNode> InNode, const FStructProperty* InStructProperty, void* InContainer);

	/// @brief Populate a array property node with array elements.
	/// @param InNode The node to populate.
	/// @param InArrayProperty The array property for the given node.
	/// @param InContainer Container memory for the array property node.
	void PopulateArrayNode(TSharedPtr<FNode> InNode, const FArrayProperty* InArrayProperty, void* InContainer);

	/// @brief Populate a set property node with set elements.
	/// @param InNode The node to populate.
	/// @param InSetProperty The set property for the given node.
	/// @param InContainer Container memory for the set property node.
	void PopulateSetNode(TSharedPtr<FNode> InNode, const FSetProperty* InSetProperty, void* InContainer);

	/// @brief Populate a map property node with map elements.
	/// @param InNode The node to populate.
	/// @param InMapProperty The map property for the given node.
	/// @param InContainer Container memory for the map property node.
	void PopulateMapNode(TSharedPtr<FNode> InNode, const FMapProperty* InMapProperty, void* InContainer);

	/// @brief Re-cache the child nodes of a struct, array, set or map node from the memory it describes as it is now.
	/// @param InNode The node to re-cache.
	void RepopulateNode(TSharedPtr<FNode> InNode);

	/// @brief Rehash every set and map the given node's value sits inside.
	/// @param InNode The node whose value was edited.
	/// @note A set element or map key edited in place stays filed under its old value until its list is rehashed.
	void RehashOwningLists(TSharedPtr<FNode> InNode);

	/// @brief Re-cache a node if the memory its child nodes point into has moved or been replaced since they were cached.
	/// @param InNode The node to check.
	/// @note The node's own memory must still be valid. That holds when its parent has already been checked this frame.
	void ValidateNode(TSharedPtr<FNode> InNode);

	/// @brief Returns a value that changes when a node's child nodes would point at different memory.
	/// @param InNode The node to read.
	/// @note Arrays use their count and allocation, sets and maps their used slots, instanced structs their type and memory.
	static uint32 GetLayoutSignature(const FNode& InNode);
	
	/// @brief Draw the table's rows, walking the tree with the list clipper so only rows in view are drawn.
	/// @note Must be called between BeginTable and EndTable.
	void DrawTableRows();

	/// @brief Take one step of the tree walk: draw or skip the next node, or close the current level once its children are done.
	/// @param Clipper The list clipper for the table, whose UserIndex is the current row.
	void DrawNextNode(ImGuiListClipper& Clipper);

	/// @brief Draw a given node as a tree node row.
	/// @param InNode The node to draw.
	/// @returns True if the tree node is open and its children should be drawn, false otherwise.
	/// @note An open tree node is left pushed. DrawNextNode pops it once its children are done.
	bool DrawTreeNode(TSharedPtr<FNode> InNode);

	/// @brief Draw a given node as a type of object tree node row.
	/// @param InNode The node to draw.
	/// @returns True if the tree node is open, false otherwise.
	bool DrawObjectTreeNode(TSharedPtr<FNode> InNode);

	/// @brief Draw a given node as a decorative tree node row.
	/// @note This is useful for drawing non-object and non-property entries while still supporting list clipping and correct indentation.
	/// @param InNode The node to draw.
	/// @returns True if the tree node is open, false otherwise.
	bool DrawDecorativeTreeNode(TSharedPtr<FNode> InNode);

	/// @brief Draw a given node as a struct tree node row.
	/// @param InNode The node to draw.
	/// @param InPropertyPair Property pair (containing memory and FProperty).
	/// @returns True if the tree node is open, false otherwise.
	bool DrawStructTreeNode(TSharedPtr<FNode> InNode, const FPropertyPair& InPropertyPair);

	/// @brief Draw a given node as an array tree node row.
	/// @param InNode The node to draw.
	/// @param InPropertyPair Property pair (containing memory and FProperty).
	/// @returns True if the tree node is open, false otherwise.
	bool DrawArrayTreeNode(TSharedPtr<FNode> InNode, const FPropertyPair& InPropertyPair);

	/// @brief Draw a given node as a set tree node row.
	/// @param InNode The node to draw.
	/// @param InPropertyPair Property pair (containing memory and FProperty).
	/// @returns True if the tree node is open, false otherwise.
	bool DrawSetTreeNode(TSharedPtr<FNode> InNode, const FPropertyPair& InPropertyPair);

	/// @brief Draw a given node as a map tree node row.
	/// @param InNode The node to draw.
	/// @param InPropertyPair Property pair (containing memory and FProperty).
	/// @returns True if the tree node is open, false otherwise.
	bool DrawMapTreeNode(TSharedPtr<FNode> InNode, const FPropertyPair& InPropertyPair);

	/// @brief Draw a property row.
	/// @note This also comes with support for custom drawing of empty list types. (Array / Map / Set)
	/// @param InNode The node to draw.
	void DrawPropertyNode(TSharedPtr<FNode> InNode);

	/// @brief Draw the right-click menu of a property row. (Copy Value / Copy Path)
	/// @param InNode The row's node.
	void DrawPropertyContextMenu(TSharedPtr<FNode> InNode);

	/// @brief Draw the Watch entry of a row's right-click menu.
	/// @param InNode The row's node.
	void DrawWatchMenuItem(TSharedPtr<FNode> InNode);

	/// @brief Get the row names from below the owning object down to the given node, joined with dots.
	/// @param InNode The node to get the path of.
	FString GetNodePath(TSharedPtr<FNode> InNode) const;
	
	/// @brief Draw the given text with a removal button next to it.
	/// @param InNode The elements tree node.
	/// @param OptionalText Optional text value to draw next to removal button.
	/// @returns True if the element is to be removed, false otherwise.
	void DrawElementNode(TSharedPtr<FNode> InNode, const FString& OptionalText);
	
	/// @brief Draw a property that is an element in a sort of list (Array / Map / Set)
	/// @param InNode The elements tree node.
	/// @param InPropertyPair Property and containing memory for the value to draw.
	void DrawElementPropertyNode(TSharedPtr<FNode> InNode, const FPropertyPair& InPropertyPair);
	
	/// @brief Delete the element property from its parent list, then re-cache the nodes of that list.
	/// @param InNode The node element to delete.
	/// @note Not safe while the rows are being drawn. Add the node to PendingDeleteElementNodes instead.
	void DeleteElementProperty(TSharedPtr<FNode> InNode);

#if WITH_METADATA
	/// @brief Draw a properties meta-data in a tabular view.
	/// @param InProperty Property to draw meta-data for.
	void DrawPropertyMetaData(const FProperty* InProperty);
	
	/// @brief Draw a objects meta-data in a tabular view.
	/// @param InObject Object draw meta-data for.
	void DrawObjectMetaData(const UObject* InObject);

	/// @brief Draw a given meta-data map in tabular view.
	/// @param InMetaDataMap The meta-data map to draw.
	void DrawMetaData(const TMap<FName, FString>* const InMetaDataMap);
#endif

	/// @brief Update tree nodes open/closed state from the node flags.
	/// @note This allows us to push tree open/close during searches etc.
	void UpdateTreeNodeState(TSharedPtr<FNode> InNode);

	/// @brief Update tree nodes open/closed state from the ImGui internal state.
	void UpdateTreeImGuiState(TSharedPtr<FNode> InNode);
	
	/// @brief Draw table node and its subproperties.
	/// @note This will depend on tree-depth.
	bool ShouldDrawAsTreeNode(TSharedPtr<FNode> InNode) const;

	/// @brief Returns true if the element property type is unsupported, false otherwise.
	/// @param InProperty The element property to check.
	bool IsUnsupportedElementType(const FProperty* InProperty) const;

	/// @brief Returns true if the given property can be a tree node, false otherwise.
	/// @param InProperty The property to check for tree node compatability.
	bool CanBeTreeNode(const FProperty* InProperty) const;

	/// @brief Returns true if a node is a struct that can be drawn as a data view, such as a curve.
	static bool HasDataView(TSharedPtr<FNode> InNode);

	/// @brief Draw the data view of an open struct node in place of its properties.
	/// @param InNode The struct node to draw.
	/// @param Clipper The list clipper for the table, whose UserIndex is the current row.
	void DrawDataView(TSharedPtr<FNode> InNode, ImGuiListClipper& Clipper);

	/// @brief Show ImGui text for this frame and remove row after the draw frame has finished.
	void InvalidateNode(TSharedPtr<FNode> InNode);

public:

	/// Tree state will be opened/closed based on the search filter.
	/// @note This can be VERY performance intensive on a large tree, so I generally avoid using it.
	bool bUpdateTreeStateOnSearch = true;

	/// The max object depth to populate the property tree.
	int32 MaxObjectDepth = 0;

	/// Is the property tree read-only?
	bool bReadOnlyMode = false;
	
private:
	
	TSharedPtr<FNode> RootNode = nullptr;
	TArray<FPendingObjectNode> PendingObjectNodes;
	TArray<TSharedPtr<FNode>> PendingDeleteNodes;

	/// List elements whose delete button was pressed this frame, removed once every row has been drawn.
	TArray<TSharedPtr<FNode>> PendingDeleteElementNodes;

	TArray<TWeakPtr<FNode>> PendingSearchNodes;
	
	uint32 TotalNodeCount = 0;
	TArray<FDrawLevel> DrawStack;
	
	ETBPropertyTreeColumnFlags ColumnMask = ETBPropertyTreeColumnFlags::All;
	bool bColumnsPendingUpdate = true;
	
	bool bDrawingTree = false;
	bool bListScope = false;
	bool bSingleItem = false;
	
	TArray<FString> SearchStrings;
};

template<TBDebugTemplateUtils::HasStaticStruct T>
FORCEINLINE void FTBDebugWidget_PropertyTable::SetStruct(T* InStruct)
{
	SetStruct(T::StaticStruct(), InStruct);
}

template<TBDebugTemplateUtils::HasStaticStruct T>
FORCEINLINE void FTBDebugWidget_PropertyTable::SetStructs(const TArray<T*>& InStruct)
{
	TArray<void*> StructMemory;
	for (T* const Struct : InStruct)
	{
		StructMemory.Add(Struct);
	}

	SetStructs(T::StaticStruct(), StructMemory);
}
