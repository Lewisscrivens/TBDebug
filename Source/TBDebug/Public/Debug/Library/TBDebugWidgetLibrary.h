// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Widgets/TBDebugWidget_SearchBar.h"

class UWorld;
class UPlayerInput;
class FProperty;

struct ImVec2;
struct ImDrawList;
struct ImGuiTextFilter;

struct FGameplayTag;
struct FGameplayTagContainer;
struct FGameplayTagNode;
struct FInstancedStruct;
struct FAssetData;
struct FARFilter;

#define BOOL_STRING(Value) Value ? TEXT("True") : TEXT("False")
#define BOOL_TEXT(Value) Value ? "true" : "false"

/// @brief Position of the text in whatever context is being used.
enum class EImGuiPositionOffset : uint8
{
	TopLeft,
	TopRight,
	TopMiddle,
	MiddleLeft,
	MiddleRight,
	Middle,
	BottomLeft,
	BottomRight,
	BottomMiddle
};

namespace FTBDebugTemplateUtils
{
	template<typename T>
	concept HasStaticStruct = requires
	{
		{ T::StaticStruct() } -> std::convertible_to<const UScriptStruct*>;
	};
}

/// @brief Collection of ImGui draw utility functions for Unreal types.
class TBDEBUG_API FTBDebugWidgetLibrary
{
	
public:
	
	/// @brief Get the screen-space position based off the EImGuiPosition within the ImGui viewport.
	/// @param InPositionOffset Offset position to get within the viewport.
	/// @returns Viewports screen-space position for the InPositionOffset.
	static FVector2D GetViewportPosition(const EImGuiPositionOffset InPositionOffset);

	/// @brief Get the window-space position based off the EImGuiPosition within the ImGui viewport.
	/// @param InPositionOffset Offset position to get within window.
	/// @returns Active windows screen-space position for the InPositionOffset.
	static FVector2D GetWindowPosition(const EImGuiPositionOffset InPositionOffset);

	/// @brief Calculates the position of text with padding based on the specified position offset.
	/// @param InText The text to calculate the position for.
	/// @param InPosition The base position to calculate the text position from.
	/// @param InPositionOffset The offset to apply to the base position.
	/// @param InEdgePadding The padding to apply to the text position.
	/// @returns The calculated position of the text with the specified padding.
	static FVector2D GetTextPosition(const FString& InText, const FVector2D& InPosition, const EImGuiPositionOffset InPositionOffset, float InEdgePadding = 5.0f);

	/// @brief Draws ImGui text with optional shadow and screen location.
	/// @param InText String to draw on screen.
	/// @param InPositionOffset Offset location within window to draw the text.
	/// @param InColor Color to draw the text.
	/// @param bShadow Draw shadow behind the text to make it more visible against backgrounds of the same color.
	/// @param InEdgePadding Padding from the position offset.
	static void DrawScreenSpaceText(const FString& InText, const EImGuiPositionOffset InPositionOffset, const FColor& InColor = FColor::Red, bool bShadow = true, float InEdgePadding = 5.0f);
	
	/// @brief Draws ImGui text with optional shadow and screen location.
	/// @param InText String to draw on screen within the ImGui viewport.
	/// @param InPosition 2D screen-space offset to draw the text.
	/// @param InColor Color to draw the text.
	/// @param bShadow Draw shadow behind the text to make it more visible against backgrounds of the same color.
	static void DrawScreenSpaceText(const FString& InText, const FVector2D& InPosition, const FColor& InColor = FColor::Red, bool bShadow = true);

	/// @brief Draws ImGui text with optional shadow and window location.
	/// @note This will draw using the active windows draw list.
	/// @param InText String to draw on screen within the active window.
	/// @param InPositionOffset Offset location within window to draw the text.
	/// @param InColor Color to draw the text.
	/// @param bShadow Draw shadow behind the text to make it more visible against backgrounds of the same color.
	/// @param InEdgePadding Padding from the position offset.
	static void DrawWindowSpaceText(const FString& InText, const EImGuiPositionOffset InPositionOffset, const FColor& InColor = FColor::Red, bool bShadow = true, float InEdgePadding = 5.0f);
	
