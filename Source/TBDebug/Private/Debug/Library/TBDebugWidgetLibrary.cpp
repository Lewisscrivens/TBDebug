// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Library/TBDebugWidgetLibrary.h"

#include <HAL/PlatformApplicationMisc.h>
#include <StructUtils/InstancedStruct.h>

#include <GameplayTagsManager.h>

#include <imgui.h>
#include <imgui_internal.h>
#include <Fonts/FontAwesomeHelpers.h>

#include "Debug/TBDebugWindowManager.h"
#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Windows/Engine/TBDebugWindow_Actor.h"
#include "Debug/Windows/Engine/TBDebugWindow_AssetRegistry.h"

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

bool FTBDebugWidgetLibrary::DrawVector(FVector& Vector)
{
	double Vector3d[3] = { Vector.X, Vector.Y, Vector.Z };
	if (ImGui::DragScalarN("", ImGuiDataType_Double, &Vector3d, 3, 1.0f, nullptr, nullptr, "%.3f"))
	{
		Vector.X = Vector3d[0];
		Vector.Y = Vector3d[1];
		Vector.Z = Vector3d[2];
		return true;
	}

	return false;
}

bool FTBDebugWidgetLibrary::DrawVector2D(FVector2D& Vector2D)
{
	double Vector2d[2] = { Vector2D.X, Vector2D.Y };
	if (ImGui::DragScalarN("", ImGuiDataType_Double, &Vector2d, 2, 1.0f, nullptr, nullptr, "%.3f"))
	{
		Vector2D.X = Vector2d[0];
		Vector2D.Y = Vector2d[1];
		return true;
	}

	return false;
}

bool FTBDebugWidgetLibrary::DrawRotator(FRotator& Rotator)
{
	double Rotator3d[3] = { Rotator.Pitch, Rotator.Yaw, Rotator.Roll };
	if (ImGui::DragScalarN("", ImGuiDataType_Double, &Rotator3d, 3, 1.0f, nullptr, nullptr, "%.3f"))
	{
		Rotator.Pitch = Rotator3d[0];
		Rotator.Yaw = Rotator3d[1];
		Rotator.Roll = Rotator3d[2];
		return true;
	}

	return false;
}

bool FTBDebugWidgetLibrary::DrawQuat(FQuat& Quat)
{
	double Quat4d[4] = { Quat.X, Quat.Y, Quat.Z, Quat.W };
	if (ImGui::DragScalarN("", ImGuiDataType_Double, &Quat4d, 4, 1.0f, nullptr, nullptr, "%.3f"))
	{
		Quat.X = Quat4d[0];
		Quat.Y = Quat4d[1];
		Quat.Z = Quat4d[2];
		Quat.W = Quat4d[3];
		return true;
	}

	return false;
}

