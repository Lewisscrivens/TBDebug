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

FVector2D FTBDebugWidgetLibrary::GetPosition(const EImGuiPosition Position, const FVector2D& Pos, const FVector2D& Size)
{
	switch (Position)
	{
		case EImGuiPosition::TopLeft:
		{
			return FVector2D(Pos.X, Pos.Y);
		}
		case EImGuiPosition::TopRight:
		{
			return FVector2D(Pos.X + Size.X, Pos.Y);
		}
		case EImGuiPosition::TopMiddle:
		{
			return FVector2D(Pos.X + (Size.X / 2.0f), Pos.Y);
		}
		case EImGuiPosition::MiddleLeft:
		{
			return FVector2D(Pos.X, Pos.Y + (Size.Y / 2.0f));
		}
		case EImGuiPosition::MiddleRight:
		{
			return FVector2D(Pos.X + Size.X, Pos.Y + (Size.Y / 2.0f));
		}
		case EImGuiPosition::Middle:
		{
			return FVector2D(Pos.X + (Size.X / 2.0f), Pos.Y + (Size.Y / 2.0f));
		}
		case EImGuiPosition::BottomLeft:
		{
			return FVector2D(Pos.X, Pos.Y + Size.Y);
		}
		case EImGuiPosition::BottomRight:
		{
			return FVector2D(Pos.X + Size.X, Pos.Y + Size.Y);
		}
		case EImGuiPosition::BottomMiddle:
		{
			return FVector2D(Pos.X + (Size.X / 2.0f), Pos.Y + Size.Y);
		}
	}
	
	return FVector2D::ZeroVector;
}

FVector2D FTBDebugWidgetLibrary::GetViewportPosition(const EImGuiPosition ViewportPosition)
{
	ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	if (Viewport == nullptr)
	{
		return FVector2D::ZeroVector;
	}

	return GetPosition(ViewportPosition, Viewport->Pos, Viewport->Size);
}

FVector2D FTBDebugWidgetLibrary::GetWindowPosition(const EImGuiPosition WindowPosition)
{
	const ImVec2 Pos = ImGui::GetWindowPos();
	const ImVec2 Size = ImGui::GetWindowSize();
	return GetPosition(WindowPosition, Pos, Size);
}

FVector2D FTBDebugWidgetLibrary::GetTextPosition(const FString& TextString, const FVector2D& TextPosition, const EImGuiPosition ScreenPosition, float EdgePadding)
{
	FVector2D TextPositionWithPadding = FVector2D();
	const ImVec2 TextSize = ImGui::CalcTextSize(TCHAR_TO_UTF8(*TextString));
	
	switch (ScreenPosition)
	{
		case EImGuiPosition::TopLeft:
		{
			TextPositionWithPadding = FVector2D(TextPosition.X + EdgePadding, TextPosition.Y + EdgePadding);
			break;
		}
		case EImGuiPosition::TopRight:
		{
			TextPositionWithPadding = FVector2D(TextPosition.X - TextSize.x - EdgePadding, TextPosition.Y + EdgePadding);
			break;
		}
		case EImGuiPosition::TopMiddle:
		{
			TextPositionWithPadding = FVector2D(TextPosition.X - (TextSize.x / 2.0f), TextPosition.Y + EdgePadding);
			break;
		}
		case EImGuiPosition::MiddleLeft:
		{
			TextPositionWithPadding = FVector2D(TextPosition.X + EdgePadding, TextPosition.Y - (TextSize.y / 2.0f));
			break;
		}
		case EImGuiPosition::MiddleRight:
		{
			TextPositionWithPadding = FVector2D(TextPosition.X - TextSize.x - EdgePadding, TextPosition.Y - (TextSize.y / 2.0f));
			break;
		}
		case EImGuiPosition::Middle:
		{
			TextPositionWithPadding = FVector2D(TextPosition.X - (TextSize.x / 2.0f), TextPosition.Y - (TextSize.y / 2.0f));
			break;
		}
		case EImGuiPosition::BottomLeft:
		{
			TextPositionWithPadding = FVector2D(TextPosition.X + EdgePadding, TextPosition.Y - TextSize.y - EdgePadding);
			break;
		}
		case EImGuiPosition::BottomRight:
		{
			TextPositionWithPadding = FVector2D(TextPosition.X - TextSize.x - EdgePadding, TextPosition.Y - TextSize.y - EdgePadding);
			break;
		}
		case EImGuiPosition::BottomMiddle:
		{
			TextPositionWithPadding = FVector2D(TextPosition.X - (TextSize.x / 2.0f), TextPosition.Y - TextSize.y - EdgePadding);
			break;
		}
	}

	return TextPositionWithPadding;
}

void FTBDebugWidgetLibrary::DrawScreenSpaceText(const FString& TextString, const EImGuiPosition ScreenPosition, const FColor& Color, bool bShadow, float EdgePadding)
{
	const ImVec2 TextPositionWithPadding = GetTextPosition(TextString, GetViewportPosition(ScreenPosition), ScreenPosition, EdgePadding);
	DrawScreenSpaceText(TextString, TextPositionWithPadding, Color, bShadow);
}

void FTBDebugWidgetLibrary::DrawScreenSpaceText(const FString& TextString, const FVector2D& TextPosition, const FColor& Color, bool bShadow)
{
	ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	if (Viewport == nullptr)
	{
		return;
	}

	DrawText(TextString, TextPosition, Color, bShadow, ImGui::GetBackgroundDrawList(Viewport));
}

void FTBDebugWidgetLibrary::DrawWindowSpaceText(const FString& TextString, const EImGuiPosition WindowPosition, const FColor& Color, bool bShadow, float EdgePadding)
{
	const ImVec2 TextPositionWithPadding = GetTextPosition(TextString, GetWindowPosition(WindowPosition), WindowPosition, EdgePadding);
	DrawWindowSpaceText(TextString, TextPositionWithPadding, Color, bShadow);
}

void FTBDebugWidgetLibrary::DrawWindowSpaceText(const FString& TextString, const FVector2D& TextPosition, const FColor& Color, bool bShadow)
{
	DrawText(TextString, TextPosition, Color, bShadow, ImGui::GetWindowDrawList());
}

void FTBDebugWidgetLibrary::DrawText(const FString& TextString, const FVector2D& TextPosition, const FColor& Color, bool bShadow, ImDrawList* DrawList)
{
	if (!DrawList)
	{
		return;
	}

	const char* const TextChar = TCHAR_TO_UTF8(*TextString);
	if (bShadow)
	{
		DrawList->AddText(ImVec2(TextPosition.X - 1.0f, TextPosition.Y + 1.0f), IM_COL32(0, 0, 0, 128), TextChar);
	}
	
	DrawList->AddText(TextPosition, ImGui::ToImU32(Color), TextChar);
}

bool FTBDebugWidgetLibrary::DrawVector(FVector& Vector, bool bReadOnly)
{
	double Vector3d[3] = { Vector.X, Vector.Y, Vector.Z };
	const ImGuiSliderFlags SliderFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalarN("", ImGuiDataType_Double, &Vector3d, 3, 1.0f, nullptr, nullptr, "%.3f", SliderFlags))
	{
		Vector.X = Vector3d[0];
		Vector.Y = Vector3d[1];
		Vector.Z = Vector3d[2];
		return true;
	}

	return false;
}

bool FTBDebugWidgetLibrary::DrawVector2D(FVector2D& Vector2D, bool bReadOnly)
{
	double Vector2d[2] = { Vector2D.X, Vector2D.Y };
	const ImGuiSliderFlags SliderFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalarN("", ImGuiDataType_Double, &Vector2d, 2, 1.0f, nullptr, nullptr, "%.3f", SliderFlags))
	{
		Vector2D.X = Vector2d[0];
		Vector2D.Y = Vector2d[1];
		return true;
	}

	return false;
}

bool FTBDebugWidgetLibrary::DrawRotator(FRotator& Rotator, bool bReadOnly)
{
	double Rotator3d[3] = { Rotator.Pitch, Rotator.Yaw, Rotator.Roll };
	const ImGuiSliderFlags SliderFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalarN("", ImGuiDataType_Double, &Rotator3d, 3, 1.0f, nullptr, nullptr, "%.3f", SliderFlags))
	{
		Rotator.Pitch = Rotator3d[0];
		Rotator.Yaw = Rotator3d[1];
		Rotator.Roll = Rotator3d[2];
		return true;
	}

	return false;
}

