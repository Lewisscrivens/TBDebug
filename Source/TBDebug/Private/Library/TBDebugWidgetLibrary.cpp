// Copyright Lewis Scrivens. All Rights Reserved.

#include "Library/TBDebugWidgetLibrary.h"

#include <Curves/CurveFloat.h>
#include <Components/PrimitiveComponent.h>
#include <Components/SceneCaptureComponent2D.h>
#include <Curves/CurveVector.h>
#include <Engine/World.h>
#include <Engine/LocalPlayer.h>
#include <Engine/Scene.h>
#include <Engine/TextureRenderTarget2D.h>
#include <GameFramework/Pawn.h>
#include <GameFramework/Actor.h>
#include <GameFramework/PlayerController.h>
#include <GameFramework/PlayerState.h>
#include <UObject/UObjectIterator.h>
#include <UObject/UnrealType.h>
#include <HAL/PlatformApplicationMisc.h>
#include <StructUtils/InstancedStruct.h>

#include <GameplayTagsManager.h>

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
#include <imgui_internal.h>
THIRD_PARTY_INCLUDES_END

#include <Fonts/IconsFontAwesome.h>
#include <TBImGuiTypes.h>
#include <TBImGuiUtils.h>

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugDrawLibrary.h"
#include "Library/TBDebugPropertyLibrary.h"
#include "Managers/TBDebugGraphManager.h"
#include "Utils/TBDebugUtils.h"
#include "Widgets/TBDebugWidget_FilterCombo.h"

void FTBDebugWidgetLibrary::DrawActorButton(AActor* InActor)
{
	if (ImGui::Button("View"))
	{
		FTBDebugLibrary::OpenObjectWindow(InActor);
	}
}

bool FTBDebugWidgetLibrary::DrawObjectPropertyByName(UObject* InObject, const FName InPropertyName, bool bReadOnly)
{
	if (!IsValid(InObject) || !IsValid(InObject->GetClass()))
	{
		ImGui::Text("None");
		ImGui::HoveredTooltip("Object/Class was invalid! Cannot draw object property!");
		return false;
	}

	const FProperty* const Property = InObject->GetClass()->FindPropertyByName(InPropertyName);
	if (!Property)
	{
		ImGui::Text("None");
		ImGui::HoveredTooltip("Property %s not found!", InPropertyName);
		return false;
	}

	return FTBDebugPropertyLibrary::DrawProperty(Property, InObject, InObject, bReadOnly);
}

bool FTBDebugWidgetLibrary::DrawVector(FVector& OutVector, bool bReadOnly)
{
	double Vector3d[3] = { OutVector.X, OutVector.Y, OutVector.Z };

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	if (ImGui::DragScalarN("##Vector", ImGuiDataType_Double, &Vector3d, 3, 1.0f, nullptr, nullptr, "%.3f"))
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

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	if (ImGui::DragScalarN("##Vector2D", ImGuiDataType_Double, &Vector2d, 2, 1.0f, nullptr, nullptr, "%.3f"))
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

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	if (ImGui::DragScalarN("##Rotator", ImGuiDataType_Double, &Rotator3d, 3, 1.0f, nullptr, nullptr, "%.3f"))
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

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	if (ImGui::DragScalarN("##Quat", ImGuiDataType_Double, &Quat4d, 4, 1.0f, nullptr, nullptr, "%.3f"))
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
			if (ImGui::BeginTable("##TransformTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable 
					| ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_BordersInnerV))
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

bool FTBDebugWidgetLibrary::DrawColor(FColor& OutColor, bool bReadOnly)
{
	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);
	return ImGui::FColorEdit("##Color", OutColor, ImGuiColorEditFlags_AlphaBar);
}

bool FTBDebugWidgetLibrary::DrawLinearColor(FLinearColor& OutLinearColor, bool bReadOnly)
{
	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);
	return ImGui::FLinearColorEdit("##LinearColor", OutLinearColor, ImGuiColorEditFlags_AlphaBar);
}

FString FTBDebugWidgetLibrary::GetMemoryText(uint64 InSizeBytes)
{
	constexpr double KB = 1024.0;
	constexpr double MB = KB * 1024.0;
	constexpr double GB = MB * 1024.0;

	if (InSizeBytes >= GB)
	{
		return FString::Printf(TEXT("%.2f GB"), InSizeBytes / GB);
	}

	if (InSizeBytes >= MB)
	{
		return FString::Printf(TEXT("%.2f MB"), InSizeBytes / MB);
	}

	if (InSizeBytes >= KB)
	{
		return FString::Printf(TEXT("%.2f KB"), InSizeBytes / KB);
	}

	return FString::Printf(TEXT("%llu B"), InSizeBytes);
}

void FTBDebugWidgetLibrary::DrawMemoryText(uint64 InSizeBytes)
{
	ImGui::TextUnformatted(TCHAR_TO_UTF8(*GetMemoryText(InSizeBytes)));
}

bool FTBDebugWidgetLibrary::DrawGameplayTag(FGameplayTag& OutTag, bool bReadOnly)
{
	FString CurrentTag = OutTag.ToString();
	const TArray<FString> TagStrings = FTBDebugLibrary::GetAllGameplayTagStrings();

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	bool bModified = false;
	if (DrawStringComboBox(CurrentTag, TagStrings))
	{
		OutTag = UGameplayTagsManager::Get().RequestGameplayTag(*CurrentTag, false);
		bModified = true;
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawGameplayTagContainer(FGameplayTagContainer& OutTagContainer, bool bReadOnly)
{
	bool bModified = false;

	const char* ComboID = "##GameplayTagContainerCombo";
	
	TArray<FString> SelectedTags;
	for (const FGameplayTag& Tag : OutTagContainer.GetGameplayTagArray())
	{
		SelectedTags.Add(Tag.ToString());
	}
	
	FTBDebugWidget_FilterCombo& GameplayTagCombo = FTBDebugLibrary::GetDataRegistry().FindOrAddRawData<FTBDebugWidget_FilterCombo>(ImGui::GetID(ComboID));
	GameplayTagCombo.MinWidth = 300.0f;

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	const FString TagContainerText = FString::Printf(TEXT("%i Tags Selected"), SelectedTags.Num());
	if (GameplayTagCombo.Begin(ComboID, TCHAR_TO_UTF8(*TagContainerText)))
	{
		bModified = DrawGameplayTagTree(SelectedTags, bReadOnly, GameplayTagCombo.GetSearchFilter());
		if (bModified)
		{
			FGameplayTagContainer NewTagContainer = FGameplayTagContainer::EmptyContainer;
			for (const FString& TagString : SelectedTags)
			{
				NewTagContainer.AddTagFast(UGameplayTagsManager::Get().RequestGameplayTag(*TagString, false));
			}

			OutTagContainer = NewTagContainer;
		}
		
		GameplayTagCombo.End();
	}
	
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_DelayNormal))
	{
		if (ImGui::BeginTooltipEx(ImGuiTooltipFlags_None, ImGuiWindowFlags_NoFocusOnAppearing))
		{
			for (const FGameplayTag& Tag : OutTagContainer.GetGameplayTagArray())
			{
				ImGui::Text(TCHAR_TO_UTF8(*Tag.ToString()));
			}
			
			ImGui::EndTooltip();
		}
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Clear Value"))
		{
			OutTagContainer = FGameplayTagContainer::EmptyContainer;
			bModified = true;
		}

		ImGui::EndPopup();
	}

	if (!GameplayTagCombo.IsComboOpen())
	{
		FTBDebugLibrary::GetDataRegistry().RemoveRawData(ImGui::GetID(ComboID));
	}
	
	return bModified;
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
		
		ensureAlwaysMsgf(Tag.IsValid(), TEXT("Invalid Gameplay Tag: %s"), *Tag.ToString());

		const UGameplayTagsManager& GameplayTagsManager = UGameplayTagsManager::Get();
		const TSharedPtr<FGameplayTagNode> TagNode = GameplayTagsManager.FindTagNode(Tag);
		check(TagNode.IsValid());
		
		const FString TagString = Tag.ToString();
		const FString TagSimpleString = TagNode->GetSimpleTagName().ToString();

		IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*TagString));

		if (FilterTag_Recursive(Tag, InSearchString))
		{
			ImGuiTreeNodeFlags NodeFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick |
				ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DrawLinesToNodes;

			const FGameplayTagContainer ChildTags = FTBDebugLibrary::GetAllGameplayChildTags(Tag, false);
			const bool bHasChildren = !ChildTags.IsEmpty();
			if (!bHasChildren)
			{
				NodeFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
			}

			const bool bNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_UTF8(*TagSimpleString), NodeFlags);
			ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*TagString));

			if (ImGui::BeginPopupContextItem())
			{
				if (ImGui::Selectable("Copy"))
				{
					FPlatformApplicationMisc::ClipboardCopy(*TagString);
				}
				
				ImGui::EndPopup();
			}
			
			if (!bReadOnly)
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
				
				if (bSelected)
				{
					ImGui::SameLine(0, ImGui::GetStyle().ItemInnerSpacing.x);
					ImGui::Text(ICON_FA_CHECK);
				}
			}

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
	if (bReadOnly)
	{
		DrawObjectButton(OutObject, bReadOnly);
		return false;
	}

	bool bModified = false;

	{
		const bool bDrawAsObject = (IsValid(OutObject) && !OutObject->IsAsset()) || (IsValid(InClassType) && (InClassType->IsChildOf(
			AActor::StaticClass()) || InClassType->IsChildOf(UActorComponent::StaticClass())));

		if (bDrawAsObject)
		{
			if (DrawObjectComboBox(OutObject, FTBDebugObjectFilter(InClassType, ETBObjectFilterType::All)))
			{
				bModified = true;
			}
		}
		else
		{
			FAssetData SelectedAsset = IsValid(OutObject) ? FAssetData(OutObject) : FAssetData();

			FARFilter AssetFilter;
			AssetFilter.bRecursiveClasses = true;
			if (IsValid(InClassType))
			{
				AssetFilter.ClassPaths.Add(InClassType->GetClassPathName());
			}

			if (DrawAssetComboBox(SelectedAsset, AssetFilter))
			{
				OutObject = SelectedAsset.IsValid() ? SelectedAsset.GetAsset() : nullptr;
				bModified = !SelectedAsset.IsValid() || IsValid(OutObject);
			}
		}
	}
	
	if (IsValid(OutObject))
	{
		ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*OutObject->GetPathName()));
	}
	
	return bModified;
}

