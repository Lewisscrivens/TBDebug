// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/StructOnScope.h>

#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Delegate.generated.h"

/// @brief Debug Window used to render FMulticastScriptDelegate'S via ImGui.
/// This allows us to broadcast a FMulticastScriptDelegate in a way to observe the result.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Delegate : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Delegate();
	virtual ~UTBDebugWindow_Delegate() override;

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// Begin UObject Override
	static void AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector);
	/// End UObject Override
	
	/// @brief Sets this window to preview the given multicast delegate.
	/// @param InDelegate Multicast delegate being viewed.
	/// @param InFunction Function template for the given multicast delegate.
	/// @param InDelegateOwner The object the delegate is a member of. When given, the window closes once that object is destroyed.
	/// @param bReadOnly Should the window only allow viewing the bindings?
	void SetMulticastDelegate(FMulticastScriptDelegate* InDelegate, UFunction* InFunction, UObject* InDelegateOwner = nullptr, bool bReadOnly = false);

	/// @brief Check if this is the window of the given multicast delegate.
	bool IsShowing(const FMulticastScriptDelegate* InDelegate) const;

	/// @brief Removes the delegate binding.
	void Clear();

	/// @brief Checks this delegate window is valid.
	bool IsValid() const;

protected:
	
	/// @brief Draw delegate options for clearing all bindings or resetting function params.
	void DrawMenuBar();
	
	UPROPERTY(Transient)
	TObjectPtr<UFunction> Function = nullptr;
	
	FMulticastScriptDelegate* FunctionDelegate = nullptr;

	/// The object FunctionDelegate is a member of. FunctionDelegate points into its memory, so it is not read once this is gone.
	TWeakObjectPtr<UObject> DelegateOwner = nullptr;

	/// Whether an owner was given. Without one the window cannot tell when the delegate's memory has been freed.
	bool bHasDelegateOwner = false;

	/// The argument values for Function. They are constructed and destroyed with the window.
	/// @note Not visible to reflection, so AddReferencedObjects reports the objects picked as arguments.
	FStructOnScope FunctionParams;

	bool bReadOnlyMode = false;
};
