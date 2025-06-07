// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Custom.generated.h"

/// @brief Window instance tied to custom delegate binding that can be
/// registered at runtime from anywhere.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Custom : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Custom();
	
	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Setup this custom window and draw function/delegate.
	void Initialize(const FTBDebugWindowEvent InFunction);	
	void Initialize(const FString& InWindowTitle, const FTBDebugWindowEvent InFunction);	
	void Initialize(const FTBDebugWindowSettings& InWindowSettings, const FTBDebugWindowEvent InDrawDelegate);

protected:

	FTBDebugWindowEvent OnDrawEvent;
};