	/// @brief Draws ImGui text with optional shadow and window location.
	/// @note This will draw using the active windows draw list.
	/// @param InText String to draw on screen within the active window.
	/// @param InPosition 2D window-space offset to draw the text.
	/// @param InColor Color to draw the text.
	/// @param bShadow Draw shadow behind the text to make it more visible against backgrounds of the same color.
	static void DrawWindowSpaceText(const FString& InText, const FVector2D& InPosition, const FColor& InColor = FColor::Red, bool bShadow = true);

	/// @brief Draws ImGui text with optional shadow and screen location to a given draw list.
	/// @param InText String to draw on screen.
	/// @param InPosition 2D screen-space offset to draw the text.
	/// @param InColor Color to draw the text.
	/// @param bShadow Draw shadow behind the text to make it more visible against backgrounds of the same color.
	/// @param InDrawList ImGui draw list to add the text to.
	static void DrawText(const FString& InText, const FVector2D& InPosition, const FColor& InColor, bool bShadow, ImDrawList* InDrawList);
	
	/// @brief Get ImGui screen position from world location.
	/// @param InLocation World location to convert to a screen-space 2D offset.
	/// @returns Screen-space 2D offset.
	static FVector2D WorldSpaceToScreenSpace(const FVector& InLocation);

	/// @brief Check if a screen-space position is valid.
	/// @param InLocation 2D screen-space location to check.
	/// @returns True if the screen position is valid, false otherwise.
	static bool IsValidScreenPosition(const FVector2D& InLocation);

	/// @brief Check if a given world location is on screen. (Even if it's behind something else)
	/// @param InLocation 3D world-space location to check.
	/// @returns True if the world location is on screen, false otherwise.
	static bool IsPointOnScreen(const FVector& InLocation);
	
	/// @brief Draw rect in screen-space from a given world location and box extent.
	/// @param InLocation World location to translate to screen-space.
	/// @param InExtent 2D extent for the calculated screen-space location to draw the box.
	/// @param InColor Color to draw the screen-space box.
	/// @param InContext Optional context string to draw at the centre of the box.
	static void DrawScreenSpaceBox(const FVector& InLocation, const FVector& InExtent, const FColor& InColor = FColor::Red, const FString& InContext = "");

	/// @brief Draw rect in screen-space for a given actor.
	/// @param InActor Actor to draw screen-space box for.
	/// @param InColor Color to draw the screen-space box.
	/// @param InContext Optional context string to draw at the centre of the box.
	static void DrawActorScreenSpaceBox(const AActor* InActor, const FColor& InColor = FColor::Red, const FString& InContext = "");

	/// @brief Draw a world-space box for a given actor.
	/// @param InActor Actor to draw world-space box for.
	/// @param InColor Color to draw the world-space box.
	static void DrawActorWorldSpaceBox(const AActor* InActor, const FColor& InColor = FColor::Red);
	
	/// @brief Draws an ImGui button that will open an TBDebugWindow_Actor instance for a given actor.
	/// @param InActor Actor to open window for.
	static void DrawActorButton(AActor* InActor);
	
	/// @brief Draws ImGui representation of a FVector.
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

	/// @brief Draws ImGui representation of an objects FTransform.
	/// @param InObject Object to draw the transform for.
	/// @param bReadOnly Transform drawn can only be viewed and not edited.
	/// @returns True if the FTransform has been edited, false otherwise.
	static bool DrawObjectTransform(UObject* InObject, bool bReadOnly = false);
	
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
	
