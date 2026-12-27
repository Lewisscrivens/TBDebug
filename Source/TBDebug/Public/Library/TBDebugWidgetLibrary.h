// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Types/TBDebugTypes.h"
#include "Utils/TBDebugTemplateUtils.h"

class UWorld;
class UPlayerInput;
class AActor;
class APawn;
class UPrimitiveComponent;
class USceneCaptureComponent2D;
class FScriptArrayHelper;
class FScriptSetHelper;
class FScriptMapHelper;

struct ImVec2;
struct ImDrawList;
struct ImGuiTextFilter;
struct FGameplayTag;
struct FGameplayTagContainer;
struct FGameplayTagNode;
struct FInstancedStruct;
struct FRuntimeFloatCurve;
struct FRuntimeVectorCurve;
struct FAssetData;
struct FPostProcessSettings;
struct FARFilter;

struct FTBDebugGraph;

#define BOOL_STRING(Value) ((Value) ? TEXT("True") : TEXT("False"))
#define BOOL_TEXT(Value) ((Value) ? "true" : "false")

/// @brief ImGui draw utility functions for Unreal types.
class TBDEBUG_API FTBDebugWidgetLibrary
{
	
public:
	
	/// @brief Draws an ImGui button that will open a TBDebugWindow_Actor instance for a given actor.
	/// @param InActor Actor to open a window for.
	static void DrawActorButton(AActor* InActor);
	
	/// @brief Draws an ImGui representation for the given object property if it can be found.
	/// @param InObject The object that owns the property.
	/// @param InPropertyName The name of the property.
	/// @param bReadOnly The property drawn can only be viewed and not edited.
	/// @returns True if the property is modified, false otherwise.
	static bool DrawObjectPropertyByName(UObject* InObject, const FName InPropertyName, bool bReadOnly = false);
	
	/// @brief Draws ImGui representation of an FVector.
	/// @param OutVector Current 3D vector value.
	/// @param bReadOnly 3D vector drawn can only be viewed and not edited.
	/// @returns True if the FVector has been edited, false otherwise.
	static bool DrawVector(FVector& OutVector, bool bReadOnly = false);

	/// @brief Draws ImGui representation of a FVector2D.
	/// @param OutVector Current 2D vector value.
	/// @param bReadOnly 2D vector drawn can only be viewed and not edited.
	/// @returns True if the FVector2D has been edited, false otherwise.
	static bool DrawVector2D(FVector2D& OutVector, bool bReadOnly = false);

	/// @brief Draws ImGui representation of a FRotator.
	/// @param OutRotator Current rotator value.
	/// @param bReadOnly Rotator drawn can only be viewed and not edited.
	/// @returns True if the FRotator has been edited, false otherwise.
	static bool DrawRotator(FRotator& OutRotator, bool bReadOnly = false);

	/// @brief Draws ImGui representation of a FQuat.
	/// @param OutQuat Current quaternion value.
	/// @param bReadOnly Quaternion drawn can only be viewed and not edited.
	/// @returns True if the FQuat has been edited, false otherwise.
	static bool DrawQuat(FQuat& OutQuat, bool bReadOnly = false);

	/// @brief Draws ImGui representation of a FTransform.
	/// @param OutTransform Current transform value.
	/// @param bReadOnly Transform drawn can only be viewed and not edited.
	/// @returns True if the FTransform has been edited, false otherwise.
	static bool DrawTransform(FTransform& OutTransform, bool bReadOnly = false);

	/// @brief Draws ImGui representation of a FColor.
	/// @param OutColor Current color value.
	/// @param bReadOnly Color drawn can only be viewed and not edited.
	/// @returns True if the FColor has been edited, false otherwise.
	static bool DrawColor(FColor& OutColor, bool bReadOnly = false);

	/// @brief Draws ImGui representation of a FLinearColor.
	/// @param OutLinearColor Current linear color value.
	/// @param bReadOnly Color drawn can only be viewed and not edited.
	/// @returns True if the FLinearColor has been edited, false otherwise.
	static bool DrawLinearColor(FLinearColor& OutLinearColor, bool bReadOnly = false);