bool FTBDebugWidgetLibrary::DrawQuat(FQuat& Quat, bool bReadOnly)
{
	double Quat4d[4] = { Quat.X, Quat.Y, Quat.Z, Quat.W };
	const ImGuiSliderFlags SliderFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalarN("", ImGuiDataType_Double, &Quat4d, 4, 1.0f, nullptr, nullptr, "%.3f", SliderFlags))
	{
		Quat.X = Quat4d[0];
		Quat.Y = Quat4d[1];
		Quat.Z = Quat4d[2];
		Quat.W = Quat4d[3];
		return true;
	}

	return false;
}

bool FTBDebugWidgetLibrary::DrawTransform(FTransform& Transform, bool bReadOnly)
{
	bool bWasModified = false;
	if (ImGui::BeginChild("##TransformChild", ImVec2(), ImGuiChildFlags_AutoResizeY))
	{
		if (ImGui::TreeNode("FTransform"))
		{
			if (ImGui::BeginTable("##TransformTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.25f);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.75f);
				
				ImGui::TableNextRowFirstColumn();

				ImGui::PushID("TransformLocation");

				ImGui::Text("Location");
				ImGui::TableNextColumn();

				FVector Location = Transform.GetLocation();
				ImGui::SetNextItemSpan();
				if (DrawVector(Location, bReadOnly))
				{
					Transform.SetLocation(Location);
					bWasModified = true;
				}

				ImGui::PopID();

				ImGui::TableNextRowFirstColumn();

				ImGui::PushID("TransformRotation");
				
				ImGui::Text("Rotation");
				ImGui::TableNextColumn();

				FRotator Rotation = Transform.GetRotation().Rotator();
				ImGui::SetNextItemSpan();
				if (DrawRotator(Rotation, bReadOnly))
				{
					Transform.SetRotation(Rotation.Quaternion());
					bWasModified = true;
				}

				ImGui::PopID();
				
				ImGui::TableNextRowFirstColumn();

				ImGui::PushID("TransformScale");

				ImGui::Text("Scale");
				ImGui::TableNextColumn();

				FVector Scale = Transform.GetScale3D();
				ImGui::SetNextItemSpan();
				if (DrawVector(Scale, bReadOnly))
				{
					Transform.SetScale3D(Scale);
					bWasModified = true;
				}

				ImGui::PopID();
				
				ImGui::EndTable();
			}

			ImGui::TreePop();
		}
	}

	ImGui::EndChild();
	
	return bWasModified;
}

bool FTBDebugWidgetLibrary::DrawObjectTransform(UObject* Object, bool bReadOnly)
{
	USceneComponent* TransformComponent = nullptr;
	if (AActor* const IsActor = GetValid(Cast<AActor>(Object)))
	{
		TransformComponent = IsActor->GetRootComponent();
	}
	else if (USceneComponent* const IsScene = GetValid(Cast<USceneComponent>(Object)))
	{
		TransformComponent = IsScene;
	}
	else
	{
		return false;
	}

	bool bModified = false;

	if (ImGui::BeginTable("##ObjectTransformTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable))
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

bool FTBDebugWidgetLibrary::DrawGameplayTag(FGameplayTag& Tag, bool bReadOnly)
{
	FString CurrentTag = Tag.ToString();
	const TArray<FString> TagStrings = FTBDebugLibrary::GetAllGameplayTagStrings();
	static FTBDebugSearchBar TagSearchFilter;

	if (bReadOnly)
	{
		ImGui::BeginDisabled();
	}

	bool bSelectionChanged = false;
	if (DrawStringComboBox(CurrentTag, TagStrings, TagSearchFilter))
	{
		Tag = UGameplayTagsManager::Get().RequestGameplayTag(*CurrentTag, false);
		bSelectionChanged = true;
	}
	
	if (bReadOnly)
	{
		ImGui::EndDisabled();
	}

	return bSelectionChanged;
}

bool FTBDebugWidgetLibrary::DrawGameplayTagContainer(FGameplayTagContainer& TagContainer, bool bReadOnly)
{
	TArray<FString> SelectedTags;
	for (const FGameplayTag& Tag : TagContainer.GetGameplayTagArray())
	{
		SelectedTags.Add(Tag.ToString());
	}
	
	bool bEdited = false;
	const FString TagContainerText = FString::Printf(TEXT("%i Tags Selected"), SelectedTags.Num());
	if (ImGui::BeginCombo("", TCHAR_TO_ANSI(*TagContainerText), ImGuiComboFlags_HeightLarge))
	{
		static FTBDebugSearchBar TagSearchFilter;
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

			TagContainer = NewTagContainer;
		}

		ImGui::EndCombo();
	}
	
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
	{
		if (ImGui::BeginTooltipEx(ImGuiTooltipFlags_None, ImGuiWindowFlags_NoFocusOnAppearing))
		{
			for (const FGameplayTag& Tag : TagContainer.GetGameplayTagArray())
			{
				ImGui::Text(TCHAR_TO_ANSI(*Tag.ToString()));
			}
			
			ImGui::EndTooltip();
		}
	}
	
	return bEdited;
}

bool FTBDebugWidgetLibrary::DrawGameplayTagTree(TArray<FString>& SelectedTags, bool bReadOnly, const FString& SearchString)
{
	const FGameplayTagContainer RootTags = FTBDebugLibrary::GetAllGameplayRootTags();
	return DrawGameplayTagTreeForTags(RootTags, SelectedTags, bReadOnly, SearchString);
}

bool FTBDebugWidgetLibrary::DrawGameplayTagTreeForTags(const FGameplayTagContainer& ParentTags, TArray<FString>& SelectedTags, bool bReadOnly, const FString& SearchString)
{
	if (ParentTags.IsEmpty())
	{
		return false;
	}
	
	bool bEdited = false;
	for (const FGameplayTag Tag : ParentTags)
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
		const char* TagText = TCHAR_TO_ANSI(*TagString);
		ImGui::PushID(TagText);

		if (FilterTag(Tag, SearchString))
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
			ImGui::HoveredTooltip(TagText);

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
				const bool bSelected = SelectedTags.Contains(TagString);
				if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
				{
					if (!bSelected)
					{
						SelectedTags.Add(TagString);
					}
					else
					{
						SelectedTags.Remove(TagString);
					}

					bEdited = true;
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
				if (DrawGameplayTagTreeForTags(ChildTags, SelectedTags, bReadOnly, SearchString))
				{
					bEdited = true;
				}

				ImGui::TreePop();
			}
		}
		
		ImGui::PopID();
	}
	
	return bEdited;
}

void FTBDebugWidgetLibrary::DrawObject(UObject* Object, bool bReadOnly)
{
	const bool bValidObject = IsValid(Object);
	const bool bButtonDisabled = bReadOnly || !bValidObject;
	if (bButtonDisabled)
	{
		ImGui::BeginDisabled();
	}
	
	if (ImGui::Button(TCHAR_TO_ANSI(*GetNameSafe(Object))))
	{
		if (Object->IsA(AActor::StaticClass()))
		{
			FTBDebugLibrary::OpenActorWindow(Cast<AActor>(Object), bReadOnly);
			
		}
		else
		{
			FTBDebugLibrary::OpenObjectWindow(Object, bReadOnly);
			
		}
	}
	
	if (bButtonDisabled)
	{
		ImGui::EndDisabled();
	}

	if (bValidObject)
	{
		if (ImGui::BeginPopupContextItem())
		{
			if (ImGui::Selectable("Copy Path"))
			{
				FPlatformApplicationMisc::ClipboardCopy(*Object->GetFullName());
			}
			
			ImGui::EndPopup();
		}

		ImGui::HoveredTooltip(TCHAR_TO_ANSI(*Object->GetPathName()));
	}

	// TODO: Add ability to modify the object?
	// Could do this by making a TBDebugWindow_AssetManager?
	// This would be like a file manager but allow you to navigate through the projects files based off the paths.
	// It would also have a drop down to select an object of that class type from the world?
}

bool FTBDebugWidgetLibrary::FilterTag(const FGameplayTag Tag, const FString& SearchString, bool bSearchChildren)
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

		if (FilterTag(ChildTag, SearchString, true))
		{
			return true;
		}
	}

	return false;
}

