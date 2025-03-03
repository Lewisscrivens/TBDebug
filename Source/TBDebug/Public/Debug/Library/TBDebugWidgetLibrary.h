// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Widgets/TBDebugSearchBar.h"

class UWorld;
class UPlayerInput;
class FProperty;

struct ImVec2;
struct ImDrawList;
struct ImGuiTextFilter;
struct FGameplayTag;
struct FGameplayTagContainer;
struct FGameplayTagNode;
struct FAssetData;
struct FARFilter;

#define BOOL_STRING(Value) Value ? TEXT("True") : TEXT("False")
#define BOOL_TEXT(Value) Value ? "true" : "false"

/// @brief Position of the text in whatever context is being used.
enum class EImGuiPosition : uint8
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

class TBDEBUG_API FTBDebugWidgetLibrary
{
	
public:
	
	/// @brief Returns screen position based off the EImGuiPosition within the ImGui viewport.
	static FVector2D GetViewportPosition(const EImGuiPosition ViewportPosition);

	/// @brief Returns window position based off the EImGuiPosition within the ImGui viewport.
	static FVector2D GetWindowPosition(const EImGuiPosition WindowPosition);

	/// @brief Returns an offset text position.
	static FVector2D GetTextPosition(const FString& TextString, const FVector2D& TextPosition, const EImGuiPosition ScreenPosition, float EdgePadding = 5.0f);

	/// @brief Draws ImGui text with optional shadow and screen location.
	static void DrawScreenSpaceText(const FString& TextString, const EImGuiPosition ScreenPosition, const FColor& Color = FColor::Red, bool bShadow = true, float EdgePadding = 5.0f);
	
	/// @brief Draws ImGui text with optional shadow and screen location.
	static void DrawScreenSpaceText(const FString& TextString, const FVector2D& TextPosition, const FColor& Color = FColor::Red, bool bShadow = true);

	/// @brief Draws ImGui text with optional shadow and window location.
	static void DrawWindowSpaceText(const FString& TextString, const EImGuiPosition ScreenPosition, const FColor& Color = FColor::Red, bool bShadow = true, float EdgePadding = 5.0f);
	
	/// @brief Draws ImGui text with optional shadow and window location.
	static void DrawWindowSpaceText(const FString& TextString, const FVector2D& TextPosition, const FColor& Color = FColor::Red, bool bShadow = true);

	/// @brief Draws ImGui representation of a FVector.
	/// @returns True if the FVector has been edited.
	static bool DrawVector(FVector& Vector, bool bReadOnly = false);

	/// @brief Draws ImGui representation of a FVector2D.
	/// @returns True if the FVector2D has been edited.
	static bool DrawVector2D(FVector2D& Vector2D, bool bReadOnly = false);

	/// @brief Draws ImGui representation of a FRotator.
	/// @returns True if the FRotator has been edited.
	static bool DrawRotator(FRotator& Rotator, bool bReadOnly = false);

	/// @brief Draws ImGui representation of a FQuat.
	/// @returns True if the FQuat has been edited.
	static bool DrawQuat(FQuat& Quat, bool bReadOnly = false);

	/// @brief Draws ImGui representation of a FTransform.
	/// @returns True if the FTransform has been edited.
	static bool DrawTransform(FTransform& Transform, bool bReadOnly = false);

	/// @brief Draws ImGui representation of an objects FTransform.
	/// @returns True if the FTransform has been edited.
	static bool DrawObjectTransform(UObject* Object, bool bReadOnly = false);
	
	/// @brief Draws ImGui representation of a FGameplayTag.
	/// @returns True if the FGameplayTag has been edited.
	static bool DrawGameplayTag(FGameplayTag& Tag, bool bReadOnly = false);

	/// @brief Draws ImGui representation of a FGameplayTagContainer.
	/// @returns True if the FGameplayTagContainer has been edited.
	static bool DrawGameplayTagContainer(FGameplayTagContainer& TagContainer, bool bReadOnly = false);

	/// @brief Draw the individual gameplay tags in a tree view for all known root tags.
	static bool DrawGameplayTagTree(TArray<FString>& SelectedTags, bool bReadOnly = false, const FString& SearchString = "");
	