	/// @brief Get the text of a size in bytes, shown in B, KB, MB or GB depending on the size.
	static FString GetMemoryText(uint64 InSizeBytes);

	/// @brief Draws ImGui text for the given bytes capped with B, KB, MB, GB depending on size.
	/// @param InSizeBytes The size in bytes for the memory text.
	static void DrawMemoryText(uint64 InSizeBytes);
	
	/// @brief Draws ImGui representation of a FGameplayTag.
	/// @param OutTag Current tag value.
	/// @param bReadOnly Tag container drawn can only be viewed and not edited.
	/// @returns True if the FGameplayTag has been edited, false otherwise.
	static bool DrawGameplayTag(FGameplayTag& OutTag, bool bReadOnly = false);

	/// @brief Draws ImGui representation of a FGameplayTagContainer.
	/// @param OutTagContainer Current container value.
	/// @param bReadOnly Tag container drawn can only be viewed and not edited.
	/// @returns True if the FGameplayTagContainer has been edited, false otherwise.
	static bool DrawGameplayTagContainer(FGameplayTagContainer& OutTagContainer, bool bReadOnly = false);

	/// @brief Draw the individual gameplay tags in a tree view for all known root tags.
	/// @param OutSelectedTags Actively selected tags as strings.
	/// @param bReadOnly Tag tree drawn can only be viewed and not edited.
	/// @param InSearchString Search filter used to filter out specific tags.
	/// @returns True if the container was modified, false otherwise.
	static bool DrawGameplayTagTree(TArray<FString>& OutSelectedTags, bool bReadOnly = false, const FString& InSearchString = "");
	
	/// @brief Draw the individual gameplay tags in a tree view for each parent tag in ParentTags.
	/// @param InTags List of tags to draw at the current tree level.
	/// @param OutSelectedTags Actively selected tags as strings.
	/// @param bReadOnly Tag tree drawn can only be viewed and not edited.
	/// @param InSearchString Search filter used to filter out specific tags.
	/// @returns True if the container was modified, false otherwise.
	static bool DrawGameplayTagTree_Recursive(const FGameplayTagContainer& InTags, TArray<FString>& OutSelectedTags, bool bReadOnly = false, const FString& InSearchString = "");
	
	/// @brief Draw ImGui UObject as a button or dropdown.
	/// @param OutObject If bReadOnly it is the object to open TBDebugWindow_Object for, otherwise it's the current object value.
	/// @param InClassType If not bReadOnly, it's used to populate the object combo box with objects of this class type.
	/// @param bReadOnly If bReadOnly the object is drawn as a button that will open a TBDebugWindow_Object, otherwise a combo box is drawn.
	/// @returns True if the object selection was changed, false otherwise.
	static bool DrawObject(UObject*& OutObject, const TSubclassOf<UObject>& InClassType = nullptr, bool bReadOnly = false);

	/// @brief Draw ImGui UObject as a button when pressed will open an object window.
	/// @param InObject Object to open TBDebugWindow_Object for.
	/// @param bReadOnly Specifies if the object window opened will be read-only.
	/// @returns True if the button was pressed to open the object in a window, false otherwise.
	static bool DrawObjectButton(UObject* InObject, bool bReadOnly = false);

	/// @brief Begin a row of a two column table with its label, where the value is drawn next.
	/// @param bAlignToTreeNode Line the label up with the text of the tree nodes in the table.
	static void BeginDetailsRow(const char* InLabel, bool bAlignToTreeNode = false);

	/// @brief Draw a label and its value as selectable text, as a row of a two column table.
	/// @param bAlignToTreeNode Line the label up with the text of the tree nodes in the table.
	static void DrawDetailsRow(const char* InLabel, const FString& InValue, bool bAlignToTreeNode = false);

