// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <InputCoreTypes.h>

#include "Windows/Core/TBDebugWindow_Object.h"

#include "TBDebugWindow_IMC.generated.h"

class UInputAction;
class UInputMappingContext;

/// @brief Object window for input mapping contexts, which adds a tab to view and edit what is mapped.
UCLASS()
class TBDEBUG_API UTBDebugWindow_IMC : public UTBDebugWindow_Object
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow_Object Override
	virtual void DrawWindowTabs() override;
	virtual UClass* GetObjectClassType() const override;
	/// End UTBDebugWindow_Object Override

protected:

#if WITH_ENHANCED_INPUT
	/// @brief Draw every mapped action with its keys and the objects bound to it.
	void DrawMappingsTab(UInputMappingContext* InMappingContext);

	/// @brief Draw an action with its keys and the objects bound to it.
	/// @param InMappingIndices Index of each of the context's mappings that use the action.
	/// @returns True if a mapping was edited, false otherwise.
	bool DrawAction(UInputMappingContext* InMappingContext, const UInputAction* InAction, const TArray<int32>& InMappingIndices);

	/// @brief Draw a key with its triggers, modifiers and settings.
	/// @returns True if the mapping was edited, false otherwise.
	bool DrawMapping(UInputMappingContext* InMappingContext, int32 InMappingIndex);

	/// Action that a key is added to once the mappings have been drawn.
	TWeakObjectPtr<const UInputAction> AddedKeyActionWeak = nullptr;

	/// Action that is removed once the mappings have been drawn.
	TWeakObjectPtr<const UInputAction> RemovedActionWeak = nullptr;

	/// Mapping that is removed once the mappings have been drawn.
	int32 RemovedMappingIndex = INDEX_NONE;
#endif

	/// Name of every key, to pick one from.
	TArray<FString> KeyNames;
	TArray<FKey> Keys;
};

/// @brief Object window for input actions, which adds a tab with its state, keys, triggers, modifiers and what is bound to it.
UCLASS()
class TBDEBUG_API UTBDebugWindow_InputAction : public UTBDebugWindow_Object
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow_Object Override
	virtual void DrawWindowTabs() override;
	virtual UClass* GetObjectClassType() const override;
	/// End UTBDebugWindow_Object Override

protected:

#if WITH_ENHANCED_INPUT
	/// @brief Draw the state of the action for the local player, with its keys, triggers, modifiers and bindings.
	void DrawActionTab(UInputAction* InAction);
#endif
};
