// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Client.generated.h"

/// TODO: Going to combine this into a net window.
/// TODO: For this will need to implement some sort of tab registry feature
/// TODO: in windows which is only added when not in standalone.

/// @brief Shows detailed client information during an active net connection.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Client : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Client();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	virtual bool IsWindowEnabled() const override;
	/// End UTBDebugWindow Override
};