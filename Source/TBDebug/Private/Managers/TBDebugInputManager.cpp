// Copyright Lewis Scrivens. All Rights Reserved.

#include "Managers/TBDebugInputManager.h"

#include <Engine/BlueprintGeneratedClass.h>
#include <Engine/GameViewportClient.h>
#include <Engine/LocalPlayer.h>
#include <GameFramework/PlayerController.h>
#include <GameFramework/PlayerInput.h>
#include <HAL/FileManager.h>
#include <InputKeyEventArgs.h>
#include <Misc/FileHelper.h>
#include <Misc/Paths.h>
#include <Serialization/JsonReader.h>
#include <Serialization/JsonSerializer.h>
#include <Serialization/JsonWriter.h>

#if WITH_ENHANCED_INPUT
#include <EnhancedActionKeyMapping.h>
#include <EnhancedInputActionDelegateBinding.h>
#include <EnhancedInputComponent.h>
#include <EnhancedInputSubsystems.h>
#include <EnhancedPlayerInput.h>
#include <InputAction.h>
#include <UObject/UObjectIterator.h>
#endif

#include "Library/TBDebugLibrary.h"
#include "Subsystems/TBDebugSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogTBDebugInputManager, Log, All);

FString FTBDebugInputEvent::GetDisplayName() const
{
	return ActionName.IsNone() ? Key.GetDisplayName().ToString() : ActionName.ToString();
}

void UTBDebugInputManager::Initialize()
{
	LoadConfig();

	UTBDebugSubsystem* const DebugSubsystem = Cast<UTBDebugSubsystem>(GetOuter());
	if (IsValid(DebugSubsystem))
	{
		DebugSubsystem->OnTick().AddUObject(this, &ThisClass::Tick);
		DebugSubsystem->OnShutdown().AddUObject(this, &ThisClass::HandleShutdown);
	}
}

void UTBDebugInputManager::HandleShutdown()
{
	BindViewport(nullptr);
}

void UTBDebugInputManager::Tick(float DeltaSeconds)
{
	const bool bWantsInput = bAlwaysRecordHistory || bHistoryRequested || bRecording;
	const ULocalPlayer* const LocalPlayer = bWantsInput ? FTBDebugLibrary::GetLocalPlayer() : nullptr;
	BindViewport(IsValid(LocalPlayer) ? LocalPlayer->ViewportClient.Get() : nullptr);

	if (BoundViewportWeak.IsValid())
	{
		RecordActionStates();
	}

	APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	if (OverriddenPlayerWeak != PlayerController)
	{
		// The player that was holding these keys is gone, so there is nothing to release.
		KeyOverrides.Empty();
		PlaybackKeys.Empty();
		OverriddenPlayerWeak = PlayerController;
	}

	if (!IsValid(PlayerController))
	{
		return;
	}

	SendKeyOverrides(PlayerController);

	if (bPlaying && !bPlaybackPaused)
	{
		UpdatePlayback(PlayerController, DeltaSeconds);
	}
}

void UTBDebugInputManager::BindViewport(UGameViewportClient* InViewportClient)
{
	if (BoundViewportWeak == InViewportClient)
	{
		return;
	}

	if (BoundViewportWeak.IsValid())
	{
		BoundViewportWeak->OnInputKey().RemoveAll(this);
		BoundViewportWeak->OnInputAxis().RemoveAll(this);
	}

	BoundViewportWeak = InViewportClient;
	ActionStates.Empty();

	if (IsValid(InViewportClient))
	{
		InViewportClient->OnInputKey().AddUObject(this, &ThisClass::HandleViewportInputKey);
		InViewportClient->OnInputAxis().AddUObject(this, &ThisClass::HandleViewportInputAxis);
	}
}

void UTBDebugInputManager::HandleViewportInputKey(const FInputKeyEventArgs& InEventArgs)
{
	// Ignore repeats from held keys, otherwise they would fill up the history.
	if (InEventArgs.Event != IE_Pressed && InEventArgs.Event != IE_Released && InEventArgs.Event != IE_DoubleClick)
	{
		return;
	}

	FTBDebugInputEvent Event;
	Event.Type = InEventArgs.Event == IE_Released ? ETBDebugInputEventType::Released : ETBDebugInputEventType::Pressed;
	Event.Key = InEventArgs.Key;
	Event.Value.X = InEventArgs.AmountDepressed;
	AddEvent(Event);
}