	/// @brief Draw a label and an object that cannot be changed as a row of a two column table.
	/// @note For an object that can be changed, use BeginDetailsRow with DrawObject or DrawProperty.
	/// @param bAlignToTreeNode Line the label up with the text of the tree nodes in the table.
	/// @param bReadOnly Specifies if the object window opened will be read-only.
	static void DrawDetailsRow(const char* InLabel, UObject* InObject, bool bAlignToTreeNode = false, bool bReadOnly = false);

	/// @brief Draw a label and the name of an enum value as a row of a two column table.
	/// @param bAlignToTreeNode Line the label up with the text of the tree nodes in the table.
	template<typename EnumType, typename = TEnableIf<TIsEnum<EnumType>::Value>::Type>
	static void DrawDetailsRow(const char* InLabel, const EnumType& InEnumValue, bool bAlignToTreeNode = false);

	/// @brief Begin a row of a two column table for a value that can be overridden, where the value is drawn next.
	/// @param bOverridden Is the value overridden? The label is highlighted if so.
	static void BeginOverrideRow(const char* InLabel, bool bOverridden);

	/// @brief Draw the right click menu of a row whose last item can be overridden.
	/// @returns True if the value should be reset, false otherwise.
	static bool DrawOverrideMenu(bool bOverridden);

	/// @brief Draw a table of every post process setting, where changing a setting overrides it.
	/// @param OutSettings Settings to edit.
	/// @param InShownSettings Values to show for the settings that are not overridden.
	/// @param InSearchString Text the name of a setting has to contain to be drawn.
	/// @returns True if a setting was changed or reset, false otherwise.
	static bool DrawPostProcessSettings(FPostProcessSettings& OutSettings, const FPostProcessSettings& InShownSettings, const FString& InSearchString = "");
	
	/// @brief Draws ImGui class category table for transform properties on a given class / uobject if it has a transform / world context.
	/// @param InObject The object to draw the transform options panel for.
	/// @param bReadOnly Specifies if the transform table is read-only.
	static void DrawObjectTransform(UObject* InObject, bool bReadOnly = false);
	
	/// @brief Draw ImGui UClass as a button or dropdown containing all classes of type InClassType. 
	/// @note InClassType is optional here, leave as nullptr to assume it can be set to any type of UObject subclass.
	/// @note InClassType does nothing in the case the draw function is marked as read-only.
	/// @param OutClass Value of the class to draw.
	/// @param InClassType The class type to populate the combo box with if bReadOnly is false.
	/// @param bReadOnly If read-only, the class is drawn as text. Otherwise, it is drawn as a class dropdown widget.
	/// @returns True if the class value was modified, false otherwise.
	static bool DrawClass(UClass*& OutClass, const TSubclassOf<UObject>& InClassType = nullptr, bool bReadOnly = false);
	
	/// @brief Draw ImGui FScriptDelegate as a tree node containing the object and function binding.
	/// @param InDelegate Delegate to draw.
	/// @param bReadOnly If read-only, the bound function cannot be removed or opened in a function window.
	/// @returns True if the delegate was modified (removed binding), false otherwise.
	static bool DrawDelegate(FScriptDelegate* InDelegate, bool bReadOnly = false);
	
	/// @brief Draw ImGui FMulticastScriptDelegate as a tree node containing its bindings in tabular format.
	/// @param InDelegate Multicast delegate to draw.
	/// @param bReadOnly If read-only, the bound functions cannot be removed or opened in a function window.
	/// @returns True if the delegate was modified (removed bindings), false otherwise.
	static bool DrawMulticastDelegate(FMulticastScriptDelegate* InDelegate, bool bReadOnly = false);

	/// @brief Return if the given script struct has an implemented ImGui widget.
	/// @returns True if DrawStruct has an ImGui widget representation of the struct, false if it's drawn as a tree.
	static bool HasDrawStructWidget(const UScriptStruct* InStructStruct);
	
