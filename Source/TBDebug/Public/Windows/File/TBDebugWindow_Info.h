// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Info.generated.h"

/// @brief Shows the current build info like CL number, Build date, etc.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Info : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Info();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

private:

	bool bIncludeCommandLineInReport = false;
};
