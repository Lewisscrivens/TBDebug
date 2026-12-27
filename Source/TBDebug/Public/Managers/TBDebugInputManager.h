// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <InputCoreTypes.h>
#include <UObject/Object.h>

#include "TBDebugInputManager.generated.h"

class APlayerController;
class UEnhancedInputLocalPlayerSubsystem;
class UGameViewportClient;
class UInputAction;
class FViewport;

struct FEnhancedInputActionEventBinding;
struct FInputKeyEventArgs;

/// @brief The types of input actions.
UENUM()
enum class ETBDebugInputEventType : uint8
{
	Pressed, 	/// A key was pressed.
	Released, 	/// A key was released.
	Axis, 		/// An axis moved.
	Started, 	/// An action started being evaluated.
	Ongoing, 	/// An action is being evaluated, such as while it is held.
	Triggered, 	/// An action triggered.
	Canceled, 	/// An action stopped before it triggered.
	Completed 	/// An action stopped triggering.
};

/// @brief A key event that reached the game, or an input action that changed state.
struct FTBDebugInputEvent
{
	/// @brief Get the name of the key or action.
	FString GetDisplayName() const;

	/// Seconds since the application started, or since the recording started for a recorded event.
	double Time = 0.0;

	uint64 FrameNumber = 0;
	ETBDebugInputEventType Type = ETBDebugInputEventType::Pressed;
	FKey Key;

	/// Name of the input action, none for a key.
	FName ActionName = NAME_None;

	FVector Value = FVector::ZeroVector;
};

/// @brief A saved recording of the keys that reached the game.
struct FTBDebugInputRecording
{
	FString Name = "";
	TArray<FTBDebugInputEvent> Events;

	/// Length of the recording in seconds.
	double Duration = 0.0;
};

