// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Server.generated.h"

/// TODO: Going to combine this into a net window.
/// TODO: For this will need to implement some sort of tab registry feature
/// TODO: in windows which is only added when not in standalone.

/// @brief Shows detailed server information during an active net connection.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Server : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Server();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	virtual bool IsWindowEnabled() const override;
	/// End UTBDebugWindow Override

private:

	void DrawServerMetrics();
};