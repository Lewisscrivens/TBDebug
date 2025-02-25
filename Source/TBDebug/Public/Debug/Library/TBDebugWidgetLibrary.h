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

#define BOOL_STRING(Value) Value ? TEXT("True") : TEXT("False")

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

	/// @brief Draws ImGui representation of an editable FVector.
	/// @returns True if the FVector has been edited.
	static bool DrawVector(FVector& Vector);

	/// @brief Draws ImGui representation of an editable FVector2D.
	/// @returns True if the FVector2D has been edited.
	static bool DrawVector2D(FVector2D& Vector2D);

	/// @brief Draws ImGui representation of an editable FRotator.
	/// @returns True if the FRotator has been edited.
	static bool DrawRotator(FRotator& Rotator);

	/// @brief Draws ImGui representation of an editable FQuat.
	/// @returns True if the FQuat has been edited.
	static bool DrawQuat(FQuat& Quat);

	/// @brief Draws ImGui representation of an editable FTransform.
	/// @returns True if the FTransform has been edited.
	static bool DrawTransform(FTransform& Transform);

	/// @brief Draws ImGui representation of an editable FGameplayTag.
	/// @returns True if the FGameplayTag has been edited.
	static bool DrawGameplayTag(FGameplayTag& Tag);

	/// @brief Draws ImGui representation of an editable FGameplayTagContainer.
	/// @returns True if the FGameplayTagContainer has been edited.
	static bool DrawGameplayTagContainer(FGameplayTagContainer& TagContainer);

	/// @brief Draw the individual gameplay tags in a tree view for all known root tags.
	static bool DrawGameplayTagTree(TArray<FString>& SelectedTags, bool bCanEdit = false, const FString& SearchString = "");
	
	/// @brief Draw the individual gameplay tags in a tree view for each parent tag in ParentTags.
	static bool DrawGameplayTagTreeForTags(const FGameplayTagContainer& ParentTags, TArray<FString>& SelectedTags, bool bCanEdit = false, const FString& SearchString = "");
	
	/// @brief Draws ImGui actor hierarchy panel.
	static void DrawActorHierarchyPanel(AActor* Actor, UActorComponent*& SelectedComponent);

	/// @brief Draws ImGui actor details panel.
	static void DrawActorDetailsPanel(AActor* Actor, FTBDebugSearchBar& SearchFilter);

	/// @brief Draws ImGui component details panel.
	static void DrawComponentDetailsPanel(UActorComponent* Component, FTBDebugSearchBar& SearchFilter);

	/// @brief Draws ImGui class details panel.
	static void DrawClassDetailsPanel(UClass* Class, UObject* Object, FTBDebugSearchBar& SearchFilter);

	/// @brief Draws ImGui FProperty value.
	static void DrawProperty_Value(FProperty* Property, UClass* Class, void* Container);
	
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

	/// @brief Open an Actor debug window for a given actor.
	static void OpenActorInWindow(AActor* Actor);

	/// @brief Open Asset Registry debug window for the given AssetData.
	static void OpenAssetInWindow(const FAssetData& AssetData);
	
	/// @brief Draw a string combo box.
	/// @return True if the selection has changed, false if not.
	static bool DrawStringComboBox(FString& StringValue, const TArray<FString>& Strings, TOptional<FTBDebugSearchBar> SearchFilter = {});

	/// @brief Draw a name combo box.
	/// @return True if the selection has changed, false if not.
	static bool DrawNameComboBox(FName& NameValue, const TArray<FName>& Names, TOptional<FTBDebugSearchBar> SearchFilter = {});
	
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
	static void DrawActorHierarchyPanel_SceneComponentNode(USceneComponent* Component, UActorComponent*& SelectedComponent);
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