// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Delegate.generated.h"

/// @brief Debug Window used to render FMulticastScriptDelegate'S via ImGui.
/// This allows us to broadcast a FMulticastScriptDelegate in a way to observe the result.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Delegate : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Delegate();
	~UTBDebugWindow_Delegate();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override
	
	/// @brief Sets this window to preview the given multicast delegate.
	/// @param InDelegate Multicast delegate being viewed.
	/// @param InFunction Function template for the given multicast delegate.
	void SetMulticastDelegate(FMulticastScriptDelegate* InDelegate, UFunction* InFunction);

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

	void* FunctionParams = nullptr;
};