// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Client.generated.h"

/// @brief Debug Window that shows detailed client information during an active net connection.
UCLASS()
class DEBUGTOOLBOX_API UTBDebugWindow_Client : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Client();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	virtual bool IsWindowEnabled() const override;
	/// End UTBDebugWindow Override
};