	/// @brief Draw ImGui representation of a given UStruct's value.
	/// @param InScriptStruct Script struct type of the struct being drawn.
	/// @param InStructMemory Struct values memory ptr.
	/// @param bReadOnly Can the structure properties be modified? True if so, false otherwise.
	/// @returns True if modified, false otherwise.
	static bool DrawStruct(const UScriptStruct* InScriptStruct, void* InStructMemory, bool bReadOnly = false);

	/// @brief Return if the given script struct has a data view, which shows its data as a whole instead of as properties.
	/// @returns True if DrawStructDataView can draw the struct, false otherwise.
	static bool HasStructDataView(const UScriptStruct* InScriptStruct);

	/// @brief Return how many rows of a table the data view of a struct needs, which can depend on its values.
	/// @param InScriptStruct Script struct type of the struct being drawn.
	/// @param InStructMemory Struct values memory ptr.
	/// @returns One when there is nothing to show but a line of text.
	static int32 GetStructDataViewRows(const UScriptStruct* InScriptStruct, const void* InStructMemory);

	/// @brief Draw the data view of a struct.
	/// @note To add a data view for a struct, add its type here, to HasStructDataView and to GetStructDataViewRows.
	/// @param InScriptStruct Script struct type of the struct being drawn.
	/// @param InStructMemory Struct values memory ptr.
	/// @param InSize Space the view has to fill.
	static void DrawStructDataView(const UScriptStruct* InScriptStruct, const void* InStructMemory, const ImVec2& InSize);

	/// @brief Draw a plot of a FRuntimeFloatCurve and its keys.
	/// @param InCurve Curve to draw, its external curve is drawn if it has one.
	/// @param InSize Size of the plot.
	static void DrawRuntimeFloatCurve(const FRuntimeFloatCurve& InCurve, const ImVec2& InSize);

	/// @brief Draw a plot of the X, Y and Z curves of a FRuntimeVectorCurve and their keys.
	/// @param InCurve Curve to draw, its external curve is drawn if it has one.
	/// @param InSize Size of the plot.
	static void DrawRuntimeVectorCurve(const FRuntimeVectorCurve& InCurve, const ImVec2& InSize);

	/// @brief Draw ImGui representation of a UStructs property drawn under a tree node.
	/// @param InScriptStruct Script struct type of the struct being drawn.
	/// @param InStructMemory Struct values memory ptr.
	/// @param bReadOnly Can the structure properties be modified? True if so, false otherwise.
	/// @returns True if modified, false otherwise.
	static bool DrawStructInTree(const UScriptStruct* InScriptStruct, void* InStructMemory, bool bReadOnly = false);

	/// @brief Draw ImGui representation of a UStruct.
	/// @param InStructData Struct value being drawn.
	/// @param bReadOnly Can the structure properties be modified? True if so, false otherwise.
	/// @returns True if modified, false otherwise.
	static bool DrawInstancedStruct(FInstancedStruct* InStructData, bool bReadOnly = false);
	
	/// @brief Draw ImGui representation of a UStruct by data type.
	/// @param InStructData Any UStruct type or any specialized struct type that implements StaticStruct.
	/// @param bReadOnly Can the structure properties be modified? True if so, false otherwise.
	/// @returns True if modified, false otherwise.
	template<TBDebugTemplateUtils::HasStaticStruct T>
	static bool DrawStructByType(T* InStructData, bool bReadOnly = false);

	/// @brief Draws ImGui UFunction as selectable text, with a button on the right to open it in a function window.
	/// @param InFunction Function to draw.
	/// @param InObject Owning object of the function. Can be nullptr if bReadOnly is true.
	/// @param bReadOnly Specifies if the function window opened will be read-only.
	static void DrawFunction(UFunction* InFunction, UObject* InObject, bool bReadOnly = false);

	/// @brief Draw ImGui UFunction input and output parameters in a tabular view.
	/// @param InFunction Function to draw properties for in a table format.
	/// @param InFunctionParams Memory used to store function parameters.
	static void DrawFunctionPanel(UFunction* InFunction, void* InFunctionParams);

