// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Library/TBDebugWidgetLibrary.h"

#include <HAL/PlatformApplicationMisc.h>
#include <StructUtils/InstancedStruct.h>
#include <AssetRegistry/IAssetRegistry.h>

#include <GameplayTagsManager.h>

#include <imgui.h>
#include <imgui_internal.h>
#include <Fonts/FontAwesomeHelpers.h>

#include "Debug/Library/TBDebugDrawLibrary.h"
#include "Debug/Library/TBDebugLibrary.h"

#define GET_STRUCT_NAME(StructName) ((void)sizeof(StructName), TEXT(#StructName))

class FTBStaticWidgetUtils
{
public:
	
	static FTBDebugWidget_SearchBar& FindOrAddWidgetSearchbar(ImGuiID Id)
	{
		return ActiveSearchBars.FindOrAdd(Id);
	}

	static void TryRemoveWidgetSearchbar(ImGuiID Id)
	{
		if (ActiveSearchBars.Contains(Id))
		{
			ActiveSearchBars.Remove(Id);
		}
	}

private:

	static TMap<ImGuiID, FTBDebugWidget_SearchBar> ActiveSearchBars;
};

TMap<ImGuiID, FTBDebugWidget_SearchBar> FTBStaticWidgetUtils::ActiveSearchBars;

FVector2D FTBDebugWidgetLibrary::GetPosition(const EImGuiPositionOffset InPositionOffset, const FVector2D& InPosition, const FVector2D& InSize)
{
	switch (InPositionOffset)
	{
		case EImGuiPositionOffset::TopLeft:
		{
			return FVector2D(InPosition.X, InPosition.Y);
		}
		case EImGuiPositionOffset::TopRight:
		{
			return FVector2D(InPosition.X + InSize.X, InPosition.Y);
		}
		case EImGuiPositionOffset::TopMiddle:
		{
			return FVector2D(InPosition.X + (InSize.X / 2.0f), InPosition.Y);
		}
		case EImGuiPositionOffset::MiddleLeft:
		{
			return FVector2D(InPosition.X, InPosition.Y + (InSize.Y / 2.0f));
		}
		case EImGuiPositionOffset::MiddleRight:
		{
			return FVector2D(InPosition.X + InSize.X, InPosition.Y + (InSize.Y / 2.0f));
		}
		case EImGuiPositionOffset::Middle:
		{
			return FVector2D(InPosition.X + (InSize.X / 2.0f), InPosition.Y + (InSize.Y / 2.0f));
		}
		case EImGuiPositionOffset::BottomLeft:
		{
			return FVector2D(InPosition.X, InPosition.Y + InSize.Y);
		}
		case EImGuiPositionOffset::BottomRight:
		{
			return FVector2D(InPosition.X + InSize.X, InPosition.Y + InSize.Y);
		}
		case EImGuiPositionOffset::BottomMiddle:
		{
			return FVector2D(InPosition.X + (InSize.X / 2.0f), InPosition.Y + InSize.Y);
		}
	}
	
	return FVector2D::ZeroVector;
}

FVector2D FTBDebugWidgetLibrary::GetViewportPosition(const EImGuiPositionOffset InPositionOffset)
{
	ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	if (Viewport == nullptr)
	{
		return FVector2D::ZeroVector;
	}

	return GetPosition(InPositionOffset, Viewport->Pos, Viewport->Size);
}

FVector2D FTBDebugWidgetLibrary::GetWindowPosition(const EImGuiPositionOffset InPositionOffset)
{
	const ImVec2 Pos = ImGui::GetWindowPos();
	const ImVec2 Size = ImGui::GetWindowSize();
	return GetPosition(InPositionOffset, Pos, Size);
}

FVector2D FTBDebugWidgetLibrary::GetTextPosition(const FString& InText, const FVector2D& InPosition, const EImGuiPositionOffset InPositionOffset, float InEdgePadding)
{
	FVector2D TextPositionWithPadding = FVector2D();
	const ImVec2 TextSize = ImGui::CalcTextSize(TCHAR_TO_UTF8(*InText));
	
	switch (InPositionOffset)
	{
		case EImGuiPositionOffset::TopLeft:
		{
			TextPositionWithPadding = FVector2D(InPosition.X + InEdgePadding, InPosition.Y + InEdgePadding);
			break;
		}
		case EImGuiPositionOffset::TopRight:
		{
			TextPositionWithPadding = FVector2D(InPosition.X - TextSize.x - InEdgePadding, InPosition.Y + InEdgePadding);
			break;
		}
		case EImGuiPositionOffset::TopMiddle:
		{
			TextPositionWithPadding = FVector2D(InPosition.X - (TextSize.x / 2.0f), InPosition.Y + InEdgePadding);
			break;
		}
		case EImGuiPositionOffset::MiddleLeft:
		{
			TextPositionWithPadding = FVector2D(InPosition.X + InEdgePadding, InPosition.Y - (TextSize.y / 2.0f));
			break;
		}
		case EImGuiPositionOffset::MiddleRight:
		{
			TextPositionWithPadding = FVector2D(InPosition.X - TextSize.x - InEdgePadding, InPosition.Y - (TextSize.y / 2.0f));
			break;
		}
		case EImGuiPositionOffset::Middle:
		{
			TextPositionWithPadding = FVector2D(InPosition.X - (TextSize.x / 2.0f), InPosition.Y - (TextSize.y / 2.0f));
			break;
		}
		case EImGuiPositionOffset::BottomLeft:
		{
			TextPositionWithPadding = FVector2D(InPosition.X + InEdgePadding, InPosition.Y - TextSize.y - InEdgePadding);
			break;
		}
		case EImGuiPositionOffset::BottomRight:
		{
			TextPositionWithPadding = FVector2D(InPosition.X - TextSize.x - InEdgePadding, InPosition.Y - TextSize.y - InEdgePadding);
			break;
		}
		case EImGuiPositionOffset::BottomMiddle:
		{
			TextPositionWithPadding = FVector2D(InPosition.X - (TextSize.x / 2.0f), InPosition.Y - TextSize.y - InEdgePadding);
			break;
		}
	}

	return TextPositionWithPadding;
}

void FTBDebugWidgetLibrary::DrawScreenSpaceText(const FString& InText, const EImGuiPositionOffset InPositionOffset, const FColor& InColor, bool bShadow, float InEdgePadding)
{
	const ImVec2 TextPositionWithPadding = GetTextPosition(InText, GetViewportPosition(InPositionOffset), InPositionOffset, InEdgePadding);
	DrawScreenSpaceText(InText, TextPositionWithPadding, InColor, bShadow);
}

void FTBDebugWidgetLibrary::DrawScreenSpaceText(const FString& InText, const FVector2D& InPosition, const FColor& InColor, bool bShadow)
{
	ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	if (Viewport == nullptr)
	{
		return;
	}

	DrawText(InText, InPosition, InColor, bShadow, ImGui::GetBackgroundDrawList(Viewport));
}

void FTBDebugWidgetLibrary::DrawWindowSpaceText(const FString& InText, const EImGuiPositionOffset WindowPosition, const FColor& InColor, bool bShadow, float InEdgePadding)
{
	const ImVec2 TextPositionWithPadding = GetTextPosition(InText, GetWindowPosition(WindowPosition), WindowPosition, InEdgePadding);
	DrawWindowSpaceText(InText, TextPositionWithPadding, InColor, bShadow);
}

void FTBDebugWidgetLibrary::DrawWindowSpaceText(const FString& InText, const FVector2D& InPosition, const FColor& InColor, bool bShadow)
{
	DrawText(InText, InPosition, InColor, bShadow, ImGui::GetWindowDrawList());
}

void FTBDebugWidgetLibrary::DrawText(const FString& InText, const FVector2D& InPosition, const FColor& InColor, bool bShadow, ImDrawList* InDrawList)
{
	if (!InDrawList)
	{
		return;
	}

	const char* const TextChar = TCHAR_TO_UTF8(*InText);
	if (bShadow)
	{
		InDrawList->AddText(ImVec2(InPosition.X - 1.0f, InPosition.Y + 1.0f), IM_COL32(0, 0, 0, 128), TextChar);
	}
	
	InDrawList->AddText(InPosition, ImGui::ToImU32(InColor), TextChar);
}

FVector2D FTBDebugWidgetLibrary::WorldSpaceToScreenSpace(const FVector& InLocation)
{
	const APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return FVector2D(-1.0f);
	}
	
	FVector2D ScreenLocation = FVector2D::ZeroVector;
	if (PlayerController->ProjectWorldLocationToScreen(InLocation, ScreenLocation, false))
	{
		return ScreenLocation;
	}
	
	return FVector2D(-1.0f);
}

bool FTBDebugWidgetLibrary::IsValidScreenPosition(const FVector2D& InLocation)
{
	ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	if (!Viewport)
	{
		return false;
	}
	
	if (InLocation.X < Viewport->Pos.x
	||	InLocation.Y < Viewport->Pos.y
	||	InLocation.X > Viewport->Pos.x + Viewport->Size.x
	||	InLocation.Y > Viewport->Pos.y + Viewport->Size.y)
	{
		return false;
	}
	
	return true;
}

bool FTBDebugWidgetLibrary::IsPointOnScreen(const FVector& InLocation)
{
	return IsValidScreenPosition(WorldSpaceToScreenSpace(InLocation));
}

void FTBDebugWidgetLibrary::DrawScreenSpaceBox(const FVector& InLocation, const FVector& InExtent, const FColor& InColor, const FString& InContext)
{
	ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	if (!Viewport)
	{
		return;
	}
	
	ImDrawList* const BackgroundDrawList = ImGui::GetBackgroundDrawList(Viewport);
	if (!BackgroundDrawList)
	{
		return;
	}
	
	TArray<FVector> BoxVertices;
	BoxVertices.Add(FVector(InExtent.X, InExtent.Y, InExtent.Z));
	BoxVertices.Add(FVector(-InExtent.X, InExtent.Y, InExtent.Z));
	BoxVertices.Add(FVector(-InExtent.X, -InExtent.Y, InExtent.Z));
	BoxVertices.Add(FVector(-InExtent.X, -InExtent.Y, -InExtent.Z));
	BoxVertices.Add(FVector(InExtent.X, -InExtent.Y, -InExtent.Z));
	BoxVertices.Add(FVector(InExtent.X, InExtent.Y, -InExtent.Z));
	BoxVertices.Add(FVector(-InExtent.X, InExtent.Y, -InExtent.Z));
	BoxVertices.Add(FVector(InExtent.X, -InExtent.Y, InExtent.Z));
	
	FVector2D Min = FVector2D(TNumericLimits<float>::Max());
	FVector2D Max = FVector2D(TNumericLimits<float>::Min());
	for (const FVector& Vertex : BoxVertices)
	{
		const FVector2D ScreenSpaceLocation = WorldSpaceToScreenSpace(InLocation + Vertex);
		Min.X = FMath::Min(ScreenSpaceLocation.X, Min.X);
		Min.Y = FMath::Min(ScreenSpaceLocation.Y, Min.Y);
		Max.X = FMath::Max(ScreenSpaceLocation.X, Max.X);
		Max.Y = FMath::Max(ScreenSpaceLocation.Y, Max.Y);
	}

	if (Min == Max || !IsValidScreenPosition(Min) && !IsValidScreenPosition(Max))
	{
		return;
	}

	const FVector2D ViewportPos = Viewport->Pos;
	const FVector2D RectMin = Min + ViewportPos;
	const FVector2D RectMax = Max + ViewportPos;
	BackgroundDrawList->AddRect(RectMin, RectMax, ImGui::ToImU32(InColor), 0.0f, 0, 1.0f);

	if (!InContext.IsEmpty())
	{
		const ImVec2 TextSize = ImGui::CalcTextSize(TCHAR_TO_ANSI(*InContext));
		DrawScreenSpaceText(InContext, FVector2D(RectMin.X, RectMin.Y - TextSize.y - 2.0f));
	}
}