bool FTBDebugWidgetLibrary::DrawObjectButton(UObject* InObject, bool bReadOnly)
{
	const bool bIsValid = IsValid(InObject);
	bool bPressed = false;

	{
		IMGUI_DISABLE_CONDITION_SCOPE(!bIsValid);

		// Make the button see-through so it looks like text until it's hovered.
		if (ImGui::TextButton(TCHAR_TO_UTF8(*GetNameSafe(InObject))))
		{
			if (bIsValid && InObject->IsAsset())
			{
				FTBDebugLibrary::OpenAssetWindow(FAssetData(InObject));
			}
			else
			{
				FTBDebugLibrary::OpenObjectWindow(InObject, bReadOnly);
			}
			
			bPressed = true;
		}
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

		ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*InObject->GetPathName()));
	}

	return bPressed;
}

void FTBDebugWidgetLibrary::BeginDetailsRow(const char* InLabel, bool bAlignToTreeNode)
{
	ImGui::TableNextRowFirstColumn();
	if (bAlignToTreeNode)
	{
		ImGui::AlignTextToTreeNode();
	}

	ImGui::TextAligned("%s", InLabel);
	ImGui::TableNextColumn();
	ImGui::AlignTextToFramePadding();
}

void FTBDebugWidgetLibrary::DrawDetailsRow(const char* InLabel, const FString& InValue, bool bAlignToTreeNode)
{
	BeginDetailsRow(InLabel, bAlignToTreeNode);
	ImGui::TextSelectable("%s", TCHAR_TO_UTF8(*InValue));
}

void FTBDebugWidgetLibrary::DrawDetailsRow(const char* InLabel, UObject* InObject, bool bAlignToTreeNode, bool bReadOnly)
{
	IMGUI_ID_SCOPE(InLabel);

	BeginDetailsRow(InLabel, bAlignToTreeNode);
	DrawObjectButton(InObject, bReadOnly);
}

void FTBDebugWidgetLibrary::BeginOverrideRow(const char* InLabel, bool bOverridden)
{
	ImGui::TableNextRowFirstColumn();
	ImGui::AlignTextToFramePadding();
	if (bOverridden)
	{
		ImGui::TextColored(ImGui::ToImVec4(FColor(255, 190, 60)), "%s", InLabel);
	}
	else
	{
		ImGui::TextUnformatted(InLabel);
	}

	ImGui::TableNextColumn();
	ImGui::SetNextItemSpan();
}

bool FTBDebugWidgetLibrary::DrawOverrideMenu(bool bOverridden)
{
	if (!bOverridden)
	{
		return false;
	}

	ImGui::OpenPopupOnItemClick("##ResetMenu", ImGuiPopupFlags_MouseButtonRight);
	if (!ImGui::TableRowBeginPopupContextItem("##ResetMenu"))
	{
		return false;
	}

	const bool bReset = ImGui::Selectable("Reset");
	ImGui::EndPopup();
	return bReset;
}

bool FTBDebugWidgetLibrary::DrawPostProcessSettings(FPostProcessSettings& OutSettings, const FPostProcessSettings& InShownSettings, const FString& InSearchString)
{
	if (!ImGui::BeginTable("##PostProcessTable", 2, FTBDebugUtils::DebugTableFlags | ImGuiTableFlags_ScrollY))
	{
		return false;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

	const UScriptStruct* const SettingsStruct = FPostProcessSettings::StaticStruct();
	FPostProcessSettings ShownSettings = InShownSettings;
	bool bModified = false;

	for (TFieldIterator<FProperty> PropertyIt(SettingsStruct); PropertyIt; ++PropertyIt)
	{
		const FProperty* const Property = *PropertyIt;
		if (Property->GetName().StartsWith(TEXT("bOverride_")) || Property->HasAnyPropertyFlags(CPF_Deprecated))
		{
			continue;
		}

		const FString PropertyName = FName::NameToDisplayString(Property->GetName(), Property->IsA<FBoolProperty>());
		if (!InSearchString.IsEmpty() && !PropertyName.Contains(InSearchString))
		{
			continue;
		}

		IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*Property->GetName()));

		// Find the bool that overrides this setting. Some settings don't have one, so they can't be overridden.
		const FString OverrideName = FString::Printf(TEXT("bOverride_%s"), *Property->GetName());
		const FBoolProperty* const OverrideProperty = FindFProperty<FBoolProperty>(SettingsStruct, *OverrideName);
		if (!OverrideProperty)
		{
			continue;
		}

		const bool bOverridden = OverrideProperty->GetPropertyValue_InContainer(&OutSettings);
		if (bOverridden)
		{
			Property->CopyCompleteValue_InContainer(&ShownSettings, &OutSettings);
		}

		BeginOverrideRow(TCHAR_TO_UTF8(*PropertyName), bOverridden);

		ImGui::BeginGroup();
		const bool bChanged = FTBDebugPropertyLibrary::DrawProperty(Property, &ShownSettings);
		ImGui::EndGroup();

		if (bChanged)
		{
			Property->CopyCompleteValue_InContainer(&OutSettings, &ShownSettings);
			OverrideProperty->SetPropertyValue_InContainer(&OutSettings, true);
			bModified = true;
		}

		if (DrawOverrideMenu(bOverridden))
		{
			Property->CopyCompleteValue_InContainer(&OutSettings, &InShownSettings);
			OverrideProperty->SetPropertyValue_InContainer(&OutSettings, false);
			bModified = true;
		}
	}

	ImGui::EndTable();
	return bModified;
}

void FTBDebugWidgetLibrary::DrawObjectTransform(UObject* InObject, bool bReadOnly)
{
	USceneComponent* const TransformComponent = FTBDebugLibrary::GetTransformComponent(InObject);
	if (!IsValid(TransformComponent))
	{
		return;	
	}
	
	if (ImGui::BeginTable("##TransformOptionsTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("");
		ImGui::TableSetupColumn("");
		
		static bool bTransformWorldSpace = true;
		static ETBImGuiGizmoMode GizmoMode = ETBImGuiGizmoMode::Translate;
		if (!bReadOnly)
		{
			ImGui::TableNextRowFirstColumn();
			ImGui::Text("Transform Type: ");
			
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			if (ImGui::BeginCombo("##TransformTypeCombo", bTransformWorldSpace ? "World" : "Relative"))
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

			ImGui::TableNextRowFirstColumn();
			ImGui::Text("Gizmo");

			ImGui::TableNextColumn();
			{
				IMGUI_ID_SCOPE("Gizmo");
				ImGui::SetNextItemSpan();
				DrawEnumComboBox(GizmoMode);
			}
		}

		// We don't show the space option when read-only, so always use the world transform.
		const FTransform Transform = bReadOnly || bTransformWorldSpace ? TransformComponent->GetComponentTransform() :
			TransformComponent->GetRelativeTransform();

		ImGui::TableNextRowFirstColumn();
		ImGui::Text("Mobility");
		ImGui::Spacing();
		
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

			TEnumAsByte<EComponentMobility::Type> Mobility = TransformComponent->Mobility;

			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			if (DrawEnumComboBox(Mobility))
			{
				TransformComponent->SetMobility(Mobility);
			}
		}
		
		ImGui::TableNextRowFirstColumn();
		ImGui::Text("Location");
		
		ImGui::TableNextColumn();
		FVector Location = Transform.GetLocation();
		{
			IMGUI_ID_SCOPE("Location");
			ImGui::SetNextItemSpan();
			if (DrawVector(Location, bReadOnly))
			{
				if (bTransformWorldSpace)
				{
					TransformComponent->SetWorldLocation(Location);
				}
				else
				{
					TransformComponent->SetRelativeLocation(Location);
				}
			}
		}

		ImGui::TableNextRowFirstColumn();
		ImGui::Text("Rotation");
		
		ImGui::TableNextColumn();
		FRotator Rotation = Transform.GetRotation().Rotator();
		{
			IMGUI_ID_SCOPE("Rotation");
			ImGui::SetNextItemSpan();
			if (DrawRotator(Rotation, bReadOnly))
			{
				if (bTransformWorldSpace)
				{
					TransformComponent->SetWorldRotation(Rotation);
				}
				else
				{
					TransformComponent->SetRelativeRotation(Rotation);
				}
			}
		}
		
		ImGui::TableNextRowFirstColumn();
		ImGui::Text("Scale");
		
		ImGui::TableNextColumn();
		FVector Scale = Transform.GetScale3D();
		{
			IMGUI_ID_SCOPE("Scale");
			ImGui::SetNextItemSpan();
			if (DrawVector(Scale, bReadOnly))
			{
				if (bTransformWorldSpace)
				{
					TransformComponent->SetWorldScale3D(Scale);
				}
				else
				{
					TransformComponent->SetRelativeScale3D(Scale);
				}
			}
		}

		ImGui::EndTable();

		// There is no gizmo to draw when read-only.
		if (bReadOnly)
		{
			return;
		}
		
		const ULocalPlayer* const LocalPlayer = FTBDebugLibrary::GetLocalPlayer();
		UPrimitiveComponent* const PhysicsComponent = Cast<UPrimitiveComponent>(TransformComponent);
		const bool bSimulatingPhysics = IsValid(PhysicsComponent) && PhysicsComponent->IsSimulatingPhysics();

		// If the drag was cut short, such as by closing the tab, drop it so it doesn't carry on later.
		const ImGuiID DragID = ImGui::GetID("##GizmoDrag");
		const FTBDebugGizmoDrag* Drag = FTBDebugLibrary::GetDataRegistry().GetRawData<FTBDebugGizmoDrag>(DragID);
		if (Drag && (!bSimulatingPhysics || Drag->LastFrame < ImGui::GetFrameCount() - 1))
		{
			FTBDebugLibrary::GetDataRegistry().RemoveRawData(DragID);
			Drag = nullptr;
		}

		// Physics moves the object between frames, so draw the gizmo where the object is being held instead.
		FTransform WorldTransform = Drag ? Drag->HeldTransform : TransformComponent->GetComponentTransform();
		const bool bMoved = FTBImGuiUtils::DrawTransformGizmo(LocalPlayer, WorldTransform, GizmoMode, bTransformWorldSpace);
		if (bSimulatingPhysics)
		{
			UpdatePhysicsGizmoDrag(PhysicsComponent, WorldTransform, DragID, bMoved);
		}
		else if (bMoved)
		{
			TransformComponent->SetWorldTransform(WorldTransform);
		}
	}
}