void FTBDebugWidgetLibrary::DrawActorHierarchyPanel(AActor* Actor, UActorComponent*& SelectedComponent)
{
	if (!IsValid(Actor))
	{
		return;
	}
	
	ImGui::PushID(Actor->GetUniqueID());

	ImVec2 HierarchySize = ImVec2(ImGui::GetContentRegionAvail().x, 100.0f);
	if (ImGui::BeginChild("##ActorHierarchy", HierarchySize, ImGuiChildFlags_Borders | ImGuiChildFlags_ResizeY, ImGuiWindowFlags_AlwaysHorizontalScrollbar | ImGuiChildFlags_Borders))
	{
		ImGuiTreeNodeFlags NodeFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick |
			ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;

		ImGuiTreeNodeFlags ActorNodeFlags = NodeFlags;
		if (SelectedComponent == nullptr)
		{
			ActorNodeFlags |= ImGuiTreeNodeFlags_Selected;
		}
		
		if (ImGui::TreeNodeEx(TCHAR_TO_ANSI(*Actor->GetName()), ActorNodeFlags))
		{
			if (ImGui::IsItemClicked())
			{
				SelectedComponent = nullptr;
			}

			USceneComponent* const RootComponent = Actor->GetRootComponent();
			if (IsValid(RootComponent))
			{
				DrawActorHierarchyPanel_SceneComponentTree(RootComponent, SelectedComponent);
			}

			ImGui::Separator();

			Actor->ForEachComponent(false,
			[NodeFlags, &SelectedComponent](UActorComponent* Component)
			{
				if (!IsValid(Component) || Component->IsA(USceneComponent::StaticClass()))
				{
					return;
				}
				
				ImGuiTreeNodeFlags ActorComponentNodeFlags = NodeFlags;
				ActorComponentNodeFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
				if (Component == SelectedComponent)
				{
					ActorComponentNodeFlags |= ImGuiTreeNodeFlags_Selected;
				}
				
				ImGui::TreeNodeEx(TCHAR_TO_ANSI(*Component->GetName()), ActorComponentNodeFlags);
				if (ImGui::IsItemClicked())
				{
					SelectedComponent = Component;
				}
			});

			ImGui::TreePop();
		}
	}

	ImGui::EndChild();
	ImGui::PopID();
}

void FTBDebugWidgetLibrary::DrawActorDetailsPanel(AActor* Actor, FTBDebugSearchBar& SearchFilter, bool bReadOnly)
{
	if (!IsValid(Actor))
	{
		return;
	}

	UClass* const ActorClass = Actor->GetClass();
	if (!IsValid(ActorClass))
	{
		return;
	}

	DrawClassDetailsPanel(ActorClass, Actor, SearchFilter, bReadOnly);
	FTBDebugDrawLibrary::DrawActor(Actor->GetWorld(), Actor, { .Color = FColor::Blue, .Thickness = 3.0f });
}

void FTBDebugWidgetLibrary::DrawComponentDetailsPanel(UActorComponent* Component, FTBDebugSearchBar& SearchFilter, bool bReadOnly)
{
	if (!IsValid(Component))
	{
		return;
	}
	
	UClass* const ComponentClass = Component->GetClass();
	if (!IsValid(ComponentClass))
	{
		return;
	}
	
	DrawClassDetailsPanel(ComponentClass, Component, SearchFilter, bReadOnly);

	if (const UPrimitiveComponent* const IsPrimitiveComponent = Cast<UPrimitiveComponent>(Component))
	{
		FTBDebugDrawLibrary::DrawPrimitiveComponent(Component->GetWorld(), IsPrimitiveComponent,
			{ .Color = FColor::Blue, .Thickness = 3.0f });
	}
}

void FTBDebugWidgetLibrary::DrawClassDetailsPanel(UClass* Class, UObject* Object, FTBDebugSearchBar& SearchFilter, bool bReadOnly)
{
	if (!IsValid(Class))
	{
		return;
	}
	
	ImGui::PushID(Class->GetUniqueID());
	
	ImGui::SetNextItemSpan();
	SearchFilter.Draw();
	ImGui::Separator();

	if (ImGui::BeginTabBar("##ClassDetailsTabBar"))
	{
		if (ImGui::BeginTabItem("Properties"))
		{
			DrawClassProperties(Class, Object, SearchFilter, bReadOnly);
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Functions"))
		{
			DrawClassFunctions(Class, Object, SearchFilter, bReadOnly);
			ImGui::EndTabItem();
		}

		const bool bHasTransform = IsValid(Object) && (Object->IsA(AActor::StaticClass()) || Object->IsA(USceneComponent::StaticClass()));
		if (bHasTransform && ImGui::BeginTabItem("Transform"))
		{
			DrawObjectTransform(Object);
			ImGui::EndTabItem();
		}
		
		ImGui::EndTabBar();
	}

	ImGui::PopID();
}

void FTBDebugWidgetLibrary::DrawClassProperties(UClass* Class, UObject* Object, FTBDebugSearchBar& SearchFilter, bool bReadOnly)
{
	TMap<FString, TArray<FProperty*>> FilteredProperties;
	for (TFieldIterator<FProperty> It(Class); It; ++It)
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
		const bool bFailedCategoryFilter = SearchFilter.IsSearchActive() && !Category.Contains(SearchFilter.ToString());
		const bool bFailedPropertyFilter = SearchFilter.IsSearchActive() && !Property->GetName().Contains(SearchFilter.ToString());
		if (bFailedCategoryFilter && bFailedPropertyFilter)
		{
			continue;
		}

		TArray<FProperty*>& PropertiesArray = FilteredProperties.FindOrAdd(Category);
		PropertiesArray.Add(Property);
	}

	if (!FilteredProperties.IsEmpty())
	{
		if (ImGui::BeginTable("##OutlinerTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_Borders))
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
							ImGui::Spacing();

							ImGui::TableNextColumn();
							DrawProperty(Property, Object, bReadOnly);
						}
					}
				
					ImGui::TreePop();
				}
			}

			ImGui::EndTable();
		}
	}
}

void FTBDebugWidgetLibrary::DrawClassFunctions(UClass* Class, UObject* Object, FTBDebugSearchBar& SearchFilter, bool bReadOnly)
{
	TArray<UFunction*> FilteredFunctions;
	for (TFieldIterator<UFunction> It(Class); It; ++It)
	{
		UFunction* const Function = *It;
		if (!Function)
		{
			continue;
		}

		const FString FunctionString = FTBDebugLibrary::GetFunctionString(Function);
		if (SearchFilter.IsSearchActive() && !FunctionString.Contains(SearchFilter.ToString()))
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
			DrawFunction(Object, Function, true);
		}
	}
	else
	{
		if (ImGui::BeginTable("##ClassFunctionsTable", 2, ImGuiTableFlags_SizingStretchSame))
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

				ImGui::PushID(Function->GetUniqueID());
				{
					if (ImGui::Button("Open"))
					{
						FTBDebugLibrary::OpenFunctionWindow(Object, Function);
					}	
				}
				ImGui::PopID();
			}
		
			ImGui::EndTable();
		}
	}
}