	/// @brief Draw the individual gameplay tags in a tree view for each parent tag in ParentTags.
	static bool DrawGameplayTagTreeForTags(const FGameplayTagContainer& ParentTags, TArray<FString>& SelectedTags, bool bReadOnly = false, const FString& SearchString = "");
	
	/// @brief Draw ImGui UObject as a button, this will open an Object window when pressed.
	static void DrawObject(UObject* Object, bool bReadOnly = false);
	
	/// @brief Draws ImGui actor hierarchy panel.
	static void DrawActorHierarchyPanel(AActor* Actor, UActorComponent*& SelectedComponent);

	/// @brief Draws ImGui actor details panel.
	static void DrawActorDetailsPanel(AActor* Actor, FTBDebugSearchBar& SearchFilter, bool bReadOnly = false);

	/// @brief Draws ImGui component details panel.
	static void DrawComponentDetailsPanel(UActorComponent* Component, FTBDebugSearchBar& SearchFilter, bool bReadOnly = false);

	/// @brief Draws ImGui class details panel.
	static void DrawClassDetailsPanel(UClass* Class, UObject* Object, FTBDebugSearchBar& SearchFilter, bool bReadOnly = false);

	/// @brief Draws ImGui class properties filtered into categories if possible.
	static void DrawClassProperties(UClass* Class, UObject* Object, FTBDebugSearchBar& SearchFilter, bool bReadOnly = false);

	/// @brief Draws ImGui class functions.
	static void DrawClassFunctions(UClass* Class, UObject* Object, FTBDebugSearchBar& SearchFilter, bool bReadOnly = false);