bool FTBDebugWidgetLibrary::DrawTransform(FTransform& Transform)
{
	bool bWasModified = false;
	if (ImGui::BeginChild("##TransformChild", ImVec2(), ImGuiChildFlags_AutoResizeY))
	{
		if (ImGui::TreeNode("FTransform"))
		{
			if (ImGui::BeginTable("##TransformTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
				ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);
				
				ImGui::TableNextRowFirstColumn();

				ImGui::PushID("TransformLocation");

				ImGui::Text("Location");
				ImGui::TableNextColumn();

				FVector Location = Transform.GetLocation();
				ImGui::SetNextItemSpan();
				if (DrawVector(Location))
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
				if (DrawRotator(Rotation))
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
				if (DrawVector(Scale))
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

bool FTBDebugWidgetLibrary::DrawGameplayTag(FGameplayTag& Tag)
{
	FString CurrentTag = Tag.ToString();
	const TArray<FString> TagStrings = FTBDebugLibrary::GetAllGameplayTagStrings();
	static FTBDebugSearchBar TagSearchFilter; 
	if (DrawStringComboBox(CurrentTag, TagStrings, TagSearchFilter))
	{
		Tag = UGameplayTagsManager::Get().RequestGameplayTag(*CurrentTag, false);
		return true;
	}

	return false;
}

bool FTBDebugWidgetLibrary::DrawGameplayTagContainer(FGameplayTagContainer& TagContainer)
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
		
		bEdited = DrawGameplayTagTree(SelectedTags, true, TagSearchFilter.ToString());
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

bool FTBDebugWidgetLibrary::DrawGameplayTagTree(TArray<FString>& SelectedTags, bool bCanEdit, const FString& SearchString)
{
	const FGameplayTagContainer RootTags = FTBDebugLibrary::GetAllGameplayRootTags();
	return DrawGameplayTagTreeForTags(RootTags, SelectedTags, bCanEdit, SearchString);
}

bool FTBDebugWidgetLibrary::DrawGameplayTagTreeForTags(const FGameplayTagContainer& ParentTags, TArray<FString>& SelectedTags, bool bCanEdit, const FString& SearchString)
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

			if (ImGui::BeginPopupContextItem("##GameplayTagContextMenu"))
			{
				if (ImGui::Selectable("Copy"))
				{
					FPlatformApplicationMisc::ClipboardCopy(*TagString);
				}
				
				ImGui::EndPopup();
			}
			
			if (bCanEdit)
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
				if (DrawGameplayTagTreeForTags(ChildTags, SelectedTags, bCanEdit, SearchString))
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
				DrawActorHierarchyPanel_SceneComponentNode(RootComponent, SelectedComponent);
			}

			ImGui::Separator();

			const TSet<UActorComponent*>& Components = Actor->GetComponents();
			if (!Components.IsEmpty())
			{
				for (UActorComponent* const Component : Components)
				{
					if (!IsValid(Component) || Component->IsA(USceneComponent::StaticClass()))
					{
						continue;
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
				}
			}

			ImGui::TreePop();
		}
	}

	ImGui::EndChild();
	ImGui::PopID();
}

void FTBDebugWidgetLibrary::DrawActorDetailsPanel(AActor* Actor, FTBDebugSearchBar& SearchFilter)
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

	DrawClassDetailsPanel(ActorClass, Actor, SearchFilter);
	DrawActorWorldSpaceBox(Actor, FColor::Blue);
}

void FTBDebugWidgetLibrary::DrawComponentDetailsPanel(UActorComponent* Component, FTBDebugSearchBar& SearchFilter)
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
	
	DrawClassDetailsPanel(ComponentClass, Component, SearchFilter);
}

void FTBDebugWidgetLibrary::DrawClassDetailsPanel(UClass* Class, UObject* Object, FTBDebugSearchBar& SearchFilter)
{
	if (!IsValid(Class))
	{
		return;
	}
	
	ImGui::PushID(Class->GetUniqueID());
	
	ImGui::SetNextItemSpan();
	SearchFilter.Draw();
	const FString SearchString = SearchFilter.ToString();
	const bool bIsSearchActive = SearchFilter.IsSearchActive();
	ImGui::Separator();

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
		const bool bFailedCategoryFilter = bIsSearchActive && !Category.Contains(SearchString);
		const bool bFailedPropertyFilter = bIsSearchActive && !Property->GetName().Contains(SearchString);
		if (bFailedCategoryFilter && bFailedPropertyFilter)
		{
			continue;
		}

		TArray<FProperty*>& PropertiesArray = FilteredProperties.FindOrAdd(Category);
		PropertiesArray.Add(Property);
	}

	if (!FilteredProperties.IsEmpty())
	{
		if (ImGui::BeginTable("##OutlinerTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

			ImGuiTreeNodeFlags CategoryNodeFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick |
				ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAllColumns | ImGuiTreeNodeFlags_Framed;

			// Draw transform category for any movable actors/components.
			if (IsValid(Object->GetWorld()))
			{
				USceneComponent* TransformComponent = nullptr;
				if (AActor* const IsActor = Cast<AActor>(Object); IsValid(IsActor))
				{
					TransformComponent = IsActor->GetRootComponent();
				}
				else if (USceneComponent* const IsScene = Cast<USceneComponent>(Object); IsValid(IsScene))
				{
					TransformComponent = IsScene;
				}

				if (IsValid(TransformComponent))
				{
					ImGui::TableNextRowFirstColumn();
					
					if (ImGui::TreeNodeEx("Transform", CategoryNodeFlags | ImGuiTreeNodeFlags_DefaultOpen))
					{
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
						if (DrawTransform(Transform))
						{
							bTransformWorldSpace ? TransformComponent->SetWorldTransform(Transform) : TransformComponent->SetRelativeTransform(Transform);
						}

						ImGui::TableNextRowFirstColumn();

						ImGui::Text("Mobility");
						ImGui::Spacing();
						ImGui::TableNextColumn();

						TEnumAsByte<EComponentMobility::Type> Mobility = TransformComponent->Mobility;
						if (DrawEnumComboBox(Mobility))
						{
							TransformComponent->SetMobility(Mobility);
						}
	
						ImGui::TreePop();
					}
				}
			}
			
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
							DrawProperty_Value(Property, Class, Object);
						}
					}
				
					ImGui::TreePop();
				}
			}

			ImGui::EndTable();
		}
	}

	ImGui::PopID();
}

