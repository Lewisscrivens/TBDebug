// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Function.generated.h"

/// @brief Debug Window used to render UFunctions via ImGui.
/// This allows execution of a given UFunction in a way to observe the result.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Function : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Function();
	~UTBDebugWindow_Function();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Sets this window to preview the given function.
	/// @param InOwner Owner of the function.
	/// @param InFunction Function to be viewed.
	void SetFunction(UObject* InOwner, UFunction* InFunction);

	/// @brief Removes the function binding.
	void Clear();

	/// @brief Checks this function window is valid.
	bool IsValid() const;

protected:
	
	/// @brief Draw function options for resetting params etc.
	void DrawMenuBar();

	UPROPERTY(Transient)
	TObjectPtr<UObject> FunctionOwner = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UFunction> Function = nullptr;

	void* FunctionParams = nullptr;
};