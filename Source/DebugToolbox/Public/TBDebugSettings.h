// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Engine/DeveloperSettings.h>

#include <InputCoreTypes.h>

#include "TBDebugSettings.generated.h"

/// @brief Debug Toolbox game user settings (Game settings)
UCLASS(Config=Game, DefaultConfig, autoexpandcategories=("Pooling"), meta = (DisplayName = "Debug Toolbox"))
class DEBUGTOOLBOX_API UTBDebugSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	
	static const UTBDebugSettings* Get();
	
	/// @brief Return true if the debugging world subsystem be should be created during runtime. False otherwise.
	UFUNCTION(BlueprintCallable)
	bool DebugEnabled() const;

	/// @brief Return true if we should always draw ImGui debug windows, even if the debugger isn't focused.
	UFUNCTION(BlueprintCallable)
	bool ShouldDrawDebugWindowsAlways() const;

	/// @brief Return the input chord for opening the ImGui menu.
	UFUNCTION(BlueprintCallable)
	FKey GetDebugKey() const;

protected:
	
	/// The input key that should open the debugger.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Debug")
	FKey OpenDebuggerKey = EKeys::Semicolon;

	/// Should the debugging subsystem be created during runtime?
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Debug")
	bool bDebugEnabled = true;
	
	/// Should the ImGui debug windows always be drawn?
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Debug")
	bool bDrawDebugWindowsAlways = true;
};