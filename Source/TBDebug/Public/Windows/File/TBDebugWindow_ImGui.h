// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_ImGui.generated.h"

class UTBDebugComponent_ObjectSelector;

///========================================================
///	Debug Windows that implement all ImGui example content.
///========================================================

UCLASS()
class TBDEBUG_API UTBDebugWindow_ImGuiDemo : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_ImGuiDemo();
	
	/// Begin UTBDebugWindow Override
	virtual void DrawWindow() override;
	virtual bool IsWindowEnabled() const override;
	/// End UTBDebugWindow Override
};

UCLASS()
class TBDEBUG_API UTBDebugWindow_ImPlotDemo : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_ImPlotDemo();
	
	/// Begin UTBDebugWindow Override
	virtual void DrawWindow() override;
	virtual bool IsWindowEnabled() const override;
	/// End UTBDebugWindow Override
};

UCLASS()
class TBDEBUG_API UTBDebugWindow_ImPlot3DDemo : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_ImPlot3DDemo();
	
	/// Begin UTBDebugWindow Override
	virtual void DrawWindow() override;
	virtual bool IsWindowEnabled() const override;
	/// End UTBDebugWindow Override
};

UCLASS()
class TBDEBUG_API UTBDebugWindow_TBImGuiDemo : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_TBImGuiDemo();
	
	/// Begin UTBDebugWindow Override
	virtual void DrawWindow() override;
	virtual bool IsWindowEnabled() const override;
	/// End UTBDebugWindow Override
};

UCLASS()
class TBDEBUG_API UTBDebugWindow_ImGuiDebugLog : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_ImGuiDebugLog();
	
	/// Begin UTBDebugWindow Override
	virtual void DrawWindow() override;
	/// End UTBDebugWindow Override
};

UCLASS()
class TBDEBUG_API UTBDebugWindow_ImGuiMetric : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_ImGuiMetric();
	
	/// Begin UTBDebugWindow Override
	virtual void DrawWindow() override;
	/// End UTBDebugWindow Override
};
