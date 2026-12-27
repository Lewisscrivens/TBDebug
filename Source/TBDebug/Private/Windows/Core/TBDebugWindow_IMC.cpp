// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Core/TBDebugWindow_IMC.h"

#include <AssetRegistry/ARFilter.h>
#include <AssetRegistry/AssetData.h>
#include <GameFramework/PlayerController.h>
#include <HAL/PlatformApplicationMisc.h>
#include <UObject/UObjectIterator.h>

#if WITH_ENHANCED_INPUT
#include <EnhancedActionKeyMapping.h>
#include <EnhancedInputComponent.h>
#include <EnhancedInputLibrary.h>
#include <EnhancedInputSubsystems.h>
#include <EnhancedPlayerInput.h>
#include <InputAction.h>
#include <InputMappingContext.h>
#include <InputModifiers.h>
#include <InputTriggers.h>
#endif

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugPropertyLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Managers/TBDebugInputManager.h"
#include "Utils/TBDebugUtils.h"

#if WITH_ENHANCED_INPUT
/// @brief Draw an icon button for a mapping row.
static bool DrawMappingButton(const char* InIcon, const char* InTooltip)
{
	const bool bPressed = ImGui::Button(InIcon, ImVec2(ImGui::GetFrameHeight(), 0.0f));
	ImGui::HoveredTooltip("%s", InTooltip);
	return bPressed;
}

/// @brief Draw the triggers or modifiers of a mapping, where each can be changed, edited or removed.
/// @returns True if any of them were edited, false otherwise.
template<typename T>
static bool DrawMappingObjects(const char* InLabel, TArray<TObjectPtr<T>>& InObjects, UObject* InOuter, bool bReadOnly)
{
	bool bModified = false;

	IMGUI_ID_SCOPE(InLabel);

	ImGui::TableNextRowFirstColumn();
	const bool bOpen = ImGui::TreeNodeEx("##Objects", ImGuiTreeNodeFlags_FramePadding, "%s", InLabel);

	ImGui::TableNextColumn();

	bool bAddedObject = false;
	bool bRemovedAllObjects = false;
	FTBDebugWidgetLibrary::DrawListControls(InObjects.Num(), bAddedObject, bRemovedAllObjects, bReadOnly);
	if (bAddedObject)
	{
		// Add an empty entry. We don't need to rebuild the mappings until its type has been picked.
		InObjects.Add(nullptr);
	}

	if (bRemovedAllObjects)
	{
		InObjects.Empty();
		bModified = true;
	}

	if (!bOpen)
	{
		return bModified;
	}

	int32 RemovedIndex = INDEX_NONE;
	for (int32 i = 0; i < InObjects.Num(); ++i)
	{
		IMGUI_ID_SCOPE(i);

		ImGui::TableNextRowFirstColumn();
		const bool bObjectOpen = ImGui::TreeNodeEx("##Object", ImGuiTreeNodeFlags_FramePadding, "[%d]", i);

		ImGui::TableNextColumn();

		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

			UClass* ObjectClass = IsValid(InObjects[i]) ? InObjects[i]->GetClass() : nullptr;
			ImGui::SetNextItemWidth(FMath::Max(ImGui::GetContentRegionAvail().x - ImGui::GetFrameHeightWithSpacing(), 1.0f));
			if (FTBDebugWidgetLibrary::DrawClassComboBox(ObjectClass, T::StaticClass()) && IsValid(ObjectClass) && !ObjectClass->HasAnyClassFlags(CLASS_Abstract))
			{
				InObjects[i] = NewObject<T>(InOuter, ObjectClass);
				bModified = true;
			}

			ImGui::SameLine();
			if (DrawMappingButton(ICON_FA_TRASH_CAN "###Remove", "Remove"))
			{
				RemovedIndex = i;
			}
		}

		if (!bObjectOpen)
		{
			continue;
		}

		T* const Object = InObjects[i];
		if (IsValid(Object))
		{
			for (TFieldIterator<FProperty> PropertyIt(Object->GetClass()); PropertyIt; ++PropertyIt)
			{
				const FProperty* const Property = *PropertyIt;
				if (!Property->HasAnyPropertyFlags(CPF_Edit))
				{
					continue;
				}

				IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*Property->GetName()));

				ImGui::TableNextRowFirstColumn();
				ImGui::AlignTextToTreeNode();
				ImGui::TextAligned("%s", TCHAR_TO_UTF8(*FName::NameToDisplayString(Property->GetName(), Property->IsA<FBoolProperty>())));
				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				bModified |= FTBDebugPropertyLibrary::DrawProperty(Property, Object, Object, bReadOnly || Property->HasAnyPropertyFlags(CPF_EditConst));
			}
		}

		ImGui::TreePop();
	}

	if (RemovedIndex != INDEX_NONE)
	{
		InObjects.RemoveAt(RemovedIndex);
		bModified = true;
	}

	ImGui::TreePop();
	return bModified;
}