void UTBDebugInputManager::HandleViewportInputAxis(FViewport* InViewport, int32 InControllerID, FKey InKey, float InDelta, float InDeltaTime, int32 InNumSamples, bool bGamepad)
{
	FTBDebugInputEvent Event;
	Event.Type = ETBDebugInputEventType::Axis;
	Event.Key = InKey;
	Event.Value.X = InDelta;
	AddEvent(Event);
}

void UTBDebugInputManager::AddEvent(const FTBDebugInputEvent& InEvent)
{
	FTBDebugInputEvent Event = InEvent;
	Event.Time = FPlatformTime::Seconds() - GStartTime;
	Event.FrameNumber = GFrameCounter;

	if (!bHistoryPaused && (bAlwaysRecordHistory || bHistoryRequested) && (bRecordAxisHistory || Event.Type != ETBDebugInputEventType::Axis))
	{
		// Remove the oldest events in blocks, as removing them one at a time is slow.
		const int32 MaxEvents = FMath::Max(HistoryBufferLength, 1);
		if (History.Num() >= MaxEvents + MaxEvents / 4)
		{
			History.RemoveAt(0, History.Num() - MaxEvents + 1, EAllowShrinking::No);
		}

		History.Add(Event);
	}

	// Only record the keys, as they will trigger the actions again during playback.
	if (bRecording && Event.ActionName.IsNone())
	{
		Event.Time -= RecordingStartTime;
		Recording.Events.Add(Event);
	}
}

void UTBDebugInputManager::RecordActionStates()
{
#if WITH_ENHANCED_INPUT
	const APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	const UEnhancedPlayerInput* const PlayerInput = IsValid(PlayerController) ? Cast<UEnhancedPlayerInput>(PlayerController->PlayerInput) : nullptr;
	if (!IsValid(PlayerInput))
	{
		return;
	}

	auto GetEventType = [] (ETriggerEvent InTriggerEvent)
	{
		switch (InTriggerEvent)
		{
			case ETriggerEvent::Started: return ETBDebugInputEventType::Started;
			case ETriggerEvent::Ongoing: return ETBDebugInputEventType::Ongoing;
			case ETriggerEvent::Triggered: return ETBDebugInputEventType::Triggered;
			case ETriggerEvent::Canceled: return ETBDebugInputEventType::Canceled;
			default: return ETBDebugInputEventType::Completed;
		}
	};

	TSet<const UInputAction*> CheckedActions;
	for (const FEnhancedActionKeyMapping& Mapping : PlayerInput->GetEnhancedActionMappingsView())
	{
		const UInputAction* const Action = Mapping.Action;
		if (!IsValid(Action) || CheckedActions.Contains(Action))
		{
			continue;
		}

		CheckedActions.Add(Action);

		const FInputActionInstance* const ActionInstance = PlayerInput->FindActionInstanceData(Action);
		if (!ActionInstance || ActionInstance->GetTriggerEvent() == ETriggerEvent::None)
		{
			ActionStates.Remove(Action);
			continue;
		}

		const ETBDebugInputEventType EventType = GetEventType(ActionInstance->GetTriggerEvent());
		const ETBDebugInputEventType* const LastEventType = ActionStates.Find(Action);
		if (LastEventType && *LastEventType == EventType)
		{
			continue;
		}

		ActionStates.Add(Action, EventType);

		FTBDebugInputEvent Event;
		Event.Type = EventType;
		Event.ActionName = Action->GetFName();
		Event.Value = ActionInstance->GetValue().Get<FVector>();
		AddEvent(Event);
	}
#endif
}

void UTBDebugInputManager::SetHistoryRequested(bool bRequested)
{
	bHistoryRequested = bRequested;
}

void UTBDebugInputManager::ClearHistory()
{
	History.Empty();
}

void UTBDebugInputManager::SetKeyOverride(const FKey& InKey, float InValue)
{
	KeyOverrides.Add(InKey, InValue);
}

void UTBDebugInputManager::ResetKeyOverride(const FKey& InKey)
{
	if (KeyOverrides.Remove(InKey) == 0)
	{
		return;
	}

	SendKey(OverriddenPlayerWeak.Get(), InKey, InKey.IsAnalog() ? IE_Axis : IE_Released, 0.0f);
}

void UTBDebugInputManager::ResetKeyOverrides()
{
	TArray<FKey> Keys;
	KeyOverrides.GetKeys(Keys);
	for (const FKey& Key : Keys)
	{
		ResetKeyOverride(Key);
	}
}