	/// @brief Draws ImGui class functions in tabular format for the given object.
	/// @param InObject Object containing the functions to draw in the table.
	/// @param InSearchString Search text to filter the visible functions in the table.
	/// @param bAsTreeNodes The function rows will be tree nodes and expandable in place with a context menu instead of an open button.
	/// @param bReadOnly If true, the functions are only listed as selectable text.
	static void DrawFunctionsTable(UObject* InObject, const FString& InSearchString = "", bool bAsTreeNodes = false, bool bReadOnly = false);
	
	/// @brief Draws ImGui class functions in tabular format for the given object.
	/// @param InObject The owning object of the functions being drawn.
	/// @param InFunctions Functions to draw in the table.
	/// @param bAsTreeNodes The function rows will be tree nodes and expandable in place with a context menu instead of an open button.
	/// @param bReadOnly If true, the functions are only listed as selectable text.
	static void DrawFunctionsTable(UObject* InObject, const TArray<UFunction*>& InFunctions, bool bAsTreeNodes = false, bool bReadOnly = false);
	
	/// @brief Draw an icon button that toggles a windows read only state, where the icon is grayed out while only viewing.
	/// @returns True if it was pressed, false otherwise.
	static bool DrawReadOnlyButton(bool& bReadOnly);

	/// @brief Draw controls for a list (Array / Map / Set) with buttons for adding and clearing the list.
	/// @param InNumElements Number of elements in the list.
	/// @param bAddedElement True if an element was added, false if not.
	/// @param bRemovedAllElements True if all elements should be cleared, false if not.
	/// @param bReadOnly Should the controls be disabled (read-only)?
	static void DrawListControls(int32 InNumElements, bool& bAddedElement, bool& bRemovedAllElements, bool bReadOnly = false);

	/// @brief Draw controls for an array and add/remove functionality.
	/// @param InArrayHelper Array helper for removing/adding from the array.
	/// @param bReadOnly Should the controls be disabled (read-only)?
	/// @returns True if the array was modified, false otherwise.
	static bool DrawArrayControls(FScriptArrayHelper& InArrayHelper, bool bReadOnly = false);

	/// @brief Draw controls for a set and add/remove functionality.
	/// @param InSetHelper Set helper for removing/adding from the set.
	/// @param bReadOnly Should the controls be disabled (read-only)?
	/// @returns True if the set was modified, false otherwise.
	static bool DrawSetControls(FScriptSetHelper& InSetHelper, bool bReadOnly = false);

	/// @brief Draw controls for a map and add/remove functionality.
	/// @param InMapHelper Map helper for removing/adding from the map.
	/// @param bReadOnly Should the controls be disabled (read-only)?
	/// @returns True if the map was modified, false otherwise.
	static bool DrawMapControls(FScriptMapHelper& InMapHelper, bool bReadOnly = false);

	/// @brief Draw controls for an array and add/remove functionality.
	/// @param InArray Array that can be added/cleared via array controls.
	/// @param InDefaultValue The default value added via the controls.
	/// @param bReadOnly Should the controls be disabled (read-only)?
	template<typename T>
	static void DrawArrayControls(TArray<T>& InArray, const T InDefaultValue, bool bReadOnly = false);

	/// @brief Draw controls for a set and add/remove functionality.
	/// @param InSet Set that can be added/cleared via array controls.
	/// @param InDefaultValue The default value added via the controls.
	/// @param bReadOnly Should the controls be disabled (read-only)?
	template<typename T>
	static void DrawSetControls(TSet<T>& InSet, const T InDefaultValue, bool bReadOnly = false);

	/// @brief Draw controls for a map and add/remove functionality.
	/// @param InMap Map that can be added/cleared via array controls.
	/// @param InDefaultKey The default key added via the controls.
	/// @param bReadOnly Should the controls be disabled (read-only)?
	template<typename K, typename V>
	static void DrawMapControls(TMap<K, V>& InMap, const K InDefaultKey, bool bReadOnly = false);
	