/// @brief Draw everything the local player has bound to an action as rows of a two column table.
static void DrawActionBindings(const UInputAction* InAction, bool bReadOnly)
{
	UTBDebugInputManager::ForEachActionBinding(FTBDebugLibrary::GetLocalPlayerController(), InAction, [bReadOnly] (const FEnhancedInputActionEventBinding& InBinding)
	{
		UObject* const BoundObject = InBinding.GetUObject();
		UFunction* const BoundFunction = UTBDebugInputManager::FindBoundFunction(InBinding);
		const FString BoundPath = IsValid(BoundFunction) ? BoundFunction->GetPathName() : GetPathNameSafe(BoundObject);

		IMGUI_ID_SCOPE(static_cast<int32>(InBinding.GetHandle()));

		ImGui::TableNextRowFirstColumn();
		const bool bOpen = ImGui::TreeNodeEx("##Binding", ImGuiTreeNodeFlags_FramePadding, "Bound To");
		if (IsValid(BoundObject) && ImGui::BeginPopupContextItem())
		{
			if (ImGui::Selectable("Open Owner"))
			{
				FTBDebugLibrary::OpenObjectWindow(BoundObject, bReadOnly);
			}

			if (ImGui::Selectable("Copy Path"))
			{
				FPlatformApplicationMisc::ClipboardCopy(*BoundPath);
			}

			ImGui::EndPopup();
		}

		ImGui::TableNextColumn();
		FTBDebugWidgetLibrary::DrawObjectButton(BoundObject, bReadOnly);

		if (!bOpen)
		{
			return;
		}

		if (IsValid(BoundFunction))
		{
			FTBDebugWidgetLibrary::BeginDetailsRow("Function", true);
			FTBDebugWidgetLibrary::DrawFunction(BoundFunction, BoundObject, bReadOnly);
		}
		else
		{
			FTBDebugWidgetLibrary::DrawDetailsRow("Function", "Bound in C++", true);
		}

		FTBDebugWidgetLibrary::DrawDetailsRow("Path", BoundPath, true);
		ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*BoundPath));
		FTBDebugWidgetLibrary::DrawDetailsRow("Event Type", InBinding.GetTriggerEvent(), true);

		ImGui::TreePop();
	});
}
#endif

void UTBDebugWindow_IMC::DrawWindowTabs()
{
#if WITH_ENHANCED_INPUT
	UInputMappingContext* const MappingContext = GetTypedObject<UInputMappingContext>();
	if (IsValid(MappingContext) && ImGui::BeginTabItem("Mappings"))
	{
		DrawMappingsTab(MappingContext);
		ImGui::EndTabItem();
	}
#endif

	Super::DrawWindowTabs();
}

UClass* UTBDebugWindow_IMC::GetObjectClassType() const
{
#if WITH_ENHANCED_INPUT
	return UInputMappingContext::StaticClass();
#else
	return nullptr;
#endif
}

