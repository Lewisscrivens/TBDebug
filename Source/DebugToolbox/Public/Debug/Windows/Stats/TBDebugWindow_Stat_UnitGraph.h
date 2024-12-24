// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Stat_UnitGraph.generated.h"

class UTBDebugComponent_Graph;

/// @brief Debug Window housing a graph that mirrors the stat UnitGraph command.
/// Active plots:
/// - Frame
/// - Game
/// - Draw
/// - RHIT
/// - GPU
UCLASS()
class DEBUGTOOLBOX_API UTBDebugWindow_Stat_UnitGraph : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Stat_UnitGraph();

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void TickWindow() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:
	
	UPROPERTY(Transient)
	TObjectPtr<UTBDebugComponent_Graph> UnitGraph = nullptr;
};