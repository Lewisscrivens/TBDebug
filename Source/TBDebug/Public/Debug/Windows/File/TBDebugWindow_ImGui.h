// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_ImGui.generated.h"

class UTBDebugComponent_ObjectSelector;

///========================================================
///	Debug Windows that implement all ImGui example content.
///========================================================

UCLASS()
class TBDEBUG_API UTBDebugWindow_ImGui_Demo : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_ImGui_Demo();
	
	/// Begin UTBDebugWindow Override
	virtual void DrawWindow() override;
	/// End UTBDebugWindow Override
};

UCLASS()
class TBDEBUG_API UTBDebugWindow_ImGui_PlotDemo : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_ImGui_PlotDemo();
	
	/// Begin UTBDebugWindow Override
	virtual void DrawWindow() override;
	/// End UTBDebugWindow Override
};

UCLASS()
class TBDEBUG_API UTBDebugWindow_ImGui_DebugLog : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_ImGui_DebugLog();
	
	/// Begin UTBDebugWindow Override
	virtual void DrawWindow() override;
	/// End UTBDebugWindow Override
};

UCLASS()
class TBDEBUG_API UTBDebugWindow_ImGui_Metric : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_ImGui_Metric();
	
	/// Begin UTBDebugWindow Override
	virtual void DrawWindow() override;
	/// End UTBDebugWindow Override
};

///	@note DISABLED after creation of the UTBDebugWindow_Theme
///
/// 	UCLASS()
/// 	class TBDEBUG_API UTBDebugWindow_ImGui_StyleEditor : public UTBDebugWindow_Base
/// 	{
/// 		GENERATED_BODY()
/// 	
/// 	public:
/// 	
/// 		UTBDebugWindow_ImGui_StyleEditor();
/// 		
/// 		/// Begin UTBDebugWindow Override
/// 		virtual void DrawWindowContents() override;
/// 		/// End UTBDebugWindow Override
/// 	};