const float* UTBDebugInputManager::FindKeyOverride(const FKey& InKey) const
{
	return KeyOverrides.Find(InKey);
}

void UTBDebugInputManager::SendKeyOverrides(APlayerController* InPlayerController)
{
	for (const TPair<FKey, float>& KeyOverride : KeyOverrides)
	{
		if (KeyOverride.Key.IsAnalog())
		{
			// Send axis values every frame, as a mouse axis goes back to zero when it isn't moving.
			SendKey(InPlayerController, KeyOverride.Key, IE_Axis, KeyOverride.Value);
		}
		else if (!InPlayerController->IsInputKeyDown(KeyOverride.Key))
		{
			// Buttons stay pressed, so we only need to press it again if something released it.
			SendKey(InPlayerController, KeyOverride.Key, IE_Pressed, 1.0f);
		}
	}
}

void UTBDebugInputManager::StartRecording()
{
	if (bRecording)
	{
		return;
	}

	StopPlayback();

	Recording = FTBDebugInputRecording();
	RecordingStartTime = FPlatformTime::Seconds() - GStartTime;
	bRecording = true;
}

void UTBDebugInputManager::StopRecording()
{
	if (!bRecording)
	{
		return;
	}

	bRecording = false;
	Recording.Name = FString::Printf(TEXT("Recording_%s"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	Recording.Duration = FPlatformTime::Seconds() - GStartTime - RecordingStartTime;

	TArray<TSharedPtr<FJsonValue>> EventValues;
	for (const FTBDebugInputEvent& Event : Recording.Events)
	{
		const TSharedRef<FJsonObject> EventObject = MakeShared<FJsonObject>();
		EventObject->SetNumberField(TEXT("Time"), Event.Time);
		EventObject->SetNumberField(TEXT("Frame"), static_cast<double>(Event.FrameNumber));
		EventObject->SetStringField(TEXT("Key"), Event.Key.ToString());
		EventObject->SetStringField(TEXT("Event"), StaticEnum<ETBDebugInputEventType>()->GetNameStringByValue(static_cast<int64>(Event.Type)));
		EventObject->SetNumberField(TEXT("Value"), Event.Value.X);
		EventValues.Add(MakeShared<FJsonValueObject>(EventObject));
	}

	const TSharedRef<FJsonObject> RootObject = MakeShared<FJsonObject>();
	RootObject->SetNumberField(TEXT("Duration"), Recording.Duration);
	RootObject->SetArrayField(TEXT("Events"), EventValues);

	FString Json;
	FJsonSerializer::Serialize(RootObject, TJsonWriterFactory<>::Create(&Json));

	const FString FilePath = GetRecordingPath(Recording.Name);
	if (!FFileHelper::SaveStringToFile(Json, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogTBDebugInputManager, Warning, TEXT("Failed to save the input recording to %s!"), *FilePath);
	}

	RefreshRecordings();
}

void UTBDebugInputManager::RefreshRecordings()
{
	RecordingNames.Empty();
	IFileManager::Get().FindFiles(RecordingNames, *GetRecordingPath(TEXT("*")), true, false);
	for (FString& RecordingName : RecordingNames)
	{
		RecordingName = FPaths::GetBaseFilename(RecordingName);
	}

	RecordingNames.Sort();
}

void UTBDebugInputManager::SelectRecording(const FString& InName)
{
	if (bRecording)
	{
		return;
	}

	StopPlayback();
	Recording = FTBDebugInputRecording();

	FString Json;
	TSharedPtr<FJsonObject> RootObject;
	const FString FilePath = GetRecordingPath(InName);
	if (!FFileHelper::LoadFileToString(Json, *FilePath) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), RootObject) || !RootObject.IsValid())
	{
		UE_LOG(LogTBDebugInputManager, Warning, TEXT("Failed to load the input recording %s!"), *FilePath);
		return;
	}

	Recording.Name = InName;
	RootObject->TryGetNumberField(TEXT("Duration"), Recording.Duration);

	const TArray<TSharedPtr<FJsonValue>>* EventValues = nullptr;
	if (!RootObject->TryGetArrayField(TEXT("Events"), EventValues))
	{
		return;
	}

	for (const TSharedPtr<FJsonValue>& EventValue : *EventValues)
	{
		if (!EventValue.IsValid() || EventValue->Type != EJson::Object)
		{
			continue;
		}
		
		FString KeyName;
		FString EventName;
		double FrameNumber = 0.0;
		FTBDebugInputEvent& Event = Recording.Events.AddDefaulted_GetRef();
		const TSharedPtr<FJsonObject>& EventObject = EventValue->AsObject();
		
		EventObject->TryGetNumberField(TEXT("Time"), Event.Time);
		EventObject->TryGetNumberField(TEXT("Frame"), FrameNumber);
		EventObject->TryGetStringField(TEXT("Key"), KeyName);
		EventObject->TryGetStringField(TEXT("Event"), EventName);
		EventObject->TryGetNumberField(TEXT("Value"), Event.Value.X);

		Event.FrameNumber = static_cast<uint64>(FrameNumber);
		Event.Key = FKey(*KeyName);

		const int64 EventType = StaticEnum<ETBDebugInputEventType>()->GetValueByNameString(EventName);
		Event.Type = EventType != INDEX_NONE ? static_cast<ETBDebugInputEventType>(EventType) : ETBDebugInputEventType::Released;
	}
}