	/// @brief Draw a string combo box.
	/// @param OutStringValue The selected string value.
	/// @param InStrings List of strings populate the combo box with.
	/// @returns True if the selection has changed, false if not.
	static bool DrawStringComboBox(FString& OutStringValue, const TArray<FString>& InStrings);

	/// @brief Draw a name combo box.
	/// @param OutNameValue The selected name value.
	/// @param InNames List of names populate the combo box with.
	/// @returns True if the selection has changed, false if not.
	static bool DrawNameComboBox(FName& OutNameValue, const TArray<FName>& InNames);

	/// @brief Draw an object combo box.
	/// @param OutObjectValue The selected object value. Can be any UObject type.
	/// @param InObjects List of objects populate the combo box with.
	/// @param InNameContext Context level to draw each object name text.
	/// @returns True if the selection has changed, false if not.
	static bool DrawObjectComboBox(UObject*& OutObjectValue, const TArray<UObject*>& InObjects, const ETBNameContextLevel InNameContext = ETBNameContextLevel::Partial);

	/// @brief Draw an object combo box listing all assets and in-world objects for the given class type.
	/// @param OutObjectValue The selected object value. Can be any UObject type.
	/// @param InObjectFilter The class type and filter level to populate the combo box with.
	/// @param InNameContext Context level to draw each objects name text.
	/// @returns True if the selection has changed, false if not.
	static bool DrawObjectComboBox(UObject*& OutObjectValue, const FTBDebugObjectFilter& InObjectFilter = FTBDebugObjectFilter::DefaultObjectFilter, const ETBNameContextLevel InNameContext = ETBNameContextLevel::Partial);
	
	/// @brief Draw an asset combo box.
	/// @param OutAssetValue The selected asset data value.
	/// @param InAssetFilter Filter used for searching the asset registry to populate the combo box with.
	/// @returns True if the selection has changed, false if not.
	static bool DrawAssetComboBox(FAssetData& OutAssetValue, const FARFilter& InAssetFilter);

	/// @brief Draw an asset combo box.
	/// @param OutClassValue The selected class value. Can be any UClass type.
	/// @param InClassTypes The class types to populate the combo box with.
	/// @returns True if the selection has changed, false if not.
	static bool DrawClassComboBox(UClass*& OutClassValue, const TArray<UClass*>& InClassTypes);
	
	/// @brief Draw a class combo box listing all classes of the given class type.
	/// @param OutClassValue The selected class value. Can be any UClass type.
	/// @param InClassType The class types to populate the combo box with.
	/// @returns True if the selection has changed, false if not.
	static bool DrawClassComboBox(UClass*& OutClassValue, const TSubclassOf<UObject>& InClassType = nullptr);

	/// @brief Draw a struct combo box listing all available struct types from a given base struct.
	/// @note If base struct is null all available structs will be listed.
	/// @param OutStructValue The selected struct type value.
	/// @param InBaseStruct The struct types to populate the combo box with.
	/// @returns True if the selection has changed, false if not.
	static bool DrawStructComboBox(const UScriptStruct*& OutStructValue, const UScriptStruct* InBaseStruct = nullptr);

	/// @brief Draw an enum combo box by type.
	/// @param OutEnumValue The selected enum value. Can be any byte-based enum.
	/// @param bDrawMaxValue Option to not draw the max value if enum ranges are in use.
	/// @returns True if the selection has changed, false if not.
	template<typename EnumType, typename = TEnableIf<TIsEnum<EnumType>::Value>::Type>
	static bool DrawEnumComboBox(TEnumAsByte<EnumType>& OutEnumValue, bool bDrawMaxValue = false);
	
	/// @brief Draw an enum combo box by type.
	/// @param OutEnumValue The selected enum value. Can be any UEnum type.
	/// @param bDrawMaxValue Option to not draw the max value if enum ranges are in use.
	/// @returns True if the selection has changed, false if not.
	template<typename EnumType, typename = TEnableIf<TIsEnum<EnumType>::Value>::Type>
	static bool DrawEnumComboBox(EnumType& OutEnumValue, bool bDrawMaxValue = false);