void FTBDebugWidgetLibrary::UpdatePhysicsGizmoDrag(UPrimitiveComponent* InComponent, const FTransform& InTransform, uint32 InDragID, bool bMoved)
{
	FTBDebugDataRegistry& DataRegistry = FTBDebugLibrary::GetDataRegistry();
	FTBDebugGizmoDrag* Drag = DataRegistry.GetRawData<FTBDebugGizmoDrag>(InDragID);
	if (!Drag)
	{
		if (!bMoved)
		{
			return;
		}

		Drag = &DataRegistry.FindOrAddRawData<FTBDebugGizmoDrag>(InDragID);
		Drag->HeldTransform = InComponent->GetComponentTransform();
	}

	const float DeltaTime = ImGui::GetIO().DeltaTime;
	if (DeltaTime > 0.0f)
	{
		FQuat DeltaRotation = InTransform.GetRotation() * Drag->HeldTransform.GetRotation().Inverse();
		DeltaRotation.EnforceShortestArcWith(FQuat::Identity);
		DeltaRotation.Normalize();

		const FVector LinearVelocity = (InTransform.GetLocation() - Drag->HeldTransform.GetLocation()) / DeltaTime;
		const FVector AngularVelocity = DeltaRotation.ToRotationVector() / DeltaTime;

		// Average the velocity so a single jump of the mouse doesn't decide the throw. A higher value follows the mouse more closely.
		constexpr float AverageSpeed = 15.0f;
		Drag->LinearVelocity = FMath::VInterpTo(Drag->LinearVelocity, LinearVelocity, DeltaTime, AverageSpeed);
		Drag->AngularVelocity = FMath::VInterpTo(Drag->AngularVelocity, AngularVelocity, DeltaTime, AverageSpeed);
	}

	Drag->HeldTransform = InTransform;
	Drag->LastFrame = ImGui::GetFrameCount();

	// Keep the object still while it's dragged so it doesn't build up speed from gravity, then let it go with the velocity of the drag.
	const bool bHeld = ImGui::IsMouseDown(ImGuiMouseButton_Left);
	InComponent->SetWorldTransform(InTransform, false, nullptr, ETeleportType::TeleportPhysics);
	InComponent->SetAllPhysicsLinearVelocity(bHeld ? FVector::ZeroVector : Drag->LinearVelocity);
	InComponent->SetAllPhysicsAngularVelocityInRadians(bHeld ? FVector::ZeroVector : Drag->AngularVelocity);

	if (!bHeld)
	{
		DataRegistry.RemoveRawData(InDragID);
	}
}

bool FTBDebugWidgetLibrary::DrawClass(UClass*& OutClass, const TSubclassOf<UObject>& InClassType, bool bReadOnly)
{
	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	bool bModified = false;
	if (DrawClassComboBox(OutClass, InClassType))
	{
		bModified = true;
	}

	ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*OutClass->GetPathName()));
	
	return bModified;
}