void FTBDebugWidgetLibrary::DrawActorScreenSpaceBox(const AActor* InActor, const FColor& InColor, const FString& InContext)
{
	if (!IsValid(InActor))
	{
		return;
	}
	
	FVector ActorOrigin;
	FVector ActorExtent;
	InActor->GetActorBounds(false, ActorOrigin, ActorExtent);
	if (!ActorExtent.IsNearlyZero())
	{
		DrawScreenSpaceBox(ActorOrigin, ActorExtent, InColor, InContext);
	}
}

void FTBDebugWidgetLibrary::DrawActorWorldSpaceBox(const AActor* InActor, const FColor& InColor)
{
	if (!IsValid(InActor) || !IsValid(InActor->GetWorld()))
	{
		return;
	}
	
	FVector Origin, BoxExtent;
	InActor->GetActorBounds(true, Origin, BoxExtent);
	
	DrawDebugBox(InActor->GetWorld(), Origin, BoxExtent, InActor->GetActorQuat(), InColor, false, -1.0f, 0.0f, 3.0f);
}

void FTBDebugWidgetLibrary::DrawActorButton(AActor* InActor)
{
	if (ImGui::Button("View"))
	{
		FTBDebugLibrary::OpenActorWindow(InActor);
	}
}

bool FTBDebugWidgetLibrary::DrawVector(FVector& OutVector, bool bReadOnly)
{
	double Vector3d[3] = { OutVector.X, OutVector.Y, OutVector.Z };
	const ImGuiSliderFlags SliderFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalarN("", ImGuiDataType_Double, &Vector3d, 3, 1.0f, nullptr, nullptr, "%.3f", SliderFlags))
	{
		OutVector.X = Vector3d[0];
		OutVector.Y = Vector3d[1];
		OutVector.Z = Vector3d[2];
		return true;
	}

	return false;
}

bool FTBDebugWidgetLibrary::DrawVector2D(FVector2D& OutVector, bool bReadOnly)
{
	double Vector2d[2] = { OutVector.X, OutVector.Y };
	const ImGuiSliderFlags SliderFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalarN("", ImGuiDataType_Double, &Vector2d, 2, 1.0f, nullptr, nullptr, "%.3f", SliderFlags))
	{
		OutVector.X = Vector2d[0];
		OutVector.Y = Vector2d[1];
		return true;
	}

	return false;
}

bool FTBDebugWidgetLibrary::DrawRotator(FRotator& OutRotator, bool bReadOnly)
{
	double Rotator3d[3] = { OutRotator.Pitch, OutRotator.Yaw, OutRotator.Roll };
	const ImGuiSliderFlags SliderFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalarN("", ImGuiDataType_Double, &Rotator3d, 3, 1.0f, nullptr, nullptr, "%.3f", SliderFlags))
	{
		OutRotator.Pitch = Rotator3d[0];
		OutRotator.Yaw = Rotator3d[1];
		OutRotator.Roll = Rotator3d[2];
		return true;
	}

	return false;
}

bool FTBDebugWidgetLibrary::DrawQuat(FQuat& OutQuat, bool bReadOnly)
{
	double Quat4d[4] = { OutQuat.X, OutQuat.Y, OutQuat.Z, OutQuat.W };
	const ImGuiSliderFlags SliderFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalarN("", ImGuiDataType_Double, &Quat4d, 4, 1.0f, nullptr, nullptr, "%.3f", SliderFlags))
	{
		OutQuat.X = Quat4d[0];
		OutQuat.Y = Quat4d[1];
		OutQuat.Z = Quat4d[2];
		OutQuat.W = Quat4d[3];
		return true;
	}

	return false;
}