#if WITH_ENHANCED_INPUT
void UTBDebugWindow_IMC::DrawMappingsTab(UInputMappingContext* InMappingContext)
{
	if (Keys.IsEmpty())
	{
		EKeys::GetAllKeys(Keys);
		for (const FKey& Key : Keys)
		{
			KeyNames.Add(Key.GetDisplayName().ToString());
		}
	}

	if (!bReadObjectOnly && ImGui::BeginTable("##AddActionTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.45f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.55f);

		FARFilter ActionFilter;
		ActionFilter.ClassPaths.Add(UInputAction::StaticClass()->GetClassPathName());

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Add Action");
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();

		FAssetData AddedAsset;
		if (FTBDebugWidgetLibrary::DrawAssetComboBox(AddedAsset, ActionFilter))
		{
			const UInputAction* const AddedAction = Cast<UInputAction>(AddedAsset.GetAsset());
			if (IsValid(AddedAction))
			{
				InMappingContext->MapKey(AddedAction, FKey());
			}
		}

		ImGui::EndTable();
	}

	ImGui::SeparatorText("Input Actions");

	if (!ImGui::BeginTable("##MappingsTable", 2, FTBDebugUtils::DebugTableFlags | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.45f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.55f);

	bool bModified = false;
	AddedKeyActionWeak = nullptr;
	RemovedActionWeak = nullptr;
	RemovedMappingIndex = INDEX_NONE;

	// Group the keys by their action, the same way the editor does.
	TMap<const UInputAction*, TArray<int32>> ActionMappings;
	const TArray<FEnhancedActionKeyMapping>& Mappings = InMappingContext->GetMappings();
	for (int32 MappingIdx = 0; MappingIdx < Mappings.Num(); ++MappingIdx)
	{
		ActionMappings.FindOrAdd(Mappings[MappingIdx].Action).Add(MappingIdx);
	}

	for (const TPair<const UInputAction*, TArray<int32>>& ActionMapping : ActionMappings)
	{
		const bool bPassesSearch = SearchString.IsEmpty() || GetNameSafe(ActionMapping.Key).Contains(SearchString)
			|| ActionMapping.Value.ContainsByPredicate([this, &Mappings] (int32 InMappingIndex)
			{
				return Mappings[InMappingIndex].Key.GetDisplayName().ToString().Contains(SearchString);
			});

		if (bPassesSearch)
		{
			bModified |= DrawAction(InMappingContext, ActionMapping.Key, ActionMapping.Value);
		}
	}

	ImGui::EndTable();

	// Apply any changes after drawing, as the rows are using the mappings.
	if (RemovedMappingIndex != INDEX_NONE)
	{
		const FEnhancedActionKeyMapping RemovedMapping = InMappingContext->GetMapping(RemovedMappingIndex);
		InMappingContext->UnmapKey(RemovedMapping.Action, RemovedMapping.Key);
	}
	else if (RemovedActionWeak.IsValid())
	{
		InMappingContext->UnmapAllKeysFromAction(RemovedActionWeak.Get());
	}
	else if (AddedKeyActionWeak.IsValid())
	{
		InMappingContext->MapKey(AddedKeyActionWeak.Get(), FKey());
	}

	if (bModified)
	{
		UEnhancedInputLibrary::RequestRebuildControlMappingsUsingContext(InMappingContext);
	}
}

bool UTBDebugWindow_IMC::DrawAction(UInputMappingContext* InMappingContext, const UInputAction* InAction, const TArray<int32>& InMappingIndices)
{
	bool bModified = false;

	IMGUI_ID_SCOPE(InAction);

	ImGui::TableNextRowFirstColumn();
	const bool bOpen = ImGui::TreeNodeEx("##Action", ImGuiTreeNodeFlags_FramePadding, "%s", TCHAR_TO_UTF8(*GetNameSafe(InAction)));

	ImGui::TableNextColumn();
	if (DrawMappingButton(ICON_FA_ARROW_UP_RIGHT_FROM_SQUARE "###OpenAction", ImGui::FormatTemp("Open %s", TCHAR_TO_UTF8(*GetNameSafe(InAction)))))
	{
		FTBDebugLibrary::OpenObjectWindow(const_cast<UInputAction*>(InAction), bReadObjectOnly);
	}

	if (!bReadObjectOnly)
	{
		ImGui::SameLine();
		if (DrawMappingButton(ICON_FA_PLUS "###AddKey", "Add a key"))
		{
			AddedKeyActionWeak = InAction;
		}

		ImGui::SameLine();
		if (DrawMappingButton(ICON_FA_TRASH_CAN "###RemoveAction", "Remove the action and its keys"))
		{
			RemovedActionWeak = InAction;
		}
	}

	if (!bOpen)
	{
		return false;
	}

	for (const int32 MappingIdx : InMappingIndices)
	{
		bModified |= DrawMapping(InMappingContext, MappingIdx);
	}

	DrawActionBindings(InAction, bReadObjectOnly);

	ImGui::TreePop();
	return bModified;
}

bool UTBDebugWindow_IMC::DrawMapping(UInputMappingContext* InMappingContext, int32 InMappingIndex)
{
	FEnhancedActionKeyMapping& Mapping = InMappingContext->GetMapping(InMappingIndex);
	bool bModified = false;

	IMGUI_ID_SCOPE(InMappingIndex);

	FString KeyName = Mapping.Key.GetDisplayName().ToString();

	ImGui::TableNextRowFirstColumn();
	const bool bOpen = ImGui::TreeNodeEx("##Mapping", ImGuiTreeNodeFlags_FramePadding, "%s", TCHAR_TO_UTF8(*KeyName));

	ImGui::TableNextColumn();

	{
		IMGUI_DISABLE_CONDITION_SCOPE(bReadObjectOnly);

		ImGui::SetNextItemWidth(FMath::Max(ImGui::GetContentRegionAvail().x - ImGui::GetFrameHeightWithSpacing(), 1.0f));
		if (FTBDebugWidgetLibrary::DrawStringComboBox(KeyName, KeyNames))
		{
			const int32 KeyIdx = KeyNames.IndexOfByKey(KeyName);
			Mapping.Key = Keys.IsValidIndex(KeyIdx) ? Keys[KeyIdx] : FKey();
			bModified = true;
		}

		ImGui::SameLine();
		if (DrawMappingButton(ICON_FA_TRASH_CAN "###RemoveKey", "Remove the key"))
		{
			RemovedMappingIndex = InMappingIndex;
		}
	}

	if (!bOpen)
	{
		return bModified;
	}

	bModified |= DrawMappingObjects<UInputTrigger>("Triggers", Mapping.Triggers, InMappingContext, bReadObjectOnly);
	bModified |= DrawMappingObjects<UInputModifier>("Modifiers", Mapping.Modifiers, InMappingContext, bReadObjectOnly);

	// This property is protected, so find it by name.
	const FProperty* const SettingBehavior = FindFProperty<FProperty>(FEnhancedActionKeyMapping::StaticStruct(), TEXT("SettingBehavior"));
	if (SettingBehavior)
	{
		ImGui::TableNextRowFirstColumn();
		ImGui::AlignTextToTreeNode();
		ImGui::TextAligned("Setting Behavior");
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		bModified |= FTBDebugPropertyLibrary::DrawProperty(SettingBehavior, &Mapping, InMappingContext, bReadObjectOnly);
	}

	ImGui::TreePop();
	return bModified;
}
#endif

void UTBDebugWindow_InputAction::DrawWindowTabs()
{
#if WITH_ENHANCED_INPUT
	UInputAction* const Action = GetTypedObject<UInputAction>();
	if (IsValid(Action) && ImGui::BeginTabItem("Action"))
	{
		DrawActionTab(Action);
		ImGui::EndTabItem();
	}
#endif

	Super::DrawWindowTabs();
}

UClass* UTBDebugWindow_InputAction::GetObjectClassType() const
{
#if WITH_ENHANCED_INPUT
	return UInputAction::StaticClass();
#else
	return nullptr;
#endif
}

#if WITH_ENHANCED_INPUT
void UTBDebugWindow_InputAction::DrawActionTab(UInputAction* InAction)
{
	if (!ImGui::BeginTable("##ActionTable", 2, FTBDebugUtils::DebugTableFlags | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.45f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.55f);

	UEnhancedInputLocalPlayerSubsystem* const InputSubsystem = UTBDebugInputManager::GetInputSubsystem(FTBDebugLibrary::GetLocalPlayerController());
	const UEnhancedPlayerInput* const PlayerInput = IsValid(InputSubsystem) ? InputSubsystem->GetPlayerInput() : nullptr;
	const FInputActionInstance* const ActionInstance = IsValid(PlayerInput) ? PlayerInput->FindActionInstanceData(InAction) : nullptr;

	FTBDebugWidgetLibrary::BeginDetailsRow("Value Type", true);
	ImGui::SetNextItemSpan();
	bool bModified = FTBDebugWidgetLibrary::DrawObjectPropertyByName(InAction, GET_MEMBER_NAME_CHECKED(UInputAction, ValueType), bReadObjectOnly);

	FTBDebugWidgetLibrary::DrawDetailsRow("State", ActionInstance ? ActionInstance->GetTriggerEvent() : ETriggerEvent::None, true);
	FTBDebugWidgetLibrary::DrawDetailsRow("Value", ActionInstance ? ActionInstance->GetValue().ToString() : FString("None"), true);
	FTBDebugWidgetLibrary::DrawDetailsRow("Elapsed / Triggered", FString::Printf(TEXT("%.2f / %.2f (s)"), ActionInstance ? ActionInstance->GetElapsedTime() : 0.0f,
		ActionInstance ? ActionInstance->GetTriggeredTime() : 0.0f), true);

	// Get every key with the mapping context it comes from.
	TArray<TPair<FString, UInputMappingContext*>> MappedKeys;
	for (TObjectIterator<UInputMappingContext> ContextIt; ContextIt; ++ContextIt)
	{
		for (const FEnhancedActionKeyMapping& Mapping : ContextIt->GetMappings())
		{
			if (Mapping.Action == InAction)
			{
				MappedKeys.Emplace(Mapping.Key.GetDisplayName().ToString(), *ContextIt);
			}
		}
	}

	ImGui::TableNextRowFirstColumn();
	const bool bKeysOpen = ImGui::TreeNodeEx("Keys", ImGuiTreeNodeFlags_FramePadding);
	ImGui::TableNextColumn();
	ImGui::TextAligned("%d", MappedKeys.Num());
	if (bKeysOpen)
	{
		for (int32 KeyIdx = 0; KeyIdx < MappedKeys.Num(); ++KeyIdx)
		{
			IMGUI_ID_SCOPE(KeyIdx);
			FTBDebugWidgetLibrary::DrawDetailsRow(TCHAR_TO_UTF8(*MappedKeys[KeyIdx].Key), MappedKeys[KeyIdx].Value, true, bReadObjectOnly);
		}

		ImGui::TreePop();
	}

	bModified |= DrawMappingObjects<UInputTrigger>("Triggers", InAction->Triggers, InAction, bReadObjectOnly);
	bModified |= DrawMappingObjects<UInputModifier>("Modifiers", InAction->Modifiers, InAction, bReadObjectOnly);
	DrawActionBindings(InAction, bReadObjectOnly);

	ImGui::EndTable();

	if (bModified && IsValid(InputSubsystem))
	{
		// The player uses its own copies of the triggers and modifiers, so we need to flush to recreate them.
		InputSubsystem->RequestRebuildControlMappings(FModifyContextOptions(), EInputMappingRebuildType::RebuildWithFlush);
	}
}
#endif