bool UTBDebugInputManager::RenameRecording(const FString& InName, const FString& InNewName)
{
	const FString NewName = FPaths::MakeValidFileName(InNewName.TrimStartAndEnd(), TEXT('_'));
	if (NewName.IsEmpty() || IFileManager::Get().FileExists(*GetRecordingPath(NewName)))
	{
		return false;
	}

	if (!IFileManager::Get().Move(*GetRecordingPath(NewName), *GetRecordingPath(InName), false))
	{
		return false;
	}

	if (Recording.Name == InName)
	{
		Recording.Name = NewName;
	}

	RefreshRecordings();
	return true;
}

void UTBDebugInputManager::DeleteRecording(const FString& InName)
{
	IFileManager::Get().Delete(*GetRecordingPath(InName));

	if (Recording.Name == InName)
	{
		StopPlayback();
		Recording = FTBDebugInputRecording();
	}

	RefreshRecordings();
}

void UTBDebugInputManager::DeleteRecordings()
{
	for (const FString& RecordingName : RecordingNames)
	{
		IFileManager::Get().Delete(*GetRecordingPath(RecordingName));
	}

	if (!bRecording)
	{
		StopPlayback();
		Recording = FTBDebugInputRecording();
	}

	RefreshRecordings();
}

FString UTBDebugInputManager::GetRecordingPath(const FString& InName)
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("TBDebug/InputRecordings") / InName + TEXT(".json"));
}

void UTBDebugInputManager::StartPlayback()
{
	if (bRecording || Recording.Events.IsEmpty())
	{
		return;
	}

	StopPlayback();
	bPlaying = true;
}

void UTBDebugInputManager::StopPlayback()
{
	ResetPlayback();
	bPlaying = false;
	bPlaybackPaused = false;
}

void UTBDebugInputManager::ResetPlayback()
{
	ReleasePlaybackKeys();
	PlaybackTime = 0.0;
	PlaybackIndex = 0;
}

void UTBDebugInputManager::UpdatePlayback(APlayerController* InPlayerController, float DeltaSeconds)
{
	PlaybackTime += DeltaSeconds * PlaybackSpeed;

	while (Recording.Events.IsValidIndex(PlaybackIndex) && Recording.Events[PlaybackIndex].Time <= PlaybackTime)
	{
		const FTBDebugInputEvent& Event = Recording.Events[PlaybackIndex];
		++PlaybackIndex;

		switch (Event.Type)
		{
			case ETBDebugInputEventType::Pressed:
			{
				SendKey(InPlayerController, Event.Key, IE_Pressed, 1.0f);
				PlaybackKeys.Add(Event.Key);
				break;
			}
			case ETBDebugInputEventType::Axis:
			{
				SendKey(InPlayerController, Event.Key, IE_Axis, static_cast<float>(Event.Value.X));
				PlaybackKeys.Add(Event.Key);
				break;
			}
			default:
			{
				SendKey(InPlayerController, Event.Key, IE_Released, 0.0f);
				PlaybackKeys.Remove(Event.Key);
				break;
			}
		}
	}

	if (PlaybackTime < Recording.Duration)
	{
		return;
	}

	if (bLoopPlayback)
	{
		ResetPlayback();
		return;
	}

	StopPlayback();
}