void FTBDebugWidgetLibrary::DrawProperty(const FProperty* Property, void* Container, bool bReadOnly)
{
	if (!Property || !Container)
	{
		return;
	}

	ImGui::PushID(TCHAR_TO_ANSI(*Property->GetPathName()));

	ON_SCOPE_EXIT
	{
		ImGui::PopID();
	};

	ImGui::SetNextItemSpan();
	
	if (const FBoolProperty* const BoolProperty = CastField<FBoolProperty>(Property))
	{
		DrawBoolProperty(BoolProperty, Container, bReadOnly);
		return;
	}

	if (const FIntProperty* const IntProperty = CastField<FIntProperty>(Property))
	{
		DrawIntProperty(IntProperty, Container, bReadOnly);
		return;
	}

	if (const FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
	{
		DrawFloatProperty(FloatProperty, Container, bReadOnly);
		return;
	}

	if (const FDoubleProperty* const DoubleProperty = CastField<FDoubleProperty>(Property))
	{
		DrawDoubleProperty(DoubleProperty, Container, bReadOnly);
		return;
	}
	
	if (const FInt8Property* const Int8Property = CastField<FInt8Property>(Property))
	{
		DrawInt8Property(Int8Property, Container, bReadOnly);
		return;
	}

	if (const FInt16Property* const Int16Property = CastField<FInt16Property>(Property))
	{
		DrawInt16Property(Int16Property, Container, bReadOnly);
		return;
	}

	if (const FInt64Property* const Int64Property = CastField<FInt64Property>(Property))
	{
		DrawInt64Property(Int64Property, Container, bReadOnly);
		return;
	}

	if (const FUInt16Property* const UInt16Property = CastField<FUInt16Property>(Property))
	{
		DrawUInt16Property(UInt16Property, Container, bReadOnly);
		return;
	}
	
	if (const FUInt32Property* const UInt32Property = CastField<FUInt32Property>(Property))
	{
		DrawUInt32Property(UInt32Property, Container, bReadOnly);
		return;
	}

	if (const FUInt64Property* const UInt64Property = CastField<FUInt64Property>(Property))
	{
		DrawUInt64Property(UInt64Property, Container, bReadOnly);
		return;
	}
	
	if (const FByteProperty* const ByteProperty = CastField<FByteProperty>(Property))
	{
		DrawByteProperty(ByteProperty, Container, bReadOnly);
		return;
	}
	
	if (const FStrProperty* const StringProperty = CastField<FStrProperty>(Property))
	{
		DrawStrProperty(StringProperty, Container, bReadOnly);
		return;
	}

	if (const FNameProperty* const NameProperty = CastField<FNameProperty>(Property))
	{
		DrawNameProperty(NameProperty, Container, bReadOnly);
		return;
	}

	if (const FTextProperty* const TextProperty = CastField<FTextProperty>(Property))
	{
		DrawTextProperty(TextProperty, Container, bReadOnly);
		return;
	}

	if (const FEnumProperty* const EnumProperty = CastField<FEnumProperty>(Property))
	{
		DrawEnumProperty(EnumProperty, Container, bReadOnly);
		return;
	}

	if (const FObjectProperty* const ObjectProperty = CastField<FObjectProperty>(Property))
	{
		DrawObjectProperty(ObjectProperty, Container);
		return;
	}
		
	if (const FWeakObjectProperty* const WeakObjectProperty = CastField<FWeakObjectProperty>(Property))
	{
		DrawWeakObjectProperty(WeakObjectProperty, Container);
		return;
	}
		
	if (const FSoftObjectProperty* const SoftObjectProperty = CastField<FSoftObjectProperty>(Property))
	{
		DrawSoftObjectProperty(SoftObjectProperty, Container);
		return;
	}
	
	if (const FArrayProperty* const ArrayProperty = CastField<FArrayProperty>(Property))
	{
		DrawArrayProperty(ArrayProperty, Container, bReadOnly);
		return;
	}
	
	if (const FMapProperty* const MapProperty = CastField<FMapProperty>(Property))
	{
		DrawMapProperty(MapProperty, Container, bReadOnly);
		return;
	}

	if (const FSetProperty* const SetProperty = CastField<FSetProperty>(Property))
	{
		DrawSetProperty(SetProperty, Container, bReadOnly);
		return;
	}
	
	if (const FDelegateProperty* const DelegateProperty = CastField<FDelegateProperty>(Property))
	{
		DrawDelegateProperty(DelegateProperty, Container, bReadOnly);
		return;
	}

	if (const FMulticastDelegateProperty* const MulticastDelegateProperty = CastField<FMulticastDelegateProperty>(Property))
	{
		DrawMulticastDelegateProperty(MulticastDelegateProperty, Container, bReadOnly);
		return;
	}
	
	if (const FStructProperty* const StructProperty = CastField<FStructProperty>(Property))
	{
		DrawStructProperty(StructProperty, Container, bReadOnly);
		return;
	}
	
	ImGui::Text(TCHAR_TO_ANSI(*FString::Printf(TEXT("Type %s not implemented!"), *Property->GetClass()->GetName())));
}

void FTBDebugWidgetLibrary::DrawBoolProperty(const FBoolProperty* BoolProperty, void* Container, bool bReadOnly)
{
	if (!BoolProperty)
	{
		return;
	}
	
	bool Value = BoolProperty->GetPropertyValue_InContainer(Container);

	if (bReadOnly)
	{
		ImGui::Text(BOOL_TEXT(Value));
		return;
	}

	if (ImGui::Checkbox("", &Value))
	{
		BoolProperty->SetPropertyValue_InContainer(Container, Value);
	}
}

void FTBDebugWidgetLibrary::DrawIntProperty(const FIntProperty* IntProperty, void* Container, bool bReadOnly)
{
	if (!IntProperty)
	{
		return;
	}
	
	int Value = IntProperty->GetPropertyValue_InContainer(Container);

	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalar("", ImGuiDataType_S32, &Value, 1.0f, nullptr, nullptr, "%d", ScalarFlags))
	{
		IntProperty->SetPropertyValue_InContainer(Container, Value);
	}
}

void FTBDebugWidgetLibrary::DrawFloatProperty(const FFloatProperty* FloatProperty, void* Container, bool bReadOnly)
{
	if (!FloatProperty)
	{
		return;
	}

	float Value = FloatProperty->GetPropertyValue_InContainer(Container);

	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalar("", ImGuiDataType_Float, &Value, 1.0f, nullptr, nullptr, "%.3f", ScalarFlags))
	{
		FloatProperty->SetPropertyValue_InContainer(Container, Value);
	}
}

void FTBDebugWidgetLibrary::DrawDoubleProperty(const FDoubleProperty* DoubleProperty, void* Container, bool bReadOnly)
{
	if (!DoubleProperty)
	{
		return;
	}

	double Value = DoubleProperty->GetPropertyValue_InContainer(Container);

	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalar("", ImGuiDataType_Double, &Value, 1.0f, nullptr, nullptr, "%.6f", ScalarFlags))
	{
		DoubleProperty->SetPropertyValue_InContainer(Container, Value);
	}
}

void FTBDebugWidgetLibrary::DrawInt8Property(const FInt8Property* Int8Property, void* Container, bool bReadOnly)
{
	if (!Int8Property)
	{
		return;
	}

	int8 Value = Int8Property->GetPropertyValue_InContainer(Container);

	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalar("", ImGuiDataType_S8, &Value, 1.0f, nullptr, nullptr, "%d", ScalarFlags))
	{
		Int8Property->SetPropertyValue_InContainer(Container, Value);
	}
}

void FTBDebugWidgetLibrary::DrawInt16Property(const FInt16Property* Int16Property, void* Container, bool bReadOnly)
{
	if (!Int16Property)
	{
		return;
	}
	
	int16 Value = Int16Property->GetPropertyValue_InContainer(Container);

	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalar("", ImGuiDataType_S16, &Value, 1.0f, nullptr, nullptr, "%d", ScalarFlags))
	{
		Int16Property->SetPropertyValue_InContainer(Container, Value);
	}
}

void FTBDebugWidgetLibrary::DrawInt64Property(const FInt64Property* Int64Property, void* Container, bool bReadOnly)
{
	if (!Int64Property)
	{
		return;
	}
	
	int64 Value = Int64Property->GetPropertyValue_InContainer(Container);

	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalar("", ImGuiDataType_S64, &Value, 1.0f, nullptr, nullptr, "%d", ScalarFlags))
	{
		Int64Property->SetPropertyValue_InContainer(Container, Value);
	}
}

void FTBDebugWidgetLibrary::DrawUInt16Property(const FUInt16Property* UInt16Property, void* Container, bool bReadOnly)
{
	if (!UInt16Property)
	{
		return;
	}
	
	uint16 Value = UInt16Property->GetPropertyValue_InContainer(Container);
		
	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalar("", ImGuiDataType_U16, &Value, 1.0f, nullptr, nullptr, "%d", ScalarFlags))
	{
		UInt16Property->SetPropertyValue_InContainer(Container, Value);
	}
}

void FTBDebugWidgetLibrary::DrawUInt32Property(const FUInt32Property* UInt32Property, void* Container, bool bReadOnly)
{
	if (!UInt32Property)
	{
		return;
	}
	
	uint32 Value = UInt32Property->GetPropertyValue_InContainer(Container);

	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalar("", ImGuiDataType_U32, &Value, 1.0f, nullptr, nullptr, "%d", ScalarFlags))
	{
		UInt32Property->SetPropertyValue_InContainer(Container, Value);
	}
}