	/// @brief Draw ImGui UObject as button or dropdown.
	/// @param OutObject If bReadOnly it is the object to open TBDebugWindow_Object for, otherwise it's the current object value.
	/// @param InClassType If not bReadOnly, it's used to populate the object combo box with objects of this class type.
	/// @param bReadOnly If bReadOnly the object is drawn as a button that will open a TBDebugWindow_Object, otherwise a combo box is drawn.
	/// @returns True if the object selection was changed, false otherwise.
	static bool DrawObject(UObject*& OutObject, const TSubclassOf<UObject>& InClassType = nullptr, bool bReadOnly = false);

	/// @brief Draw ImGui UObject as a button when pressed will open an object window.
	/// @param InObject Object to open TBDebugWindow_Object for.
	/// @param bReadOnly Specifies if the object window opened will be read only.
	/// @returns True if the button was pressed to open the object in a window, false otherwise.
	static bool DrawObject(UObject* InObject, bool bReadOnly);

	/// @brief Draw ImGui UClass as button or dropdown containing all classes of type InClassType. 
	/// @note InClassType is optional here, leave as nullptr to assume it can be set to any type of UObject subclass.
	/// @npte InClassType does nothing in the case the draw function is marked as read only.
	/// @param OutClass Value of the class to draw.
	/// @param InClassType The class type to populate the combo box with if bReadOnly is false.
	/// @param bReadOnly If read-only, the class is drawn as text. Otherwise, it is drawn as a class dropdown widget.
	/// @returns True if the class value was modified, false otherwise.
	static bool DrawClass(UClass*& OutClass, const TSubclassOf<UObject>& InClassType = nullptr, bool bReadOnly = false);
	
	/// @brief Draw ImGui FScriptDelegate as a tree node containing the object and function binding.
	/// @param InDelegate Delegate to draw.
	/// @param bReadOnly If read-only the bound function cannot be removed or opened in a function window.
	/// @returns True if the delegate was modified (removed binding), false otherwise.
	static bool DrawDelegate(FScriptDelegate* InDelegate, bool bReadOnly = false);
	
	/// @brief Draw ImGui FMulticastScriptDelegate as a tree node containing its bindings in tabular format.
	/// @param InDelegate Multicast delegate to draw.
	/// @param bReadOnly If read-only the bound functions cannot be removed or opened in a function window.
	/// @returns True if the delegate was modified (removed bindings), false otherwise.
	static bool DrawMulticastDelegate(FMulticastScriptDelegate* InDelegate, bool bReadOnly = false);
	
	/// @brief Draw ImGui representation of a UStructs properties drawn under a tree node.
	/// @param InScriptStruct Script struct type of the struct being drawn.
	/// @param InStructMemory Struct values memory ptr.
	/// @param bReadOnly Can the structures properties be modified? True if so, false otherwise.
	/// @returns True if modified, false otherwise.
	static bool DrawStruct(const UScriptStruct* InScriptStruct, void* InStructMemory, bool bReadOnly = false);

	/// @brief Draw ImGui representation of a UStruct.
	/// @param InStructData Struct value being drawn.
	/// @param bReadOnly Can the structures properties be modified? True if so, false otherwise.
	/// @returns True if modified, false otherwise.
	static bool DrawInstancedStruct(FInstancedStruct* InStructData, bool bReadOnly = false);

	/// @brief Draw ImGui representation of a UStruct's properties in a table.
	/// @param InScriptStruct Script struct type of the struct being drawn.
	/// @param InStructMemory Struct values memory ptr.
	/// @param bReadOnly Can the structures properties be modified? True if so, false otherwise.
	/// @returns True if modified, false otherwise.
	static bool DrawStructProperties(const UScriptStruct* InScriptStruct, void* InStructMemory, bool bReadOnly = false);

	/// @brief Draw ImGui representation of a UStruct by data type by drawing each property via DrawProperty.
	/// @param InStructData Any UStruct type or any specialized struct type that implements StaticStruct.
	/// @param bReadOnly Can the structures properties be modified? True if so, false otherwise.
	/// @returns True if modified, false otherwise.
	template<FTBDebugTemplateUtils::HasStaticStruct T>
	static bool DrawStructByType(T* InStructData, bool bReadOnly = false);

