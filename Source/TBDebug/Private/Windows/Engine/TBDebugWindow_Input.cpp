// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Input.h"

#include <Engine/LocalPlayer.h>
#include <Engine/World.h>
#include <GameFramework/PlayerController.h>
#include <GameFramework/PlayerInput.h>
#include <HAL/PlatformProcess.h>

#if WITH_ENHANCED_INPUT
#include <EnhancedActionKeyMapping.h>
#include <EnhancedInputComponent.h>
#include <EnhancedInputSubsystems.h>
#include <EnhancedPlayerInput.h>
#include <InputAction.h>
#include <InputMappingContext.h>
#include <InputModifiers.h>
#include <InputTriggers.h>
#include <UObject/UObjectIterator.h>
#endif

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Managers/TBDebugInputManager.h"

#if WITH_ENHANCED_INPUT
/// @brief Join the class names of a mapping's triggers or modifiers.
template<typename T>
static FString GetClassNames(const TArray<TObjectPtr<T>>& InObjects, const TCHAR* InClassPrefix)
{
	TArray<FString> ClassNames;
	for (const T* const Object : InObjects)
	{
		if (IsValid(Object))
		{
			FString ClassName = Object->GetClass()->GetName();
			ClassName.RemoveFromStart(InClassPrefix);
			ClassNames.Add(ClassName);
		}
	}

	return FString::Join(ClassNames, TEXT(", "));
}
#endif

/// @brief Draw the value of an input event, which only actions have a Y and Z for.
static void DrawEventValue(const FTBDebugInputEvent& InEvent)
{
	if (InEvent.Value.Y == 0.0 && InEvent.Value.Z == 0.0)
	{
		ImGui::Text("%.3f", InEvent.Value.X);
		return;
	}

	ImGui::Text("%.3f, %.3f, %.3f", InEvent.Value.X, InEvent.Value.Y, InEvent.Value.Z);
}

/// @brief Draw the current value of a key, which has a Y when it is a 2D axis.
static void DrawKeyValue(const FKey& InKey, const FVector& InVectorValue, float InValue)
{
	if (InKey.IsAxis2D())
	{
		ImGui::TextAligned("%.3f, %.3f", InVectorValue.X, InVectorValue.Y);
		return;
	}

	ImGui::TextAligned("%.3f", InValue);
}