void FTBDebugWidgetLibrary::DrawUInt64Property(const FUInt64Property* UInt64Property, void* Container, bool bReadOnly)
{
	if (!UInt64Property)
	{
		return;
	}
	
	uint64 Value = UInt64Property->GetPropertyValue_InContainer(Container);

	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalar("", ImGuiDataType_U64, &Value, 1.0f, nullptr, nullptr, "%d", ScalarFlags))
	{
		UInt64Property->SetPropertyValue_InContainer(Container, Value);
	}
}

void FTBDebugWidgetLibrary::DrawByteProperty(const FByteProperty* ByteProperty, void* Container, bool bReadOnly)
{
	if (!ByteProperty)
	{
		return;
	}
	
	int64 Value = ByteProperty->GetPropertyValue_InContainer(Container);
	if (ByteProperty->IsEnum())
	{
		if (bReadOnly)
		{
			ImGui::BeginDisabled();
		}
			
		ImGui::SetNextItemWidth(180.0f);
		if (DrawEnumComboBox(Value, ByteProperty->Enum))
		{
			ByteProperty->SetPropertyValue_InContainer(Container, Value);
		}

		if (bReadOnly)
		{
			ImGui::EndDisabled();
		}

		return;
	}

	const ImGuiSliderFlags ScalarFlags = bReadOnly ? ImGuiSliderFlags_ReadOnly : ImGuiSliderFlags_None;
	if (ImGui::DragScalar("", ImGuiDataType_U8, &Value, 1.0f, nullptr, nullptr, "%d", ScalarFlags))
	{
		ByteProperty->SetPropertyValue_InContainer(Container, Value);
	}
}

void FTBDebugWidgetLibrary::DrawStrProperty(const FStrProperty* StringProperty, void* Container, bool bReadOnly)
{
	if (!StringProperty)
	{
		return;
	}
	
	const FString Value = StringProperty->GetPropertyValue_InContainer(Container);

	static char Buffer[256] = "";
	const char* ValueAsChar = TCHAR_TO_ANSI(*Value);
	ImStrncpy(Buffer, ValueAsChar, IM_ARRAYSIZE(Buffer));

	const ImGuiInputTextFlags InputTextFlags = bReadOnly ? ImGuiInputTextFlags_ReadOnly : ImGuiInputTextFlags_None;
	if (ImGui::InputText("", Buffer, IM_ARRAYSIZE(Buffer), InputTextFlags))
	{
		StringProperty->SetPropertyValue_InContainer(Container, ANSI_TO_TCHAR(Buffer));
	}
}

void FTBDebugWidgetLibrary::DrawNameProperty(const FNameProperty* NameProperty, void* Container, bool bReadOnly)
{
	if (!NameProperty)
	{
		return;
	}
	
	const FName Value = NameProperty->GetPropertyValue_InContainer(Container);

	static char Buffer[256] = "";
	const char* ValueAsChar = TCHAR_TO_ANSI(*Value.ToString());
	ImStrncpy(Buffer, ValueAsChar, IM_ARRAYSIZE(Buffer));

	const ImGuiInputTextFlags InputTextFlags = bReadOnly ? ImGuiInputTextFlags_ReadOnly : ImGuiInputTextFlags_None;
	if (ImGui::InputText("", Buffer, IM_ARRAYSIZE(Buffer), InputTextFlags))
	{
		NameProperty->SetPropertyValue_InContainer(Container, FName(ANSI_TO_TCHAR(Buffer)));
	}
}

void FTBDebugWidgetLibrary::DrawTextProperty(const FTextProperty* TextProperty, void* Container, bool bReadOnly)
{
	if (!TextProperty)
	{
		return;
	}
	
	const FText Value = TextProperty->GetPropertyValue_InContainer(Container);
		
	static char Buffer[256] = "";
	const char* ValueAsChar = TCHAR_TO_ANSI(*Value.ToString());
	ImStrncpy(Buffer, ValueAsChar, IM_ARRAYSIZE(Buffer));

	const ImGuiInputTextFlags InputTextFlags = bReadOnly ? ImGuiInputTextFlags_ReadOnly : ImGuiInputTextFlags_None;
	if (ImGui::InputText("", Buffer, IM_ARRAYSIZE(Buffer), InputTextFlags))
	{
		TextProperty->SetPropertyValue_InContainer(Container, FText::FromString(ANSI_TO_TCHAR(Buffer)));
	}
}

void FTBDebugWidgetLibrary::DrawEnumProperty(const FEnumProperty* EnumProperty, void* Container, bool bReadOnly)
{
	if (!EnumProperty)
	{
		return;
	}
	
	FNumericProperty* const EnumNumericProperty = EnumProperty->GetUnderlyingProperty();
	ensure(EnumNumericProperty);
		
	int64 EnumValue = EnumNumericProperty->GetSignedIntPropertyValue_InContainer(
		EnumProperty->ContainerPtrToValuePtr<void>(Container));

	if (bReadOnly)
	{
		ImGui::BeginDisabled();
	}
		
	ImGui::SetNextItemWidth(180.0f);
	if (DrawEnumComboBox(EnumValue, EnumProperty->GetEnum()))
	{
		EnumNumericProperty->SetIntPropertyValue(EnumProperty->ContainerPtrToValuePtr<void>(Container), EnumValue);
	}

	if (bReadOnly)
	{
		ImGui::EndDisabled();
	}
}

void FTBDebugWidgetLibrary::DrawObjectProperty(const FObjectProperty* ObjectProperty, void* Container, bool bReadOnly)
{
	if (!ObjectProperty)
	{
		return;
	}
	
	UObject* Object = ObjectProperty->GetPropertyValue_InContainer(Container);
	DrawObject(Object, bReadOnly);

	// NOTE: We could add in a way to modify an object from a drop-down list here.
	// But I don't really see a use case for it for runtime? 
}

void FTBDebugWidgetLibrary::DrawWeakObjectProperty(const FWeakObjectProperty* WeakObjectProperty, void* Container, bool bReadOnly)
{
	if (!WeakObjectProperty)
	{
		return;
	}
	
	const FWeakObjectPtr& WeakObject = WeakObjectProperty->GetPropertyValue_InContainer(Container);
	UObject* Object = WeakObject.Get();
	DrawObject(Object, bReadOnly);

	// NOTE: We could add in a way to modify an object from a drop-down list here.
	// But I don't really see a use case for it for runtime? 
}

void FTBDebugWidgetLibrary::DrawSoftObjectProperty(const FSoftObjectProperty* SoftObjectProperty, void* Container)
{
	if (!SoftObjectProperty)
	{
		return;
	}
	
	const FSoftObjectPtr& SoftObject = SoftObjectProperty->GetPropertyValue_InContainer(Container);
	ImGui::Text(TCHAR_TO_ANSI(*GetNameSafe(SoftObject.Get())));
	ImGui::HoveredTooltip(TCHAR_TO_ANSI(*SoftObject.ToSoftObjectPath().ToString()));

	// NOTE: We could add in a way to modify an object from a drop-down list here.
	// But I don't really see a use case for it for runtime? 
}

void FTBDebugWidgetLibrary::DrawArrayProperty(const FArrayProperty* ArrayProperty, void* Container, bool bReadOnly)
{
	if (!ArrayProperty)
	{
		return;
	}
	
	ensure(ArrayProperty->Inner);
	if (ImGui::TreeNode("TArray"))
	{
		FScriptArrayHelper_InContainer ArrayHelper(ArrayProperty, Container);
		if (ArrayHelper.Num() <= 0)
		{
			ImGui::Text("Empty");
		}
		else
		{
			for (int32 i = 0; i < ArrayHelper.Num(); ++i)
			{
				void* ValuePtr = ArrayHelper.GetRawPtr(i);

				const FString ArrayIndexString = FString::FromInt(i) + ":";
				const char* ArrayIndexText = TCHAR_TO_ANSI(*ArrayIndexString);
				ImGui::PushID(ArrayIndexText);
				ImGui::Text(ArrayIndexText);

				const float TextSize = ImGui::CalcTextSize(ArrayIndexText).x;
				ImGui::SameLine(0, 50.0f - TextSize);
					
				DrawProperty(ArrayProperty->Inner, ValuePtr, bReadOnly);
				ImGui::PopID();

				// TODO: Add array add and removal?
			}
		}
				
		ImGui::TreePop();
	}
}