bool FTBDebugWidgetLibrary::DrawDelegate(FScriptDelegate* InDelegate, bool bReadOnly)
{
	if (!InDelegate || !InDelegate->IsBound())
	{
		ImGui::TextDisabled("Unbound");
		return false;
	}

	UObject* const BoundObject = InDelegate->GetUObjectEvenIfUnreachable();
	const FName BoundFunctionName = InDelegate->GetFunctionName();
	bool bModified = false;

	const bool bViewingDelegate = ImGui::TreeNode("FScriptDelegate");

	if (ImGui::BeginPopupContextItem())
	{
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

			if (ImGui::Selectable("Clear"))
			{
				InDelegate->Clear();
				bModified = true;
			}
		}

		ImGui::EndPopup();
	}
	
	if (bViewingDelegate && !bModified)
	{
		if (ImGui::BeginTable("##DelegateTable", 2, ImGuiTableFlags_SizingStretchSame))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.5f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.5f);

			ImGui::TableNextRowFirstColumn();
			DrawObjectButton(BoundObject, bReadOnly);

			ImGui::TableNextColumn();
			UFunction* const BoundFunction = BoundObject->FindFunction(BoundFunctionName);
			DrawFunction(BoundFunction, BoundObject, bReadOnly);

			ImGui::EndTable();
		}

		ImGui::TreePop();
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawMulticastDelegate(FMulticastScriptDelegate* InDelegate, bool bReadOnly)
{
	if (!InDelegate || !InDelegate->IsBound())
	{
		ImGui::TextDisabled("Unbound");
		return false;
	}

	const TArray<UObject*> BoundObjects = InDelegate->GetAllObjectsEvenIfUnreachable();
	const TArray<FString> BoundFunctionNames = FTBDebugLibrary::GetMulticastDelegateFunctionNames(InDelegate);
	if (BoundObjects.Num() != BoundFunctionNames.Num())
	{
		// This should never happen, but just in case at least it's handled.
		ImGui::Text(TCHAR_TO_UTF8(*FString::Printf(TEXT("Bound (%i)"), BoundObjects.Num())));
		return false;
	}

	const bool bViewingDelegate = ImGui::TreeNode("FMulticastScriptDelegate");
	bool bModified = false;

	if (ImGui::BeginPopupContextItem())
	{
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

			if (ImGui::Selectable("Clear") && !bReadOnly)
			{
				InDelegate->Clear();
				bModified = true;
			}
		}

		ImGui::EndPopup();
	}
	
	if (bViewingDelegate)
	{
		if (BoundObjects.IsEmpty())
		{
			ImGui::Text("None");
		}
		else
		{
			if (ImGui::BeginTable("##MulticastDelegateTable", 4, ImGuiTableFlags_SizingStretchSame |
				ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerH))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);

				for (int32 i = 0; i < BoundObjects.Num(); i++)
				{
					UObject* const BoundObject = BoundObjects[i];
					const FName BoundFunctionName = FName(BoundFunctionNames[i]);

					if (!ensureMsgf(InDelegate->Contains(BoundObject, BoundFunctionName), TEXT("Invalid list of bound objects/names!")))
					{
						continue;
					}
				
					IMGUI_ID_SCOPE(i);

					ImGui::TableNextRowFirstColumn();
					ImGui::TextAligned("[%i]", i);

					ImGui::TableNextColumn();
					DrawObjectButton(BoundObject, bReadOnly);

					ImGui::TableNextColumn();
					UFunction* const BoundFunction = BoundObject->FindFunction(BoundFunctionName);
					DrawFunction(BoundFunction, BoundObject, bReadOnly);
					
					{
						IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);
						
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
		}	
		
		ImGui::TreePop();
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


bool FTBDebugWidgetLibrary::HasDrawStructWidget(const UScriptStruct* InStructStruct)
{
	if (!IsValid(InStructStruct))
	{
		return false;
	}
	
	if (FTBDebugPropertyLibrary::FindDrawFunction(InStructStruct))
	{
		return true;
	}
	
	return InStructStruct == TBaseStructure<FVector>::Get() || InStructStruct == TBaseStructure<FVector2D>::Get()
		|| InStructStruct == TBaseStructure<FRotator>::Get() || InStructStruct == TBaseStructure<FQuat>::Get()
		|| InStructStruct == TBaseStructure<FTransform>::Get() || InStructStruct == TBaseStructure<FColor>::Get()
		|| InStructStruct == TBaseStructure<FLinearColor>::Get() || InStructStruct == FGameplayTag::StaticStruct()
		|| InStructStruct == FGameplayTagContainer::StaticStruct();
}

bool FTBDebugWidgetLibrary::DrawStruct(const UScriptStruct* InScriptStruct, void* InStructMemory, bool bReadOnly)
{
	if (!InScriptStruct || !InStructMemory)
	{
		ImGui::TextDisabled("Invalid struct");
		return false;
	}
	
	// Check for a registered draw function here too, as not every struct is drawn from a property. (e.g. the contents of an instanced struct)
	if (const FTBDebugDrawFunction* const DrawFunction = FTBDebugPropertyLibrary::FindDrawFunction(InScriptStruct))
	{
		return (*DrawFunction)(InStructMemory, bReadOnly);
	}
	
	if (InScriptStruct == TBaseStructure<FVector2D>::Get())
	{
		return DrawVector2D(*static_cast<FVector2D*>(InStructMemory), bReadOnly);
	}
	
	if (InScriptStruct == TBaseStructure<FVector>::Get())
	{
		return DrawVector(*static_cast<FVector*>(InStructMemory), bReadOnly);
	}
	
	if (InScriptStruct == TBaseStructure<FRotator>::Get())
	{
		return DrawRotator(*static_cast<FRotator*>(InStructMemory), bReadOnly);
	}

	if (InScriptStruct == TBaseStructure<FQuat>::Get())
	{
		return DrawQuat(*static_cast<FQuat*>(InStructMemory), bReadOnly);
	}
	
	if (InScriptStruct == TBaseStructure<FTransform>::Get())
	{
		return DrawTransform(*static_cast<FTransform*>(InStructMemory), bReadOnly);
	}
	
	if (InScriptStruct == TBaseStructure<FColor>::Get())
	{
		return DrawColor(*static_cast<FColor*>(InStructMemory), bReadOnly);
	}

	if (InScriptStruct == TBaseStructure<FLinearColor>::Get())
	{
		return DrawLinearColor(*static_cast<FLinearColor*>(InStructMemory), bReadOnly);
	}

	if (InScriptStruct == FGameplayTag::StaticStruct())
	{
		return DrawGameplayTag(*static_cast<FGameplayTag*>(InStructMemory), bReadOnly);
	}

	if (InScriptStruct == FGameplayTagContainer::StaticStruct())
	{
		return DrawGameplayTagContainer(*static_cast<FGameplayTagContainer*>(InStructMemory), bReadOnly);
	}

	if (InScriptStruct == FInstancedStruct::StaticStruct())
	{
		FInstancedStruct* const InstancedStruct = static_cast<FInstancedStruct*>(InStructMemory);
		if (InstancedStruct->IsValid())
		{
			return DrawInstancedStruct(InstancedStruct, bReadOnly);
		}
			
		IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

		const UScriptStruct* Struct = nullptr;
		if (DrawStructComboBox(Struct) && IsValid(Struct) && !bReadOnly)
		{
			InstancedStruct->InitializeAs(Struct);
			return true;
		}

		return false;
	}

	return FTBDebugPropertyLibrary::DrawStructProperties(InScriptStruct, InStructMemory, bReadOnly);
}

bool FTBDebugWidgetLibrary::HasStructDataView(const UScriptStruct* InScriptStruct)
{
	if (!IsValid(InScriptStruct))
	{
		return false;
	}

	return InScriptStruct == FRuntimeFloatCurve::StaticStruct() || InScriptStruct == FRuntimeVectorCurve::StaticStruct();
}

int32 FTBDebugWidgetLibrary::GetStructDataViewRows(const UScriptStruct* InScriptStruct, const void* InStructMemory)
{
	constexpr int32 NumCurveRows = 8;

	if (InStructMemory && InScriptStruct == FRuntimeFloatCurve::StaticStruct())
	{
		const FRichCurve* const Curve = static_cast<const FRuntimeFloatCurve*>(InStructMemory)->GetRichCurveConst();
		return Curve && Curve->GetNumKeys() > 0 ? NumCurveRows : 1;
	}

	if (InStructMemory && InScriptStruct == FRuntimeVectorCurve::StaticStruct())
	{
		return FTBDebugUtils::HasCurveKeys(*static_cast<const FRuntimeVectorCurve*>(InStructMemory)) ? NumCurveRows : 1;
	}

	return 1;
}

void FTBDebugWidgetLibrary::DrawStructDataView(const UScriptStruct* InScriptStruct, const void* InStructMemory, const ImVec2& InSize)
{
	if (!InScriptStruct || !InStructMemory)
	{
		ImGui::TextDisabled("Invalid struct");
		return;
	}

	if (InScriptStruct == FRuntimeFloatCurve::StaticStruct())
	{
		DrawRuntimeFloatCurve(*static_cast<const FRuntimeFloatCurve*>(InStructMemory), InSize);
	}
	else if (InScriptStruct == FRuntimeVectorCurve::StaticStruct())
	{
		DrawRuntimeVectorCurve(*static_cast<const FRuntimeVectorCurve*>(InStructMemory), InSize);
	}
}

void FTBDebugWidgetLibrary::DrawRuntimeFloatCurve(const FRuntimeFloatCurve& InCurve, const ImVec2& InSize)
{
	const FRichCurve* const Curve = InCurve.GetRichCurveConst();
	if (!Curve || Curve->GetNumKeys() == 0)
	{
		ImGui::AlignTextToTreeNode();
		ImGui::AlignTextToFramePadding();
		ImGui::TextDisabled("Curve has no keys...");
		return;
	}
	
	IMGUI_ID_SCOPE(&InCurve);
	
	ImPlot::PushStyleVar(ImPlotStyleVar_FitPadding, ImVec2(0.2f, 0.2f));
	
	if (ImPlot::BeginPlot("##RuntimeFloatCurve", InSize, ImPlotFlags_NoTitle | ImPlotFlags_NoLegend | ImPlotFlags_NoMenus | ImPlotFlags_NoBoxSelect))
	{
		ImPlot::SetupAxes(nullptr, nullptr);
		FTBDebugUtils::PlotCurve("Curve", *Curve);
		ImPlot::EndPlot();
	}
	
	ImPlot::PopStyleVar();
}

void FTBDebugWidgetLibrary::DrawRuntimeVectorCurve(const FRuntimeVectorCurve& InCurve, const ImVec2& InSize)
{
	if (!FTBDebugUtils::HasCurveKeys(InCurve))
	{
		ImGui::AlignTextToTreeNode();
		ImGui::AlignTextToFramePadding();
		ImGui::TextDisabled("Curve has no keys...");
		return;
	}
	
	IMGUI_ID_SCOPE(&InCurve);
	
	ImPlot::PushStyleVar(ImPlotStyleVar_FitPadding, ImVec2(0.2f, 0.2f));
	
	if (ImPlot::BeginPlot("##RuntimeVectorCurve", InSize, ImPlotFlags_NoTitle | ImPlotFlags_NoMenus | ImPlotFlags_NoBoxSelect))
	{
		ImPlot::SetupAxes(nullptr, nullptr);
		ImPlot::SetupLegend(ImPlotLocation_NorthWest, ImPlotLegendFlags_Horizontal);

		// Use the same axis colors as the editor.
		const TPair<FString, FColor> Axes[3] = { { "X", FColor(230, 80, 80) }, { "Y", FColor(110, 200, 90) }, { "Z", FColor(80, 140, 240) } };
		for (int32 i = 0; i < 3; ++i)
		{
			if (const FRichCurve* const Curve = InCurve.GetRichCurveConst(i))
			{
				FTBDebugUtils::PlotCurve(Axes[i].Key, *Curve, Axes[i].Value);
			}
		}

		ImPlot::EndPlot();
	}
	
	ImPlot::PopStyleVar();
}

bool FTBDebugWidgetLibrary::DrawStructInTree(const UScriptStruct* InScriptStruct, void* InStructMemory, bool bReadOnly)
{
	if (!InScriptStruct || !InStructMemory)
	{
		ImGui::TextDisabled("Invalid struct");
		return false;
	}
	
	const FString StructName = InScriptStruct->GetStructCPPName();
	const bool bViewingStruct = ImGui::TreeNode(TCHAR_TO_UTF8(*StructName));
	bool bModified = false;
	
	if (ImGui::BeginPopupContextItem())
	{
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

			if (ImGui::Selectable("Clear Value") && !bReadOnly)
			{
				InScriptStruct->ClearScriptStruct(InStructMemory);
				bModified = true;
			}
		}

		ImGui::EndPopup();
	}
	
	if (bViewingStruct)
	{
		if (!bModified)
		{
			bModified |= DrawStruct(InScriptStruct, InStructMemory, bReadOnly);
		}
		
		ImGui::TreePop();
	}
	
	return bModified;
}

bool FTBDebugWidgetLibrary::DrawInstancedStruct(FInstancedStruct* InStructData, bool bReadOnly)
{
	if (!InStructData || !InStructData->IsValid())
	{
		ImGui::TextDisabled("Empty struct...");
		return false;
	}
	
	return DrawStruct(InStructData->GetScriptStruct(), InStructData->GetMutableMemory(), bReadOnly);
}

void FTBDebugWidgetLibrary::DrawFunction(UFunction* InFunction, UObject* InObject, bool bReadOnly)
{
	if (!IsValid(InFunction))
	{
		ImGui::TextDisabled("Invalid function!");
		return;
	}

	const FString FunctionString = FTBDebugLibrary::GetFunctionString(InFunction);
	
	// Make the button see-through so it looks like text until it's hovered.
	if (ImGui::TextButton(TCHAR_TO_UTF8(*FunctionString)))
	{
		FTBDebugLibrary::OpenFunctionWindow(InObject, InFunction);
	}
	
	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Open Owner"))
		{
			FTBDebugLibrary::OpenObjectWindow(InObject, bReadOnly);
		}
		
		if (ImGui::Selectable("Copy"))
		{
			FPlatformApplicationMisc::ClipboardCopy(*FunctionString);
		}
			
		ImGui::EndPopup();
	}

	ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*FunctionString));
}

void FTBDebugWidgetLibrary::DrawFunctionPanel(UFunction* InFunction, void* InFunctionParams)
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

	if (!InputProperties.IsEmpty())
	{
		ImGui::SeparatorText("Input");
			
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
				ImGui::Text(TCHAR_TO_UTF8(*Property->GetName()));
				
				ImGui::TableNextColumn();
				ImGui::Text(TCHAR_TO_UTF8(*Property->GetCPPType()));
	
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				FTBDebugPropertyLibrary::DrawProperty(Property, InFunctionParams, nullptr, false);
			}
			
			ImGui::EndTable();
		}
		
		ImGui::Spacing();
	}
	
	if (!OutputProperties.IsEmpty())
	{
		ImGui::SeparatorText("Output");
		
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
				ImGui::Text(TCHAR_TO_UTF8(*Property->GetName()));
	
				ImGui::TableNextColumn();
				ImGui::Text(TCHAR_TO_UTF8(*Property->GetCPPType()));
	
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				FTBDebugPropertyLibrary::DrawProperty(Property, InFunctionParams, nullptr, true);
			}
			
			ImGui::EndTable();
		}
	}
}

void FTBDebugWidgetLibrary::DrawFunctionsTable(UObject* InObject, const FString& InSearchString, bool bAsTreeNodes, bool bReadOnly)
{
	TArray<UFunction*> Functions = FTBDebugLibrary::GetFunctions(InObject, InSearchString);
	if (Functions.IsEmpty())
	{
		ImGui::Text("No UFunctions found...");
		return;
	}
	
	DrawFunctionsTable(InObject, Functions, bAsTreeNodes, bReadOnly);
}

