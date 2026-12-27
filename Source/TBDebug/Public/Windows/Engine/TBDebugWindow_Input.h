// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <InputCoreTypes.h>

#include "Widgets/TBDebugWidget_SearchBar.h"
#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Input.generated.h"

class APlayerController;
class UEnhancedInputLocalPlayerSubsystem;
class UEnhancedPlayerInput;
class UInputAction;
class UInputMappingContext;
class UPlayerInput;

class UTBDebugInputManager;

/// @brief Shows the local player's input actions, keys, bindings and input history, and records and plays back input.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Input : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Input();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void OnWindowRemoved() override;
	/// End UTBDebugWindow Override

#if WITH_ENHANCED_INPUT
	/// @brief Draw the applied mapping contexts, followed by the state of every action they map.
	void DrawOverviewTab(const APlayerController* InPlayerController);

	/// @brief Draw the table of mapped actions, where input can be injected into each of them.
	void DrawActionsTable(UEnhancedInputLocalPlayerSubsystem* InInputSubsystem, const UEnhancedPlayerInput* InPlayerInput);

	/// @brief Draw the value given to an injected action, which is shown in place of the value it has.
	void DrawInjectedValue(UEnhancedInputLocalPlayerSubsystem* InInputSubsystem, const UInputAction* InAction);

	/// @brief Stop injecting input into every action.
	void StopInjecting();

	/// @brief Draw every loaded mapping context with its actions, their keys and the objects bound to them.
	void DrawBindingsTab(const APlayerController* InPlayerController);

	/// @brief Draw a mapping context's actions, their keys and the objects bound to them.
	void DrawContextBindings(const APlayerController* InPlayerController, const UInputMappingContext* InMappingContext, const FString& InSearchString);
#endif

	/// @brief Draw the keys that are pressed or have a value.
	void DrawActiveTab(const UPlayerInput* InPlayerInput);

	/// @brief Draw every key there is, where each of them can be held at a value.
	void DrawRawTab(const UPlayerInput* InPlayerInput, UTBDebugInputManager* InInputManager);

	/// @brief Draw the checkbox or value that holds a key.
	void DrawKeyOverride(const FKey& InKey, UTBDebugInputManager* InInputManager);

	/// @brief Draw the recorded input events, newest first.
	void DrawHistoryTab(UTBDebugInputManager* InInputManager);

	/// @brief Draw the saved recordings, and the events of the selected one.
	void DrawRecordingTab(UTBDebugInputManager* InInputManager);

	/// @brief Draw the list of saved recordings.
	void DrawRecordingList(UTBDebugInputManager* InInputManager);

	/// @brief Draw the playback controls and events of the selected recording.
	void DrawSelectedRecording(UTBDebugInputManager* InInputManager);

	/// Every key the engine knows, gathered when the window is created.
	TArray<FKey> AllKeys;

	/// The X and Y keys that make up each 2D axis.
	TMap<FKey, TPair<FKey, FKey>> AxisComponents;

	FTBDebugWidget_SearchBar ActiveSearchFilter;
	FTBDebugWidget_SearchBar RawSearchFilter;
	FTBDebugWidget_SearchBar HistorySearchFilter;
	FTBDebugWidget_SearchBar BindingsSearchFilter;

	/// Values given to the actions that input is injected into.
	TMap<TWeakObjectPtr<const UInputAction>, FVector> InjectedValues;

	/// Name typed into the rename menu of a recording.
	char RecordingNameText[128] = "";
};