void FTBDebugWidgetLibrary::DrawMapProperty(const FMapProperty* MapProperty, void* Container, bool bReadOnly)
{
	if (!MapProperty)
	{
		return;
	}

	// TODO: Implement TMap property reading/writing from ImGui.
	
	ImGui::Text("TMap properties not implemented!");
}

void FTBDebugWidgetLibrary::DrawSetProperty(const FSetProperty* SetProperty, void* Container, bool bReadOnly)
{
	if (!SetProperty)
	{
		return;
	}

	// TODO: Implement TSet property reading/writing from ImGui.

	ImGui::Text("TSet properties not implemented!");
}

void FTBDebugWidgetLibrary::DrawDelegateProperty(const FDelegateProperty* DelegateProperty, void* Container, bool bReadOnly)
{
	if (!DelegateProperty)
	{
		return;
	}
	
	FScriptDelegate* const ScriptDelegate = DelegateProperty->GetPropertyValuePtr_InContainer(Container);

	if (bReadOnly)
	{
		ImGui::BeginDisabled();
	}
		
	if (ImGui::Button("Clear") && ScriptDelegate)
	{
		ScriptDelegate->Clear();
	}

	if (bReadOnly)
	{
		ImGui::EndDisabled();
	}
		
	// TODO: Show bound function / event type.
}

void FTBDebugWidgetLibrary::DrawMulticastDelegateProperty(const FMulticastDelegateProperty* MulticastDelegateProperty, void* Container, bool bReadOnly)
{
	if (!MulticastDelegateProperty)
	{
		return;
	}
	
	if (bReadOnly)
	{
		ImGui::BeginDisabled();
	}
		
	if (ImGui::Button("Clear"))
	{
		MulticastDelegateProperty->ClearDelegate(nullptr, MulticastDelegateProperty->ContainerPtrToValuePtr<void>(Container));
	}
		
	if (bReadOnly)
	{
		ImGui::EndDisabled();
	}

	// TODO: Show bound functions / event types list.
}

void FTBDebugWidgetLibrary::DrawStructProperty(const FStructProperty* StructProperty, void* Container, bool bReadOnly)
{
	if (!StructProperty)
	{
		return;
	}
	
	ensure(StructProperty->Struct);
	const FString StructName = StructProperty->Struct->GetStructCPPName();

	if (StructName.Contains(GET_STRUCT_NAME(FVector)))
	{
		if (FVector* const VectorValue = StructProperty->ContainerPtrToValuePtr<FVector>(Container))
		{
			DrawVector(*VectorValue, bReadOnly);
		}
		
		return;
	}

	if (StructName.Contains(GET_STRUCT_NAME(FVector2D)))
	{
		if (FVector2D* const Vector2dValue = StructProperty->ContainerPtrToValuePtr<FVector2D>(Container))
		{
			DrawVector2D(*Vector2dValue, bReadOnly);
		}
		
		return;
	}

	if (StructName.Contains(GET_STRUCT_NAME(FRotator)))
	{
		if (FRotator* const RotatorValue = StructProperty->ContainerPtrToValuePtr<FRotator>(Container))
		{
			DrawRotator(*RotatorValue, bReadOnly);
		}
		
		return;
	}

	if (StructName.Contains(GET_STRUCT_NAME(FQuat)))
	{
		if (FQuat* const QuatValue = StructProperty->ContainerPtrToValuePtr<FQuat>(Container))
		{
			DrawQuat(*QuatValue, bReadOnly);
		}
		
		return;
	}

	if (StructName.Contains(GET_STRUCT_NAME(FTransform)))
	{
		if (FTransform* const TransformValue = StructProperty->ContainerPtrToValuePtr<FTransform>(Container))
		{
			DrawTransform(*TransformValue, bReadOnly);
		}
		
		return;
	}

	if (StructProperty->Struct == FGameplayTag::StaticStruct())
	{
		if (FGameplayTag* const GameplayTagValue = StructProperty->ContainerPtrToValuePtr<FGameplayTag>(Container))
		{
			DrawGameplayTag(*GameplayTagValue, bReadOnly);
		}
		
		return;
	}

	if (StructProperty->Struct == FGameplayTagContainer::StaticStruct())
	{
		if (FGameplayTagContainer* const GameplayTagContainerValue = StructProperty->ContainerPtrToValuePtr<FGameplayTagContainer>(Container))
		{
			DrawGameplayTagContainer(*GameplayTagContainerValue, bReadOnly);
		}
		
		return;
	}

	if (StructProperty->Struct == FInstancedStruct::StaticStruct())
	{
		if (FInstancedStruct* const InstancedStructContainerValue = StructProperty->ContainerPtrToValuePtr<FInstancedStruct>(Container))
		{
			if (!InstancedStructContainerValue->IsValid())
			{
				ImGui::Text("Invalid Data Entry...");
				return;
			}

			const FString InstancedStructName = StructProperty->Struct->GetStructCPPName();

			if (ImGui::TreeNode(TCHAR_TO_ANSI(*InstancedStructName)))
			{
				const UScriptStruct* const InstancedStructType = InstancedStructContainerValue->GetScriptStruct();
				void* const InstancedStructMemory = InstancedStructContainerValue->GetMutableMemory();

				for (TFieldIterator<FProperty> StructPropIt(InstancedStructType); StructPropIt; ++StructPropIt)
				{
					FProperty* InstancedStructProperty = *StructPropIt;
					if (!InstancedStructProperty)
					{
						continue;
					}
		
					DrawProperty(InstancedStructProperty, InstancedStructMemory, bReadOnly);
				}

				ImGui::TreePop();
			}
		}
		
		return;
	}
	
	// @note Draw generic struct now as a fallback. Cannot realistically implement every single struct type.
	if (ImGui::BeginChild("##StructChild", ImVec2(), ImGuiChildFlags_AutoResizeY))
	{
		if (ImGui::TreeNode(TCHAR_TO_ANSI(*StructName)))
		{
			if (void* const StructPtr = StructProperty->ContainerPtrToValuePtr<void>(Container))
			{
				if (ImGui::BeginTable("##StructTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable))
				{
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);
					
					for (TFieldIterator<FProperty> It(StructProperty->Struct); It; ++It)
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
						DrawProperty(InnerStructProperty, StructPtr, bReadOnly);
					}
				
					ImGui::EndTable();
				}
			}

			ImGui::TreePop();
		}
	}
	
	ImGui::EndChild();
}

void FTBDebugWidgetLibrary::DrawFunction(UObject* Object, UFunction* Function, bool bReadOnly)
{
	if (!IsValid(Object) || !IsValid(Function))
	{
		ImGui::Text("Invalid!");
		return;
	}

	const FString FunctionString = FTBDebugLibrary::GetFunctionString(Function);
	const char* FunctionText = TCHAR_TO_ANSI(*FunctionString);

	if (bReadOnly)
	{
		ImGui::Text(FunctionText);
	}
	else
	{
		if (ImGui::Button(FunctionText))
		{
			FTBDebugLibrary::OpenFunctionWindow(Object, Function);
		}
	}
}

void FTBDebugWidgetLibrary::DrawActorHierarchyPanel_SceneComponentTree(USceneComponent* RootComponent, UActorComponent*& SelectedComponent)
{
	if (!IsValid(RootComponent))
	{
		return;
	}

	ImGuiTreeNodeFlags NodeFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick |
		ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;
	if (RootComponent == SelectedComponent)
	{
		NodeFlags |= ImGuiTreeNodeFlags_Selected;
	}

	const TArray<USceneComponent*>& AttachChildren = RootComponent->GetAttachChildren();
	const bool bHasChildren = !AttachChildren.IsEmpty();
	if (!bHasChildren)
	{
		NodeFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
	}

	const bool bNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_ANSI(*RootComponent->GetName()), NodeFlags);
	if (ImGui::IsItemClicked())
	{
		SelectedComponent = RootComponent;
	}
	
	if (bNodeOpen && bHasChildren)
	{
		for (USceneComponent* const AttachChild : AttachChildren)
		{
			if (!IsValid(AttachChild))
			{
				continue;
			}
						
			DrawActorHierarchyPanel_SceneComponentTree(AttachChild, SelectedComponent);
		}
		
		ImGui::TreePop();
	}
}