void FTBDebugWidgetLibrary::DrawProperty_Value(FProperty* Property, UClass* Class, void* Container)
{
	if (!Property || !IsValid(Class) || !Container)
	{
		return;
	}

	ImGui::PushID(TCHAR_TO_ANSI(*Property->GetPathName()));

	ON_SCOPE_EXIT
	{
		ImGui::PopID();
	};

	ImGui::SetNextItemSpan();
	
	if (FBoolProperty* const BoolProperty = CastField<FBoolProperty>(Property))
	{
		bool Value = BoolProperty->GetPropertyValue_InContainer(Container);
		if (ImGui::Checkbox("", &Value))
		{
			BoolProperty->SetPropertyValue_InContainer(Container, Value);
		}

		return;
	}

	if (FIntProperty* const IntProperty = CastField<FIntProperty>(Property))
	{
		int Value = IntProperty->GetPropertyValue_InContainer(Container);
		if (ImGui::DragScalar("", ImGuiDataType_S32, &Value, 1.0f, nullptr, nullptr, "%d"))
		{
			IntProperty->SetPropertyValue_InContainer(Container, Value);
		}
		
		return;
	}

	if (const FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
	{
		float Value = FloatProperty->GetPropertyValue_InContainer(Container);
		if (ImGui::DragScalar("", ImGuiDataType_Float, &Value, 1.0f, nullptr, nullptr, "%.3f"))
		{
			FloatProperty->SetPropertyValue_InContainer(Container, Value);
		}

		return;
	}

	if (FDoubleProperty* const DoubleProperty = CastField<FDoubleProperty>(Property))
	{
		double Value = DoubleProperty->GetPropertyValue_InContainer(Container);
		if (ImGui::DragScalar("", ImGuiDataType_Double, &Value, 1.0f, nullptr, nullptr, "%.6f"))
		{
			DoubleProperty->SetPropertyValue_InContainer(Container, Value);
		}

		return;
	}
	
	if (FInt8Property* const Int8Property = CastField<FInt8Property>(Property))
	{
		int8 Value = Int8Property->GetPropertyValue_InContainer(Container);
		if (ImGui::DragScalar("", ImGuiDataType_S8, &Value, 1.0f, nullptr, nullptr, "%d"))
		{
			Int8Property->SetPropertyValue_InContainer(Container, Value);
		}
		
		return;
	}

	if (FInt16Property* const Int16Property = CastField<FInt16Property>(Property))
	{
		int16 Value = Int16Property->GetPropertyValue_InContainer(Container);
		if (ImGui::DragScalar("", ImGuiDataType_S16, &Value, 1.0f, nullptr, nullptr, "%d"))
		{
			Int16Property->SetPropertyValue_InContainer(Container, Value);
		}
		
		return;
	}

	if (FInt64Property* const Int64Property = CastField<FInt64Property>(Property))
	{
		int64 Value = Int64Property->GetPropertyValue_InContainer(Container);
		if (ImGui::DragScalar("", ImGuiDataType_S64, &Value, 1.0f, nullptr, nullptr, "%d"))
		{
			Int64Property->SetPropertyValue_InContainer(Container, Value);
		}
		
		return;
	}

	if (FUInt16Property* const UInt16Property = CastField<FUInt16Property>(Property))
	{
		uint16 Value = UInt16Property->GetPropertyValue_InContainer(Container);
		if (ImGui::DragScalar("", ImGuiDataType_U16, &Value, 1.0f, nullptr, nullptr, "%d"))
		{
			UInt16Property->SetPropertyValue_InContainer(Container, Value);
		}
		
		return;
	}
	
	if (FUInt32Property* const UInt32Property = CastField<FUInt32Property>(Property))
	{
		uint32 Value = UInt32Property->GetPropertyValue_InContainer(Container);
		if (ImGui::DragScalar("", ImGuiDataType_U32, &Value, 1.0f, nullptr, nullptr, "%d"))
		{
			UInt32Property->SetPropertyValue_InContainer(Container, Value);
		}
		
		return;
	}

	if (FUInt64Property* const UInt64Property = CastField<FUInt64Property>(Property))
	{
		uint64 Value = UInt64Property->GetPropertyValue_InContainer(Container);
		if (ImGui::DragScalar("", ImGuiDataType_U64, &Value, 1.0f, nullptr, nullptr, "%d"))
		{
			UInt64Property->SetPropertyValue_InContainer(Container, Value);
		}
		
		return;
	}
	
	if (FByteProperty* const ByteProperty = CastField<FByteProperty>(Property))
	{
		int64 Value = ByteProperty->GetPropertyValue_InContainer(Container);
		if (ByteProperty->IsEnum())
		{
			ImGui::SetNextItemWidth(180.0f);
			if (DrawEnumComboBox(Value, ByteProperty->Enum))
			{
				ByteProperty->SetPropertyValue_InContainer(Container, Value);
			}

			return;
		}

		if (ImGui::DragScalar("", ImGuiDataType_U8, &Value, 1.0f, nullptr, nullptr, "%d"))
		{
			ByteProperty->SetPropertyValue_InContainer(Container, Value);
		}

		return;
	}
	
	if (FStrProperty* const StringProperty = CastField<FStrProperty>(Property))
	{
		const FString Value = StringProperty->GetPropertyValue_InContainer(Container);

		static char Buffer[256] = "";
		const char* ValueAsChar = TCHAR_TO_ANSI(*Value);
		ImStrncpy(Buffer, ValueAsChar, IM_ARRAYSIZE(Buffer));
		
		if (ImGui::InputText("", Buffer, IM_ARRAYSIZE(Buffer)))
		{
			StringProperty->SetPropertyValue_InContainer(Container, ANSI_TO_TCHAR(Buffer));
		}
		
		return;
	}

	if (FNameProperty* const NameProperty = CastField<FNameProperty>(Property))
	{
		const FName Value = NameProperty->GetPropertyValue_InContainer(Container);

		static char Buffer[256] = "";
		const char* ValueAsChar = TCHAR_TO_ANSI(*Value.ToString());
		ImStrncpy(Buffer, ValueAsChar, IM_ARRAYSIZE(Buffer));
		
		if (ImGui::InputText("", Buffer, IM_ARRAYSIZE(Buffer)))
		{
			NameProperty->SetPropertyValue_InContainer(Container, FName(ANSI_TO_TCHAR(Buffer)));
		}
		
		return;
	}

	if (FTextProperty* const TextProperty = CastField<FTextProperty>(Property))
	{
		const FText Value = TextProperty->GetPropertyValue_InContainer(Container);
		
		static char Buffer[256] = "";
		const char* ValueAsChar = TCHAR_TO_ANSI(*Value.ToString());
		ImStrncpy(Buffer, ValueAsChar, IM_ARRAYSIZE(Buffer));
		
		if (ImGui::InputText("", Buffer, IM_ARRAYSIZE(Buffer)))
		{
			TextProperty->SetPropertyValue_InContainer(Container, FText::FromString(ANSI_TO_TCHAR(Buffer)));
		}
		
		return;
	}

	if (FEnumProperty* const EnumProperty = CastField<FEnumProperty>(Property))
	{
		FNumericProperty* const EnumNumericProperty = EnumProperty->GetUnderlyingProperty();
		ensure(EnumNumericProperty);
		
		int64 EnumValue = EnumNumericProperty->GetSignedIntPropertyValue_InContainer(
			EnumProperty->ContainerPtrToValuePtr<void>(Container));
		
		ImGui::SetNextItemWidth(180.0f);
		if (DrawEnumComboBox(EnumValue, EnumProperty->GetEnum()))
		{
			EnumNumericProperty->SetIntPropertyValue(EnumProperty->ContainerPtrToValuePtr<void>(Container), EnumValue);
		}

		return;
	}

	// Handle object property types.
	{
		UObject* ObjectInProperty = nullptr;
		bool bIsObjectType = false;
		if (FObjectProperty* const ObjectProperty = CastField<FObjectProperty>(Property))
		{
			ObjectInProperty = ObjectProperty->GetPropertyValue_InContainer(Container);
			bIsObjectType = true;
		}
		else if (FWeakObjectProperty* const WeakObjectProperty = CastField<FWeakObjectProperty>(Property))
		{
			FWeakObjectPtr WeakObject = WeakObjectProperty->GetPropertyValue_InContainer(Container);
			ObjectInProperty = WeakObject.Get();
			bIsObjectType = true;
		}
		else if (FSoftObjectProperty* const SoftObjectProperty = CastField<FSoftObjectProperty>(Property))
		{
			FSoftObjectPtr SoftObject = SoftObjectProperty->GetPropertyValue_InContainer(Container);
			ObjectInProperty = SoftObject.Get();
			bIsObjectType = true;
		}

		if (bIsObjectType)
		{
			const FString ObjectString = ObjectInProperty && IsValid(ObjectInProperty) ? ObjectInProperty->GetName() : FString("None");
			char* ObjectText = TCHAR_TO_ANSI(*ObjectString);
			ImGui::InputText("", ObjectText, IM_ARRAYSIZE(ObjectText), ImGuiInputTextFlags_ReadOnly);
			ImGui::HoveredTooltip("Object properties are read-only.");
			return;
		}
	}
	
	if (FArrayProperty* const ArrayProperty = CastField<FArrayProperty>(Property))
	{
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
					
					DrawProperty_Value(ArrayProperty->Inner, Class, ValuePtr);
					ImGui::PopID();
				}
			}
				
			ImGui::TreePop();
		}
		
		return;
	}

	// #TODO Support TMap Property 
	// #TODO Support TSet Property
	// #TODO Could probably show delegate bindings for more info.
	
	if (FDelegateProperty* const DelegateProperty = CastField<FDelegateProperty>(Property))
	{
		FScriptDelegate* const ScriptDelegate = DelegateProperty->GetPropertyValuePtr_InContainer(Container);
		
		if (ImGui::Button("Clear") && ScriptDelegate)
		{
			ScriptDelegate->Clear();
		}
		
		return;
	}

	if (FMulticastDelegateProperty* const MulticastDelegateProperty = CastField<FMulticastDelegateProperty>(Property))
	{
		if (ImGui::Button("Clear"))
		{
			MulticastDelegateProperty->ClearDelegate(nullptr, Property->ContainerPtrToValuePtr<void>(Container));
		}
		
		return;
	}
	
	if (FStructProperty* const StructProperty = CastField<FStructProperty>(Property))
	{
		ensure(StructProperty->Struct);
		const FString StructName = StructProperty->Struct->GetStructCPPName();

		if (StructName.Contains(GET_STRUCT_NAME(FVector)))
		{
			if (FVector* const VectorValue = StructProperty->ContainerPtrToValuePtr<FVector>(Container))
			{
				DrawVector(*VectorValue);
			}
			
			return;
		}

		if (StructName.Contains(GET_STRUCT_NAME(FVector2D)))
		{
			if (FVector2D* const Vector2dValue = StructProperty->ContainerPtrToValuePtr<FVector2D>(Container))
			{
				DrawVector2D(*Vector2dValue);
			}
			
			return;
		}

		if (StructName.Contains(GET_STRUCT_NAME(FRotator)))
		{
			if (FRotator* const RotatorValue = StructProperty->ContainerPtrToValuePtr<FRotator>(Container))
			{
				DrawRotator(*RotatorValue);
			}
			
			return;
		}

		if (StructName.Contains(GET_STRUCT_NAME(FQuat)))
		{
			if (FQuat* const QuatValue = StructProperty->ContainerPtrToValuePtr<FQuat>(Container))
			{
				DrawQuat(*QuatValue);
			}
			
			return;
		}

		if (StructName.Contains(GET_STRUCT_NAME(FTransform)))
		{
			if (FTransform* const TransformValue = StructProperty->ContainerPtrToValuePtr<FTransform>(Container))
			{
				DrawTransform(*TransformValue);
			}
			
			return;
		}

		if (StructProperty->Struct == FGameplayTag::StaticStruct())
		{
			if (FGameplayTag* const GameplayTagValue = StructProperty->ContainerPtrToValuePtr<FGameplayTag>(Container))
			{
				DrawGameplayTag(*GameplayTagValue);
			}
			
			return;
		}

		if (StructProperty->Struct == FGameplayTagContainer::StaticStruct())
		{
			if (FGameplayTagContainer* const GameplayTagContainerValue = StructProperty->ContainerPtrToValuePtr<FGameplayTagContainer>(Container))
			{
				DrawGameplayTagContainer(*GameplayTagContainerValue);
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
			
						DrawProperty_Value(InstancedStructProperty, InstancedStructType->GetClass(), InstancedStructMemory);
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
					if (ImGui::BeginTable("##StructTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY))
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
							DrawProperty_Value(InnerStructProperty, StructProperty->Struct->GetClass(), StructPtr);
						}
					
						ImGui::EndTable();
					}
				}

				ImGui::TreePop();
			}
		}
		
		ImGui::EndChild();
		return;
	}
	
	ImGui::Text(TCHAR_TO_ANSI(*FString::Printf(TEXT("Type %s not implemented!"), *Property->GetClass()->GetName())));
}