	/// @brief Draw an enum combo box by type.
	/// @param OutEnumValue The selected enum value.
	/// @param InEnum Enum type, used to populate combo box.
	/// @param bDrawMaxValue Option to not draw the max value if enum ranges are in use.
	/// @returns True if the selection has changed, false if not.
	static bool DrawEnumComboBox(int64& OutEnumValue, const UEnum* InEnum, bool bDrawMaxValue = false);

	/// @brief Draw an ImGui text element using the given enum as a byte value.
	/// @param InEnumValue Any byte-based enum to draw.
	template<typename EnumType, typename = TEnableIf<TIsEnum<EnumType>::Value>::Type>
	static void DrawEnumText(TEnumAsByte<EnumType>& InEnumValue);

	/// @brief Draw an ImGui text element using the given enum value.
	/// @param InEnumValue Any UEnum type to draw as text.
	template<typename EnumType, typename = TEnableIf<TIsEnum<EnumType>::Value>::Type>
	static void DrawEnumText(const EnumType& InEnumValue);

	/// @brief Draw an ImGui text element using the given enum value and object.
	/// @param InEnumValue Enum integer-based value.
	/// @param InEnum Enum type to draw.
	static void DrawEnumText(int64 InEnumValue, const UEnum* InEnum);

	/// @brief Draw the table of a graph's lines and its plot, sampling the graph as it is drawn.
	/// @param InGraph Graph to draw.
	/// @param bReadOnly If true, lines cannot be removed from the graph.
	static void DrawGraph(FTBDebugGraph& InGraph, bool bReadOnly = false);

	/// @brief Draw a registered or custom graph by its name, like TBDebugGraphs::Graph_Network for example.
	/// @param InGraphName Name the graph is registered or saved under.
	static void DrawGraph(FName InGraphName);

	/// @brief Draw what a scene capture sees, capturing it again each time.
	/// @param InSceneCapture Scene capture to draw, its texture is resized to what is drawn.
	/// @param InSize Size to draw it at.
	/// @param InRenderScale Scale of the texture against the size it is drawn at.
	static void DrawSceneCapture(USceneCaptureComponent2D* InSceneCapture, const ImVec2& InSize, float InRenderScale = 1.0f);

	/// @brief Draw a marker for a pawn on a map, with a line for the way it faces.
	/// @param InPawn Pawn to draw the marker of.
	/// @param InPosition Screen position of the pawn on the map.
	/// @param bDrawName Should the name of the player be drawn beside the marker?
	static void DrawPawnMarker(const APawn* InPawn, const FVector2D& InPosition, bool bDrawName = false);
	
private:

	/// @brief Hold a physics object where the gizmo has moved it, and let it go with the velocity of the drag.
	/// @note This makes it function similarly to the editor gizmo for physics simulated objects when ejected in PIE.
	/// @param InComponent Component that is simulating physics.
	/// @param InTransform World transform the gizmo has given the component.
	/// @param InDragID ID the drag is kept under in the data registry.
	/// @param bMoved True if the gizmo moved the component this frame, which starts a drag.
	static void UpdatePhysicsGizmoDrag(UPrimitiveComponent* InComponent, const FTransform& InTransform, uint32 InDragID, bool bMoved);

	/// @brief Recursive function used by DrawGameplayTagNodeTree to check if a node or its children passes the search filter.
	/// @param InTag Tag to filter against the search string.
	/// @param InSearchString Text to search for in gameplay tag.
	/// @param bSearchChildren Should recursively search the Tag's children.
	/// @returns True if the given tag or its one of its children passes the search filter. False otherwise.
	static bool FilterTag_Recursive(const FGameplayTag InTag, const FString& InSearchString, bool bSearchChildren = true);
};

template<TBDebugTemplateUtils::HasStaticStruct T>
FORCEINLINE bool FTBDebugWidgetLibrary::DrawStructByType(T* InStructData, bool bReadOnly)
{
	return DrawStruct(T::StaticStruct(), static_cast<void*>(InStructData), bReadOnly);
}