void FTBDebugWidgetLibrary::DrawFunctionsTable(UObject* InObject, const TArray<UFunction*>& InFunctions, bool bAsTreeNodes, bool bReadOnly)
{
	if (!IsValid(InObject))
	{
		ImGui::Text("Null object...");
		return;
	}

	// We can't do anything with the functions when read-only, so just list them.
	if (bReadOnly)
	{
		if (ImGui::BeginTable("##ReadOnlyFunctionsTable", 1, ImGuiTableFlags_BordersInnerH))
		{
			ImGuiListClipper Clipper;
			Clipper.Begin(InFunctions.Num());
			while (Clipper.Step())
			{
				for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
				{
					ImGui::TableNextRowFirstColumn();
					ImGui::AlignTextToFramePadding();
					ImGui::TextSelectable("%s", TCHAR_TO_UTF8(*FTBDebugLibrary::GetFunctionString(InFunctions[i])));
				}
			}

			ImGui::EndTable();
		}

		return;
	}
	
	if (ImGui::BeginTable("##FunctionsTable", bAsTreeNodes ? 1 : 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_BordersInnerH 
			| ImGuiTableFlags_BordersInnerV))
	{
		if (bAsTreeNodes)
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
		}
		else
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 1.0f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
		}

		// We can't use the list clipper for tree nodes, as they have different heights when open.
		if (bAsTreeNodes)
		{
			FTBDebugDataRegistry& DataRegistry = FTBDebugLibrary::GetDataRegistry();
			for (UFunction* const Function : InFunctions)
			{
				ImGui::Spacing();
				ImGui::TableNextRowFirstColumn();
				ImGui::Spacing();
				
				if (!IsValid(Function))
				{
					ImGui::Text("Invalid UFunction");
					continue;
				}

				IMGUI_ID_SCOPE(Function);

				// If the row is closed and off screen, skip drawing it and leave an empty space of the same height.
				// This isn't as cheap as clipping but we cannot do that here since we don't know the height of the function panel before hand.
				const ImVec2 RowSize(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeight());
				const bool bWasNodeOpen = ImGui::GetStateStorage()->GetBool(ImGui::GetID("##FunctionNode"));
				if (!bWasNodeOpen && !ImGui::IsRectVisible(RowSize))
				{
					ImGui::Dummy(RowSize);
					continue;
				}

				const ImGuiID ParamsID = ImGui::GetID("##FunctionParams");
				const bool bNodeOpen = ImGui::TreeNodeEx("##FunctionNode", ImGuiTreeNodeFlags_SpanAvailWidth, "%s",
						TCHAR_TO_UTF8(*FTBDebugLibrary::GetFunctionString(Function)));

				if (ImGui::BeginPopupContextItem())
				{
					if (ImGui::MenuItem("Open"))
					{
						FTBDebugLibrary::OpenFunctionWindow(InObject, Function);
					}

					if (ImGui::MenuItem("Reset Parameters"))
					{
						DataRegistry.RemoveData(ParamsID);
					}

					ImGui::EndPopup();
				}

				if (!bNodeOpen)
				{
					DataRegistry.RemoveData(ParamsID);
					continue;
				}
				
				IMGUI_UNINDENT_SCOPE();

				FTBDebugFunctionParams& FunctionParams = DataRegistry.FindOrAddData<FTBDebugFunctionParams>(ParamsID);
				uint8* const ParamsMemory = FunctionParams.FindOrAddMemory(Function);
				DrawFunctionPanel(Function, ParamsMemory);

				if (ImGui::Button("Execute Function", ImVec2(ImGui::GetContentRegionAvail().x, 0.0f)))
				{
					InObject->ProcessEvent(Function, ParamsMemory);
				}
				
				ImGui::TreePop();
			}
		}
		else
		{
			ImGuiListClipper Clipper;
			Clipper.Begin(InFunctions.Num());
			while (Clipper.Step())
			{
				for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
				{
					ImGui::TableNextRowFirstColumn();
					
					UFunction* const Function = InFunctions[i];
					if (!IsValid(Function))
					{
						ImGui::Text("Invalid UFunction");
						continue;
					}
					
					ImGui::TextAligned(TCHAR_TO_UTF8(*FTBDebugLibrary::GetFunctionString(Function)));
					ImGui::TableNextColumn();

					{
						IMGUI_ID_SCOPE(i);
						if (ImGui::Button("Open"))
						{
							FTBDebugLibrary::OpenFunctionWindow(InObject, Function);
						}
					}
				}
			}
		}
		
		ImGui::EndTable();
	}
}

bool FTBDebugWidgetLibrary::DrawReadOnlyButton(bool& bReadOnly)
{
	ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(bReadOnly ? ImGuiCol_TextDisabled : ImGuiCol_Text));
	const bool bPressed = ImGui::Button(ICON_FA_PEN_TO_SQUARE "###ReadOnly", ImVec2(ImGui::GetFrameHeight(), 0.0f));
	ImGui::PopStyleColor();
	ImGui::HoveredTooltip("%s", bReadOnly ? "Read only. Press to edit the values in memory." : "Read and write. Press to only view the values.");
	
	if (bPressed)
	{
		bReadOnly = !bReadOnly;
	}
	
	return bPressed;
}

void FTBDebugWidgetLibrary::DrawListControls(int32 InNumElements, bool& bAddedElement, bool& bRemovedAllElements, bool bReadOnly)
{
	bAddedElement = false;
	bRemovedAllElements = false;
	
	ImGui::PushStyleVarY(ImGuiStyleVar_CellPadding, 0.0f);
	{
		if (ImGui::BeginTable("##ListControlsTable", 3, ImGuiTableFlags_SizingStretchSame))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);

			{
				IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

				ImGui::TableNextRowFirstColumn();
				ImGui::TextAligned("%i Elements", InNumElements);

				ImGui::TableNextColumn();
				if (ImGui::TextButton(ICON_FA_CIRCLE_PLUS))
				{
					bAddedElement = true;
				}
				ImGui::HoveredTooltip("Add an item to the list.");

				ImGui::TableNextColumn();
				if (ImGui::TextButton(ICON_FA_TRASH_CAN))
				{
					bRemovedAllElements = true;
				}
				ImGui::HoveredTooltip("Remove all items from the list.");
			}
			
			ImGui::EndTable();
		}
	}
	ImGui::PopStyleVar();
}

bool FTBDebugWidgetLibrary::DrawArrayControls(FScriptArrayHelper& InArrayHelper, bool bReadOnly)
{
	bool bAddedElement, bRemovedAllElements = false;
	DrawListControls(InArrayHelper.Num(), bAddedElement, bRemovedAllElements, bReadOnly);
	if (bAddedElement)
	{
		InArrayHelper.AddValue();
	}
	
	if (bRemovedAllElements)
	{
		InArrayHelper.EmptyValues();
	}

	return bAddedElement || bRemovedAllElements;
}

bool FTBDebugWidgetLibrary::DrawSetControls(FScriptSetHelper& InSetHelper, bool bReadOnly)
{
	bool bAddedElement, bRemovedAllElements = false;
	DrawListControls(InSetHelper.Num(), bAddedElement, bRemovedAllElements, bReadOnly);
	if (bAddedElement)
	{
		InSetHelper.AddDefaultValue_Invalid_NeedsRehash();
		InSetHelper.Rehash();
	}
	
	if (bRemovedAllElements)
	{
		InSetHelper.EmptyElements();
	}

	return bAddedElement || bRemovedAllElements;
}

bool FTBDebugWidgetLibrary::DrawMapControls(FScriptMapHelper& InMapHelper, bool bReadOnly)
{
	bool bAddedElement, bRemovedAllElements = false;
	DrawListControls(InMapHelper.Num(), bAddedElement, bRemovedAllElements, bReadOnly);
	if (bAddedElement)
	{
		InMapHelper.AddDefaultValue_Invalid_NeedsRehash();
		InMapHelper.Rehash();
	}

	if (bRemovedAllElements)
	{
		InMapHelper.EmptyValues();
	}

	return bAddedElement || bRemovedAllElements;
}

