// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Engine/DeveloperSettings.h>

#include <InputCoreTypes.h>

#include "TBDebugSettings.generated.h"

/// @brief TBDebug config settings.
UCLASS(Config=Game, DefaultConfig, autoexpandcategories=("Pooling"), meta = (DisplayName = "Debug Toolbox"))
class TBDEBUG_API UTBDebugSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	
	static const UTBDebugSettings* Get();
	
	/// @brief Returns true if the ImGui debugging tools should be enabled at runtime. False otherwise.
	UFUNCTION(BlueprintCallable)
	bool IsImGuiDebugEnabled() const;

	/// @brief Return the input chord for opening the ImGui tools.
	UFUNCTION(BlueprintCallable)
	FKey GetDebugKey() const;

protected:
	
	/// The input key that should open the debugger.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Debug")
	FKey OpenDebuggerKey = EKeys::Semicolon;

	/// Should the ImGui debugging subsystem be created during runtime?
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Debug")
	bool bImGuiDebugEnabled = true;
};