	/// @brief Draws ImGui FProperty value.
	static void DrawProperty(const FProperty* Property, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FBoolProperty within a container and allows modification if bReadOnly is false.
	static void DrawBoolProperty(const FBoolProperty* BoolProperty, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FIntProperty within a container and allows modification if bReadOnly is false.
	static void DrawIntProperty(const FIntProperty* IntProperty, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FFloatProperty within a container and allows modification if bReadOnly is false.
	static void DrawFloatProperty(const FFloatProperty* FloatProperty, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FDoubleProperty within a container and allows modification if bReadOnly is false.
	static void DrawDoubleProperty(const FDoubleProperty* DoubleProperty, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FInt8Property within a container and allows modification if bReadOnly is false.
	static void DrawInt8Property(const FInt8Property* Int8Property, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FInt16Property within a container and allows modification if bReadOnly is false.
	static void DrawInt16Property(const FInt16Property* Int16Property, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FInt64Property within a container and allows modification if bReadOnly is false.
	static void DrawInt64Property(const FInt64Property* Int64Property, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FUInt16Property within a container and allows modification if bReadOnly is false.
	static void DrawUInt16Property(const FUInt16Property* UInt16Property, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FUInt32Property within a container and allows modification if bReadOnly is false.
	static void DrawUInt32Property(const FUInt32Property* UInt32Property, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FUInt64Property within a container and allows modification if bReadOnly is false.
	static void DrawUInt64Property(const FUInt64Property* UInt64Property, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FByteProperty within a container and allows modification if bReadOnly is false.
	static void DrawByteProperty(const FByteProperty* ByteProperty, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FStrProperty within a container and allows modification if bReadOnly is false.
	static void DrawStrProperty(const FStrProperty* StringProperty, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FNameProperty within a container and allows modification if bReadOnly is false.
	static void DrawNameProperty(const FNameProperty* NameProperty, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FTextProperty within a container and allows modification if bReadOnly is false.
	static void DrawTextProperty(const FTextProperty* TextProperty, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FEnumProperty within a container and allows modification if bReadOnly is false.
	static void DrawEnumProperty(const FEnumProperty* EnumProperty, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FObjectProperty within a container and can allow modifications in an object window when opened.
	static void DrawObjectProperty(const FObjectProperty* ObjectProperty, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FWeakObjectProperty within a container can allow modifications in an object window when opened.
	static void DrawWeakObjectProperty(const FWeakObjectProperty* WeakObjectProperty, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FSoftObjectProperty within a container. These are read only!
	static void DrawSoftObjectProperty(const FSoftObjectProperty* SoftObjectProperty, void* Container);
	
	/// @brief Draws ImGui FArrayProperty within a container and allows modification if bReadOnly is false.
	static void DrawArrayProperty(const FArrayProperty* ArrayProperty, void* Container, bool bReadOnly = false);

	/// @brief Draws ImGui FMapProperty within a container and allows modification if bReadOnly is false.
	static void DrawMapProperty(const FMapProperty* MapProperty, void* Container, bool bReadOnly = false);

	/// @brief Draws ImGui FSetProperty within a container and allows modification if bReadOnly is false.
	static void DrawSetProperty(const FSetProperty* SetProperty, void* Container, bool bReadOnly = false);

	/// @brief Draws ImGui FDelegateProperty within a container and allows modification if bReadOnly is false.
	static void DrawDelegateProperty(const FDelegateProperty* DelegateProperty, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FMulticastDelegateProperty within a container and allows modification if bReadOnly is false.
	static void DrawMulticastDelegateProperty(const FMulticastDelegateProperty* MulticastDelegateProperty, void* Container, bool bReadOnly = false);
	
	/// @brief Draws ImGui FStructProperty within a container and allows modification if bReadOnly is false.
	static void DrawStructProperty(const FStructProperty* StructProperty, void* Container, bool bReadOnly = false);

	/// @brief Draws ImGui UFunction and allows calling it in a drop-down if not read only.
	static void DrawFunction(UObject* Object, UFunction* Function, bool bReadOnly = false);
	
	/// @brief Get ImGui screen position from world location. 
	static FVector2D GetScreenPositionFromWorldLocation(const FVector& WorldLocation);

	/// @brief Check if a screen space location is valid.
	static bool IsValidScreenPosition(const FVector2D& ScreenSpaceLocation);
	
	/// @brief Draw rect in screen-space from a given world location and box extent.
	static void DrawScreenSpaceBox(const FVector& WorldLocation, const FVector& Extent, const FColor& Color = FColor::Red, const FString& Context = "");

	/// @brief Draw rect in screen-space for a given actor.
	static void DrawActorScreenSpaceBox(const AActor* Actor, const FColor& Color = FColor::Red, const FString& Context = "");

	/// @brief Draw a world-space box for a given actor.
	static void DrawActorWorldSpaceBox(const AActor* Actor, const FColor& Color = FColor::Red);

	/// @brief Draws an ImGui button that will open a Actor debug window for a given actor when pressed.
	static void DrawViewActorButton(AActor* Actor);
	
	/// @brief Draw a string combo box.
	/// @return True if the selection has changed, false if not.
	static bool DrawStringComboBox(FString& StringValue, const TArray<FString>& Strings, TOptional<FTBDebugSearchBar> SearchFilter = {});

	/// @brief Draw a name combo box.
	/// @return True if the selection has changed, false if not.
	static bool DrawNameComboBox(FName& NameValue, const TArray<FName>& Names, TOptional<FTBDebugSearchBar> SearchFilter = {});

	/// @brief Draw an object combo box.
	/// @return True if the selection has changed, false if not.
	static bool DrawObjectComboBox(UObject*& ObjectValue, const TArray<UObject*>& Objects, TOptional<FTBDebugSearchBar> SearchFilter = {});

	/// @brief Draw an asset combo box.
	/// @return True if the selection has changed, false if not.
	static bool DrawAssetComboBox(FAssetData& AssetValue, const FARFilter& AssetFilter, TOptional<FTBDebugSearchBar> SearchFilter = {});

	/// @brief Draw an asset combo box.
	/// @return True if the selection has changed, false if not.
	static bool DrawClassComboBox(UClass*& ClassValue, const TArray<UClass*>& Classes, TOptional<FTBDebugSearchBar> SearchFilter = {});
	
	/// @brief Draw an enum combo box by type.
	/// @return True if the selection has changed, false if not.
	template <typename EnumType, typename = typename TEnableIf<TIsEnum<EnumType>::Value>::Type>
	static bool DrawEnumComboBox(TEnumAsByte<EnumType>& EnumAsByteValue, bool bDrawMaxValue = false);
	
	/// @brief Draw an enum combo box by type.
	/// @return True if the selection has changed, false if not.
	template <typename EnumType, typename = typename TEnableIf<TIsEnum<EnumType>::Value>::Type>
	static bool DrawEnumComboBox(EnumType& EnumValue, bool bDrawMaxValue = false);

	/// @brief Draw an enum combo box by type.
	/// @return True if the selection has changed, false if not.
	static bool DrawEnumComboBox(int64& EnumValue, const UEnum* Enum, bool bDrawMaxValue = false);

	/// @brief Draw an ImGui text element using the given enum as byte value.
	template <typename EnumType, typename = typename TEnableIf<TIsEnum<EnumType>::Value>::Type>
	static void DrawEnumText(TEnumAsByte<EnumType>& EnumAsByteValue);

	/// @brief Draw an ImGui text element using the given enum value.
	template <typename EnumType, typename = typename TEnableIf<TIsEnum<EnumType>::Value>::Type>
	static void DrawEnumText(EnumType& EnumValue);

	/// @brief Draw an ImGui text element using the given enum value and object.
	static void DrawEnumText(int64 EnumValue, const UEnum* Enum);

	/// @brief Draws hit result out in a table view.
	static void DrawHitResult(const FHitResult& HitResult);

	/// @brief Draws overlap result out in a table view.
	static void DrawOverlapResult(const FOverlapResult& OverlapResult);
	
private:

	/// @brief Returns position based off the EImGuiPosition with the given size and position values.
	static FVector2D GetPosition(const EImGuiPosition Position, const FVector2D& Pos, const FVector2D& Size);

	/// @brief Draws ImGui text with optional shadow and screen location to a given draw list.
	static void DrawText(const FString& TextString, const FVector2D& TextPosition, const FColor& Color, bool bShadow, ImDrawList* DrawList);
	
	/// @brief Used by DrawGameplayTagNodeTree to check if a node or its children passes the search filter.
	/// @note This is not the best way to do this (it's costly and doesn't scale well)
	/// But it's only for debugging and I dont wish to spend even more time on this. ¯\_(ツ)_/¯
	static bool FilterTag(const FGameplayTag Tag, const FString& SearchString, bool bSearchChildren = true);
	
	/// @brief Used by DrawActorHierarchyPanel to draw a tree view of a component and its children.
	static void DrawActorHierarchyPanel_SceneComponentTree(USceneComponent* RootComponent, UActorComponent*& SelectedComponent);
};

template <typename EnumType, typename>
bool FTBDebugWidgetLibrary::DrawEnumComboBox(TEnumAsByte<EnumType>& EnumAsByteValue, bool bDrawMaxValue)
{
	EnumType EnumValue = EnumAsByteValue.GetValue();
	const bool bSelectionChanged = DrawEnumComboBox(EnumValue, bDrawMaxValue);
	EnumAsByteValue = EnumValue;
	return bSelectionChanged;
}

template <typename EnumType, typename>
bool FTBDebugWidgetLibrary::DrawEnumComboBox(EnumType& EnumValue, bool bDrawMaxValue)
{
	const UEnum* const Enum = StaticEnum<EnumType>();
	ensure(IsValid(Enum));
	
	int64 EnumIndex = static_cast<int64>(EnumValue);
	const bool bSelectionChanged = DrawEnumComboBox(EnumIndex, Enum, bDrawMaxValue);
	EnumValue = static_cast<EnumType>(EnumIndex);
	return bSelectionChanged;
}

template <typename EnumType, typename>
void FTBDebugWidgetLibrary::DrawEnumText(TEnumAsByte<EnumType>& EnumAsByteValue)
{
	EnumType EnumValue = EnumAsByteValue.GetValue();
	DrawEnumText(EnumValue);
}

template <typename EnumType, typename>
void FTBDebugWidgetLibrary::DrawEnumText(EnumType& EnumValue)
{
	const UEnum* const Enum = StaticEnum<EnumType>();
	ensure(IsValid(Enum));
	
	int64 EnumIndex = static_cast<int64>(EnumValue);
	DrawEnumText(EnumIndex, Enum);
}