template<typename T>
void FTBDebugWidgetLibrary::DrawArrayControls(TArray<T>& InArray, const T InDefaultValue, bool bReadOnly)
{
	bool bAddedElement = false, bRemovedAllElements = false;
	DrawListControls(InArray.Num(), bAddedElement, bRemovedAllElements, bReadOnly);
	if (bAddedElement)
	{
		InArray.Add(InDefaultValue);
	}
	
	if (bRemovedAllElements)
	{
		InArray.Empty();
	}
}

template<typename T>
void FTBDebugWidgetLibrary::DrawSetControls(TSet<T>& InSet, const T InDefaultValue, bool bReadOnly)
{
	bool bAddedElement = false, bRemovedAllElements = false;
	DrawListControls(InSet.Num(), bAddedElement, bRemovedAllElements, bReadOnly);
	if (bAddedElement)
	{
		InSet.FindOrAdd(InDefaultValue);
	}
	
	if (bRemovedAllElements)
	{
		InSet.Empty();
	}
}

template<typename K, typename V>
void FTBDebugWidgetLibrary::DrawMapControls(TMap<K, V>& InMap, const K InDefaultKey, bool bReadOnly)
{
	bool bAddedElement = false, bRemovedAllElements = false;
	DrawListControls(InMap.Num(), bAddedElement, bRemovedAllElements, bReadOnly);
	if (bAddedElement)
	{
		InMap.FindOrAdd(InDefaultKey);
	}
	
	if (bRemovedAllElements)
	{
		InMap.Empty();
	}
}

template<typename EnumType, typename>
bool FTBDebugWidgetLibrary::DrawEnumComboBox(TEnumAsByte<EnumType>& OutEnumValue, bool bDrawMaxValue)
{
	EnumType EnumValue = OutEnumValue.GetValue();
	const bool bSelectionChanged = DrawEnumComboBox(EnumValue, bDrawMaxValue);
	OutEnumValue = EnumValue;
	return bSelectionChanged;
}

template<typename EnumType, typename>
bool FTBDebugWidgetLibrary::DrawEnumComboBox(EnumType& OutEnumValue, bool bDrawMaxValue)
{
	const UEnum* const Enum = StaticEnum<EnumType>();
	check(IsValid(Enum));
	
	int64 EnumIndex = static_cast<int64>(OutEnumValue);
	const bool bSelectionChanged = DrawEnumComboBox(EnumIndex, Enum, bDrawMaxValue);
	OutEnumValue = static_cast<EnumType>(EnumIndex);
	return bSelectionChanged;
}

template<typename EnumType, typename>
void FTBDebugWidgetLibrary::DrawDetailsRow(const char* InLabel, const EnumType& InEnumValue, bool bAlignToTreeNode)
{
	BeginDetailsRow(InLabel, bAlignToTreeNode);
	DrawEnumText(InEnumValue);
}

template<typename EnumType, typename>
void FTBDebugWidgetLibrary::DrawEnumText(TEnumAsByte<EnumType>& InEnumValue)
{
	EnumType EnumValue = InEnumValue.GetValue();
	DrawEnumText(EnumValue);
}

template<typename EnumType, typename>
void FTBDebugWidgetLibrary::DrawEnumText(const EnumType& InEnumValue)
{
	if constexpr (TBDebugTemplateUtils::IsUnrealEnum<EnumType>)
	{
		const UEnum* const Enum = StaticEnum<EnumType>();
		check(IsValid(Enum));
	
		int64 EnumIndex = static_cast<int64>(InEnumValue);
		DrawEnumText(EnumIndex, Enum);
		return;
	}

	if constexpr (TBDebugTemplateUtils::HasEnumToString<EnumType>)
	{
		ImGui::Text(TCHAR_TO_UTF8(EnumToString(InEnumValue)));
		return;
	}

	static_assert("DrawEnumText: EnumType must be a UENUM (IsUnrealEnum) or have EnumToString implemented (HasEnumToString)!");
}