/// @brief Records the local player's input, plays recordings back and holds keys down for debugging.
UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugInputManager : public UObject
{
	GENERATED_BODY()

	friend class UTBDebugSubsystem;

public:

	/// @brief Record the history until it is no longer requested, even if bAlwaysRecordHistory is off.
	void SetHistoryRequested(bool bRequested);

	/// @brief Get the recorded input events, oldest first.
	const TArray<FTBDebugInputEvent>& GetHistory() const;

	/// @brief Clear every recorded input event.
	void ClearHistory();

	/// @brief Hold a key at a value as if a device sent it, until it is reset.
	/// @param InKey A button or a single axis, not a 2D or 3D axis.
	/// @param InValue One for a pressed button, or the value of an axis.
	void SetKeyOverride(const FKey& InKey, float InValue);

	/// @brief Let a key go that was held by SetKeyOverride.
	void ResetKeyOverride(const FKey& InKey);

	/// @brief Let every held key go.
	void ResetKeyOverrides();

	/// @brief Get the value a key is held at.
	/// @returns Null if the key is not held by SetKeyOverride.
	const float* FindKeyOverride(const FKey& InKey) const;

	/// @brief Start recording the keys that reach the game.
	void StartRecording();

	/// @brief Stop recording, then save and select the recording.
	void StopRecording();

	/// @brief Returns true while keys are being recorded, false otherwise.
	bool IsRecording() const;

	/// @brief Get the recording being made or the selected recording.
	const FTBDebugInputRecording& GetRecording() const;

	/// @brief Get the names of the saved recordings.
	const TArray<FString>& GetRecordingNames() const;

	/// @brief Find the saved recordings on disk.
	void RefreshRecordings();

	/// @brief Load a saved recording, ready to play.
	void SelectRecording(const FString& InName);

	/// @brief Rename a saved recording.
	/// @returns False if the name is empty or taken.
	bool RenameRecording(const FString& InName, const FString& InNewName);

	/// @brief Delete a saved recording from disk.
	void DeleteRecording(const FString& InName);

	/// @brief Delete every saved recording from disk.
	void DeleteRecordings();

	/// @brief Get the file a recording is saved to.
	static FString GetRecordingPath(const FString& InName);

	/// @brief Play the selected recording from the start.
	void StartPlayback();

	/// @brief Stop playing and let go of every key the recording was holding.
	void StopPlayback();

	/// @brief Go back to the start of the recording, carrying on from there if it is playing.
	void ResetPlayback();

	/// @brief Returns true while a recording is played, false otherwise.
	bool IsPlaying() const;

	/// @brief Get how far the playback is in seconds.
	double GetPlaybackTime() const;

	/// @brief Get the index of the next event the playback sends.
	int32 GetPlaybackIndex() const;

#if WITH_ENHANCED_INPUT
	/// @brief Get the enhanced input subsystem of a local player.
	/// @returns Null if the player does not use enhanced input.
	static UEnhancedInputLocalPlayerSubsystem* GetInputSubsystem(const APlayerController* InPlayerController);

	/// @brief Call a function for everything that a player's pawn and controller have bound to an action.
	static void ForEachActionBinding(const APlayerController* InPlayerController, const UInputAction* InAction, const TFunctionRef<void(const FEnhancedInputActionEventBinding&)>& InFunction);

	/// @brief Find the function that a Blueprint's input event runs.
	/// @returns Null if it was bound in C++, as a binding does not keep the name of its function.
	static UFunction* FindBoundFunction(const FEnhancedInputActionEventBinding& InBinding);
#endif

	/// Number of events the history keeps.
	UPROPERTY(Config)
	int32 HistoryBufferLength = 2048;

	/// If true, the history is recorded while the input window is closed.
	UPROPERTY(Config)
	bool bAlwaysRecordHistory = false;

	/// If true, axis movement is added to the history, which is an event every frame while an axis moves.
	UPROPERTY(Config)
	bool bRecordAxisHistory = false;

	/// If true, nothing is added to the history until it is resumed.
	bool bHistoryPaused = false;

	/// If true, the playback starts again each time it reaches the end.
	bool bLoopPlayback = false;

	/// How fast a recording is played.
	float PlaybackSpeed = 1.0f;

	/// If true, the playback stays where it is until it is resumed.
	bool bPlaybackPaused = false;

private:

	/// @brief Read the config and start listening for input.
	void Initialize();

	void Tick(float DeltaSeconds);

	/// @brief Stop listening for input.
	void HandleShutdown();

	/// @brief Listen to the input of a game viewport, or to nothing if it is null.
	void BindViewport(UGameViewportClient* InViewportClient);

	void HandleViewportInputKey(const FInputKeyEventArgs& InEventArgs);
	void HandleViewportInputAxis(FViewport* InViewport, int32 InControllerID, FKey InKey, float InDelta, float InDeltaTime, int32 InNumSamples, bool bGamepad);

	/// @brief Add an event to the history and to the recording being made.
	void AddEvent(const FTBDebugInputEvent& InEvent);

	/// @brief Add an event for every input action that changed state since the last tick.
	void RecordActionStates();

	/// @brief Send the values of the held keys to the player.
	void SendKeyOverrides(APlayerController* InPlayerController);

	/// @brief Send the recorded events that are due to the player.
	void UpdatePlayback(APlayerController* InPlayerController, float DeltaSeconds);

	/// @brief Let go of every key the playback is holding.
	void ReleasePlaybackKeys();

	/// @brief Send a key event to the player as if a device sent it, and add it to the history.
	void SendKey(APlayerController* InPlayerController, const FKey& InKey, EInputEvent InEvent, float InValue);

	TArray<FTBDebugInputEvent> History;

	/// Keys held by SetKeyOverride and the values they are held at.
	TMap<FKey, float> KeyOverrides;

	/// Player the keys are held on, which they are let go for when it changes.
	TWeakObjectPtr<APlayerController> OverriddenPlayerWeak = nullptr;

	TArray<FString> RecordingNames;
	FTBDebugInputRecording Recording;

	/// Time the recording started, in seconds since the engine started.
	double RecordingStartTime = 0.0;

	double PlaybackTime = 0.0;
	int32 PlaybackIndex = 0;

	/// Keys the playback is holding.
	TSet<FKey> PlaybackKeys;

	TWeakObjectPtr<UGameViewportClient> BoundViewportWeak = nullptr;

	/// Last state of each input action, to find when it changes.
	TMap<TWeakObjectPtr<const UInputAction>, ETBDebugInputEventType> ActionStates;

	bool bHistoryRequested = false;
	bool bRecording = false;
	bool bPlaying = false;
};