void FTBDebugWidgetLibrary::DrawActorHierarchyPanel_SceneComponentNode(USceneComponent* Component, UActorComponent*& SelectedComponent)
{
	if (!IsValid(Component))
	{
		return;
	}

	ImGuiTreeNodeFlags NodeFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick |
		ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;
	if (Component == SelectedComponent)
	{
		NodeFlags |= ImGuiTreeNodeFlags_Selected;
	}

	const TArray<USceneComponent*>& AttachChildren = Component->GetAttachChildren();
	const bool bHasChildren = !AttachChildren.IsEmpty();
	if (!bHasChildren)
	{
		NodeFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
	}

	const bool bNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_ANSI(*Component->GetName()), NodeFlags);
	if (ImGui::IsItemClicked())
	{
		SelectedComponent = Component;
	}
	
	if (bNodeOpen && bHasChildren)
	{
		for (USceneComponent* const AttachChild : AttachChildren)
		{
			if (!IsValid(AttachChild))
			{
				continue;
			}
						
			DrawActorHierarchyPanel_SceneComponentNode(AttachChild, SelectedComponent);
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
		OpenActorInWindow(Actor);
	}
}

void FTBDebugWidgetLibrary::OpenActorInWindow(AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return;
	}

	UTBDebugWindowManager* const WindowManager = FTBDebugLibrary::GetWindowManager();
	if (ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot open actor window!")))
	{
		WindowManager->RequestCreateWindow(UTBDebugWindow_Actor::StaticClass(), {},
		FTBDebugWindowRequestEvent::CreateLambda([Actor](UTBDebugWindow_Base* NewWindow)
		{
			UTBDebugWindow_Actor* const ActorWindow = Cast<UTBDebugWindow_Actor>(NewWindow);
			if (IsValid(ActorWindow))
			{
				ActorWindow->SetActorSelection(Actor);
			}
		}));
	}
}

