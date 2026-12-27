// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/StructOnScope.h>

#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Function.generated.h"

/// @brief Debug Window used to render UFunctions via ImGui.
/// This allows execution of a given UFunction in a way to observe the result.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Function : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Function();
	virtual ~UTBDebugWindow_Function() override;

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// Begin UObject Override
	static void AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector);
	/// End UObject Override

	/// @brief Sets this window to preview the given function.
	/// @param InOwner Owner of the function.
	/// @param InFunction Function to be viewed.
	/// @param bReadOnly Should the window only allow viewing the function?
	void SetFunction(UObject* InOwner, UFunction* InFunction, bool bReadOnly = false);

	/// @brief Check if this is the window of the given function on the given owner.
	bool IsShowing(const UObject* InOwner, const UFunction* InFunction) const;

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

	/// The argument values for Function. They are constructed and destroyed with the window.
	/// @note Not visible to reflection, so AddReferencedObjects reports the objects picked as arguments.
	FStructOnScope FunctionParams;

	/// Only view the function, without changing its parameters or executing it?
	bool bReadOnlyMode = false;
};
