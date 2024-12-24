// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Stat_NetGraph.generated.h"

class UTBDebugComponent_Graph;

/// @brief Debug Window housing a graph that plots network traffic data.
/// Active plots:
/// - Packets In (s)
/// - Packets Out (s)
/// - Packet Loss In (s)
/// - Packet Loss Out (s)
/// - Kbs In (s)
UCLASS()
class DEBUGTOOLBOX_API UTBDebugWindow_Stat_NetGraph : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Stat_NetGraph();

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void TickWindow() override;
	virtual void DrawWindowContents() override;
	virtual bool IsWindowEnabled() const override;
	/// End UTBDebugWindow Override

protected:
	
	UPROPERTY(Transient)
	TObjectPtr<UTBDebugComponent_Graph> NetGraph = nullptr;
};