FVector2D FTBDebugWidgetLibrary::GetScreenPositionFromWorldLocation(const FVector& WorldLocation)
{
	const APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return FVector2D(-1.0f);
	}
	
	FVector2D ScreenLocation = FVector2D::ZeroVector;
	if (PlayerController->ProjectWorldLocationToScreen(WorldLocation, ScreenLocation, false))
	{
		return ScreenLocation;
	}
	
	return FVector2D(-1.0f);
}

bool FTBDebugWidgetLibrary::IsValidScreenPosition(const FVector2D& ScreenSpaceLocation)
{
	ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	if (!Viewport)
	{
		return false;
	}
	
	if (ScreenSpaceLocation.X < Viewport->Pos.x
	||	ScreenSpaceLocation.Y < Viewport->Pos.y
	||	ScreenSpaceLocation.X > Viewport->Pos.x + Viewport->Size.x
	||	ScreenSpaceLocation.Y > Viewport->Pos.y + Viewport->Size.y)
	{
		return false;
	}
	
	return true;
}

void FTBDebugWidgetLibrary::DrawScreenSpaceBox(const FVector& WorldLocation, const FVector& Extent, const FColor& Color, const FString& Context)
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
	BoxVertices.Add(FVector(Extent.X, Extent.Y, Extent.Z));
	BoxVertices.Add(FVector(-Extent.X, Extent.Y, Extent.Z));
	BoxVertices.Add(FVector(-Extent.X, -Extent.Y, Extent.Z));
	BoxVertices.Add(FVector(-Extent.X, -Extent.Y, -Extent.Z));
	BoxVertices.Add(FVector(Extent.X, -Extent.Y, -Extent.Z));
	BoxVertices.Add(FVector(Extent.X, Extent.Y, -Extent.Z));
	BoxVertices.Add(FVector(-Extent.X, Extent.Y, -Extent.Z));
	BoxVertices.Add(FVector(Extent.X, -Extent.Y, Extent.Z));
	
	FVector2D Min = FVector2D(TNumericLimits<float>::Max());
	FVector2D Max = FVector2D(TNumericLimits<float>::Min());
	for (const FVector& Vertex : BoxVertices)
	{
		const FVector2D ScreenSpaceLocation = GetScreenPositionFromWorldLocation(WorldLocation + Vertex);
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
	BackgroundDrawList->AddRect(RectMin, RectMax, ImGui::ToImU32(Color), 0.0f, 0, 1.0f);

	if (!Context.IsEmpty())
	{
		const char* ContextChar = TCHAR_TO_ANSI(*Context);
		const ImVec2 TextSize = ImGui::CalcTextSize(ContextChar);
		DrawScreenSpaceText(ContextChar, FVector2D(RectMin.X, RectMin.Y - TextSize.y - 2.0f));
	}
}

void FTBDebugWidgetLibrary::DrawActorScreenSpaceBox(const AActor* Actor, const FColor& Color, const FString& Context)
{
	if (!IsValid(Actor))
	{
		return;
	}
	
	FVector ActorOrigin;
	FVector ActorExtent;
	Actor->GetActorBounds(false, ActorOrigin, ActorExtent);
	if (!ActorExtent.IsNearlyZero())
	{
		DrawScreenSpaceBox(ActorOrigin, ActorExtent, Color, Context);
	}
}

void FTBDebugWidgetLibrary::DrawActorWorldSpaceBox(const AActor* Actor, const FColor& Color)
{
	if (!IsValid(Actor) || !IsValid(Actor->GetWorld()))
	{
		return;
	}
	
	FVector Origin, BoxExtent;
	Actor->GetActorBounds(true, Origin, BoxExtent);
	
	DrawDebugBox(Actor->GetWorld(), Origin, BoxExtent, Actor->GetActorQuat(), Color, false, -1.0f, 0.0f, 3.0f);
}

void FTBDebugWidgetLibrary::DrawViewActorButton(AActor* Actor)
{
	if (ImGui::Button("View"))
	{
		FTBDebugLibrary::OpenActorWindow(Actor);
	}
}

bool FTBDebugWidgetLibrary::DrawStringComboBox(FString& StringValue, const TArray<FString>& Strings, TOptional<FTBDebugSearchBar> SearchFilter)
{
	bool bSelectionChanged = false;
	if (ImGui::BeginCombo("##StringCombo", TCHAR_TO_ANSI(*StringValue)))
	{
		FString SearchString = "";
		bool bSearchFilterActive = false;
		if (SearchFilter.IsSet())
		{
			ImGui::SetNextItemSpan();
			SearchFilter.GetValue().Draw();
			SearchString = SearchFilter->ToString();
			bSearchFilterActive = SearchFilter->IsSearchActive();
		}

		for (const FString String : Strings)
		{
			if (bSearchFilterActive && !String.Contains(SearchString))
			{
				continue;
			}
			
			if (ImGui::Selectable(TCHAR_TO_ANSI(*String), StringValue == String))
			{
				StringValue = String;
				bSelectionChanged = true;
			}

			if (ImGui::BeginPopupContextItem())
			{
				if (ImGui::Selectable("Copy"))
				{
					FPlatformApplicationMisc::ClipboardCopy(*String);
				}
				
				ImGui::EndPopup();
			}
		}

		ImGui::EndCombo();
	}

	return bSelectionChanged;
}

bool FTBDebugWidgetLibrary::DrawNameComboBox(FName& NameValue, const TArray<FName>& Names, TOptional<FTBDebugSearchBar> SearchFilter)
{
	TArray<FString> Strings;
	for (const FName Name : Names)
	{
		Strings.Add(Name.ToString());
	}

	FString ValueAsString = NameValue.ToString();
	const bool bSelectionChanged = DrawStringComboBox(ValueAsString, Strings, SearchFilter);
	if (bSelectionChanged)
	{
		NameValue = FName(ValueAsString);
	}

	return bSelectionChanged;
}

bool FTBDebugWidgetLibrary::DrawObjectComboBox(UObject*& ObjectValue, const TArray<UObject*>& Objects, TOptional<FTBDebugSearchBar> SearchFilter)
{
	bool bSelectionChanged = false;
	
	if (ImGui::BeginCombo("##ObjectCombo", TCHAR_TO_ANSI(*GetNameSafe(ObjectValue))))
	{
		FString SearchString = "";
		bool bSearchFilterActive = false;
		if (SearchFilter.IsSet())
		{
			ImGui::SetNextItemSpan();
			SearchFilter.GetValue().Draw();
			SearchString = SearchFilter->ToString();
			bSearchFilterActive = SearchFilter->IsSearchActive();
		}

		const FString SelectedObjectPath = IsValid(ObjectValue) ? ObjectValue->GetFullName() : "";
		
		for (UObject* Object : Objects)
		{
			if (!IsValid(Object))
			{
				continue;
			}
			
			const FString ObjectName = FTBDebugLibrary::GetObjectNameWithContext(Object, ETBNameContextLevel::Partial);
			if (bSearchFilterActive && !ObjectName.Contains(SearchString))
			{
				continue;
			}
			
			if (ImGui::Selectable(TCHAR_TO_ANSI(*ObjectName), Object->GetFullName() == SelectedObjectPath))
			{
				ObjectValue = Object;
				bSelectionChanged = true;
			}

			if (ImGui::BeginPopupContextItem())
			{
				if (ImGui::Selectable("Copy Path"))
				{
					FPlatformApplicationMisc::ClipboardCopy(*Object->GetFullName());
				}
				
				ImGui::EndPopup();
			}
		}

		ImGui::EndCombo();
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Clear Value"))
		{
			ObjectValue = nullptr;
			bSelectionChanged = true;
		}
				
		ImGui::EndPopup();
	}

	return bSelectionChanged;
}