UTBDebugWindow_Input::UTBDebugWindow_Input()
{
	WindowSettings.WindowTitle = "Input";
	WindowSettings.MenuTitle = "Input";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Input actions, keys, bindings and history, with recording and playback";
	WindowSettings.WindowSize = FVector2D(850.0, 500.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_Input::OnWindowCreated()
{
	Super::OnWindowCreated();

	EKeys::GetAllKeys(AllKeys);
	AllKeys.Remove(EKeys::AnyKey);

	for (const FKey& Key : AllKeys)
	{
		const FKey PairedKey = Key.GetPairedAxisKey();
		if (!PairedKey.IsValid())
		{
			continue;
		}

		TPair<FKey, FKey>& Components = AxisComponents.FindOrAdd(PairedKey);
		if (Key.GetPairedAxis() == EPairedAxis::X)
		{
			Components.Key = Key;
		}
		else if (Key.GetPairedAxis() == EPairedAxis::Y)
		{
			Components.Value = Key;
		}
	}

	UTBDebugInputManager* const InputManager = FTBDebugLibrary::GetInputManager();
	if (IsValid(InputManager))
	{
		InputManager->SetHistoryRequested(true);
		InputManager->RefreshRecordings();
	}
}

void UTBDebugWindow_Input::OnWindowRemoved()
{
#if WITH_ENHANCED_INPUT
	StopInjecting();
#endif

	UTBDebugInputManager* const InputManager = FTBDebugLibrary::GetInputManager();
	if (IsValid(InputManager))
	{
		InputManager->StopRecording();
		InputManager->StopPlayback();
		InputManager->ResetKeyOverrides();
		InputManager->SetHistoryRequested(false);
		InputManager->bHistoryPaused = false;
	}

	Super::OnWindowRemoved();
}

void UTBDebugWindow_Input::DrawWindowContents()
{
	const APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	UTBDebugInputManager* const InputManager = FTBDebugLibrary::GetInputManager();
	if (!IsValid(PlayerController) || !IsValid(PlayerController->PlayerInput) || !IsValid(InputManager))
	{
		ImGui::TextDisabled("No local player with input.");
		return;
	}

	if (!ImGui::BeginTabBar("##InputTabs"))
	{
		return;
	}

	auto DrawTab = [] (const char* InName, const TFunctionRef<void()>& InDrawContents)
	{
		if (!ImGui::BeginTabItem(InName))
		{
			return;
		}

		if (ImGui::BeginChild("##TabContents", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
		{
			InDrawContents();
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	};

#if WITH_ENHANCED_INPUT
	if (ImGui::BeginTabItem("Overview"))
	{
		DrawOverviewTab(PlayerController);
		ImGui::EndTabItem();
	}
#endif

	DrawTab("Active", [this, PlayerController]
	{
		DrawActiveTab(PlayerController->PlayerInput);
	});
	
	DrawTab("Raw", [this, PlayerController, InputManager]
	{
		DrawRawTab(PlayerController->PlayerInput, InputManager);
	});
	
	DrawTab("History", [this, InputManager]
	{
		DrawHistoryTab(InputManager);
	});

#if WITH_ENHANCED_INPUT
	DrawTab("Bindings", [this, PlayerController]
	{
		DrawBindingsTab(PlayerController);
	});
#endif

	DrawTab("Recording", [this, InputManager]
	{
		DrawRecordingTab(InputManager);
	});

	ImGui::EndTabBar();
}

#if WITH_ENHANCED_INPUT
void UTBDebugWindow_Input::DrawOverviewTab(const APlayerController* InPlayerController)
{
	UEnhancedInputLocalPlayerSubsystem* const InputSubsystem = UTBDebugInputManager::GetInputSubsystem(InPlayerController);
	const UEnhancedPlayerInput* const PlayerInput = IsValid(InputSubsystem) ? InputSubsystem->GetPlayerInput() : nullptr;
	if (!IsValid(PlayerInput))
	{
		ImGui::TextDisabled("The local player does not use enhanced input.");
		return;
	}

	ImGui::SeparatorText("Mapping Contexts");

	// The engine has no public list of applied contexts, so check every loaded one.
	TArray<TPair<UInputMappingContext*, int32>> AppliedContexts;
	for (TObjectIterator<UInputMappingContext> ContextIt; ContextIt; ++ContextIt)
	{
		int32 Priority = 0;
		if (InputSubsystem->HasMappingContext(*ContextIt, Priority))
		{
			AppliedContexts.Emplace(*ContextIt, Priority);
		}
	}

	AppliedContexts.Sort([] (const TPair<UInputMappingContext*, int32>& First, const TPair<UInputMappingContext*, int32>& Second)
	{
		return First.Value > Second.Value;
	});

	if (AppliedContexts.IsEmpty())
	{
		ImGui::TextDisabled("None");
	}
	else if (ImGui::BeginTable("##MappingContextsTable", 3, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg))
	{
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.6f);
		ImGui::TableSetupColumn("Priority", ImGuiTableColumnFlags_WidthStretch, 0.2f);
		ImGui::TableSetupColumn("Mappings", ImGuiTableColumnFlags_WidthStretch, 0.2f);
		ImGui::TableHeadersRow();

		for (const TPair<UInputMappingContext*, int32>& AppliedContext : AppliedContexts)
		{
			IMGUI_ID_SCOPE(AppliedContext.Key);

			ImGui::TableNextRowFirstColumn();
			ImGui::TableRowHighlightOnHovered();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*AppliedContext.Key->GetName()));

			ImGui::TableNextColumn();
			ImGui::Text("%d", AppliedContext.Value);

			ImGui::TableNextColumn();
			ImGui::Text("%d", AppliedContext.Key->GetMappings().Num());

			if (ImGui::TableRowBeginPopupContextItem("##MappingContextMenu"))
			{
				if (ImGui::Selectable("Open"))
				{
					FTBDebugLibrary::OpenObjectWindow(AppliedContext.Key);
				}

				ImGui::EndPopup();
			}
		}

		ImGui::EndTable();
	}

	ImGui::SeparatorText("Actions");
	DrawActionsTable(InputSubsystem, PlayerInput);
}

void UTBDebugWindow_Input::DrawActionsTable(UEnhancedInputLocalPlayerSubsystem* InInputSubsystem, const UEnhancedPlayerInput* InPlayerInput)
{
	// Get each mapped action once, with every key that is mapped to it.
	TMap<const UInputAction*, FString> ActionKeys;
	for (const FEnhancedActionKeyMapping& Mapping : InPlayerInput->GetEnhancedActionMappingsView())
	{
		if (!IsValid(Mapping.Action))
		{
			continue;
		}

		FString& Keys = ActionKeys.FindOrAdd(Mapping.Action);
		if (!Keys.IsEmpty())
		{
			Keys += ", ";
		}

		Keys += Mapping.Key.GetDisplayName().ToString();
	}

	if (!ImGui::BeginTable("##ActionsTable", 6, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.2f);
	ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 0.12f);
	ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.22f);
	ImGui::TableSetupColumn("Elapsed / Triggered", ImGuiTableColumnFlags_WidthStretch, 0.16f);
	ImGui::TableSetupColumn("Keys", ImGuiTableColumnFlags_WidthStretch, 0.22f);
	ImGui::TableSetupColumn("Inject", ImGuiTableColumnFlags_WidthStretch, 0.08f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	for (const TPair<const UInputAction*, FString>& ActionEntry : ActionKeys)
	{
		const UInputAction* const Action = ActionEntry.Key;
		const FInputActionInstance* const ActionInstance = InPlayerInput->FindActionInstanceData(Action);

		bool bInjecting = InjectedValues.Contains(Action);

		IMGUI_ID_SCOPE(Action);

		ImGui::TableNextRowFirstColumn();
		ImGui::TableRowHighlightOnHovered();
		ImGui::TextAligned("%s", TCHAR_TO_UTF8(*Action->GetName()));

		if (ImGui::TableNextColumn())
		{
			ImGui::AlignTextToFramePadding();
			FTBDebugWidgetLibrary::DrawEnumText(ActionInstance ? ActionInstance->GetTriggerEvent() : ETriggerEvent::None);
		}

		if (ImGui::TableNextColumn())
		{
			if (bInjecting)
			{
				DrawInjectedValue(InInputSubsystem, Action);
			}
			else
			{
				ImGui::TextAligned("%s", ActionInstance ? TCHAR_TO_UTF8(*ActionInstance->GetValue().ToString()) : "None");
			}
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::TextAligned("%.2f / %.2f (s)", ActionInstance ? ActionInstance->GetElapsedTime() : 0.0f, ActionInstance ? ActionInstance->GetTriggeredTime() : 0.0f);
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::TextAligned("%s", TCHAR_TO_UTF8(*ActionEntry.Value));
		}

		if (ImGui::TableNextColumn() && ImGui::Checkbox("##Inject", &bInjecting))
		{
			if (bInjecting)
			{
				// Start with the current value of the action, so that nothing changes until it's edited.
				const FVector StartValue = ActionInstance ? ActionInstance->GetValue().Get<FVector>() : FVector::ZeroVector;
				InjectedValues.Add(Action, StartValue);
				InInputSubsystem->StartContinuousInputInjectionForAction(Action, FInputActionValue(Action->ValueType, StartValue), {}, {});
			}
			else
			{
				InjectedValues.Remove(Action);
				InInputSubsystem->StopContinuousInputInjectionForAction(Action);
			}
		}

		if (ImGui::TableRowBeginPopupContextItem("##ActionMenu"))
		{
			if (ImGui::Selectable("Open"))
			{
				FTBDebugLibrary::OpenObjectWindow(const_cast<UInputAction*>(Action));
			}

			ImGui::EndPopup();
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Input::DrawInjectedValue(UEnhancedInputLocalPlayerSubsystem* InInputSubsystem, const UInputAction* InAction)
{
	FVector& InjectedValue = InjectedValues.FindOrAdd(InAction);
	ImGui::SetNextItemSpan();

	bool bModified = false;
	switch (InAction->ValueType)
	{
		case EInputActionValueType::Boolean:
		{
			bool bPressed = InjectedValue.X != 0.0;
			bModified = ImGui::Checkbox("##InjectedValue", &bPressed);
			InjectedValue.X = bPressed ? 1.0 : 0.0;
			break;
		}
		case EInputActionValueType::Axis1D:
		{
			bModified = ImGui::DragDouble("##InjectedValue", &InjectedValue.X, 0.01f);
			break;
		}
		case EInputActionValueType::Axis2D:
		{
			FVector2D Value(InjectedValue);
			bModified = FTBDebugWidgetLibrary::DrawVector2D(Value);
			InjectedValue = FVector(Value, 0.0);
			break;
		}
		default:
		{
			bModified = FTBDebugWidgetLibrary::DrawVector(InjectedValue);
			break;
		}
	}

	if (bModified)
	{
		InInputSubsystem->UpdateValueOfContinuousInputInjectionForAction(InAction, FInputActionValue(InAction->ValueType, InjectedValue));
	}
}

void UTBDebugWindow_Input::StopInjecting()
{
	UEnhancedInputLocalPlayerSubsystem* const InputSubsystem = UTBDebugInputManager::GetInputSubsystem(FTBDebugLibrary::GetLocalPlayerController());
	if (IsValid(InputSubsystem))
	{
		for (const TPair<TWeakObjectPtr<const UInputAction>, FVector>& InjectedAction : InjectedValues)
		{
			if (InjectedAction.Key.IsValid())
			{
				InputSubsystem->StopContinuousInputInjectionForAction(InjectedAction.Key.Get());
			}
		}
	}

	InjectedValues.Empty();
}

void UTBDebugWindow_Input::DrawBindingsTab(const APlayerController* InPlayerController)
{
	if (ImGui::BeginMenuBar())
	{
		ImGui::SetNextItemSpan();
		BindingsSearchFilter.Draw();
		ImGui::EndMenuBar();
	}

	const UEnhancedInputLocalPlayerSubsystem* const InputSubsystem = UTBDebugInputManager::GetInputSubsystem(InPlayerController);

	// List every loaded mapping context, with the applied ones first.
	TArray<UInputMappingContext*> MappingContexts;
	for (TObjectIterator<UInputMappingContext> ContextIt; ContextIt; ++ContextIt)
	{
		MappingContexts.Add(*ContextIt);
	}
	
	MappingContexts.Sort([InputSubsystem] (const UInputMappingContext& First, const UInputMappingContext& Second)
	{
		const bool bFirstApplied = IsValid(InputSubsystem) && InputSubsystem->HasMappingContext(&First);
		const bool bSecondApplied = IsValid(InputSubsystem) && InputSubsystem->HasMappingContext(&Second);
		return bFirstApplied != bSecondApplied ? bFirstApplied : First.GetName() < Second.GetName();
	});

	if (!ImGui::BeginTable("##BindingsTable", 3, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.45f);
	ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 0.2f);
	ImGui::TableSetupColumn("Details", ImGuiTableColumnFlags_WidthStretch, 0.35f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	const FString SearchString = BindingsSearchFilter.ToString();
	for (UInputMappingContext* const MappingContext : MappingContexts)
	{
		IMGUI_ID_SCOPE(MappingContext);

		int32 Priority = 0;
		const bool bApplied = IsValid(InputSubsystem) && InputSubsystem->HasMappingContext(MappingContext, Priority);

		ImGui::TableNextRowFirstColumn();
		ImGui::TableRowHighlightOnHovered();
		const bool bContextOpen = ImGui::TreeNodeEx("##Context", ImGuiTreeNodeFlags_SpanAllColumns, "%s", TCHAR_TO_UTF8(*MappingContext->GetName()));
		if (ImGui::BeginPopupContextItem())
		{
			if (ImGui::Selectable("Open"))
			{
				FTBDebugLibrary::OpenObjectWindow(MappingContext);
			}

			ImGui::EndPopup();
		}

		ImGui::TableNextColumn();
		ImGui::TextUnformatted("Mapping Context");

		ImGui::TableNextColumn();
		if (bApplied)
		{
			ImGui::Text("Applied, priority %d", Priority);
		}
		else
		{
			ImGui::TextDisabled("Not applied");
		}

		if (bContextOpen)
		{
			DrawContextBindings(InPlayerController, MappingContext, SearchString);
			ImGui::TreePop();
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Input::DrawContextBindings(const APlayerController* InPlayerController, const UInputMappingContext* InMappingContext, const FString& InSearchString)
{
	TMap<const UInputAction*, TArray<const FEnhancedActionKeyMapping*>> ActionMappings;
	for (const FEnhancedActionKeyMapping& Mapping : InMappingContext->GetMappings())
	{
		if (IsValid(Mapping.Action))
		{
			ActionMappings.FindOrAdd(Mapping.Action).Add(&Mapping);
		}
	}

	for (const TPair<const UInputAction*, TArray<const FEnhancedActionKeyMapping*>>& ActionEntry : ActionMappings)
	{
		const UInputAction* const Action = ActionEntry.Key;
		const bool bPassesSearch = InSearchString.IsEmpty() || Action->GetName().Contains(InSearchString)
			|| ActionEntry.Value.ContainsByPredicate([&InSearchString] (const FEnhancedActionKeyMapping* const InMapping)
			{
				return InMapping->Key.GetDisplayName().ToString().Contains(InSearchString);
			});

		if (!bPassesSearch)
		{
			continue;
		}

		IMGUI_ID_SCOPE(Action);

		ImGui::TableNextRowFirstColumn();
		ImGui::TableRowHighlightOnHovered();
		const bool bActionOpen = ImGui::TreeNodeEx("##Action", ImGuiTreeNodeFlags_SpanAllColumns, 
			"%s", TCHAR_TO_UTF8(*Action->GetName()));
		
		if (ImGui::BeginPopupContextItem())
		{
			if (ImGui::Selectable("Open"))
			{
				FTBDebugLibrary::OpenObjectWindow(const_cast<UInputAction*>(Action));
			}

			ImGui::EndPopup();
		}

		ImGui::TableNextColumn();
		ImGui::TextUnformatted("Action");
		ImGui::TableNextColumn();
		FTBDebugWidgetLibrary::DrawEnumText(Action->ValueType);

		if (!bActionOpen)
		{
			continue;
		}

		constexpr ImGuiTreeNodeFlags LeafFlags = ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen 
			| ImGuiTreeNodeFlags_SpanAllColumns;
		
		for (const FEnhancedActionKeyMapping* const Mapping : ActionEntry.Value)
		{
			const FString TriggerNames = GetClassNames(Mapping->Triggers, TEXT("InputTrigger"));
			const FString ModifierNames = GetClassNames(Mapping->Modifiers, TEXT("InputModifier"));

			ImGui::TableNextRowFirstColumn();
			ImGui::TreeNodeEx(Mapping, LeafFlags, "%s", TCHAR_TO_UTF8(*Mapping->Key.GetDisplayName().ToString()));

			ImGui::TableNextColumn();
			ImGui::TextUnformatted("Key");

			ImGui::TableNextColumn();
			if (!TriggerNames.IsEmpty())
			{
				ImGui::Text("Triggers: %s", TCHAR_TO_UTF8(*TriggerNames));
			}

			if (!ModifierNames.IsEmpty())
			{
				ImGui::Text("Modifiers: %s", TCHAR_TO_UTF8(*ModifierNames));
			}
		}

		UTBDebugInputManager::ForEachActionBinding(InPlayerController, Action, [] (const FEnhancedInputActionEventBinding& InBinding)
		{
			UObject* const BoundObject = InBinding.GetUObject();

			IMGUI_ID_SCOPE(static_cast<int32>(InBinding.GetHandle()));

			ImGui::TableNextRowFirstColumn();
			ImGui::TableRowHighlightOnHovered();
			ImGui::TreeNodeEx("##Binding", LeafFlags, "%s", TCHAR_TO_UTF8(*GetNameSafe(BoundObject)));
			if (IsValid(BoundObject) && ImGui::BeginPopupContextItem())
			{
				if (ImGui::Selectable("Open"))
				{
					FTBDebugLibrary::OpenObjectWindow(BoundObject);
				}

				ImGui::EndPopup();
			}

			ImGui::TableNextColumn();
			ImGui::TextUnformatted("Bound Object");

			ImGui::TableNextColumn();
			FTBDebugWidgetLibrary::DrawEnumText(InBinding.GetTriggerEvent());
		});

		ImGui::TreePop();
	}
}
#endif

void UTBDebugWindow_Input::DrawActiveTab(const UPlayerInput* InPlayerInput)
{
	if (ImGui::BeginMenuBar())
	{
		ImGui::SetNextItemSpan();
		ActiveSearchFilter.Draw();
		ImGui::EndMenuBar();
	}

	if (!ImGui::BeginTable("##ActiveKeysTable", 4, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.4f);
	ImGui::TableSetupColumn("Raw", ImGuiTableColumnFlags_WidthStretch, 0.2f);
	ImGui::TableSetupColumn("Processed", ImGuiTableColumnFlags_WidthStretch, 0.2f);
	ImGui::TableSetupColumn("Time Down", ImGuiTableColumnFlags_WidthStretch, 0.2f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	const FString SearchString = ActiveSearchFilter.ToString();
	for (const FKey& Key : AllKeys)
	{
		// Skip 2D axes, as we already list the two keys that they're made of.
		if (Key.IsAxis2D() || (!InPlayerInput->IsPressed(Key) && InPlayerInput->GetRawKeyValue(Key) == 0.0f))
		{
			continue;
		}

		const FString KeyName = Key.GetDisplayName().ToString();
		if (!SearchString.IsEmpty() && !KeyName.Contains(SearchString))
		{
			continue;
		}

		ImGui::TableNextRowFirstColumn();
		ImGui::TableRowHighlightOnHovered();
		ImGui::TextUnformatted(TCHAR_TO_UTF8(*KeyName));

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%.3f", InPlayerInput->GetRawKeyValue(Key));
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%.3f", InPlayerInput->GetKeyValue(Key));
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%.2f (s)", InPlayerInput->GetTimeDown(Key));
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Input::DrawRawTab(const UPlayerInput* InPlayerInput, UTBDebugInputManager* InInputManager)
{
	if (ImGui::BeginMenuBar())
	{
		ImGui::SetNextItemSpan();
		RawSearchFilter.Draw();
		ImGui::EndMenuBar();
	}

	if (!ImGui::BeginTable("##RawTable", 6, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.28f);
	ImGui::TableSetupColumn("Pressed", ImGuiTableColumnFlags_WidthStretch, 0.1f);
	ImGui::TableSetupColumn("Raw", ImGuiTableColumnFlags_WidthStretch, 0.14f);
	ImGui::TableSetupColumn("Processed", ImGuiTableColumnFlags_WidthStretch, 0.14f);
	ImGui::TableSetupColumn("Time Down", ImGuiTableColumnFlags_WidthStretch, 0.12f);
	ImGui::TableSetupColumn("Input", ImGuiTableColumnFlags_WidthStretch, 0.22f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	const FString SearchString = RawSearchFilter.ToString();

	TArray<int32> VisibleRows;
	VisibleRows.Reserve(AllKeys.Num());
	for (int32 KeyIdx = 0; KeyIdx < AllKeys.Num(); ++KeyIdx)
	{
		if (SearchString.IsEmpty() || AllKeys[KeyIdx].GetDisplayName().ToString().Contains(SearchString))
		{
			VisibleRows.Add(KeyIdx);
		}
	}

	ImGuiListClipper Clipper;
	Clipper.Begin(VisibleRows.Num(), ImGui::GetFrameHeightWithSpacing());
	while (Clipper.Step())
	{
		for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
		{
			const FKey& Key = AllKeys[VisibleRows[RowIdx]];

			IMGUI_ID_SCOPE(VisibleRows[RowIdx]);

			ImGui::TableNextRowFirstColumn();
			ImGui::TableRowHighlightOnHovered();
			ImGui::TextAligned("%s", TCHAR_TO_UTF8(*Key.GetDisplayName().ToString()));

			if (ImGui::TableNextColumn())
			{
				ImGui::TextAligned(InPlayerInput->IsPressed(Key) ? "Yes" : "No");
			}

			if (ImGui::TableNextColumn())
			{
				DrawKeyValue(Key, InPlayerInput->GetRawVectorKeyValue(Key), InPlayerInput->GetRawKeyValue(Key));
			}

			if (ImGui::TableNextColumn())
			{
				DrawKeyValue(Key, InPlayerInput->GetProcessedVectorKeyValue(Key), InPlayerInput->GetKeyValue(Key));
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextAligned("%.2f (s)", InPlayerInput->GetTimeDown(Key));
			}

			if (ImGui::TableNextColumn())
			{
				DrawKeyOverride(Key, InInputManager);
				ImGui::OpenPopupOnItemClick("##KeyMenu", ImGuiPopupFlags_MouseButtonRight);
			}

			if (ImGui::TableRowBeginPopupContextItem("##KeyMenu"))
			{
				const TPair<FKey, FKey>* const Components = AxisComponents.Find(Key);
				const bool bHeld = InInputManager->FindKeyOverride(Key) || (Components && (InInputManager->FindKeyOverride(Components->Key) || InInputManager->FindKeyOverride(Components->Value)));
				if (ImGui::MenuItem("Reset", nullptr, false, bHeld))
				{
					InInputManager->ResetKeyOverride(Key);
					
					if (Components)
					{
						InInputManager->ResetKeyOverride(Components->Key);
						InInputManager->ResetKeyOverride(Components->Value);
					}
				}

				ImGui::EndPopup();
			}
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Input::DrawKeyOverride(const FKey& InKey, UTBDebugInputManager* InInputManager)
{
	auto GetHeldValue = [InInputManager] (const FKey& InHeldKey)
	{
		const float* const HeldValue = InInputManager->FindKeyOverride(InHeldKey);
		return HeldValue ? *HeldValue : 0.0f;
	};

	if (InKey.IsDigital())
	{
		bool bHeld = InInputManager->FindKeyOverride(InKey) != nullptr;
		if (ImGui::Checkbox("##Held", &bHeld))
		{
			if (bHeld)
			{
				InInputManager->SetKeyOverride(InKey, 1.0f);
			}
			else
			{
				InInputManager->ResetKeyOverride(InKey);
			}
		}

		return;
	}

	if (InKey.IsAxis1D())
	{
		// A gamepad axis goes from -1 to 1. A mouse axis has no limit, as it's how far the mouse moved.
		const float Limit = InKey.IsGamepadKey() ? 1.0f : 0.0f;
		float HeldValue = GetHeldValue(InKey);
		ImGui::SetNextItemSpan();
		if (ImGui::DragFloat("##Held", &HeldValue, 0.01f, -Limit, Limit, "%.2f", ImGuiSliderFlags_AlwaysClamp))
		{
			InInputManager->SetKeyOverride(InKey, HeldValue);
		}

		return;
	}

	const TPair<FKey, FKey>* const Components = AxisComponents.Find(InKey);
	if (!Components || !Components->Key.IsValid() || !Components->Value.IsValid())
	{
		ImGui::AlignTextToFramePadding();
		ImGui::TextDisabled("None");
		return;
	}

	// 2D axes get their value from the two keys that they're made of.
	FVector2D HeldValue(GetHeldValue(Components->Key), GetHeldValue(Components->Value));
	ImGui::SetNextItemSpan();
	if (FTBDebugWidgetLibrary::DrawVector2D(HeldValue))
	{
		InInputManager->SetKeyOverride(Components->Key, static_cast<float>(HeldValue.X));
		InInputManager->SetKeyOverride(Components->Value, static_cast<float>(HeldValue.Y));
	}
}

void UTBDebugWindow_Input::DrawHistoryTab(UTBDebugInputManager* InInputManager)
{
	if (ImGui::BeginMenuBar())
	{
		const bool bPaused = InInputManager->bHistoryPaused;
		if (ImGui::MenuItem(bPaused ? ICON_FA_PLAY "###PauseHistory" : ICON_FA_PAUSE "###PauseHistory"))
		{
			InInputManager->bHistoryPaused = !bPaused;
		}
		ImGui::HoveredTooltip("%s", bPaused ? "Resume history" : "Pause history");

		if (ImGui::BeginMenu("Options"))
		{
			if (ImGui::BeginTable("##HistoryOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);

				ImGui::TableNextRowFirstColumn();
				ImGui::TextAligned("History Buffer");
				ImGui::TableNextColumn();

				ImGui::SetNextItemWidth(100.0f);
				ImGui::DragInt("##HistoryBufferLength", &InInputManager->HistoryBufferLength, 16.0f, 64, 65536, "%d", ImGuiSliderFlags_AlwaysClamp);
				ImGui::HoveredTooltip("Number of events the history keeps.");
				if (ImGui::IsItemDeactivatedAfterEdit())
				{
					InInputManager->SaveConfig();
				}

				ImGui::EndTable();
			}

			ImGui::AlignTextToFramePadding();
			if (ImGui::MenuItem("Always Record History", nullptr, &InInputManager->bAlwaysRecordHistory))
			{
				InInputManager->SaveConfig();
			}

			ImGui::HoveredTooltip("Keep recording the history while this window is closed.");

			ImGui::AlignTextToFramePadding();
			if (ImGui::MenuItem("Record Axis Movement", nullptr, &InInputManager->bRecordAxisHistory))
			{
				InInputManager->SaveConfig();
			}

			ImGui::HoveredTooltip("Add mouse and stick movement to the history, which is an event every frame while they move.");

			ImGui::AlignTextToFramePadding();
			if (ImGui::MenuItem("Reset History"))
			{
				InInputManager->ClearHistory();
			}

			ImGui::EndMenu();
		}

		ImGui::SetNextItemSpan();
		HistorySearchFilter.Draw();

		ImGui::EndMenuBar();
	}

	if (!ImGui::BeginTable("##HistoryTable", 5, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("Time", ImGuiTableColumnFlags_WidthStretch, 0.15f);
	ImGui::TableSetupColumn("Frame", ImGuiTableColumnFlags_WidthStretch, 0.15f);
	ImGui::TableSetupColumn("Event Type", ImGuiTableColumnFlags_WidthStretch, 0.18f);
	ImGui::TableSetupColumn("Key / Action", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.3f);
	ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.22f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	const TArray<FTBDebugInputEvent>& History = InInputManager->GetHistory();
	const FString SearchString = HistorySearchFilter.ToString();

	// Show the newest events first.
	TArray<int32> VisibleRows;
	VisibleRows.Reserve(History.Num());
	for (int32 EventIdx = History.Num() - 1; EventIdx >= 0; --EventIdx)
	{
		if (SearchString.IsEmpty() || History[EventIdx].GetDisplayName().Contains(SearchString))
		{
			VisibleRows.Add(EventIdx);
		}
	}

	ImGuiListClipper Clipper;
	Clipper.Begin(VisibleRows.Num());
	while (Clipper.Step())
	{
		for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
		{
			const FTBDebugInputEvent& Event = History[VisibleRows[RowIdx]];

			ImGui::TableNextRowFirstColumn();
			ImGui::Text("%.3f (s)", Event.Time);

			if (ImGui::TableNextColumn())
			{
				ImGui::Text("%llu", Event.FrameNumber);
			}

			if (ImGui::TableNextColumn())
			{
				FTBDebugWidgetLibrary::DrawEnumText(Event.Type);
			}

			if (ImGui::TableNextColumn())
			{
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*Event.GetDisplayName()));
			}

			if (ImGui::TableNextColumn())
			{
				DrawEventValue(Event);
			}
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Input::DrawRecordingTab(UTBDebugInputManager* InInputManager)
{
	const bool bRecording = InInputManager->IsRecording();
	if (ImGui::BeginMenuBar())
	{
		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ToImVec4(bRecording ? FColor(255, 90, 90) : FColor(90, 210, 110)));
		const bool bPressed = ImGui::MenuItem(bRecording ? ICON_FA_SQUARE "###Record" : ICON_FA_CIRCLE "###Record");
		ImGui::PopStyleColor();
		ImGui::HoveredTooltip("%s", bRecording ? "Stop recording" : "Record game input");

		if (bPressed && bRecording)
		{
			InInputManager->StopRecording();
		}
		else if (bPressed)
		{
			InInputManager->StartRecording();
		}

		if (ImGui::MenuItem(ICON_FA_ARROWS_ROTATE "###RefreshRecordings"))
		{
			InInputManager->RefreshRecordings();
		}

		ImGui::HoveredTooltip("Refresh");

		if (ImGui::MenuItem(ICON_FA_TRASH_CAN "###DeleteRecordings", nullptr, false, !bRecording && !InInputManager->GetRecordingNames().IsEmpty()))
		{
			ImGui::OpenPopup("##DeleteRecordingsPopup");
		}
		ImGui::HoveredTooltip("Delete all recordings");

		if (ImGui::BeginPopup("##DeleteRecordingsPopup"))
		{
			if (ImGui::Selectable(ImGui::FormatTemp("Delete all %d recordings", InInputManager->GetRecordingNames().Num())))
			{
				InInputManager->DeleteRecordings();
			}

			ImGui::EndPopup();
		}

		if (bRecording)
		{
			ImGui::TextDisabled("Recording, %d events", InInputManager->GetRecording().Events.Num());
		}

		ImGui::EndMenuBar();
	}

	if (!ImGui::BeginTable("##RecordingLayout", 2, ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV, ImGui::GetContentRegionAvail()))
	{
		return;
	}

	ImGui::TableSetupColumn("Recordings", ImGuiTableColumnFlags_WidthStretch, 0.3f);
	ImGui::TableSetupColumn("Events", ImGuiTableColumnFlags_WidthStretch, 0.7f);

	ImGui::TableNextRowFirstColumn();
	if (ImGui::BeginChild("##Recordings"))
	{
		DrawRecordingList(InInputManager);
	}

	ImGui::EndChild();

	ImGui::TableNextColumn();
	if (ImGui::BeginChild("##SelectedRecording"))
	{
		DrawSelectedRecording(InInputManager);
	}

	ImGui::EndChild();
	ImGui::EndTable();
}

void UTBDebugWindow_Input::DrawRecordingList(UTBDebugInputManager* InInputManager)
{
	if (InInputManager->GetRecordingNames().IsEmpty())
	{
		ImGui::TextDisabled("No recordings.");
		return;
	}

	IMGUI_DISABLE_CONDITION_SCOPE(InInputManager->IsRecording());

	// Copy the names, as renaming or deleting a recording changes the list.
	const TArray<FString> RecordingNames = InInputManager->GetRecordingNames();
	for (const FString& RecordingName : RecordingNames)
	{
		IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*RecordingName));

		if (ImGui::Selectable(TCHAR_TO_UTF8(*RecordingName), InInputManager->GetRecording().Name == RecordingName))
		{
			InInputManager->SelectRecording(RecordingName);
		}

		if (!ImGui::BeginPopupContextItem())
		{
			continue;
		}

		if (ImGui::IsWindowAppearing())
		{
			FCStringAnsi::Strncpy(RecordingNameText, TCHAR_TO_UTF8(*RecordingName), UE_ARRAY_COUNT(RecordingNameText));
		}

		if (ImGui::BeginMenu("Rename"))
		{
			ImGui::SetNextItemWidth(200.0f);
			if (ImGui::InputText("##RecordingName", RecordingNameText, UE_ARRAY_COUNT(RecordingNameText), ImGuiInputTextFlags_EnterReturnsTrue)
				&& InInputManager->RenameRecording(RecordingName, UTF8_TO_TCHAR(RecordingNameText)))
			{
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndMenu();
		}

		if (ImGui::MenuItem("Show In Explorer"))
		{
			FPlatformProcess::ExploreFolder(*UTBDebugInputManager::GetRecordingPath(RecordingName));
		}

		if (ImGui::MenuItem("Delete"))
		{
			InInputManager->DeleteRecording(RecordingName);
		}

		ImGui::EndPopup();
	}
}

void UTBDebugWindow_Input::DrawSelectedRecording(UTBDebugInputManager* InInputManager)
{
	const FTBDebugInputRecording& Recording = InInputManager->GetRecording();
	if (!InInputManager->IsRecording() && Recording.Name.IsEmpty())
	{
		ImGui::TextDisabled("Select a recording...");
		return;
	}

	const bool bPlaying = InInputManager->IsPlaying();
	const bool bShowPause = bPlaying && !InInputManager->bPlaybackPaused;
	const ImVec2 ButtonSize(ImGui::GetFrameHeight(), 0.0f);

	{
		IMGUI_DISABLE_CONDITION_SCOPE(InInputManager->IsRecording());

		if (ImGui::Button(bShowPause ? ICON_FA_PAUSE "###Play" : ICON_FA_PLAY "###Play", ButtonSize))
		{
			if (bPlaying)
			{
				InInputManager->bPlaybackPaused = !InInputManager->bPlaybackPaused;
			}
			else
			{
				InInputManager->StartPlayback();
			}
		}

		ImGui::HoveredTooltip("%s", bShowPause ? "Pause" : "Play");

		ImGui::SameLine();
		if (ImGui::Button(ICON_FA_STOP "###Stop", ButtonSize))
		{
			InInputManager->StopPlayback();
		}

		ImGui::HoveredTooltip("Stop");

		ImGui::SameLine();
		if (ImGui::Button(ICON_FA_ROTATE_LEFT "###ResetPlayback", ButtonSize))
		{
			InInputManager->ResetPlayback();
		}
		ImGui::HoveredTooltip("Go back to the start");
	}

	ImGui::SameLine();
	ImGui::Checkbox("Loop", &InInputManager->bLoopPlayback);

	ImGui::SameLine();
	ImGui::SetNextItemWidth(80.0f);
	ImGui::DragFloat("##PlaybackSpeed", &InInputManager->PlaybackSpeed, 0.01f, 0.1f, 10.0f, "%.2fx", ImGuiSliderFlags_AlwaysClamp);
	ImGui::HoveredTooltip("Playback speed.");

	const double PlaybackTime = InInputManager->GetPlaybackTime();
	const float Progress = Recording.Duration > 0.0 ? static_cast<float>(PlaybackTime / Recording.Duration) : 0.0f;
	ImGui::SameLine();
	ImGui::ProgressBar(Progress, ImVec2(-FLT_MIN, 0.0f), ImGui::FormatTemp("%.2f / %.2f (s)", PlaybackTime, Recording.Duration));

	if (!ImGui::BeginTable("##RecordingTable", 4, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("Time", ImGuiTableColumnFlags_WidthStretch, 0.2f);
	ImGui::TableSetupColumn("Event Type", ImGuiTableColumnFlags_WidthStretch, 0.25f);
	ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_WidthStretch, 0.35f);
	ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.2f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	// Highlight the last event that was sent and keep it in view.
	const int32 CurrentIndex = bPlaying ? InInputManager->GetPlaybackIndex() - 1 : INDEX_NONE;

	ImGuiListClipper Clipper;
	Clipper.Begin(Recording.Events.Num());
	if (CurrentIndex != INDEX_NONE)
	{
		Clipper.IncludeItemByIndex(CurrentIndex);
	}

	while (Clipper.Step())
	{
		for (int32 EventIdx = Clipper.DisplayStart; EventIdx < Clipper.DisplayEnd; ++EventIdx)
		{
			const FTBDebugInputEvent& Event = Recording.Events[EventIdx];

			ImGui::TableNextRowFirstColumn();
			if (EventIdx == CurrentIndex)
			{
				ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImGuiCol_Header));
				if (bShowPause)
				{
					ImGui::SetScrollHereY();
				}
			}

			ImGui::Text("%.3f (s)", Event.Time);

			ImGui::TableNextColumn();
			FTBDebugWidgetLibrary::DrawEnumText(Event.Type);

			ImGui::TableNextColumn();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*Event.GetDisplayName()));

			ImGui::TableNextColumn();
			DrawEventValue(Event);
		}
	}

	ImGui::EndTable();
}