bool FTBDebugWidgetLibrary::DrawTransform(FTransform& OutTransform, bool bReadOnly)
{
	bool bModified = false;
	if (ImGui::BeginChild("##TransformChild", ImVec2(), ImGuiChildFlags_AutoResizeY))
	{
		if (ImGui::TreeNode("FTransform"))
		{
			if (ImGui::BeginTable("##TransformTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerH))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.25f);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.75f);
				
				ImGui::TableNextRowFirstColumn();

				{
					IMGUI_ID_SCOPE("TransformLocation");

					ImGui::Text("Location");
					ImGui::TableNextColumn();

					FVector Location = OutTransform.GetLocation();
					ImGui::SetNextItemSpan();
					if (DrawVector(Location, bReadOnly))
					{
						OutTransform.SetLocation(Location);
						bModified = true;
					}
				}

				ImGui::TableNextRowFirstColumn();

				{
					IMGUI_ID_SCOPE("TransformRotation");

					ImGui::Text("Rotation");
					ImGui::TableNextColumn();

					FRotator Rotation = OutTransform.GetRotation().Rotator();
					ImGui::SetNextItemSpan();
					if (DrawRotator(Rotation, bReadOnly))
					{
						OutTransform.SetRotation(Rotation.Quaternion());
						bModified = true;
					}
				}
				
				ImGui::TableNextRowFirstColumn();

				{
					IMGUI_ID_SCOPE("TransformScale");

					ImGui::Text("Scale");
					ImGui::TableNextColumn();

					FVector Scale = OutTransform.GetScale3D();
					ImGui::SetNextItemSpan();
					if (DrawVector(Scale, bReadOnly))
					{
						OutTransform.SetScale3D(Scale);
						bModified = true;
					}
				}

				ImGui::EndTable();
			}

			ImGui::TreePop();
		}
	}

	ImGui::EndChild();
	
	return bModified;
}

bool FTBDebugWidgetLibrary::DrawObjectTransform(UObject* InObject, bool bReadOnly)
{
	USceneComponent* TransformComponent = nullptr;
	if (AActor* const IsActor = GetValid(Cast<AActor>(InObject)))
	{
		TransformComponent = IsActor->GetRootComponent();
	}
	else if (USceneComponent* const IsScene = GetValid(Cast<USceneComponent>(InObject)))
	{
		TransformComponent = IsScene;
	}
	
	if (!IsValid(TransformComponent))
	{
		ImGui::Text("No transform component found...");
		return false;	
	}

	bool bModified = false;

	if (ImGui::BeginTable("##ObjectTransformTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersV))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);
				
		ImGui::TableNextRowFirstColumn();

		// 0 == World, 1 == Relative
		static bool bTransformWorldSpace = true;
				
		if (ImGui::BeginCombo("##TransformTypeCombo", "Transform"))
		{
			if (ImGui::Selectable("World", bTransformWorldSpace))
			{
				bTransformWorldSpace = true;
			}

			if (ImGui::Selectable("Relative", !bTransformWorldSpace))
			{
				bTransformWorldSpace = false;
			}

			ImGui::EndCombo();
		}

		ImGui::Spacing();
		ImGui::TableNextColumn();
				
		FTransform Transform = bTransformWorldSpace ? TransformComponent->GetComponentTransform() : TransformComponent->GetRelativeTransform();
		if (DrawTransform(Transform, bReadOnly))
		{
			bTransformWorldSpace ? TransformComponent->SetWorldTransform(Transform) : TransformComponent->SetRelativeTransform(Transform);
			bModified = true;
		}

		ImGui::TableNextRowFirstColumn();

		ImGui::Text("Mobility");
		ImGui::Spacing();
		ImGui::TableNextColumn();

		if (bReadOnly)
		{
			ImGui::BeginDisabled();
		}
				
		TEnumAsByte<EComponentMobility::Type> Mobility = TransformComponent->Mobility;

		ImGui::SetNextItemSpan();
		if (DrawEnumComboBox(Mobility))
		{
			TransformComponent->SetMobility(Mobility);
			bModified = true;
		}

		if (bReadOnly)
		{
			ImGui::EndDisabled();
		}

		ImGui::EndTable();
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawGameplayTag(FGameplayTag& OutTag, bool bReadOnly)
{
	FString CurrentTag = OutTag.ToString();
	const TArray<FString> TagStrings = FTBDebugLibrary::GetAllGameplayTagStrings();

	if (bReadOnly)
	{
		ImGui::BeginDisabled();
	}

	bool bSelectionChanged = false;
	if (DrawStringComboBox(CurrentTag, TagStrings))
	{
		OutTag = UGameplayTagsManager::Get().RequestGameplayTag(*CurrentTag, false);
		bSelectionChanged = true;
	}
	
	if (bReadOnly)
	{
		ImGui::EndDisabled();
	}

	return bSelectionChanged;
}

bool FTBDebugWidgetLibrary::DrawGameplayTagContainer(FGameplayTagContainer& OutTagContainer, bool bReadOnly)
{
	TArray<FString> SelectedTags;
	for (const FGameplayTag& Tag : OutTagContainer.GetGameplayTagArray())
	{
		SelectedTags.Add(Tag.ToString());
	}
	
	bool bEdited = false;
	const FString TagContainerText = FString::Printf(TEXT("%i Tags Selected"), SelectedTags.Num());
	if (ImGui::BeginCombo("", TCHAR_TO_ANSI(*TagContainerText), ImGuiComboFlags_HeightLarge))
	{
		static FTBDebugWidget_SearchBar TagSearchFilter;
		ImGui::SetNextItemSpan();
		TagSearchFilter.Draw();
		
		bEdited = DrawGameplayTagTree(SelectedTags, bReadOnly, TagSearchFilter.ToString());
		if (bEdited)
		{
			FGameplayTagContainer NewTagContainer = FGameplayTagContainer::EmptyContainer;
			for (const FString& TagString : SelectedTags)
			{
				NewTagContainer.AddTagFast(UGameplayTagsManager::Get().RequestGameplayTag(*TagString, false));
			}

			OutTagContainer = NewTagContainer;
		}

		ImGui::EndCombo();
	}
	
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
	{
		if (ImGui::BeginTooltipEx(ImGuiTooltipFlags_None, ImGuiWindowFlags_NoFocusOnAppearing))
		{
			for (const FGameplayTag& Tag : OutTagContainer.GetGameplayTagArray())
			{
				ImGui::Text(TCHAR_TO_ANSI(*Tag.ToString()));
			}
			
			ImGui::EndTooltip();
		}
	}
	
	return bEdited;
}

bool FTBDebugWidgetLibrary::DrawGameplayTagTree(TArray<FString>& OutSelectedTags, bool bReadOnly, const FString& InSearchString)
{
	const FGameplayTagContainer RootTags = FTBDebugLibrary::GetAllGameplayRootTags();
	return DrawGameplayTagTree_Recursive(RootTags, OutSelectedTags, bReadOnly, InSearchString);
}

bool FTBDebugWidgetLibrary::DrawGameplayTagTree_Recursive(const FGameplayTagContainer& InTags, TArray<FString>& OutSelectedTags, bool bReadOnly, const FString& InSearchString)
{
	if (InTags.IsEmpty())
	{
		return false;
	}
	
	bool bModified = false;
	for (const FGameplayTag Tag : InTags)
	{
		if (!Tag.IsValid())
		{
			continue;
		}

		const UGameplayTagsManager& GameplayTagsManager = UGameplayTagsManager::Get();
		const TSharedPtr<FGameplayTagNode> TagNode = GameplayTagsManager.FindTagNode(Tag);
		check(TagNode.IsValid());
		
		const FString TagString = Tag.ToString();
		const FString TagSimpleString = TagNode->GetSimpleTagName().ToString();

		IMGUI_ID_SCOPE(TCHAR_TO_ANSI(*TagString));

		if (FilterTag_Recursive(Tag, InSearchString))
		{
			ImGuiTreeNodeFlags NodeFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick |
			ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth;

			const FGameplayTagContainer ChildTags = FTBDebugLibrary::GetAllGameplayChildTags(Tag, false);
			const bool bHasChildren = !ChildTags.IsEmpty();
			if (!bHasChildren)
			{
				NodeFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
			}

			const bool bNodeOpen = ImGui::TreeNodeEx("##TagNode", NodeFlags);
			ImGui::HoveredTooltip(TCHAR_TO_ANSI(*TagString));

			if (ImGui::BeginPopupContextItem())
			{
				if (ImGui::Selectable("Copy"))
				{
					FPlatformApplicationMisc::ClipboardCopy(*TagString);
				}
				
				ImGui::EndPopup();
			}
			
			if (bReadOnly == false)
			{
				const bool bSelected = OutSelectedTags.Contains(TagString);
				if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
				{
					if (!bSelected)
					{
						OutSelectedTags.Add(TagString);
					}
					else
					{
						OutSelectedTags.Remove(TagString);
					}

					bModified = true;
				}

				ImGui::SameLine(0, ImGui::GetStyle().ItemInnerSpacing.x);
				if (bSelected)
				{
					ImGui::Text(ICON_FA_CHECK);
				}
				else
				{
					ImGui::Dummy(ImGui::CalcTextSize(ICON_FA_CHECK));
				}
			}

			ImGui::SameLine(0, ImGui::GetStyle().ItemInnerSpacing.x);
			ImGui::Text(TCHAR_TO_ANSI(*TagSimpleString));
		
			if (bNodeOpen && bHasChildren)
			{
				if (DrawGameplayTagTree_Recursive(ChildTags, OutSelectedTags, bReadOnly, InSearchString))
				{
					bModified = true;
				}

				ImGui::TreePop();
			}
		}
	}
	
	return bModified;
}

bool FTBDebugWidgetLibrary::DrawObject(UObject*& OutObject, const TSubclassOf<UObject>& InClassType, bool bReadOnly)
{
	bool bModified = false;
	
	if (bReadOnly)
	{
		DrawObject(OutObject, bReadOnly);
	}
	else
	{
		if (DrawObjectComboBox(OutObject, InClassType))
		{
			bModified = true;
		}

		ImGui::HoveredTooltip(TCHAR_TO_ANSI(*OutObject->GetPathName()));
	}
	
	return bModified;
}

bool FTBDebugWidgetLibrary::DrawObject(UObject* InObject, bool bReadOnly)
{
	const bool bIsValid = IsValid(InObject);
	bool bPressed = false;
	
	if (ImGui::Button(TCHAR_TO_ANSI(*GetNameSafe(InObject))))
	{
		FTBDebugLibrary::OpenObjectWindow(InObject, bReadOnly);
		bPressed = true;
	}

	if (bIsValid)
	{
		if (ImGui::BeginPopupContextItem())
		{
			if (ImGui::Selectable("Copy Path"))
			{
				FPlatformApplicationMisc::ClipboardCopy(*InObject->GetFullName());
			}
			
			ImGui::EndPopup();
		}

		ImGui::HoveredTooltip(TCHAR_TO_ANSI(*InObject->GetPathName()));
	}

	return bPressed;
}

bool FTBDebugWidgetLibrary::DrawClass(UClass*& OutClass, const TSubclassOf<UObject>& InClassType, bool bReadOnly)
{
	bool bModified = false;
	
	if (bReadOnly)
	{
		const bool bValidClass = IsValid(OutClass);
		const FString ClassString = bValidClass ? OutClass->GetFullName() : "None";
		ImGui::Text(TCHAR_TO_ANSI(*ClassString));

		if (bValidClass)
		{
			const FString PopupStringId = OutClass->GetPathName();
			if (ImGui::BeginPopupContextItem(TCHAR_TO_ANSI(*PopupStringId)))
			{
				if (ImGui::Selectable("Copy Path"))
				{
					FPlatformApplicationMisc::ClipboardCopy(*ClassString);
				}

				ImGui::EndPopup();
			}

			ImGui::HoveredTooltip(TCHAR_TO_ANSI(*OutClass->GetPathName()));
		}
	}
	else
	{
		if (DrawClassComboBox(OutClass, InClassType))
		{
			bModified = true;
		}

		ImGui::HoveredTooltip(TCHAR_TO_ANSI(*OutClass->GetPathName()));
	}
	
	return bModified;
}

bool FTBDebugWidgetLibrary::DrawDelegate(FScriptDelegate* InDelegate, bool bReadOnly)
{
	if (!InDelegate || !InDelegate->IsBound())
	{
		ImGui::Text("Unbound");
		return false;
	}

	UObject* const BoundObject = InDelegate->GetUObjectEvenIfUnreachable();
	const FName BoundFunctionName = InDelegate->GetFunctionName();
	bool bModified = false;

	const bool bViewingDelegate = ImGui::TreeNode("FScriptDelegate");

	if (!bReadOnly && ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Clear"))
		{
			InDelegate->Clear();
			bModified = true;
		}

		ImGui::EndPopup();
	}
	
	if (bViewingDelegate)
	{
		if (ImGui::BeginTable("##DelegateTable", 2, ImGuiTableFlags_SizingStretchSame |
				ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerH))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.5f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.5f);

			ImGui::TableNextRowFirstColumn();
			DrawObject(BoundObject, bReadOnly);

			ImGui::TableNextColumn();
			UFunction* const BoundFunction = BoundObject->FindFunction(BoundFunctionName);
			DrawFunction(BoundFunction, BoundObject, bReadOnly);

			ImGui::EndTable();
		}
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawMulticastDelegate(FMulticastScriptDelegate* InDelegate, bool bReadOnly)
{
	if (!InDelegate || !InDelegate->IsBound())
	{
		ImGui::Text("Unbound");
		return false;
	}

	const TArray<UObject*> BoundObjects = InDelegate->GetAllObjectsEvenIfUnreachable();
	const TArray<FString> BoundFunctionNames = FTBDebugLibrary::GetMulticastDelegateFunctionNames(InDelegate);
	if (BoundObjects.Num() != BoundFunctionNames.Num())
	{
		// This should never happen, but just in case at least it's handled.
		ImGui::Text(TCHAR_TO_ANSI(*FString::Printf(TEXT("Bound (%i)"), BoundObjects.Num())));
		return false;
	}

	const bool bViewingDelegate = ImGui::TreeNode("FMulticastScriptDelegate");
	bool bModified = false;

	if (!bReadOnly && ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Clear"))
		{
			InDelegate->Clear();
			bModified = true;
		}

		ImGui::EndPopup();
	}
	
	if (bViewingDelegate && ImGui::BeginTable("##MulticastDelegateTable", bReadOnly ? 3 : 4, ImGuiTableFlags_SizingStretchSame |
				ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerH))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);

		if (!bReadOnly)
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
		}

		for (int32 i = 0; i < BoundObjects.Num(); i++)
		{
			UObject* const BoundObject = BoundObjects[i];
			const FName BoundFunctionName = FName(BoundFunctionNames[i]);

			if (!ensureMsgf(InDelegate->Contains(BoundObject, BoundFunctionName), TEXT("Invalid list of bound objects/names!")))
			{
				continue;
			}
				
			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("[%i]", i);

			ImGui::TableNextColumn();
			DrawObject(BoundObject, bReadOnly);

			ImGui::TableNextColumn();
			UFunction* const BoundFunction = BoundObject->FindFunction(BoundFunctionName);
			DrawFunction(BoundFunction, BoundObject, bReadOnly);

			if (!bReadOnly)
			{
				ImGui::TableNextColumn();
				if (ImGui::TextButton(ICON_FA_TRASH_CAN))
				{
					InDelegate->Remove(BoundObject, BoundFunctionName);
					bModified = true;
				}
			}
		}
			
		ImGui::EndTable();
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::FilterTag_Recursive(const FGameplayTag Tag, const FString& SearchString, bool bSearchChildren)
{
	if (FText::FromString(SearchString).IsEmptyOrWhitespace() || Tag.ToString().Contains(SearchString))
	{
		return true;
	}

	if (!bSearchChildren)
	{
		return false;
	}

	const FGameplayTagContainer ChildTags = FTBDebugLibrary::GetAllGameplayChildTags(Tag, false);
	if (ChildTags.IsEmpty())
	{
		return false;
	}

	for (const FGameplayTag ChildTag : ChildTags)
	{
		if (!ChildTag.IsValid())
		{
			continue;
		}

		if (FilterTag_Recursive(ChildTag, SearchString, true))
		{
			return true;
		}
	}

	return false;
}

bool FTBDebugWidgetLibrary::DrawStruct(const UScriptStruct* InScriptStruct, void* InStructMemory, bool bReadOnly)
{
	if (!InScriptStruct || !InStructMemory)
	{
		ImGui::Text("Invalid struct");
		return false;
	}
	
	const FString StructName = InScriptStruct->GetStructCPPName();
	bool bModified = false;
	
	if (StructName.Contains(GET_STRUCT_NAME(FVector)))
	{
		if (FVector* const VectorValue = static_cast<FVector*>(InStructMemory))
		{
			bModified = DrawVector(*VectorValue, bReadOnly);
		}
	}
	else if (StructName.Contains(GET_STRUCT_NAME(FVector2D)))
	{
		if (FVector2D* const Vector2dValue = static_cast<FVector2D*>(InStructMemory))
		{
			bModified = DrawVector2D(*Vector2dValue, bReadOnly);
		}
	}
	else if (StructName.Contains(GET_STRUCT_NAME(FRotator)))
	{
		if (FRotator* const RotatorValue = static_cast<FRotator*>(InStructMemory))
		{
			bModified = DrawRotator(*RotatorValue, bReadOnly);
		}
	}
	else if (StructName.Contains(GET_STRUCT_NAME(FQuat)))
	{
		if (FQuat* const QuatValue = static_cast<FQuat*>(InStructMemory))
		{
			bModified = DrawQuat(*QuatValue, bReadOnly);
		}
	}
	else if (StructName.Contains(GET_STRUCT_NAME(FTransform)))
	{
		if (FTransform* const TransformValue = static_cast<FTransform*>(InStructMemory))
		{
			bModified = DrawTransform(*TransformValue, bReadOnly);
		}
	}
	else if (InScriptStruct == FGameplayTag::StaticStruct())
	{
		if (FGameplayTag* const GameplayTagValue = static_cast<FGameplayTag*>(InStructMemory))
		{
			bModified = DrawGameplayTag(*GameplayTagValue, bReadOnly);
		}
	}
	else if (InScriptStruct == FGameplayTagContainer::StaticStruct())
	{
		if (FGameplayTagContainer* const GameplayTagContainerValue = static_cast<FGameplayTagContainer*>(InStructMemory))
		{
			bModified = DrawGameplayTagContainer(*GameplayTagContainerValue, bReadOnly);
		}
	}
	else if (InScriptStruct == FInstancedStruct::StaticStruct())
	{
		if (FInstancedStruct* const InstancedStructContainerValue = static_cast<FInstancedStruct*>(InStructMemory))
		{
			bModified = DrawInstancedStruct(InstancedStructContainerValue, bReadOnly);
		}
	}
	else
	{
		const bool bViewingStruct = ImGui::TreeNode(TCHAR_TO_ANSI(*StructName));

		if (ImGui::BeginPopupContextItem())
		{
			if (ImGui::Selectable("Open"))
			{
				FTBDebugLibrary::OpenStructWindow(InScriptStruct, InStructMemory, bReadOnly);
				bModified = true;
			}
		
			if (!bReadOnly)
			{
				if (ImGui::Selectable("Clear"))
				{
					InScriptStruct->InitializeDefaultValue(static_cast<uint8*>(InStructMemory));
					bModified = true;
				}
			}

			ImGui::EndPopup();
		}
		
		if (bViewingStruct)
		{
			bModified = DrawStructProperties(InScriptStruct, InStructMemory, bReadOnly);
			ImGui::TreePop();
		}
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawInstancedStruct(FInstancedStruct* InStructData, bool bReadOnly)
{
	if (!InStructData || !InStructData->IsValid())
	{
		ImGui::Text("Invalid struct");
		return false;
	}
	
	return DrawStruct(InStructData->GetScriptStruct(), InStructData->GetMutableMemory(), bReadOnly);
}

bool FTBDebugWidgetLibrary::DrawStructProperties(const UScriptStruct* InScriptStruct, void* InStructMemory, bool bReadOnly)
{
	bool bModified = false;
	
	if (InScriptStruct->PropertyLink && ImGui::BeginTable("##StructTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable
		| ImGuiTableFlags_BordersInnerH))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		for (TFieldIterator<FProperty> It(InScriptStruct); It; ++It)
		{
			FProperty* const InnerStructProperty = *It;
			if (!InnerStructProperty)
			{
				continue;
			}
						
			ImGui::TableNextRowFirstColumn();
							
			ImGui::Text(TCHAR_TO_ANSI(*InnerStructProperty->GetName()));
			ImGui::Spacing();

			ImGui::TableNextColumn();
			bModified |= DrawProperty(InnerStructProperty, InStructMemory, bReadOnly);
		}
	
		ImGui::EndTable();
	}
	else
	{
		ImGui::Text("No UProperties found...");
		ImGui::HoveredTooltip("Non uproperty variables cannot be shown since there is no\nreflection, a custom draw function must be implemented for\nthis type.");
	}

	return bModified;
}

void FTBDebugWidgetLibrary::DrawActorHierarchyPanel(AActor* InActor, UActorComponent*& OutComponent)
{
	if (!IsValid(InActor))
	{
		return;
	}

	IMGUI_ID_SCOPE(InActor->GetUniqueID());

	ImVec2 HierarchySize = ImVec2(ImGui::GetContentRegionAvail().x, 100.0f);
	if (ImGui::BeginChild("##ActorHierarchy", HierarchySize, ImGuiChildFlags_Borders | ImGuiChildFlags_ResizeY, ImGuiWindowFlags_AlwaysHorizontalScrollbar | ImGuiChildFlags_Borders))
	{
		ImGuiTreeNodeFlags NodeFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick |
			ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;

		ImGuiTreeNodeFlags ActorNodeFlags = NodeFlags;
		if (OutComponent == nullptr)
		{
			ActorNodeFlags |= ImGuiTreeNodeFlags_Selected;
		}
		
		if (ImGui::TreeNodeEx(TCHAR_TO_ANSI(*InActor->GetName()), ActorNodeFlags))
		{
			if (ImGui::IsItemClicked())
			{
				OutComponent = nullptr;
			}

			USceneComponent* const RootComponent = InActor->GetRootComponent();
			if (IsValid(RootComponent))
			{
				DrawActorHierarchyPanel_SceneComponent_Recursive(RootComponent, OutComponent);
			}

			ImGui::Separator();

			InActor->ForEachComponent(false,
			[NodeFlags, &OutComponent](UActorComponent* Component)
			{
				if (!IsValid(Component) || Component->IsA(USceneComponent::StaticClass()))
				{
					return;
				}
				
				ImGuiTreeNodeFlags ActorComponentNodeFlags = NodeFlags;
				ActorComponentNodeFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
				if (Component == OutComponent)
				{
					ActorComponentNodeFlags |= ImGuiTreeNodeFlags_Selected;
				}
				
				ImGui::TreeNodeEx(TCHAR_TO_ANSI(*Component->GetName()), ActorComponentNodeFlags);
				if (ImGui::IsItemClicked())
				{
					OutComponent = Component;
				}
			});

			ImGui::TreePop();
		}
	}

	ImGui::EndChild();
}

void FTBDebugWidgetLibrary::DrawActorDetailsPanel(AActor* InActor, FTBDebugWidget_SearchBar& InSearchFilter, bool bReadOnly)
{
	if (!IsValid(InActor))
	{
		return;
	}

	UClass* const ActorClass = InActor->GetClass();
	if (!IsValid(ActorClass))
	{
		return;
	}

	DrawClassDetailsPanel(ActorClass, InActor, InSearchFilter, bReadOnly);
	FTBDebugDrawLibrary::DrawActor(InActor->GetWorld(), InActor, { .Color = FColor::Blue, .Thickness = 3.0f });
}

void FTBDebugWidgetLibrary::DrawComponentDetailsPanel(UActorComponent* InComponent, FTBDebugWidget_SearchBar& InSearchFilter, bool bReadOnly)
{
	if (!IsValid(InComponent))
	{
		return;
	}
	
	UClass* const ComponentClass = InComponent->GetClass();
	if (!IsValid(ComponentClass))
	{
		return;
	}
	
	DrawClassDetailsPanel(ComponentClass, InComponent, InSearchFilter, bReadOnly);

	if (const UPrimitiveComponent* const IsPrimitiveComponent = Cast<UPrimitiveComponent>(InComponent))
	{
		FTBDebugDrawLibrary::DrawPrimitiveComponent(InComponent->GetWorld(), IsPrimitiveComponent,
			{ .Color = FColor::Blue, .Thickness = 3.0f });
	}
}

void FTBDebugWidgetLibrary::DrawClassDetailsPanel(UClass* InClass, UObject* InObject, FTBDebugWidget_SearchBar& InSearchFilter, bool bReadOnly)
{
	if (!IsValid(InClass))
	{
		return;
	}
	
	IMGUI_ID_SCOPE(InClass->GetUniqueID());
	
	ImGui::SetNextItemSpan();
	InSearchFilter.Draw();
	ImGui::Separator();

	if (ImGui::BeginTabBar("##ClassDetailsTabBar"))
	{
		if (ImGui::BeginTabItem("Properties"))
		{
			DrawClassProperties(InClass, InObject, InSearchFilter, bReadOnly);
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Functions"))
		{
			DrawClassFunctions(InClass, InObject, InSearchFilter, bReadOnly);
			ImGui::EndTabItem();
		}

		const bool bHasTransform = IsValid(InObject) && (InObject->IsA(AActor::StaticClass()) || InObject->IsA(USceneComponent::StaticClass()));
		if (bHasTransform && ImGui::BeginTabItem("Transform"))
		{
			DrawObjectTransform(InObject, bReadOnly);
			ImGui::EndTabItem();
		}
		
		ImGui::EndTabBar();
	}
}

void FTBDebugWidgetLibrary::DrawClassProperties(UClass* InClass, UObject* InObject, FTBDebugWidget_SearchBar& InSearchFilter, bool bReadOnly)
{
	TMap<FString, TArray<FProperty*>> FilteredProperties;
	for (TFieldIterator<FProperty> It(InClass); It; ++It)
	{
		FProperty* const Property = *It;
		if (!Property)
		{
			continue;
		}

#if WITH_METADATA
		const FString FoundCategory = Property->GetMetaData("Category").Replace(TEXT("|"), TEXT(" "));
#else
		const FString FoundCategory = "";
#endif
		
		const FString Category = FoundCategory.IsEmpty() ? "Uncategorized" : FoundCategory;
		const bool bFailedCategoryFilter = InSearchFilter.IsSearchActive() && !Category.Contains(InSearchFilter.ToString());
		const bool bFailedPropertyFilter = InSearchFilter.IsSearchActive() && !Property->GetName().Contains(InSearchFilter.ToString());
		if (bFailedCategoryFilter && bFailedPropertyFilter)
		{
			continue;
		}

		TArray<FProperty*>& PropertiesArray = FilteredProperties.FindOrAdd(Category);
		PropertiesArray.Add(Property);
	}

	if (!FilteredProperties.IsEmpty())
	{
		if (ImGui::BeginTable("##OutlinerTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
			ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_BordersInnerV))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

			ImGuiTreeNodeFlags CategoryNodeFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick |
				ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAllColumns | ImGuiTreeNodeFlags_Framed;
			
			for (const TPair<FString, TArray<FProperty*>>& FilteredPropertiesPair : FilteredProperties)
			{
				ImGui::TableNextRowFirstColumn();
				
				const FString Category = FilteredPropertiesPair.Key;
				const bool bCategoryOpen = ImGui::TreeNodeEx(TCHAR_TO_ANSI(*Category), CategoryNodeFlags | ImGuiTreeNodeFlags_DefaultOpen);

				ImGui::TableNextColumn();
				ImGui::Dummy(ImVec2());
				
				if (bCategoryOpen)
				{
					TArray<FProperty*> PropertiesArray = FilteredPropertiesPair.Value;
					if (!PropertiesArray.IsEmpty())
					{
						for (FProperty* const Property : PropertiesArray)
						{
							if (!Property)
							{
								continue;
							}

							ImGui::TableNextRowFirstColumn();
							
							ImGui::Text(TCHAR_TO_ANSI(*Property->GetName()));
							ImGui::HoveredTooltip(TCHAR_TO_ANSI(*Property->GetCPPType()));
							
							ImGui::Spacing();
							ImGui::TableNextColumn();
							DrawProperty(Property, InObject, bReadOnly);
						}
					}
				
					ImGui::TreePop();
				}
			}

			ImGui::EndTable();
		}
	}
}

void FTBDebugWidgetLibrary::DrawClassFunctions(UClass* InClass, UObject* InObject, FTBDebugWidget_SearchBar& InSearchFilter, bool bReadOnly)
{
	TArray<UFunction*> FilteredFunctions;
	for (TFieldIterator<UFunction> It(InClass); It; ++It)
	{
		UFunction* const Function = *It;
		if (!Function)
		{
			continue;
		}

		const FString FunctionString = FTBDebugLibrary::GetFunctionString(Function);
		if (InSearchFilter.IsSearchActive() && !FunctionString.Contains(InSearchFilter.ToString()))
		{
			continue;
		}

		FilteredFunctions.Add(Function);
	}

	if (FilteredFunctions.IsEmpty())
	{
		ImGui::Text("No UFunctions found...");
		return;
	}

	if (bReadOnly)
	{
		for (UFunction* const Function : FilteredFunctions)
		{
			DrawFunction(Function, InObject, true);
		}
	}
	else
	{
		if (ImGui::BeginTable("##ClassFunctionsTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 1.0f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);

			for (UFunction* const Function : FilteredFunctions)
			{
				if (!Function)
				{
					continue;
				}

				ImGui::TableNextRowFirstColumn();
				ImGui::Text(TCHAR_TO_ANSI(*FTBDebugLibrary::GetFunctionString(Function)));

				ImGui::TableNextColumn();

				IMGUI_ID_SCOPE(Function->GetUniqueID());
				
				if (ImGui::Button("Open"))
				{
					FTBDebugLibrary::OpenFunctionWindow(InObject, Function);
				}
			}
		
			ImGui::EndTable();
		}
	}
}

bool FTBDebugWidgetLibrary::DrawProperty(const FProperty* InProperty, void* Container, bool bReadOnly)
{
	if (!InProperty || !Container)
	{
		return false;
	}
	
	IMGUI_ID_SCOPE(TCHAR_TO_ANSI(*InProperty->GetPathName()));
	
	ImGui::SetNextItemSpan();
	
	if (const FBoolProperty* const BoolProperty = CastField<FBoolProperty>(InProperty))
	{
		return DrawBoolProperty(BoolProperty, Container, bReadOnly);
	}

	if (const FIntProperty* const IntProperty = CastField<FIntProperty>(InProperty))
	{
		return DrawIntProperty(IntProperty, Container, bReadOnly);
	}

	if (const FFloatProperty* FloatProperty = CastField<FFloatProperty>(InProperty))
	{
		return DrawFloatProperty(FloatProperty, Container, bReadOnly);
	}

	if (const FDoubleProperty* const DoubleProperty = CastField<FDoubleProperty>(InProperty))
	{
		return DrawDoubleProperty(DoubleProperty, Container, bReadOnly);
	}
	
	if (const FInt8Property* const Int8Property = CastField<FInt8Property>(InProperty))
	{
		return DrawInt8Property(Int8Property, Container, bReadOnly);
	}

	if (const FInt16Property* const Int16Property = CastField<FInt16Property>(InProperty))
	{
		return DrawInt16Property(Int16Property, Container, bReadOnly);
	}

	if (const FInt64Property* const Int64Property = CastField<FInt64Property>(InProperty))
	{
		return DrawInt64Property(Int64Property, Container, bReadOnly);
	}

	if (const FUInt16Property* const UInt16Property = CastField<FUInt16Property>(InProperty))
	{
		return DrawUInt16Property(UInt16Property, Container, bReadOnly);
	}
	
	if (const FUInt32Property* const UInt32Property = CastField<FUInt32Property>(InProperty))
	{
		return DrawUInt32Property(UInt32Property, Container, bReadOnly);
	}

	if (const FUInt64Property* const UInt64Property = CastField<FUInt64Property>(InProperty))
	{
		return DrawUInt64Property(UInt64Property, Container, bReadOnly);
	}
	
	if (const FByteProperty* const ByteProperty = CastField<FByteProperty>(InProperty))
	{
		return DrawByteProperty(ByteProperty, Container, bReadOnly);
	}
	
	if (const FStrProperty* const StringProperty = CastField<FStrProperty>(InProperty))
	{
		return DrawStrProperty(StringProperty, Container, bReadOnly);
	}

	if (const FNameProperty* const NameProperty = CastField<FNameProperty>(InProperty))
	{
		return DrawNameProperty(NameProperty, Container, bReadOnly);
	}

	if (const FTextProperty* const TextProperty = CastField<FTextProperty>(InProperty))
	{
		return DrawTextProperty(TextProperty, Container, bReadOnly);
	}

	if (const FEnumProperty* const EnumProperty = CastField<FEnumProperty>(InProperty))
	{
		return DrawEnumProperty(EnumProperty, Container, bReadOnly);
	}

	if (const FClassProperty* const ClassProperty = CastField<FClassProperty>(InProperty))
	{
		return DrawClassProperty(ClassProperty, Container, bReadOnly);
	}

	if (const FSoftClassProperty* const SoftClassProperty = CastField<FSoftClassProperty>(InProperty))
	{
		return DrawSoftClassProperty(SoftClassProperty, Container, bReadOnly);
	}

	if (const FObjectProperty* const ObjectProperty = CastField<FObjectProperty>(InProperty))
	{
		return DrawObjectProperty(ObjectProperty, Container, bReadOnly);
	}
		
	if (const FWeakObjectProperty* const WeakObjectProperty = CastField<FWeakObjectProperty>(InProperty))
	{
		return DrawWeakObjectProperty(WeakObjectProperty, Container, bReadOnly);
	}
		
	if (const FSoftObjectProperty* const SoftObjectProperty = CastField<FSoftObjectProperty>(InProperty))
	{
		return DrawSoftObjectProperty(SoftObjectProperty, Container, bReadOnly);
	}
	
	if (const FArrayProperty* const ArrayProperty = CastField<FArrayProperty>(InProperty))
	{
		return DrawArrayProperty(ArrayProperty, Container, bReadOnly);
	}
	
	if (const FMapProperty* const MapProperty = CastField<FMapProperty>(InProperty))
	{
		return DrawMapProperty(MapProperty, Container, bReadOnly);
	}

	if (const FSetProperty* const SetProperty = CastField<FSetProperty>(InProperty))
	{
		return DrawSetProperty(SetProperty, Container, bReadOnly);
	}
	
	if (const FDelegateProperty* const DelegateProperty = CastField<FDelegateProperty>(InProperty))
	{
		return DrawDelegateProperty(DelegateProperty, Container, bReadOnly);
	}

	if (const FMulticastDelegateProperty* const MulticastDelegateProperty = CastField<FMulticastDelegateProperty>(InProperty))
	{
		return DrawMulticastDelegateProperty(MulticastDelegateProperty, Container, bReadOnly);
	}
	
	if (const FStructProperty* const StructProperty = CastField<FStructProperty>(InProperty))
	{
		return DrawStructProperty(StructProperty, Container, bReadOnly);
	}
	
	ImGui::Text(TCHAR_TO_ANSI(*FString::Printf(TEXT("Type %s not implemented!"), *InProperty->GetClass()->GetName())));
	return false;
}

bool FTBDebugWidgetLibrary::DrawBoolProperty(const FBoolProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	bool Value = InProperty->GetPropertyValue_InContainer(InContainer);

	if (bReadOnly)
	{
		ImGui::Text(BOOL_TEXT(Value));
		return false;
	}

	const bool bModified = ImGui::Checkbox("", &Value);
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawIntProperty(const FIntProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	int32 Value = InProperty->GetPropertyValue_InContainer(InContainer);
	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	const bool bModified = ImGui::DragScalar("", ImGuiDataType_S32, &Value, 1.0f, nullptr,
		nullptr, "%d", ScalarFlags);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawFloatProperty(const FFloatProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}

	float Value = InProperty->GetPropertyValue_InContainer(InContainer);
	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	const bool bModified = ImGui::DragScalar("", ImGuiDataType_Float, &Value, 1.0f, nullptr,
		nullptr, "%.3f", ScalarFlags);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawDoubleProperty(const FDoubleProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}

	double Value = InProperty->GetPropertyValue_InContainer(InContainer);
	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	const bool bModified = ImGui::DragScalar("", ImGuiDataType_Double, &Value, 1.0f, nullptr,
		nullptr, "%.6f", ScalarFlags);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawInt8Property(const FInt8Property* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}

	int8 Value = InProperty->GetPropertyValue_InContainer(InContainer);
	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	const bool bModified = ImGui::DragScalar("", ImGuiDataType_S8, &Value, 1.0f, nullptr,
		nullptr, "%d", ScalarFlags);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawInt16Property(const FInt16Property* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	int16 Value = InProperty->GetPropertyValue_InContainer(InContainer);
	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	const bool bModified = ImGui::DragScalar("", ImGuiDataType_S16, &Value, 1.0f, nullptr,
		nullptr, "%d", ScalarFlags);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawInt64Property(const FInt64Property* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	int64 Value = InProperty->GetPropertyValue_InContainer(InContainer);
	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	const bool bModified = ImGui::DragScalar("", ImGuiDataType_S64, &Value, 1.0f, nullptr,
		nullptr, "%d", ScalarFlags);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawUInt16Property(const FUInt16Property* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	uint16 Value = InProperty->GetPropertyValue_InContainer(InContainer);
	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	const bool bModified = ImGui::DragScalar("", ImGuiDataType_U16, &Value, 1.0f, nullptr,
		nullptr, "%d", ScalarFlags);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawUInt32Property(const FUInt32Property* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	uint32 Value = InProperty->GetPropertyValue_InContainer(InContainer);
	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	const bool bModified = ImGui::DragScalar("", ImGuiDataType_U32, &Value, 1.0f, nullptr,
		nullptr, "%d", ScalarFlags);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawUInt64Property(const FUInt64Property* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	uint64 Value = InProperty->GetPropertyValue_InContainer(InContainer);
	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	const bool bModified = ImGui::DragScalar("", ImGuiDataType_U64, &Value, 1.0f, nullptr,
		nullptr, "%d", ScalarFlags);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawByteProperty(const FByteProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}

	bool bModified = false;
	
	int64 Value = InProperty->GetPropertyValue_InContainer(InContainer);
	if (InProperty->IsEnum())
	{
		if (bReadOnly)
		{
			ImGui::BeginDisabled();
		}
			
		ImGui::SetNextItemSpan();
		if (DrawEnumComboBox(Value, InProperty->Enum))
		{
			InProperty->SetPropertyValue_InContainer(InContainer, Value);
			bModified = true;
		}

		if (bReadOnly)
		{
			ImGui::EndDisabled();
		}

		return bModified;
	}

	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	bModified = ImGui::DragScalar("", ImGuiDataType_U8, &Value, 1.0f, nullptr,
		nullptr, "%d", ScalarFlags);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawStrProperty(const FStrProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	const FString Value = InProperty->GetPropertyValue_InContainer(InContainer);

	static char Buffer[256] = "";
	ImStrncpy(Buffer, TCHAR_TO_ANSI(*Value), IM_ARRAYSIZE(Buffer));

	const ImGuiInputTextFlags InputTextFlags = bReadOnly ? ImGuiInputTextFlags_ReadOnly : ImGuiInputTextFlags_None;
	const bool bModified = ImGui::InputText("", Buffer, IM_ARRAYSIZE(Buffer), InputTextFlags);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, ANSI_TO_TCHAR(Buffer));
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawNameProperty(const FNameProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	const FName Value = InProperty->GetPropertyValue_InContainer(InContainer);

	static char Buffer[256] = "";
	ImStrncpy(Buffer, TCHAR_TO_ANSI(*Value.ToString()), IM_ARRAYSIZE(Buffer));

	const ImGuiInputTextFlags InputTextFlags = bReadOnly ? ImGuiInputTextFlags_ReadOnly : ImGuiInputTextFlags_None;
	const bool bModified = ImGui::InputText("", Buffer, IM_ARRAYSIZE(Buffer), InputTextFlags);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, FName(ANSI_TO_TCHAR(Buffer)));
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawTextProperty(const FTextProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	const FText Value = InProperty->GetPropertyValue_InContainer(InContainer);
		
	static char Buffer[256] = "";
	ImStrncpy(Buffer, TCHAR_TO_ANSI(*Value.ToString()), IM_ARRAYSIZE(Buffer));

	const ImGuiInputTextFlags InputTextFlags = bReadOnly ? ImGuiInputTextFlags_ReadOnly : ImGuiInputTextFlags_None;
	const bool bModified = ImGui::InputText("", Buffer, IM_ARRAYSIZE(Buffer), InputTextFlags);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, FText::FromString(ANSI_TO_TCHAR(Buffer)));
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawEnumProperty(const FEnumProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	FNumericProperty* const EnumNumericProperty = InProperty->GetUnderlyingProperty();
	ensure(EnumNumericProperty);
		
	int64 EnumValue = EnumNumericProperty->GetSignedIntPropertyValue_InContainer(
		InProperty->ContainerPtrToValuePtr<void>(InContainer));

	if (bReadOnly)
	{
		ImGui::BeginDisabled();
	}
		
	ImGui::SetNextItemSpan();
	const bool bModified = DrawEnumComboBox(EnumValue, InProperty->GetEnum());
	if (bModified)
	{
		EnumNumericProperty->SetIntPropertyValue(InProperty->ContainerPtrToValuePtr<void>(InContainer), EnumValue);
	}

	if (bReadOnly)
	{
		ImGui::EndDisabled();
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawObjectProperty(const FObjectProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	UObject* Object = InProperty->GetPropertyValue_InContainer(InContainer);
	const bool bModified = DrawObject(Object, InProperty->PropertyClass, bReadOnly);
	if (bModified)
	{
		InProperty->SetObjectPropertyValue(InProperty->ContainerPtrToValuePtr<void>(InContainer), Object);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawWeakObjectProperty(const FWeakObjectProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	const FWeakObjectPtr& WeakObject = InProperty->GetPropertyValue_InContainer(InContainer);
	UObject* Object = WeakObject.Get();
	const bool bModified = DrawObject(Object, InProperty->PropertyClass, bReadOnly);
	if (bModified)
	{
		InProperty->SetObjectPropertyValue(InProperty->ContainerPtrToValuePtr<void>(InContainer), Object);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawSoftObjectProperty(const FSoftObjectProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	const FSoftObjectPtr& SoftObject = InProperty->GetPropertyValue_InContainer(InContainer);
	UObject* Object = SoftObject.Get();
	const bool bModified = DrawObject(Object, InProperty->PropertyClass, bReadOnly);
	if (bModified)
    {
		InProperty->SetObjectPropertyValue(InProperty->ContainerPtrToValuePtr<void>(InContainer), Object);
    }

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawClassProperty(const FClassProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	UClass* Class = Cast<UClass>(InProperty->GetPropertyValue_InContainer(InContainer));
	const bool bModified = DrawClass(Class, InProperty->MetaClass, bReadOnly);
	if (bModified)
	{
		InProperty->SetObjectPropertyValue(InProperty->ContainerPtrToValuePtr<void>(InContainer), Class);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawSoftClassProperty(const FSoftClassProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	const FSoftObjectPtr& SoftClass = InProperty->GetPropertyValue_InContainer(InContainer);
	UClass* Class = Cast<UClass>(SoftClass.Get());
	const bool bModified = DrawClass(Class, InProperty->MetaClass, bReadOnly);
	if (bModified)
	{
		InProperty->SetValue_InContainer(InProperty->ContainerPtrToValuePtr<void>(InContainer), FSoftObjectPtr(Class));
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawArrayProperty(const FArrayProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	check(InProperty->Inner);
	const bool bViewingArray = ImGui::TreeNode(TCHAR_TO_ANSI(*FString::Printf(TEXT("TArray<%s>"), *InProperty->Inner->GetCPPType())));

	FScriptArrayHelper ArrayHelper(InProperty, InProperty->ContainerPtrToValuePtr<void>(InContainer));
	bool bModified = false;
	
	if (!bReadOnly && ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Add Item"))
		{
			ArrayHelper.AddValue();
			bModified = true;
		}

		if (ImGui::Selectable("Clear"))
		{
			ArrayHelper.EmptyValues();
			bModified = true;
		}
		
		ImGui::EndPopup();
	}
	
	if (bViewingArray)
	{
		if (ArrayHelper.Num() <= 0)
		{
			ImGui::Text("Empty");
		}
		else
		{
			if (ImGui::BeginTable("##ArrayTable", bReadOnly ? 2 : 3, ImGuiTableFlags_SizingStretchSame |
				ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerH))
			{
				if (bReadOnly)
				{
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
				}
				else
				{
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
				}

				TArray<int32> RemovedIndices;
				for (int32 i = 0; i < ArrayHelper.Num(); ++i)
				{
					IMGUI_ID_SCOPE(i);

					void* const ValuePtr = ArrayHelper.GetRawPtr(i);

					ImGui::TableNextRowFirstColumn();
					ImGui::Text(TCHAR_TO_ANSI(*FString::Printf(TEXT("[%i]"), i)));

					ImGui::TableNextColumn();
					bModified |= DrawProperty(InProperty->Inner, ValuePtr, bReadOnly);

					if (!bReadOnly)
					{
						ImGui::TableNextColumn();
						if (ImGui::TextButton(ICON_FA_TRASH_CAN))
						{
							RemovedIndices.Add(i);
							bModified = true;
						}
					}
				}

				for (const int32 i : RemovedIndices)
				{
					if (!ArrayHelper.IsValidIndex(i))
					{
						continue;
					}
					
					ArrayHelper.RemoveValues(i);
				}
				
				ImGui::EndTable();
			}
		}
				
		ImGui::TreePop();
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawMapProperty(const FMapProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	check(InProperty->KeyProp && InProperty->ValueProp);
	const bool bViewingMap = ImGui::TreeNode(TCHAR_TO_ANSI(*FString::Printf(TEXT("TMap<%s, %s>"),
		*InProperty->KeyProp->GetCPPType(), *InProperty->ValueProp->GetCPPType())));

	FScriptMapHelper MapHelper(InProperty, InProperty->ContainerPtrToValuePtr<void>(InContainer));
	bool bModified = false;
	
	if (!bReadOnly && ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Add Item"))
		{
			MapHelper.AddDefaultValue_Invalid_NeedsRehash();
			MapHelper.Rehash();
			bModified = true;
		}

		if (ImGui::Selectable("Clear"))
		{
			MapHelper.EmptyValues();
			bModified = true;
		}
		
		ImGui::EndPopup();
	}

	if (bViewingMap)
	{
		if (ImGui::BeginTable("##MapTable", bReadOnly ? 2 : 3, ImGuiTableFlags_SizingStretchSame |
				ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerH))
		{
			if (bReadOnly)
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.5f);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.5f);
			}
			else
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.5f);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.5f);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
			}

			TArray<int32> RemovedIndices;

			for (FScriptMapHelper::FIterator It = MapHelper.CreateIterator(); It; ++It)
			{
				const int32 Index = It.GetInternalIndex();
				
				IMGUI_ID_SCOPE(Index);
				
				void* const PairPtr = MapHelper.GetPairPtr(Index);
				check(PairPtr);
				
				ImGui::TableNextRowFirstColumn();
				bModified |= DrawProperty(InProperty->KeyProp, PairPtr, bReadOnly);

				ImGui::TableNextColumn();
				bModified |= DrawProperty(InProperty->ValueProp, PairPtr, bReadOnly);
				
				if (!bReadOnly)
				{
					ImGui::TableNextColumn();
					if (ImGui::TextButton(ICON_FA_TRASH_CAN))
					{
						RemovedIndices.Add(Index);
					}
				}
			}

			if (!RemovedIndices.IsEmpty())
			{
				for (const int32 i : RemovedIndices)
				{
					if (!MapHelper.IsValidIndex(i))
					{
						continue;
					}

					MapHelper.RemoveAt(i);
				}
				
				MapHelper.Rehash();
				bModified = true;
			}
			
			ImGui::EndTable();
		}
		
		ImGui::TreePop();
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawSetProperty(const FSetProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	check(InProperty->ElementProp);
	const bool bViewingArray = ImGui::TreeNode(TCHAR_TO_ANSI(*FString::Printf(TEXT("TSet<%s>"), *InProperty->ElementProp->GetCPPType())));

	FScriptSetHelper SetHelper(InProperty, InProperty->ContainerPtrToValuePtr<void>(InContainer));
	bool bModified = false;
	
	if (!bReadOnly && ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Add Item"))
		{
			SetHelper.AddDefaultValue_Invalid_NeedsRehash();
			SetHelper.Rehash();
			bModified = true;
		}

		if (ImGui::Selectable("Clear"))
		{
			SetHelper.EmptyElements();
			bModified = true;
		}
		
		ImGui::EndPopup();
	}
	
	if (bViewingArray)
	{
		if (SetHelper.Num() <= 0)
		{
			ImGui::Text("Empty");
		}
		else
		{
			if (ImGui::BeginTable("##SetTable", bReadOnly ? 2 : 3, ImGuiTableFlags_SizingStretchSame |
				ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerH))
			{
				if (bReadOnly)
				{
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
				}
				else
				{
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
				}

				TArray<int32> RemovedIndices;
				for (FScriptSetHelper::FIterator It = SetHelper.CreateIterator(); It; ++It)
				{
					const int32 Index = It.GetInternalIndex();
					
					IMGUI_ID_SCOPE(Index);
					
					void* const ElementPtr = SetHelper.GetElementPtr(Index);

					ImGui::TableNextRowFirstColumn();
					ImGui::Text(TCHAR_TO_ANSI(*FString::Printf(TEXT("[%i]"), Index)));

					ImGui::TableNextColumn();
					bModified |= DrawProperty(InProperty->ElementProp, ElementPtr, bReadOnly);

					if (!bReadOnly)
					{
						ImGui::TableNextColumn();
						if (ImGui::TextButton(ICON_FA_TRASH_CAN))
						{
							RemovedIndices.Add(Index);
						}
					}
				}
				
				if (!RemovedIndices.IsEmpty())
				{
					for (const int32 i : RemovedIndices)
					{
						if (!SetHelper.IsValidIndex(i))
						{
							continue;
						}

						SetHelper.RemoveAt(i);
					}
				
					SetHelper.Rehash();
					bModified = true;
				}

				ImGui::EndTable();
			}
		}
				
		ImGui::TreePop();
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawDelegateProperty(const FDelegateProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	FScriptDelegate* const ScriptDelegate = InProperty->GetPropertyValuePtr_InContainer(InContainer);
	
	if (!ScriptDelegate || !ScriptDelegate->IsBound())
	{
		ImGui::Text("Unbound");
		return false;
	}
	
	IMGUI_ID_SCOPE(TCHAR_TO_ANSI(*InProperty->GetName()));
	
	return DrawDelegate(ScriptDelegate, bReadOnly);
}

bool FTBDebugWidgetLibrary::DrawMulticastDelegateProperty(const FMulticastDelegateProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}

	void* const PropertyValuePtr = InProperty->ContainerPtrToValuePtr<void>(InContainer);
	FMulticastScriptDelegate* const MulticastScriptDelegate = const_cast<FMulticastScriptDelegate*>(
		InProperty->GetMulticastDelegate(PropertyValuePtr));

	if (!MulticastScriptDelegate || !MulticastScriptDelegate->IsBound())
	{
		ImGui::Text("Unbound");
		return false;
	}
	
	if (bReadOnly)
	{
		const int32 NumBindings = MulticastScriptDelegate->GetAllObjectsEvenIfUnreachable().Num();
		if (ImGui::TreeNode(TCHAR_TO_ANSI(*FString::Printf(TEXT("FMulticastDelegateProperty (%i)"), NumBindings))))
		{
			DrawMulticastDelegate(MulticastScriptDelegate, bReadOnly);
			ImGui::TreePop();
		}

		return false;
	}

	bool bModified = false;

	IMGUI_ID_SCOPE(TCHAR_TO_ANSI(*InProperty->GetName()));
	
	if (ImGui::Button("Open"))
	{
		FTBDebugLibrary::OpenDelegateWindow(MulticastScriptDelegate, InProperty->SignatureFunction);
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Clear"))
		{
			InProperty->ClearDelegate(nullptr, PropertyValuePtr);
			bModified = true;
		}

		ImGui::EndPopup();
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawStructProperty(const FStructProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty || !InProperty->Struct)
	{
		return false;
	}
	
	if (void* const StructValuePtr = InProperty->ContainerPtrToValuePtr<void>(InContainer))
	{
		return DrawStruct(InProperty->Struct, StructValuePtr, bReadOnly);
	}

	return false;
}

void FTBDebugWidgetLibrary::DrawFunction(UFunction* InFunction, UObject* InObject, bool bReadOnly)
{
	if (!IsValid(InFunction))
	{
		ImGui::Text("Invalid function!");
		return;
	}

	const FString FunctionString = FTBDebugLibrary::GetFunctionString(InFunction);

	if (bReadOnly)
	{
		ImGui::Text(TCHAR_TO_ANSI(*FunctionString));
	}
	else
	{
		if (!IsValid(InObject))
		{
			ImGui::Text("No function object!");
			return;
		}
		
		if (ImGui::Button("Open"))
		{
			FTBDebugLibrary::OpenFunctionWindow(InObject, InFunction);
		}
	}
}

void FTBDebugWidgetLibrary::DrawFunctionTable(UFunction* InFunction, void* InFunctionParams)
{
	TArray<FProperty*> InputProperties;
	TArray<FProperty*> OutputProperties;

	for (TFieldIterator<FProperty> PropIt(InFunction); PropIt && (PropIt->PropertyFlags & CPF_Parm); ++PropIt)
	{
		FProperty* const Property = *PropIt;
		if (!Property)
		{
			continue;
		}

		// If the param has some sort of output, add it to the output properties.
		if ((Property->PropertyFlags & (CPF_OutParm | CPF_ReturnParm)) != 0)
		{
			const bool bIsReferenceParam = (Property->PropertyFlags & CPF_ReferenceParm) != 0;
			const bool bIsConstParam = (Property->PropertyFlags & CPF_ConstParm) != 0;
			if (bIsReferenceParam)
			{
				// Add to both input and output properties if the parameter is a non-const reference.
				// If it is, it should only be used as input.
				if (!bIsConstParam)
				{
					OutputProperties.Add(Property);
				}
			}
			else
			{
				OutputProperties.Add(Property);
				continue;
			}
		}

		InputProperties.Add(Property);
	}

	if (!InputProperties.IsEmpty() && ImGui::TreeNodeEx("Input", ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_DefaultOpen))
	{
		IMGUI_UNINDENT_SCOPE();
			
		if (ImGui::BeginTable("##FunctionInputTable", 3, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_Borders))
		{
			ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.2f);
			ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 0.3f);
			ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.5f);
			ImGui::TableHeadersRow();
			
			for (const FProperty* const Property : InputProperties)
			{
				if (!Property)
				{
					continue;
				}

				ImGui::TableNextRowFirstColumn();
				ImGui::Text(TCHAR_TO_ANSI(*Property->GetName()));
				
				ImGui::TableNextColumn();
				ImGui::Text(TCHAR_TO_ANSI(*Property->GetCPPType()));
	
				ImGui::TableNextColumn();
				DrawProperty(Property, InFunctionParams, false);
			}
			
			ImGui::EndTable();
		}

		ImGui::TreePop();
	}

	if (!OutputProperties.IsEmpty() && ImGui::TreeNodeEx("Output", ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_DefaultOpen))
	{
		IMGUI_UNINDENT_SCOPE();
				
		if (ImGui::BeginTable("##FunctionOutputTable", 3, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_Borders))
		{
			ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.2f);
			ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 0.3f);
			ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.5f);
			ImGui::TableHeadersRow();
			
			for (const FProperty* const Property : OutputProperties)
			{
				if (!Property)
				{
					continue;
				}
	
				ImGui::TableNextRowFirstColumn();
				ImGui::Text(TCHAR_TO_ANSI(*Property->GetName()));
	
				ImGui::TableNextColumn();
				ImGui::Text(TCHAR_TO_ANSI(*Property->GetCPPType()));
	
				ImGui::TableNextColumn();
				DrawProperty(Property, InFunctionParams, true);
			}
			
			ImGui::EndTable();
		}
		
		ImGui::TreePop();
	}
}

void FTBDebugWidgetLibrary::DrawActorHierarchyPanel_SceneComponent_Recursive(USceneComponent* InRootComponent, UActorComponent*& OutSelectedComponent)
{
	if (!IsValid(InRootComponent))
	{
		return;
	}

	ImGuiTreeNodeFlags NodeFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick |
		ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;
	if (InRootComponent == OutSelectedComponent)
	{
		NodeFlags |= ImGuiTreeNodeFlags_Selected;
	}

	const TArray<USceneComponent*>& AttachChildren = InRootComponent->GetAttachChildren();
	const bool bHasChildren = !AttachChildren.IsEmpty();
	if (!bHasChildren)
	{
		NodeFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
	}

	const bool bNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_ANSI(*InRootComponent->GetName()), NodeFlags);
	if (ImGui::IsItemClicked())
	{
		OutSelectedComponent = InRootComponent;
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Open in window"))
		{
			FTBDebugLibrary::OpenObjectWindow(InRootComponent);
		}
		
		ImGui::EndPopup();
	}
	
	if (bNodeOpen && bHasChildren)
	{
		for (USceneComponent* const AttachChild : AttachChildren)
		{
			if (!IsValid(AttachChild))
			{
				continue;
			}
						
			DrawActorHierarchyPanel_SceneComponent_Recursive(AttachChild, OutSelectedComponent);
		}
		
		ImGui::TreePop();
	}
}

bool FTBDebugWidgetLibrary::DrawStringComboBox(FString& OutStringValue, const TArray<FString>& InStrings)
{
	bool bSelectionChanged = false;

	const char* ComboID = "##StringCombo";
	const ImGuiID SearchBarID = ImGui::GetID(ComboID);
	
	if (ImGui::BeginCombo(ComboID, TCHAR_TO_ANSI(*OutStringValue)))
	{
		FTBDebugWidget_SearchBar& SearchBar = FTBStaticWidgetUtils::FindOrAddWidgetSearchbar(SearchBarID);
		SearchBar.Draw();

		for (const FString String : InStrings)
		{
			if (SearchBar.IsSearchActive() && !String.Contains(SearchBar.ToString()))
			{
				continue;
			}
			
			if (ImGui::Selectable(TCHAR_TO_ANSI(*String), OutStringValue == String))
			{
				OutStringValue = String;
				bSelectionChanged = true;
			}
		}

		ImGui::EndCombo();
	}
	else
	{
		FTBStaticWidgetUtils::TryRemoveWidgetSearchbar(SearchBarID);
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Copy"))
		{
			FPlatformApplicationMisc::ClipboardCopy(*OutStringValue);
		}
				
		ImGui::EndPopup();
	}

	return bSelectionChanged;
}

bool FTBDebugWidgetLibrary::DrawNameComboBox(FName& OutNameValue, const TArray<FName>& InNames)
{
	TArray<FString> Strings;
	for (const FName Name : InNames)
	{
		Strings.Add(Name.ToString());
	}

	FString ValueAsString = OutNameValue.ToString();
	const bool bSelectionChanged = DrawStringComboBox(ValueAsString, Strings);
	if (bSelectionChanged)
	{
		OutNameValue = FName(ValueAsString);
	}

	return bSelectionChanged;
}

bool FTBDebugWidgetLibrary::DrawObjectComboBox(UObject*& OutObjectValue, const TArray<UObject*>& InObjects)
{
	bool bSelectionChanged = false;
	const FString SelectedObjectName = FTBDebugLibrary::GetObjectNameWithContext(OutObjectValue, ETBNameContextLevel::Partial);

	const char* ComboID = "##ObjectCombo";
	const ImGuiID SearchBarID = ImGui::GetID(ComboID);
	
	if (ImGui::BeginCombo(ComboID, TCHAR_TO_ANSI(*SelectedObjectName)))
	{
		FTBDebugWidget_SearchBar& SearchBar = FTBStaticWidgetUtils::FindOrAddWidgetSearchbar(SearchBarID);
		SearchBar.Draw();

		const FString SelectedObjectPath = IsValid(OutObjectValue) ? OutObjectValue->GetFullName() : "";
		
		for (UObject* const Object : InObjects)
		{
			if (!IsValid(Object))
			{
				continue;
			}
			
			const FString ObjectName = FTBDebugLibrary::GetObjectNameWithContext(Object, ETBNameContextLevel::Partial);
			if (SearchBar.IsSearchActive() && !ObjectName.Contains(SearchBar.ToString()))
			{
				continue;
			}
			
			if (ImGui::Selectable(TCHAR_TO_ANSI(*ObjectName), Object->GetFullName() == SelectedObjectPath))
			{
				OutObjectValue = Object;
				bSelectionChanged = true;
			}
		}

		ImGui::EndCombo();
	}
	else
	{
		FTBStaticWidgetUtils::TryRemoveWidgetSearchbar(SearchBarID);
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (IsValid(OutObjectValue))
		{
			if (ImGui::Selectable("Open"))
			{
				FTBDebugLibrary::OpenObjectWindow(OutObjectValue);
			}
			
			if (ImGui::Selectable("Copy Path"))
			{
				FPlatformApplicationMisc::ClipboardCopy(*OutObjectValue->GetFullName());
			}
		}
		
		if (ImGui::Selectable("Clear Value"))
		{
			OutObjectValue = nullptr;
			bSelectionChanged = true;
		}
	
		ImGui::EndPopup();
	}

	return bSelectionChanged;
}

bool FTBDebugWidgetLibrary::DrawObjectComboBox(UObject*& OutObjectValue, const TSubclassOf<UObject>& InClassType)
{
	bool bSelectionChanged = false;
	const FString SelectedObjectName = FTBDebugLibrary::GetObjectNameWithContext(OutObjectValue, ETBNameContextLevel::Partial);

	const char* ComboID = "##ObjectComboByType";
	const ImGuiID SearchBarID = ImGui::GetID(ComboID);
	
	if (ImGui::BeginCombo(ComboID, TCHAR_TO_ANSI(*SelectedObjectName)))
	{
		ImGui::SetNextItemSpan();

		FTBDebugWidget_SearchBar& SearchBar = FTBStaticWidgetUtils::FindOrAddWidgetSearchbar(SearchBarID);
		SearchBar.Draw();
		
		const FString SearchString = SearchBar.ToString();
		const FString SelectedObjectPath = IsValid(OutObjectValue) ? OutObjectValue->GetFullName() : "";
		const TArray<UObject*> WorldObjects = FTBDebugLibrary::GetObjectList(InClassType, ETBObjectFilter::All);
		
		for (UObject* const Object : WorldObjects)
		{
			if (!IsValid(Object))
			{
				continue;
			}
			
			const FString ObjectName = FTBDebugLibrary::GetObjectNameWithContext(Object, ETBNameContextLevel::Partial);
			if (SearchBar.IsSearchActive() && !ObjectName.Contains(SearchString))
			{
				continue;
			}

			IMGUI_ID_SCOPE(TCHAR_TO_ANSI(*ObjectName));

			if (ImGui::Selectable(TCHAR_TO_ANSI(*ObjectName), Object->GetFullName() == SelectedObjectPath))
			{
				OutObjectValue = Object;
				bSelectionChanged = true;
			}
		}
		
		TArray<FAssetData> Assets;
		const IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();
		
		if (IsValid(InClassType))
		{
			FARFilter AssetFilter;
			AssetFilter.ClassPaths.Add(InClassType->GetClassPathName());
			AssetRegistry.GetAssets(AssetFilter, Assets);
		}
		else
		{
			AssetRegistry.GetAllAssets(Assets);
		}
		
		const FString SelectedAssetPath = FAssetData(OutObjectValue).GetFullName();

		for (const FAssetData& AssetData : Assets)
		{
			if (!AssetData.IsValid())
			{
				continue;
			}
			
			const FString AssetPath = AssetData.GetFullName();
			const FString AssetName = "[Asset] " + AssetData.AssetName.ToString();
			if (SearchBar.IsSearchActive() && !AssetPath.Contains(SearchString) && !AssetName.Contains(SearchString))
			{
				continue;
			}

			IMGUI_ID_SCOPE(TCHAR_TO_ANSI(*AssetPath));

			if (ImGui::Selectable(TCHAR_TO_ANSI(*AssetName), AssetPath == SelectedAssetPath))
			{
				OutObjectValue = AssetData.GetAsset();
				bSelectionChanged = true;
			}
		}

		ImGui::EndCombo();
	}
	else
	{
		FTBStaticWidgetUtils::TryRemoveWidgetSearchbar(SearchBarID);
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (IsValid(OutObjectValue))
		{
			if (ImGui::Selectable("Open"))
			{
				FTBDebugLibrary::OpenObjectWindow(OutObjectValue);
			}
			
			if (ImGui::Selectable("Copy Path"))
			{
				FPlatformApplicationMisc::ClipboardCopy(*OutObjectValue->GetFullName());
			}
		}
		
		if (ImGui::Selectable("Clear Value"))
        {
        	OutObjectValue = nullptr;
        	bSelectionChanged = true;
        }
		
		ImGui::EndPopup();
	}

	return bSelectionChanged;
}

bool FTBDebugWidgetLibrary::DrawAssetComboBox(FAssetData& OutAssetValue, const FARFilter& InAssetFilter)
{
	bool bSelectionChanged = false;

	const char* ComboID = "##AssetCombo";
	const ImGuiID SearchBarID = ImGui::GetID(ComboID);
	
	if (ImGui::BeginCombo(ComboID, TCHAR_TO_ANSI(*OutAssetValue.AssetName.ToString())))
	{
		FTBDebugWidget_SearchBar& SearchBar = FTBStaticWidgetUtils::FindOrAddWidgetSearchbar(SearchBarID);
		SearchBar.Draw();
		
		const FString SelectedAssetPath = OutAssetValue.GetFullName();

		TArray<FAssetData> Assets;
		const IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();
		if (InAssetFilter.IsEmpty())
		{
			AssetRegistry.GetAllAssets(Assets, false);
		}
		else
		{
			AssetRegistry.GetAssets(InAssetFilter, Assets);
		}
		
		for (const FAssetData& AssetData : Assets)
		{
			if (!AssetData.IsValid())
			{
				continue;
			}
			
			const FString AssetPath = AssetData.GetFullName();
			if (SearchBar.IsSearchActive() && !AssetPath.Contains(SearchBar.ToString()))
			{
				continue;
			}
			
			if (ImGui::Selectable(TCHAR_TO_ANSI(*AssetData.AssetName.ToString()), AssetPath == SelectedAssetPath))
			{
				OutAssetValue = AssetData;
				bSelectionChanged = true;
			}
		}

		ImGui::EndCombo();
	}
	else
	{
		FTBStaticWidgetUtils::TryRemoveWidgetSearchbar(SearchBarID);
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (OutAssetValue.IsValid())
		{
			if (ImGui::Selectable("Open"))
			{
				FTBDebugLibrary::OpenAssetWindow(OutAssetValue);
			}
			
			if (ImGui::Selectable("Copy Path"))
			{
				FPlatformApplicationMisc::ClipboardCopy(*OutAssetValue.GetFullName());
			}
		}

		if (ImGui::Selectable("Clear Value"))
		{
			OutAssetValue = FAssetData();
			bSelectionChanged = true;
		}
				
		ImGui::EndPopup();
	}

	return bSelectionChanged;
}

bool FTBDebugWidgetLibrary::DrawClassComboBox(UClass*& OutClassValue, const TArray<UClass*>& InClassTypes)
{
	bool bSelectionChanged = false;
	const FString SelectedClassName = IsValid(OutClassValue) ? OutClassValue->GetClassPathName().GetAssetName().ToString() : "None";

	const char* ComboID = "##ClassCombo";
	const ImGuiID SearchBarID = ImGui::GetID(ComboID);
	
	if (ImGui::BeginCombo(ComboID, TCHAR_TO_ANSI(*SelectedClassName)))
	{
		FTBDebugWidget_SearchBar& SearchBar = FTBStaticWidgetUtils::FindOrAddWidgetSearchbar(SearchBarID);
		SearchBar.Draw();

		for (UClass* const Class : InClassTypes)
		{
			if (!IsValid(Class))
			{
				continue;
			}
			
			const FString ClassName = Class->GetClassPathName().GetAssetName().ToString();
			if (SearchBar.IsSearchActive() && !ClassName.Contains(SearchBar.ToString()))
			{
				continue;
			}

			if (ImGui::Selectable(TCHAR_TO_ANSI(*FString::Printf(TEXT("%s"), *ClassName)), ClassName == SelectedClassName))
			{
				OutClassValue = Class;
				bSelectionChanged = true;
			}
		}

		ImGui::EndCombo();
	}
	else
	{
		FTBStaticWidgetUtils::TryRemoveWidgetSearchbar(SearchBarID);
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (IsValid(OutClassValue))
		{
			if (ImGui::Selectable("Copy Path"))
			{
				FPlatformApplicationMisc::ClipboardCopy(*OutClassValue->GetFullName());
			}
		}
		
		if (ImGui::Selectable("Clear Value"))
		{
			OutClassValue = nullptr;
			bSelectionChanged = true;
		}
				
		ImGui::EndPopup();
	}
	
	return bSelectionChanged;
}

bool FTBDebugWidgetLibrary::DrawClassComboBox(UClass*& OutClassValue, const TSubclassOf<UObject>& InClassType)
{
	return DrawClassComboBox(OutClassValue, FTBDebugLibrary::GetClassList(InClassType));
}

bool FTBDebugWidgetLibrary::DrawEnumComboBox(int64& OutEnumValue, const UEnum* InEnum, bool bDrawMaxValue)
{
	if (!IsValid(InEnum))
	{
		return false;
	}
	
	const FString SelectedValueString = InEnum->GetNameStringByValue(OutEnumValue);
	bool bSelectionChanged = false;
	
	if (ImGui::BeginCombo("##EnumCombo", TCHAR_TO_ANSI(*SelectedValueString)))
	{
		const int32 Num = bDrawMaxValue ? InEnum->NumEnums() : InEnum->NumEnums() - 1;
		for (int32 i = 0; i < Num; ++i)
		{
			if (!InEnum->IsValidEnumValue(i))
			{
				continue;
			}
			
			const FString EnumAsString = InEnum->GetNameStringByValue(i);
			if (ImGui::Selectable(TCHAR_TO_ANSI(*EnumAsString), SelectedValueString == EnumAsString))
			{
				OutEnumValue = static_cast<int64>(i);
				bSelectionChanged = true;
			}
		}

		ImGui::EndCombo();
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Copy"))
		{
			FPlatformApplicationMisc::ClipboardCopy(*InEnum->GetNameStringByValue(OutEnumValue));
		}
				
		ImGui::EndPopup();
	}

	return bSelectionChanged;
}

void FTBDebugWidgetLibrary::DrawEnumText(int64 InEnumValue, const UEnum* InEnum)
{
	if (!IsValid(InEnum))
	{
		return;
	}
	
	ImGui::Text(TCHAR_TO_ANSI(*InEnum->GetNameStringByValue(InEnumValue)));
}