bool FTBDebugWidgetLibrary::DrawStringComboBox(FString& OutStringValue, const TArray<FString>& InStrings)
{
	bool bModified = false;

	const char* ComboID = "##StringCombo";
	
	FTBDebugWidget_FilterCombo& StringCombo = FTBDebugLibrary::GetDataRegistry().FindOrAddRawData<FTBDebugWidget_FilterCombo>(ImGui::GetID(ComboID));
	StringCombo.MinWidth = 300.0f;

	if (StringCombo.Begin(ComboID, TCHAR_TO_UTF8(*OutStringValue)))
	{
		TArray<FString> FilteredStrings;
		const FString SearchString = StringCombo.GetSearchFilter();
		if (FText::FromString(SearchString).IsEmptyOrWhitespace())
		{
			FilteredStrings = InStrings;
		}
		else
		{
			for (const FString& String : InStrings)
			{
				if (String.Contains(SearchString))
				{
					FilteredStrings.Add(String);
				}
			}
		}
		
		ImGuiListClipper Clipper;
		Clipper.Begin(FilteredStrings.Num());
		while (Clipper.Step())
		{
			for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
			{
				const FString& String = FilteredStrings[i];
				if (ImGui::Selectable(TCHAR_TO_UTF8(*String), String == OutStringValue))
				{
					OutStringValue = String;
					bModified = true;
					ImGui::CloseCurrentPopup();
				}
				
				ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*String));
			}
		}
		
		StringCombo.End();
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Copy"))
		{
			FPlatformApplicationMisc::ClipboardCopy(*OutStringValue);
		}

		if (ImGui::Selectable("Clear Value"))
		{
			OutStringValue = "";
			bModified = true;
		}
				
		ImGui::EndPopup();
	}

	if (!StringCombo.IsComboOpen())
	{
		FTBDebugLibrary::GetDataRegistry().RemoveRawData(ImGui::GetID(ComboID));
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawNameComboBox(FName& OutNameValue, const TArray<FName>& InNames)
{
	TArray<FString> Strings;
	for (const FName Name : InNames)
	{
		Strings.Add(Name.ToString());
	}

	FString ValueAsString = OutNameValue.ToString();
	const bool bModified = DrawStringComboBox(ValueAsString, Strings);
	if (bModified)
	{
		OutNameValue = FName(ValueAsString);
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawObjectComboBox(UObject*& OutObjectValue, const TArray<UObject*>& InObjects, const ETBNameContextLevel InNameContext)
{
	bool bModified = false;
	const char* ComboID = "##ObjectComboByType";
	const FString SelectedObjectName = FTBDebugLibrary::GetObjectNameWithContext(OutObjectValue, InNameContext);

	FTBDebugWidget_FilterCombo& ObjectCombo = FTBDebugLibrary::GetDataRegistry().FindOrAddRawData<FTBDebugWidget_FilterCombo>(ImGui::GetID(ComboID));
	ObjectCombo.MinWidth = 300.0f;
	
	if (ObjectCombo.Begin(ComboID, TCHAR_TO_UTF8(*SelectedObjectName)))
	{
		const FString SelectedObjectPath = IsValid(OutObjectValue) ? OutObjectValue->GetFullName() : "None";
		
		ImGuiListClipper Clipper;
		Clipper.Begin(InObjects.Num());
		while (Clipper.Step())
		{
			for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
			{
				UObject* const Object = InObjects[i];
				if (!IsValid(Object))
				{
					ImGui::TextDisabled("Invalid Object!");
					continue;
				}

				const FString ObjectName = FTBDebugLibrary::GetObjectNameWithContext(Object, InNameContext);
				const FString ObjectPath = Object->GetFullName();

				{
					IMGUI_ID_SCOPE(i);
					if (ImGui::Selectable(TCHAR_TO_UTF8(*ObjectName), Object->GetFullName() == SelectedObjectPath))
					{
						OutObjectValue = Object;
						bModified = true;
						ImGui::CloseCurrentPopup();
					}
				}

				if (ImGui::IsItemHovered())
				{
					if (const UWorld* const ObjectWorld = GetValid(Object->GetWorld()))
					{
						if (ObjectWorld->IsGameWorld())
						{
							FTBDebugDrawLibrary::TryDrawObjectBounds(Object, FColor::Blue);
						}
					}
				}

				ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*ObjectPath));
			}
		}
		
		ObjectCombo.End();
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
			bModified = true;
		}
	
		ImGui::EndPopup();
	}

	if (!ObjectCombo.IsComboOpen())
	{
		FTBDebugLibrary::GetDataRegistry().RemoveRawData(ImGui::GetID(ComboID));
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawObjectComboBox(UObject*& OutObjectValue, const FTBDebugObjectFilter& InObjectFilter, const ETBNameContextLevel InNameContext)
{
	bool bModified = false;
	bool bRefreshObjectList = true;
	const char* ComboID = "##ObjectComboByType";
	const FString SelectedObjectName = FTBDebugLibrary::GetObjectNameWithContext(OutObjectValue, InNameContext);
	
	FTBDebugWidget_FilterCombo& ObjectCombo = FTBDebugLibrary::GetDataRegistry().FindOrAddRawData<FTBDebugWidget_FilterCombo>(ImGui::GetID(ComboID));
	ObjectCombo.MinWidth = 300.0f;
	
	if (ObjectCombo.IsComboOpen())
	{
		bRefreshObjectList = false;
	}

	if (ObjectCombo.Begin(ComboID, TCHAR_TO_UTF8(*SelectedObjectName)))
	{
		FTBDebugObjectFilter ObjectFilter = InObjectFilter;
		ObjectFilter.FilterString = ObjectCombo.GetSearchFilter();
		const TArray<UObject*>& ObjectList = FTBDebugLibrary::GetObjects(ObjectFilter, bRefreshObjectList);
		const FString SelectedObjectPath = IsValid(OutObjectValue) ? OutObjectValue->GetFullName() : "None";
		
		ImGuiListClipper Clipper;
		Clipper.Begin(ObjectList.Num());
		while (Clipper.Step())
		{
			for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
			{
				UObject* const Object = ObjectList[i];
				if (!IsValid(Object))
				{
					ImGui::TextDisabled("Invalid Object!");
					continue;
				}

				const FString ObjectName = FTBDebugLibrary::GetObjectNameWithContext(Object, InNameContext);
				const FString ObjectPath = Object->GetFullName();

				{
					IMGUI_ID_SCOPE(i);
					if (ImGui::Selectable(TCHAR_TO_UTF8(*ObjectName), Object->GetFullName() == SelectedObjectPath))
					{
						OutObjectValue = Object;
						bModified = true;
						ImGui::CloseCurrentPopup();
					}
				}
				
				if (ImGui::IsItemHovered())
				{
					if (const UWorld* const ObjectWorld = GetValid(Object->GetWorld()))
					{
						if (ObjectWorld->IsGameWorld())
						{
							FTBDebugDrawLibrary::TryDrawObjectBounds(Object, FColor::Blue);
						}
					}
				}

				ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*ObjectPath));
			}
		}
		
		ObjectCombo.End();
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
		
		// Add quick options for the local player's objects if they match the filter.
		const UClass* const FilterClass = IsValid(InObjectFilter.ClassType) ? InObjectFilter.ClassType.Get() : UObject::StaticClass();
		auto TryDrawSelectLocalObject = [&OutObjectValue, &bModified, FilterClass] (const char* InLabel, UObject* InLocalObject)
		{
			if (!IsValid(InLocalObject) || InLocalObject == OutObjectValue || !InLocalObject->IsA(FilterClass))
			{
				return;
			}
			
			if (ImGui::Selectable(InLabel))
			{
				OutObjectValue = InLocalObject;
				bModified = true;
			}
		};
		
		TryDrawSelectLocalObject("Select My Pawn", FTBDebugLibrary::GetLocalPawn());
		TryDrawSelectLocalObject("Select My Controller", FTBDebugLibrary::GetLocalPlayerController());
		TryDrawSelectLocalObject("Select My Local Player", FTBDebugLibrary::GetLocalPlayer());
		
		if (ImGui::Selectable("Clear Value"))
		{
			OutObjectValue = nullptr;
			bModified = true;
		}
		
		ImGui::EndPopup();
	}

	if (!ObjectCombo.IsComboOpen())
	{
		FTBDebugLibrary::GetDataRegistry().RemoveRawData(ImGui::GetID(ComboID));
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawAssetComboBox(FAssetData& OutAssetValue, const FARFilter& InAssetFilter)
{
	bool bModified = false;
	bool bRefreshAssetList = true;
	const FString SelectedAssetName = OutAssetValue.IsValid() ? OutAssetValue.AssetName.ToString() : "None";
	const FString SelectedAssetPath = OutAssetValue.IsValid() ? OutAssetValue.GetFullName() : "None";
	const char* ComboID = "##AssetCombo";

	FTBDebugWidget_FilterCombo& AssetCombo = FTBDebugLibrary::GetDataRegistry().FindOrAddRawData<FTBDebugWidget_FilterCombo>(ImGui::GetID(ComboID));
	AssetCombo.MinWidth = 300.0f;

	if (AssetCombo.IsComboOpen())
	{
		bRefreshAssetList = false;
	}
	
	if (AssetCombo.Begin(ComboID, TCHAR_TO_UTF8(*SelectedAssetName)))
	{
		const FTBDebugAssetFilter AssetFilter = FTBDebugAssetFilter(InAssetFilter, AssetCombo.GetSearchFilter());
		const TArray<FAssetData>& AssetList = FTBDebugLibrary::GetAssets(AssetFilter, bRefreshAssetList);
		
		ImGuiListClipper Clipper;
		Clipper.Begin(AssetList.Num());
		while (Clipper.Step())
		{
			for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
			{
				const FAssetData& AssetData = AssetList[i];
				const FString AssetName = "[Asset] " + AssetData.AssetName.ToString();

				{
					IMGUI_ID_SCOPE(i);
					if (ImGui::Selectable(TCHAR_TO_UTF8(*AssetName), AssetName == SelectedAssetName))
					{
						OutAssetValue = AssetData;
						bModified = true;
						ImGui::CloseCurrentPopup();
					}
				}
				
				ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*AssetName));
			}
		}
		
		AssetCombo.End();
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (OutAssetValue.IsValid())
		{
			if (ImGui::Selectable("Open Asset"))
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
			bModified = true;
		}
				
		ImGui::EndPopup();
	}
	
	if (!AssetCombo.IsComboOpen())
	{
		FTBDebugLibrary::GetDataRegistry().RemoveRawData(ImGui::GetID(ComboID));
	}

	return bModified;
}

bool FTBDebugWidgetLibrary::DrawClassComboBox(UClass*& OutClassValue, const TArray<UClass*>& InClassTypes)
{
	bool bModified = false;
	const FString SelectedClassName = IsValid(OutClassValue) ? FTBDebugLibrary::GetClassName(OutClassValue) : "None";
	const char* ComboID = "##ClassCombo";
	
	FTBDebugWidget_FilterCombo& ClassCombo = FTBDebugLibrary::GetDataRegistry().FindOrAddRawData<FTBDebugWidget_FilterCombo>(ImGui::GetID(ComboID));
	ClassCombo.MinWidth = 300.0f;
	
	if (ClassCombo.Begin(ComboID, TCHAR_TO_UTF8(*SelectedClassName)))
	{
		ImGuiListClipper Clipper;
		Clipper.Begin(InClassTypes.Num());
		while (Clipper.Step())
		{
			for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
			{
				UClass* const Class = InClassTypes[i];
				if (!IsValid(Class))
				{
					continue;
				}
				
				const FString ClassName = FTBDebugLibrary::GetClassName(Class);

				{
					IMGUI_ID_SCOPE(i);
					if (ImGui::Selectable(TCHAR_TO_UTF8(*ClassName), ClassName == SelectedClassName))
					{
						OutClassValue = Class;
						bModified = true;
						ImGui::CloseCurrentPopup();
					}
				}
				
				ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*ClassName));
			}
		}
		
		ClassCombo.End();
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
			bModified = true;
		}
				
		ImGui::EndPopup();
	}

	if (!ClassCombo.IsComboOpen())
	{
		FTBDebugLibrary::GetDataRegistry().RemoveRawData(ImGui::GetID(ComboID));
	}
	
	return bModified;
}