void UTBDebugInputManager::ReleasePlaybackKeys()
{
	for (const FKey& Key : PlaybackKeys)
	{
		SendKey(OverriddenPlayerWeak.Get(), Key, Key.IsAnalog() ? IE_Axis : IE_Released, 0.0f);
	}

	PlaybackKeys.Empty();
}

void UTBDebugInputManager::SendKey(APlayerController* InPlayerController, const FKey& InKey, EInputEvent InEvent, float InValue)
{
	if (!IsValid(InPlayerController))
	{
		return;
	}

	const FInputKeyEventArgs EventArgs = FInputKeyEventArgs::CreateSimulated(InKey, InEvent, InValue);
	InPlayerController->InputKey(EventArgs);

	// This doesn't go through the game viewport, so we need to add the event to the history ourselves.
	FTBDebugInputEvent Event;
	Event.Type = ETBDebugInputEventType::Released;
	Event.Key = InKey;
	Event.Value.X = InValue;
	if (InEvent == IE_Axis)
	{
		Event.Type = ETBDebugInputEventType::Axis;
	}
	else if (InEvent == IE_Pressed)
	{
		Event.Type = ETBDebugInputEventType::Pressed;
	}

	AddEvent(Event);
}

const TArray<FTBDebugInputEvent>& UTBDebugInputManager::GetHistory() const
{
	return History;
}

bool UTBDebugInputManager::IsRecording() const
{
	return bRecording;
}

const FTBDebugInputRecording& UTBDebugInputManager::GetRecording() const
{
	return Recording;
}

const TArray<FString>& UTBDebugInputManager::GetRecordingNames() const
{
	return RecordingNames;
}

bool UTBDebugInputManager::IsPlaying() const
{
	return bPlaying;
}

double UTBDebugInputManager::GetPlaybackTime() const
{
	return PlaybackTime;
}

int32 UTBDebugInputManager::GetPlaybackIndex() const
{
	return PlaybackIndex;
}

#if WITH_ENHANCED_INPUT
UEnhancedInputLocalPlayerSubsystem* UTBDebugInputManager::GetInputSubsystem(const APlayerController* InPlayerController)
{
	return IsValid(InPlayerController) ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(InPlayerController->GetLocalPlayer()) : nullptr;
}

void UTBDebugInputManager::ForEachActionBinding(const APlayerController* InPlayerController, const UInputAction* InAction, const TFunctionRef<void(const FEnhancedInputActionEventBinding&)>& InFunction)
{
	if (!IsValid(InPlayerController))
	{
		return;
	}

	for (TObjectIterator<UEnhancedInputComponent> ComponentIt; ComponentIt; ++ComponentIt)
	{
		// Only check input components that belong to this player's pawn or controller.
		const UEnhancedInputComponent* const InputComponent = *ComponentIt;
		const AActor* const InputOwner = InputComponent->GetOwner();
		if (InputComponent->GetWorld() != InPlayerController->GetWorld() || !IsValid(InputOwner)
			|| (InputOwner != InPlayerController && InputOwner->GetInstigatorController() != InPlayerController))
		{
			continue;
		}

		for (const TUniquePtr<FEnhancedInputActionEventBinding>& Binding : InputComponent->GetActionEventBindings())
		{
			if (Binding->GetAction() == InAction)
			{
				InFunction(*Binding);
			}
		}
	}
}

UFunction* UTBDebugInputManager::FindBoundFunction(const FEnhancedInputActionEventBinding& InBinding)
{
	const UObject* const BoundObject = InBinding.GetUObject();
	if (!IsValid(BoundObject))
	{
		return nullptr;
	}

	for (const UClass* Class = BoundObject->GetClass(); IsValid(Class); Class = Class->GetSuperClass())
	{
		const UEnhancedInputActionDelegateBinding* const ClassBindings = Cast<UEnhancedInputActionDelegateBinding>(
			UBlueprintGeneratedClass::GetDynamicBindingObject(Class, UEnhancedInputActionDelegateBinding::StaticClass()));
		if (!IsValid(ClassBindings))
		{
			continue;
		}

		for (const FBlueprintEnhancedInputActionBinding& ClassBinding : ClassBindings->InputActionDelegateBindings)
		{
			if (ClassBinding.InputAction == InBinding.GetAction() && ClassBinding.TriggerEvent == InBinding.GetTriggerEvent())
			{
				return BoundObject->FindFunction(ClassBinding.FunctionNameToBind);
			}
		}
	}

	return nullptr;
}
#endif