	/// @brief Draws ImGui UFunction and allows calling it in a drop-down if not read only.
	/// @param InFunction Function to draw.
	/// @param InObject Owning object of the function. Can be nullptr if bReadOnly is true.
	/// @param bReadOnly If true function is drawn as text, otherwise its drawn as a button that opens a function window.
	static void DrawFunction(UFunction* InFunction, UObject* InObject, bool bReadOnly = false);

	/// @brief Draw ImGui UFunction input and output parameters in a tabular view.
	/// @param InFunction Function to draw properties for in a table format.
	/// @param InFunctionParams Memory used to store function parameters.
	static void DrawFunctionTable(UFunction* InFunction, void* InFunctionParams);

	/// @brief Draws ImGui actor hierarchy panel.
	/// @param InActor Actor to draw component tree view for.
	/// @param OutComponent Selected component from the tree view.
	static void DrawActorHierarchyPanel(AActor* InActor, UActorComponent*& OutComponent);

	/// @brief Draws ImGui actor details panel. Same as DrawClassDetailsPanel but draws outline on actor.
	/// @param InActor Actor to draw details-panel for.
	/// @param InSearchFilter Search filter used to filter properties and functions.
	/// @param bReadOnly Passed through to any draw functions for drawing details which indicates if modifications can be made.
	static void DrawActorDetailsPanel(AActor* InActor, FTBDebugWidget_SearchBar& InSearchFilter, bool bReadOnly = false);

	/// @brief Draws ImGui component details panel. Same as DrawClassDetailsPanel but draws outline on component if primitive.
	/// @param InComponent Component to draw details-panel for.
	/// @param InSearchFilter Search filter used to filter properties and functions.
	/// @param bReadOnly Passed through to any draw functions for drawing details which indicates if modifications can be made.
	static void DrawComponentDetailsPanel(UActorComponent* InComponent, FTBDebugWidget_SearchBar& InSearchFilter, bool bReadOnly = false);

	/// @brief Draws ImGui class details panel.
	/// @param InClass Class to draw details-panel containing a tab for properties, functions and a transform if available.
	/// @param InObject Object instance details are being drawn for.
	/// @param InSearchFilter Search filter used to filter properties and functions.
	/// @param bReadOnly Passed through to any draw functions for drawing details which indicates if modifications can be made.
	static void DrawClassDetailsPanel(UClass* InClass, UObject* InObject, FTBDebugWidget_SearchBar& InSearchFilter, bool bReadOnly = false);

	/// @brief Draws ImGui class properties filtered into categories if possible.
	/// @param InClass Class to draw properties for.
	/// @param InObject Object instance properties are being drawn for.
	/// @param InSearchFilter Search filter used to filter drawn properties by property names.
	/// @param bReadOnly Passed through to the property draw functions which indicate if they can be modified.
	static void DrawClassProperties(UClass* InClass, UObject* InObject, FTBDebugWidget_SearchBar& InSearchFilter, bool bReadOnly = false);

	/// @brief Draws ImGui class functions.
	/// @param InClass Class to draw functions for.
	/// @param InObject Object instance functions are being drawn for.
	/// @param InSearchFilter Search filter used to filter drawn functions.
	/// @param bReadOnly When true, functions are drawn as text. If false, they are drawn in a tabular view with button to open function window.
	static void DrawClassFunctions(UClass* InClass, UObject* InObject, FTBDebugWidget_SearchBar& InSearchFilter, bool bReadOnly = false);