bool FTBDebugWidgetLibrary::DrawClassComboBox(UClass*& OutClassValue, const TSubclassOf<UObject>& InClassType)
{
	bool bModified = false;
	bool bRefreshClassList = true;
	const FString SelectedClassName = IsValid(OutClassValue) ? FTBDebugLibrary::GetClassName(OutClassValue) : "None";
	const char* ComboID = "##ClassCombo";

	FTBDebugWidget_FilterCombo& ClassCombo = FTBDebugLibrary::GetDataRegistry().FindOrAddRawData<FTBDebugWidget_FilterCombo>(ImGui::GetID(ComboID));
	ClassCombo.MinWidth = 300.0f;

	if (ClassCombo.IsComboOpen())
	{
		bRefreshClassList = false;
	}
	
	if (ClassCombo.Begin(ComboID, TCHAR_TO_UTF8(*SelectedClassName)))
	{
		const FTBDebugObjectFilter ClassFilter = FTBDebugObjectFilter(InClassType, ETBObjectFilterType::All, ClassCombo.GetSearchFilter());
		const TArray<UClass*>& Classes = FTBDebugLibrary::GetClasses(ClassFilter, bRefreshClassList);

		ImGuiListClipper Clipper;
		Clipper.Begin(Classes.Num());
		while (Clipper.Step())
		{
			for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
			{
				UClass* const Class = Classes[i];
				if (!IsValid(Class))
				{
					continue;
				}

				const FString ClassName = FTBDebugLibrary::GetClassName(Class);

				{
					IMGUI_ID_SCOPE(i);
					if (ImGui::Selectable(TCHAR_TO_UTF8(*ClassName), ClassName == SelectedClassName))
					{
						OutClassValue = Class;
						bModified = true;
						ImGui::CloseCurrentPopup();
					}
				}

				ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*ClassName));
			}
		}

		ClassCombo.End();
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
			bModified = true;
		}
				
		ImGui::EndPopup();
	}

	if (!ClassCombo.IsComboOpen())
	{
		FTBDebugLibrary::GetDataRegistry().RemoveRawData(ImGui::GetID(ComboID));
	}
	
	return bModified;
}

bool FTBDebugWidgetLibrary::DrawStructComboBox(const UScriptStruct*& OutStructValue, const UScriptStruct* InBaseStruct)
{
	bool bModified = false;
	const FString SelectedStructName = IsValid(OutStructValue) ? OutStructValue->GetStructCPPName() : "None";
	const char* ComboID = "##StructCombo";

	FTBDebugWidget_FilterCombo& StructCombo = FTBDebugLibrary::GetDataRegistry().FindOrAddRawData<FTBDebugWidget_FilterCombo>(ImGui::GetID(ComboID));
	StructCombo.MinWidth = 300.0f;

	if (StructCombo.Begin(ComboID, TCHAR_TO_UTF8(*SelectedStructName)))
	{
		TArray<const UScriptStruct*> FoundStructs;
		for (TObjectIterator<UScriptStruct> It; It; ++It)
		{
			const UScriptStruct* const Struct = *It;
			if (!IsValid(Struct))
			{
				continue;
			}
			
			if (!InBaseStruct || Struct->IsChildOf(InBaseStruct))
			{
				const FString SearchFilter = StructCombo.GetSearchFilter();
				if (SearchFilter.IsEmpty() || Struct->GetStructCPPName().Contains(SearchFilter))
				{
					FoundStructs.Add(Struct);
				}
			}
		}

		ImGuiListClipper Clipper;
		Clipper.Begin(FoundStructs.Num());
		while (Clipper.Step())
		{
			for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
			{
				const UScriptStruct* const Struct = FoundStructs[i];
				if (!IsValid(Struct))
				{
					continue;
				}

				const FString StructName = Struct->GetStructCPPName();

				{
					IMGUI_ID_SCOPE(i);
					if (ImGui::Selectable(TCHAR_TO_UTF8(*StructName), StructName == SelectedStructName))
					{
						OutStructValue = Struct;
						bModified = true;
						ImGui::CloseCurrentPopup();
					}
				}

				ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*StructName));
			}
		}

		StructCombo.End();
	}
	
	if (ImGui::BeginPopupContextItem())
	{
		if (IsValid(OutStructValue))
		{
			if (ImGui::Selectable("Copy Path"))
			{
				FPlatformApplicationMisc::ClipboardCopy(*OutStructValue->GetFullName());
			}
		}
		
		if (ImGui::Selectable("Clear Value"))
		{
			OutStructValue = nullptr;
			bModified = true;
		}
				
		ImGui::EndPopup();
	}

	if (!StructCombo.IsComboOpen())
	{
		FTBDebugLibrary::GetDataRegistry().RemoveRawData(ImGui::GetID(ComboID));
	}
	
	return bModified;
}

bool FTBDebugWidgetLibrary::DrawEnumComboBox(int64& OutEnumValue, const UEnum* InEnum, bool bDrawMaxValue)
{
	if (!IsValid(InEnum))
	{
		return false;
	}
	
	const FString SelectedValueString = InEnum->GetAuthoredNameStringByValue(OutEnumValue);
	bool bModified = false;
	
	if (ImGui::BeginCombo("##EnumCombo", TCHAR_TO_UTF8(*SelectedValueString)))
	{
		const int32 Num = bDrawMaxValue ? InEnum->NumEnums() : InEnum->NumEnums() - 1;

		ImGuiListClipper Clipper;
		Clipper.Begin(Num);
		while (Clipper.Step())
		{
			for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
			{
				const int64 EnumValueAtIndex = InEnum->GetValueByIndex(i);
				const FString EnumAsString = InEnum->GetAuthoredNameStringByValue(EnumValueAtIndex);
				
				{
					IMGUI_ID_SCOPE(i);
					if (ImGui::Selectable(TCHAR_TO_UTF8(*EnumAsString), SelectedValueString == EnumAsString))
					{
						OutEnumValue = EnumValueAtIndex;
						bModified = true;
					}
				}

#if WITH_METADATA
				const FString TooltipString = InEnum->GetMetaData( TEXT("ToolTip"), i);
				if (!TooltipString.IsEmpty())
				{
					ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*TooltipString));
				}
#endif
			}
		}

		ImGui::EndCombo();
	}
	else
	{
		ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*SelectedValueString));
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Copy"))
		{
			FPlatformApplicationMisc::ClipboardCopy(*InEnum->GetAuthoredNameStringByValue(OutEnumValue));
		}
				
		ImGui::EndPopup();
	}

	return bModified;
}

void FTBDebugWidgetLibrary::DrawEnumText(int64 InEnumValue, const UEnum* InEnum)
{
	if (!IsValid(InEnum))
	{
		return;
	}
	
	ImGui::TextUnformatted(TCHAR_TO_UTF8(*InEnum->GetAuthoredNameStringByValue(InEnumValue)));
}

