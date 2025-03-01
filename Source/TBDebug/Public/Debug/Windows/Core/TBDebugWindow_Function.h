#pragma once
// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Function.generated.h"

/// @brief Debug Window that renders a given UFunction from an Object.
/// This allows execution of a UFunction and a way to observe the result.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Function : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Function();
	~UTBDebugWindow_Function();

	/// Begin UTBDebugWindow Override
	virtual void DrawMenuBar() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Sets this window to preview the given function.
	void SetFunction(UObject* InOwner, UFunction* InFunction);

	/// @brief Removes the function binding.
	void Clear();

protected:

	UPROPERTY(Transient)
	TObjectPtr<UObject> FunctionOwner = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UFunction> Function = nullptr;

	void* FunctionParams = nullptr;
};