bool FTBDebugWidgetLibrary::DrawAssetComboBox(FAssetData& AssetValue, const FARFilter& AssetFilter, TOptional<FTBDebugSearchBar> SearchFilter)
{
	bool bSelectionChanged = false;
	
	if (ImGui::BeginCombo("##AssetCombo", TCHAR_TO_ANSI(*AssetValue.AssetName.ToString())))
	{
		FString SearchString = "";
		bool bSearchFilterActive = false;
		if (SearchFilter.IsSet())
		{
			ImGui::SetNextItemSpan();
			SearchFilter.GetValue().Draw();
			SearchString = SearchFilter->ToString();
			bSearchFilterActive = SearchFilter->IsSearchActive();
		}

		const FString SelectedAssetPath = AssetValue.GetFullName();

		TArray<FAssetData> Assets;
		const IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();
		if (AssetFilter.IsEmpty())
		{
			AssetRegistry.GetAllAssets(Assets, false);
		}
		else
		{
			AssetRegistry.GetAssets(AssetFilter, Assets);
		}
		
		for (const FAssetData& AssetData : Assets)
		{
			if (!AssetData.IsValid())
			{
				continue;
			}
			
			const FString AssetPath = AssetData.GetFullName();
			if (bSearchFilterActive && !AssetPath.Contains(SearchString))
			{
				continue;
			}
			
			if (ImGui::Selectable(TCHAR_TO_ANSI(*AssetData.AssetName.ToString()), AssetPath == SelectedAssetPath))
			{
				AssetValue = AssetData;
				bSelectionChanged = true;
			}

			if (ImGui::BeginPopupContextItem())
			{
				if (ImGui::Selectable("Copy Path"))
				{
					FPlatformApplicationMisc::ClipboardCopy(*AssetPath);
				}
				
				ImGui::EndPopup();
			}
		}

		ImGui::EndCombo();
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Clear Value"))
		{
			AssetValue = FAssetData();
			bSelectionChanged = true;
		}
				
		ImGui::EndPopup();
	}

	return bSelectionChanged;
}

bool FTBDebugWidgetLibrary::DrawClassComboBox(UClass*& ClassValue, const TArray<UClass*>& Classes, TOptional<FTBDebugSearchBar> SearchFilter)
{
	bool bSelectionChanged = false;

	FString SelectedClassName = GetNameSafe(ClassValue);
	
	if (ImGui::BeginCombo("##ClassCombo", TCHAR_TO_ANSI(*SelectedClassName)))
	{
		FString SearchString = "";
		bool bSearchFilterActive = false;
		if (SearchFilter.IsSet())
		{
			ImGui::SetNextItemSpan();
			SearchFilter.GetValue().Draw();
			SearchString = SearchFilter->ToString();
			bSearchFilterActive = SearchFilter->IsSearchActive();
		}

		for (UClass* Class : Classes)
		{
			if (!IsValid(Class))
			{
				continue;
			}
			
			const FString ClassName = GetNameSafe(Class);
			if (bSearchFilterActive && !ClassName.Contains(SearchString))
			{
				continue;
			}

			if (ImGui::Selectable(TCHAR_TO_ANSI(*FString::Printf(TEXT("U%s"), *ClassName)), ClassName == SelectedClassName))
			{
				ClassValue = Class;
				bSelectionChanged = true;
			}

			if (ImGui::BeginPopupContextItem())
			{
				if (ImGui::Selectable("Copy Path"))
				{
					FPlatformApplicationMisc::ClipboardCopy(*Class->GetClassPathName().ToString());
				}
				
				ImGui::EndPopup();
			}
		}

		ImGui::EndCombo();
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Clear Value"))
		{
			ClassValue = nullptr;
			bSelectionChanged = true;
		}
				
		ImGui::EndPopup();
	}
	
	return bSelectionChanged;
}

bool FTBDebugWidgetLibrary::DrawEnumComboBox(int64& EnumValue, const UEnum* Enum, bool bDrawMaxValue)
{
	if (!IsValid(Enum))
	{
		return false;
	}
	
	const FString SelectedValueString = Enum->GetNameStringByValue(EnumValue);
	bool bSelectionChanged = false;
	
	if (ImGui::BeginCombo("##EnumCombo", TCHAR_TO_ANSI(*SelectedValueString)))
	{
		const int32 Num = bDrawMaxValue ? Enum->NumEnums() : Enum->NumEnums() - 1;
		for (int32 i = 0; i < Num; ++i)
		{
			if (!Enum->IsValidEnumValue(i))
			{
				continue;
			}
			
			const FString EnumAsString = Enum->GetNameStringByValue(i);
			if (ImGui::Selectable(TCHAR_TO_ANSI(*EnumAsString), SelectedValueString == EnumAsString))
			{
				EnumValue = static_cast<int64>(i);
				bSelectionChanged = true;
			}

			if (ImGui::BeginPopupContextItem())
			{
				if (ImGui::Selectable("Copy"))
				{
					FPlatformApplicationMisc::ClipboardCopy(*EnumAsString);
				}
				
				ImGui::EndPopup();
			}
		}

		ImGui::EndCombo();
	}

	return bSelectionChanged;
}

void FTBDebugWidgetLibrary::DrawEnumText(int64 EnumValue, const UEnum* Enum)
{
	if (!IsValid(Enum))
	{
		return;
	}
	
	ImGui::Text(TCHAR_TO_ANSI(*Enum->GetNameStringByValue(EnumValue)));
}

void FTBDebugWidgetLibrary::DrawHitResult(const FHitResult& HitResult)
{
	if (ImGui::BeginTable("", 2, ImGuiTableFlags_Resizable))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

		auto DrawResultParam = [] (const char* Label, const FString& Value)
		{
			ImGui::TableNextRowFirstColumn();
				
			ImGui::Text(Label);
			ImGui::Spacing();
			ImGui::TableNextColumn();
			ImGui::Text(TCHAR_TO_ANSI(*Value));
		};

		DrawResultParam("bBlockingHit", BOOL_STRING(HitResult.bBlockingHit));
		DrawResultParam("bStartPenetrating", BOOL_STRING(HitResult.bStartPenetrating));
		DrawResultParam("Time", FString::SanitizeFloat(HitResult.Time));
		DrawResultParam("Location", HitResult.Location.ToString());
		DrawResultParam("ImpactPoint", HitResult.ImpactPoint.ToString());
		DrawResultParam("Normal", HitResult.Normal.ToString());
		DrawResultParam("ImpactNormal", HitResult.ImpactNormal.ToString());
		DrawResultParam("TraceStart", HitResult.TraceStart.ToString());
		DrawResultParam("TraceEnd", HitResult.TraceEnd.ToString());
		DrawResultParam("PenetrationDepth", FString::SanitizeFloat(HitResult.PenetrationDepth));
		DrawResultParam("Item", FString::FromInt(HitResult.Item));
		DrawResultParam("PhysMaterial", HitResult.PhysMaterial.IsValid() ? HitResult.PhysMaterial->GetName() : TEXT("None"));

		AActor* const HitActor = HitResult.HitObjectHandle.GetCachedActor();
		DrawResultParam("Actor", GetNameSafe(HitActor));
		if (IsValid(HitActor))
		{
			ImGui::SameLine();
			DrawViewActorButton(HitActor);
		}

		DrawResultParam("Component", HitResult.Component.IsValid() ? HitResult.Component->GetName() : TEXT("None"));
		DrawResultParam("BoneName", HitResult.BoneName.IsValid() ? HitResult.BoneName.ToString() : TEXT("None"));
		DrawResultParam("FaceIndex", FString::FromInt(HitResult.FaceIndex));

		ImGui::EndTable();
	}
}

void FTBDebugWidgetLibrary::DrawOverlapResult(const FOverlapResult& OverlapResult)
{
	if (ImGui::BeginTable("", 2, ImGuiTableFlags_Resizable))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

		auto DrawResultParam = [] (const char* Label, const FString& Value)
		{
			ImGui::TableNextRowFirstColumn();
				
			ImGui::Text(Label);
			ImGui::Spacing();
			ImGui::TableNextColumn();
			ImGui::Text(TCHAR_TO_ANSI(*Value));
		};

		AActor* const OverlappedActor = OverlapResult.GetActor();
		
		DrawResultParam("bBlockingHit", BOOL_STRING(OverlapResult.bBlockingHit));
		DrawResultParam("Actor", GetNameSafe(OverlappedActor));
		if (IsValid(OverlappedActor))
		{
			ImGui::SameLine();
			DrawViewActorButton(OverlappedActor);
		}
			
		DrawResultParam("Component", OverlapResult.Component.IsValid() ? OverlapResult.Component->GetName() : TEXT("None"));
		DrawResultParam("ItemIndex", FString::FromInt(OverlapResult.ItemIndex));

		ImGui::EndTable();
	}
}