void FTBDebugWidgetLibrary::DrawGraph(FTBDebugGraph& InGraph, bool bReadOnly)
{
	UTBDebugGraphManager* const GraphManager = FTBDebugLibrary::GetGraphManager();
	if (!IsValid(GraphManager))
	{
		return;
	}

	// Sample the graph here so that it still gathers history while it's drawn, even if it isn't always sampled.
	GraphManager->SampleGraph(InGraph);

	// If the graph is paused, stay at its last sample. Otherwise, end at the current time.
	const double CurrentTime = InGraph.bPaused || InGraph.bExternalSamples ? InGraph.LastSampleTime : FPlatformTime::Seconds() - GStartTime;

	// Push an ID for the graph so that two graphs in one window don't share a table or plot.
	IMGUI_ID_SCOPE(&InGraph);

	int32 RemoveIndex = INDEX_NONE;

	if (InGraph.bShowAverageTable && ImGui::BeginTable("##GraphEntriesTable", 3, ImGuiTableFlags_PadOuterX
			| ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_RowBg))
	{
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("Current", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		ImGui::TableSetupColumn("Average", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		ImGui::TableHeadersRow();

		for (int32 i = 0; i < InGraph.Entries.Num(); ++i)
		{
			constexpr int32 AverageWindow = 100;

			// How often to update the current value in seconds, so that it's steady enough to read.
			constexpr double CurrentValueUpdateInterval = 0.25;

			FTBDebugGraphEntry& Entry = InGraph.Entries[i];

			IMGUI_ID_SCOPE(i);

			ImGui::TableNextRowFirstColumn();
			ImGui::TableRowHighlightOnHovered();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*Entry.DisplayName));

			ImGui::TableNextColumn();

			if (CurrentTime - Entry.CurrentValueTime >= CurrentValueUpdateInterval)
			{
				Entry.bCurrentValueValid = GraphManager->GetGraphEntryValue(Entry, Entry.CurrentValue);
				Entry.CurrentValueTime = CurrentTime;
			}

			if (Entry.bCurrentValueValid)
			{
				ImGui::Text("%.2f %s", Entry.CurrentValue, TCHAR_TO_UTF8(*Entry.Unit));
			}
			else
			{
				ImGui::TextDisabled("Unavailable");
			}

			ImGui::TableNextColumn();
			ImGui::Text("%.2f %s", FTBDebugUtils::ImGuiRingBuffer_GetAverage_Vector2D(Entry.Points, AverageWindow),
				TCHAR_TO_UTF8(*Entry.Unit));

			if (!bReadOnly && ImGui::TableRowBeginPopupContextItem("##GraphEntryMenu"))
			{
				if (ImGui::Selectable("Remove"))
				{
					RemoveIndex = i;
				}

				ImGui::EndPopup();
			}
		}

		ImGui::EndTable();
	}

	if (RemoveIndex != INDEX_NONE)
	{
		InGraph.Entries.RemoveAt(RemoveIndex);
	}

	// ImPlot opens its right-click menu under the plot's own ID, so work out the same ID here.
	const ImGuiID PlotID = ImGui::GetID("##GraphPlot");

	// Add some space above and below so the highest and lowest lines aren't hidden by the edge of the plot.
	ImPlot::PushStyleVar(ImPlotStyleVar_FitPadding, ImVec2(0.0f, 0.1f));
	if (ImPlot::BeginPlot("##GraphPlot", ImVec2(-1, -1), ImPlotFlags_None))
	{
		// Fit the value axis to the samples that are currently shown.
		ImPlot::SetupAxes("##Time", "##Value", ImPlotAxisFlags_NoLabel,
			ImPlotAxisFlags_NoLabel | ImPlotAxisFlags_AutoFit | ImPlotAxisFlags_RangeFit);
		ImPlot::SetupAxisLimits(ImAxis_X1, CurrentTime - InGraph.HistorySeconds, CurrentTime, ImPlotCond_Always);

		auto GetLineSpec = [GraphManager] (FName InSourceName)
		{
			ImPlotSpec LineSpec;
			const FTBDebugGraphSource* const LineSource = GraphManager->FindGraphSource(InSourceName);
			if (LineSource && LineSource->Color.IsSet())
			{
				LineSpec.LineColor = ImGui::ToImVec4(LineSource->Color.GetValue());
			}

			return LineSpec;
		};

		for (int32 i = 0; i < InGraph.Entries.Num(); ++i)
		{
			FTBDebugGraphEntry& Entry = InGraph.Entries[i];
			if (Entry.Points.Num() == 0)
			{
				continue;
			}

			IMGUI_ID_SCOPE(i);

			const FTBDebugGraphSource* const Source = GraphManager->FindGraphSource(Entry.SourceName);
			if (Source && Source->bEvent)
			{
				// The value is the time of the last event, so a new value means there was another event.
				TArray<double> EventTimes;
				for (int32 PointIdx = 0; PointIdx < Entry.Points.Num(); ++PointIdx)
				{
					const double EventTime = Entry.Points.GetElement((Entry.Points.GetOldestIndex() + PointIdx) % Entry.Points.Num()).Y;
					if (EventTime > 0.0 && (EventTimes.IsEmpty() || EventTimes.Last() != EventTime))
					{
						EventTimes.Add(EventTime);
					}
				}

				ImPlot::PlotInfLines(TCHAR_TO_UTF8(*Entry.DisplayName), EventTimes.GetData(), EventTimes.Num(), GetLineSpec(Entry.SourceName));
				continue;
			}

			ImPlot::PlotLineG(TCHAR_TO_UTF8(*Entry.DisplayName), FTBDebugUtils::ImGuiRingBuffer_PlotPointGetter_Vector2D,
				&Entry.Points, Entry.Points.Num(), GetLineSpec(Entry.SourceName));
		}

		// ImPlot ignores scrolling while Ctrl is held, so we use that to scale the history shown.
		const ImGuiIO& IO = ImGui::GetIO();
		if (ImPlot::IsPlotHovered() && IO.KeyCtrl && IO.MouseWheel != 0.0f)
		{
			constexpr float ZoomRate = 0.1f;
			InGraph.HistorySeconds = FMath::Clamp(InGraph.HistorySeconds * (1.0f - IO.MouseWheel * ZoomRate), 1.0f, InGraph.MaxHistorySeconds);
		}

		ImPlot::EndPlot();

		ImGui::PushOverrideID(PlotID);
		if (ImGui::BeginPopup("##PlotContext"))
		{
			// Add our own options to the end of the plot's right-click menu.
			
			ImGui::Separator();
			if (ImGui::BeginMenu("View"))
			{
				if (ImGui::BeginTable("##GraphViewTable", 2, ImGuiTableFlags_SizingFixedFit))
				{
					// Start a row with the option's name, ready for its value to be drawn next.
					auto BeginOptionRow = [] (const char* InName)
					{
						ImGui::TableNextRowFirstColumn();
						ImGui::AlignTextToFramePadding();
						ImGui::TextUnformatted(InName);

						ImGui::TableNextColumn();
						ImGui::SetNextItemWidth(100.0f);
					};

					BeginOptionRow("History (s)");
					ImGui::DragFloat("##HistorySeconds", &InGraph.HistorySeconds, 0.1f, 1.0f, InGraph.MaxHistorySeconds, "%.1f");

					if (!InGraph.bExternalSamples)
					{
						BeginOptionRow("Sample Interval (s)");
						ImGui::DragFloat("##SampleInterval", &InGraph.SampleInterval, 0.01f, 0.0f, 5.0f, "%.2f");
						ImGui::HoveredTooltip("Seconds between samples. Zero samples every frame.");

						BeginOptionRow("Samples");
						ImGui::DragInt("##MaxSamples", &InGraph.MaxSamples, 16.0f, 256, 65536, "%d", ImGuiSliderFlags_AlwaysClamp);
						ImGui::HoveredTooltip("How many samples each line keeps. More lets a longer history be shown.");
					}

					ImGui::EndTable();
				}
				
				if (!InGraph.bExternalSamples)
				{
					// Graphs that are drawn by name can't be saved, so they can't be set to always sample either.
					if (!bReadOnly)
					{
						ImGui::AlignTextToFramePadding();
						ImGui::MenuItem("Always Sample", nullptr, &InGraph.bAlwaysSample);
						ImGui::HoveredTooltip("Keep sampling while no window shows the graph. Applies once the graph is saved.");
					}
				
					ImGui::AlignTextToFramePadding();
					ImGui::MenuItem("Show Average Table", nullptr, &InGraph.bShowAverageTable);
					ImGui::HoveredTooltip(bReadOnly ? "Show each line's current and average value."
							: "Show each line's current and average value. Right-click a row to remove its line.");
				}

				ImGui::EndMenu();
			}
			
			if (!InGraph.bExternalSamples)
			{
				ImGui::Separator();
				ImGui::MenuItem("Pause", nullptr, &InGraph.bPaused);

				if (ImGui::MenuItem("Clear"))
				{
					UTBDebugGraphManager::ClearGraph(InGraph);
				}

				ImGui::HoveredTooltip("Remove all samples.");

				if (ImGui::MenuItem("Export CSV"))
				{
					FString FilePath;
					if (UTBDebugGraphManager::ExportGraph(InGraph, FilePath))
					{
						FPlatformProcess::ExploreFolder(*FilePath);
					}
				}

				ImGui::HoveredTooltip("Write the samples every line has kept to a CSV file in Saved/TBDebug/Graphs.");
			}

			ImGui::EndPopup();
		}

		ImGui::PopID();
	}

	ImPlot::PopStyleVar();
}

void FTBDebugWidgetLibrary::DrawGraph(FName InGraphName)
{
	UTBDebugGraphManager* const GraphManager = FTBDebugLibrary::GetGraphManager();
	if (!IsValid(GraphManager))
	{
		return;
	}

	const TSharedPtr<FTBDebugGraph> Graph = GraphManager->FindOrLoadGraph(InGraphName);
	if (!Graph.IsValid())
	{
		ImGui::TextDisabled("No graph named %s!", TCHAR_TO_UTF8(*InGraphName.ToString()));
		return;
	}

	DrawGraph(*Graph, true);
}

void FTBDebugWidgetLibrary::DrawSceneCapture(USceneCaptureComponent2D* InSceneCapture, const ImVec2& InSize, float InRenderScale)
{
	UTextureRenderTarget2D* const RenderTarget = IsValid(InSceneCapture) ? InSceneCapture->TextureTarget.Get() : nullptr;
	if (!IsValid(RenderTarget) || InSize.x <= 0.0f || InSize.y <= 0.0f)
	{
		return;
	}

	const int32 TargetSizeX = FMath::Max(FMath::RoundToInt32(InSize.x * InRenderScale), 1);
	const int32 TargetSizeY = FMath::Max(FMath::RoundToInt32(InSize.y * InRenderScale), 1);
	if (RenderTarget->SizeX != TargetSizeX || RenderTarget->SizeY != TargetSizeY)
	{
		RenderTarget->ResizeTarget(TargetSizeX, TargetSizeY);
		InSceneCapture->CaptureScene();
	}
	else
	{
		InSceneCapture->CaptureSceneDeferred();
	}

	ImGui::Image(ImTextureRef(RenderTarget), InSize);
}

void FTBDebugWidgetLibrary::DrawPawnMarker(const APawn* InPawn, const FVector2D& InPosition, bool bDrawName)
{
	if (!IsValid(InPawn))
	{
		return;
	}

	// Change the color of the marker depending on who owns the pawn.
	FColor PawnColor = FColor(150, 170, 200);
	if (InPawn == FTBDebugLibrary::GetLocalPawn())
	{
		PawnColor = FColor(80, 230, 100);
	}
	else if (InPawn->IsPlayerControlled())
	{
		PawnColor = FColor(255, 190, 60);
	}

	const ImU32 MarkerColor = ImGui::ToImU32(PawnColor);
	const ImVec2 MarkerPosition = InPosition;
	const float Yaw = FMath::DegreesToRadians(static_cast<float>(InPawn->GetActorRotation().Yaw));
	const ImVec2 FacingEnd(MarkerPosition.x + FMath::Sin(Yaw) * 14.0f, MarkerPosition.y - FMath::Cos(Yaw) * 14.0f);

	ImDrawList* const DrawList = ImGui::GetWindowDrawList();
	DrawList->AddLine(MarkerPosition, FacingEnd, MarkerColor, 2.0f);
	DrawList->AddCircleFilled(MarkerPosition, 5.0f, MarkerColor);
	DrawList->AddCircle(MarkerPosition, 5.0f, IM_COL32(0, 0, 0, 200), 0, 1.5f);

	if (bDrawName)
	{
		const APlayerState* const PlayerState = InPawn->GetPlayerState();
		const FString MarkerName = IsValid(PlayerState) ? PlayerState->GetPlayerName() : InPawn->GetName();
		DrawList->AddText(ImVec2(MarkerPosition.x + 8.0f, MarkerPosition.y - ImGui::GetTextLineHeight() * 0.5f), MarkerColor, TCHAR_TO_UTF8(*MarkerName));
	}
}