	/// @brief Draws ImGui FProperty value, will filter down into the correct draw function.
	/// @param InProperty Generic property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawProperty(const FProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FBoolProperty within a container.
	/// @param InProperty Bool property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawBoolProperty(const FBoolProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FIntProperty within a container.
	/// @param InProperty Signed 32-bit integer property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawIntProperty(const FIntProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FFloatProperty within a container.
	/// @param InProperty Float property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawFloatProperty(const FFloatProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FDoubleProperty within a container.
	/// @param InProperty Double property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawDoubleProperty(const FDoubleProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FInt8Property within a container.
	/// @param InProperty Signed 8-bit integer property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawInt8Property(const FInt8Property* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FInt16Property within a container.
	/// @param InProperty Signed 16-bit integer property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawInt16Property(const FInt16Property* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FInt64Property within a container.
	/// @param InProperty Signed 64-bit integer property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawInt64Property(const FInt64Property* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FUInt16Property within a container.
	/// @param InProperty unsigned 16-bit integer property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawUInt16Property(const FUInt16Property* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FUInt32Property within a container.
	/// @param InProperty unsigned 32-bit integer property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawUInt32Property(const FUInt32Property* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FUInt64Property within a container.
	/// @param InProperty unsigned 64-bit integer property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawUInt64Property(const FUInt64Property* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FByteProperty within a container.
	/// @param InProperty Byte property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawByteProperty(const FByteProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FStrProperty within a container.
	/// @param InProperty String property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawStrProperty(const FStrProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FNameProperty within a container.
	/// @param InProperty Name property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawNameProperty(const FNameProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FTextProperty within a container.
	/// @param InProperty Text property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawTextProperty(const FTextProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FEnumProperty within a container.
	/// @param InProperty Enum property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawEnumProperty(const FEnumProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FObjectProperty within a container.
	/// @param InProperty Object property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawObjectProperty(const FObjectProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FWeakObjectProperty within a container.
	/// @param InProperty Weak object property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawWeakObjectProperty(const FWeakObjectProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FSoftObjectProperty within a container.
	/// @param InProperty Soft object property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawSoftObjectProperty(const FSoftObjectProperty* InProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Draws ImGui FClassProperty within a container.
	/// @param InProperty Class property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawClassProperty(const FClassProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FSoftClassProperty within a container.
	/// @param InProperty Soft class property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawSoftClassProperty(const FSoftClassProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FArrayProperty within a container.
	/// @param InProperty Array property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawArrayProperty(const FArrayProperty* InProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Draws ImGui FMapProperty within a container.
	/// @param InProperty Map property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawMapProperty(const FMapProperty* InProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Draws ImGui FSetProperty within a container.
	/// @param InProperty Set property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawSetProperty(const FSetProperty* InProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Draws ImGui FDelegateProperty within a container.
	/// @param InProperty Delegate property to draw.
	/// @param InContainer Container memory holding the properties value data.//
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawDelegateProperty(const FDelegateProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FMulticastDelegateProperty within a container.
	/// @param InProperty Multicast delegate property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawMulticastDelegateProperty(const FMulticastDelegateProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FStructProperty within a container.
	/// @param InProperty Struct property to draw.
	/// @param InContainer Container memory holding the properties value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawStructProperty(const FStructProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draw a string combo box.
	/// @param OutStringValue The selected string value.
	/// @param InStrings List of strings populate the combo box with.
	/// @param InSearchFilter Optional search filter rendered inside the combo box at the top.
	/// @returns True if the selection has changed, false if not.
	static bool DrawStringComboBox(FString& OutStringValue, const TArray<FString>& InStrings, TOptional<FTBDebugWidget_SearchBar> InSearchFilter = {});

	/// @brief Draw a name combo box.
	/// @param OutNameValue The selected name value.
	/// @param InNames List of names populate the combo box with.
	/// @param InSearchFilter Optional search filter rendered inside the combo box at the top.
	/// @returns True if the selection has changed, false if not.
	static bool DrawNameComboBox(FName& OutNameValue, const TArray<FName>& InNames, TOptional<FTBDebugWidget_SearchBar> InSearchFilter = {});

	/// @brief Draw an object combo box.
	/// @param OutObjectValue The selected object value. Can be any UObject type.
	/// @param InObjects List of objects populate the combo box with.
	/// @param InSearchFilter Optional search filter rendered inside the combo box at the top.
	/// @returns True if the selection has changed, false if not.
	static bool DrawObjectComboBox(UObject*& OutObjectValue, const TArray<UObject*>& InObjects, TOptional<FTBDebugWidget_SearchBar> InSearchFilter = {});

	/// @brief Draw an object combo box listing all assets and in-world objects for the given class type.
	/// @param OutObjectValue The selected object value. Can be any UObject type.
	/// @param InClassType The class type to populate the combo box with.
	/// @param InSearchFilter Optional search filter rendered inside the combo box at the top.
	/// @returns True if the selection has changed, false if not.
	static bool DrawObjectComboBox(UObject*& OutObjectValue, const TSubclassOf<UObject>& InClassType = nullptr, TOptional<FTBDebugWidget_SearchBar> InSearchFilter = {});
	
	/// @brief Draw an asset combo box.
	/// @param OutAssetValue The selected asset data value.
	/// @param InAssetFilter Filter used for searching the asset registry to populate the combo box with.
	/// @param InSearchFilter Optional search filter rendered inside the combo box at the top.
	/// @returns True if the selection has changed, false if not.
	static bool DrawAssetComboBox(FAssetData& OutAssetValue, const FARFilter& InAssetFilter, TOptional<FTBDebugWidget_SearchBar> InSearchFilter = {});

	/// @brief Draw an asset combo box.
	/// @param OutClassValue The selected class value. Can be any UClass type.
	/// @param InClassTypes The class types to populate the combo box with.
	/// @param InSearchFilter Optional search filter rendered inside the combo box at the top.
	/// @returns True if the selection has changed, false if not.
	static bool DrawClassComboBox(UClass*& OutClassValue, const TArray<UClass*>& InClassTypes, TOptional<FTBDebugWidget_SearchBar> InSearchFilter = {});
	
	/// @brief Draw a class combo box listing all classes of the given class type.
	/// @param OutClassValue The selected class value. Can be any UClass type.
	/// @param InClassType The class types to populate the combo box with.
	/// @param InSearchFilter Optional search filter rendered inside the combo box at the top.
	/// @returns True if the selection has changed, false if not.
	static bool DrawClassComboBox(UClass*& OutClassValue, const TSubclassOf<UObject>& InClassType, TOptional<FTBDebugWidget_SearchBar> InSearchFilter = {});

	/// @brief Draw an enum combo box by type.
	/// @param OutEnumValue The selected enum value. Can be any byte based enum.
	/// @param bDrawMaxValue Option to not draw the max value if enum ranges are in use.
	/// @returns True if the selection has changed, false if not.
	template <typename EnumType, typename = typename TEnableIf<TIsEnum<EnumType>::Value>::Type>
	static bool DrawEnumComboBox(TEnumAsByte<EnumType>& OutEnumValue, bool bDrawMaxValue = false);
	
	/// @brief Draw an enum combo box by type.
	/// @param OutEnumValue The selected enum value. Can be any UEnum type.
	/// @param bDrawMaxValue Option to not draw the max value if enum ranges are in use.
	/// @returns True if the selection has changed, false if not.
	template <typename EnumType, typename = typename TEnableIf<TIsEnum<EnumType>::Value>::Type>
	static bool DrawEnumComboBox(EnumType& OutEnumValue, bool bDrawMaxValue = false);

	/// @brief Draw an enum combo box by type.
	/// @param OutEnumValue The selected enum value.
	/// @param InEnum Enum type, used to populate combo box.
	/// @param bDrawMaxValue Option to not draw the max value if enum ranges are in use.
	/// @returns True if the selection has changed, false if not.
	static bool DrawEnumComboBox(int64& OutEnumValue, const UEnum* InEnum, bool bDrawMaxValue = false);

	/// @brief Draw an ImGui text element using the given enum as byte value.
	/// @param InEnumValue Any byte based enum to draw.
	template <typename EnumType, typename = typename TEnableIf<TIsEnum<EnumType>::Value>::Type>
	static void DrawEnumText(TEnumAsByte<EnumType>& InEnumValue);

	/// @brief Draw an ImGui text element using the given enum value.
	/// @param InEnumValue Any UEnum type to draw as text.
	template <typename EnumType, typename = typename TEnableIf<TIsEnum<EnumType>::Value>::Type>
	static void DrawEnumText(const EnumType& InEnumValue);

	/// @brief Draw an ImGui text element using the given enum value and object.
	/// @param InEnumValue Enum integer based value.
	/// @param InEnum Enum type to draw.
	static void DrawEnumText(int64 InEnumValue, const UEnum* InEnum);
	
private:

	/// @brief Get position based off the EImGuiPosition with the given size and position values.
	/// @param InPositionOffset Position offset within InPosition and InSize.
	/// @param InPosition Base position to find positional offset for. (This should be the top left corner for ImGui)
	/// @param InSize Size of area to get position with in. (This should be the relative offset from InPosition to the bottom right corner for ImGui)
	/// @returns 2D Co-ordinates for the given position offset.
	static FVector2D GetPosition(const EImGuiPositionOffset InPositionOffset, const FVector2D& InPosition, const FVector2D& InSize);
	
	/// @brief Recursive function used by DrawGameplayTagNodeTree to check if a node or its children passes the search filter.
	/// @param InTag Tag to filter against the search string.
	/// @param InSearchString Text to search for in gameplay tag.
	/// @param bSearchChildren Should recursively search the Tag's children.
	/// @returns True if the given tag or its one of its children passes the search filter. False otherwise.
	static bool FilterTag_Recursive(const FGameplayTag InTag, const FString& InSearchString, bool bSearchChildren = true);
	
	/// @brief Recursive function used by DrawActorHierarchyPanel to draw a tree view of a component and its attached children.
	/// @param InRootComponent Root scene component to draw tree view for.
	/// @param OutSelectedComponent Component that is selected from the tree.
	static void DrawActorHierarchyPanel_SceneComponent_Recursive(USceneComponent* InRootComponent, UActorComponent*& OutSelectedComponent);
};

template <FTBDebugTemplateUtils::HasStaticStruct T>
FORCEINLINE bool FTBDebugWidgetLibrary::DrawStructByType(T* InStructData, bool bReadOnly)
{
	return DrawStruct(T::StaticStruct(), static_cast<void*>(InStructData), bReadOnly);
}

template <typename EnumType, typename>
bool FTBDebugWidgetLibrary::DrawEnumComboBox(TEnumAsByte<EnumType>& OutEnumValue, bool bDrawMaxValue)
{
	EnumType EnumValue = OutEnumValue.GetValue();
	const bool bSelectionChanged = DrawEnumComboBox(EnumValue, bDrawMaxValue);
	OutEnumValue = EnumValue;
	return bSelectionChanged;
}

template <typename EnumType, typename>
bool FTBDebugWidgetLibrary::DrawEnumComboBox(EnumType& OutEnumValue, bool bDrawMaxValue)
{
	const UEnum* const Enum = StaticEnum<EnumType>();
	check(IsValid(Enum));
	
	int64 EnumIndex = static_cast<int64>(OutEnumValue);
	const bool bSelectionChanged = DrawEnumComboBox(EnumIndex, Enum, bDrawMaxValue);
	OutEnumValue = static_cast<EnumType>(EnumIndex);
	return bSelectionChanged;
}

template <typename EnumType, typename>
void FTBDebugWidgetLibrary::DrawEnumText(TEnumAsByte<EnumType>& InEnumValue)
{
	EnumType EnumValue = InEnumValue.GetValue();
	DrawEnumText(EnumValue);
}

template <typename EnumType, typename>
void FTBDebugWidgetLibrary::DrawEnumText(const EnumType& InEnumValue)
{
	const UEnum* const Enum = StaticEnum<EnumType>();
	check(IsValid(Enum));
	
	int64 EnumIndex = static_cast<int64>(InEnumValue);
	DrawEnumText(EnumIndex, Enum);
}