void FTBDebugWidgetLibrary::OpenAssetInWindow(const FAssetData& AssetData)
{
	if (!AssetData.IsValid())
	{
		return;
	}

	UTBDebugWindowManager* const WindowManager = FTBDebugLibrary::GetWindowManager();
	if (ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot open actor window!")))
	{
		WindowManager->RequestCreateWindow(UTBDebugWindow_AssetRegistry::StaticClass(), {},
		FTBDebugWindowRequestEvent::CreateLambda([AssetData](UTBDebugWindow_Base* NewWindow)
		{
			UTBDebugWindow_AssetRegistry* const AssetDataWindow = Cast<UTBDebugWindow_AssetRegistry>(NewWindow);
			if (IsValid(AssetDataWindow))
			{
				AssetDataWindow->SetAssetDataSelection(AssetData);
			}
		}));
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

			if (ImGui::BeginPopupContextItem("##StringComboContextMenu"))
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

	if (!Strings.IsEmpty())
	{
		FString ValueAsString = NameValue.ToString();
		const bool bSelectionChanged = DrawStringComboBox(ValueAsString, Strings, SearchFilter);
		if (bSelectionChanged)
		{
			NameValue = FName(ValueAsString);
		}

		return bSelectionChanged;
	}

	return false;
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

			if (ImGui::BeginPopupContextItem("##EnumComboContextMenu"))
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