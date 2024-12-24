// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include "TBDebugWindowManager.generated.h"

DECLARE_MULTICAST_DELEGATE(FTBDebugWindowEvent);

DECLARE_DELEGATE_OneParam(FTBDebugWindowRequestEvent, UTBDebugWindow_Base* /* Window */);
DECLARE_DELEGATE_OneParam(FTBDebugWindowsRequestEvent, TArray<UTBDebugWindow_Base*> /* Windows */);

class UTBDebugWindow_Base;

USTRUCT()
struct FTBDebugCreateWindowRequest
{
	GENERATED_BODY()
	
	UPROPERTY(Transient)
	TSubclassOf<UTBDebugWindow_Base> WindowClass = nullptr;
	
	FTBDebugWindowRequestEvent Callback;
};

USTRUCT()
struct FTBDebugRemoveWindowRequest
{
	GENERATED_BODY()
	
	UPROPERTY(Transient)
	TObjectPtr<UTBDebugWindow_Base> Window = nullptr;
	
	FTBDebugWindowRequestEvent Callback;
};

UCLASS()
class DEBUGTOOLBOX_API UTBDebugWindowManager : public UObject
{
	GENERATED_BODY()

public:
	
	void Initialise();
	void Deinitialize();

	/// @brief Draw the Debug windows to the screen. If bHidden, only tick the windows.
	void DrawWindows(bool bHidden);

	/// @brief Open an instance of the debug window class.
	/// @note DO NOT USE THIS WITHIN WINDOW DRAW CODE. (It will error due to modifying the window count during the draw loop)
	/// Instead use RequestWindow and use the callback to react to the window opening if need-be.
	UTBDebugWindow_Base* CreateWindow(const TSubclassOf<UTBDebugWindow_Base>& CreateWindowClass);
	
	/// @brief Will open an instance of the debug window class at the start of the debug tick.
	void RequestCreateWindow(const TSubclassOf<UTBDebugWindow_Base>& CreateWindowClass, FTBDebugWindowRequestEvent Callback = FTBDebugWindowRequestEvent());

	/// @brief Will open instanced of the debug window classes at the start of debug tick. 
	void RequestCreateWindows(const TArray<TSubclassOf<UTBDebugWindow_Base>>& CreateWindowClasses, FTBDebugWindowsRequestEvent Callback = FTBDebugWindowsRequestEvent());

	/// @brief Immediately closes and removes a window from the debug subsystem.
	/// @note DO NOT USE THIS WITHIN WINDOW DRAW CODE. (It will error due to modifying the window count during the draw loop)
	/// Instead use RequestCloseWindow and use the callback to react to the window close/removal if need-be.
	void CloseWindow(UTBDebugWindow_Base* CloseWindow);
	
	/// @brief Marks window as pending removal, these are closed/removed at the end of the subsystems tick.
	void RequestCloseWindow(UTBDebugWindow_Base* CloseWindow, FTBDebugWindowRequestEvent Callback = FTBDebugWindowRequestEvent());

	/// @brief Marks windows as pending removal, these are closed/removed at the end of the subsystems tick.
	void RequestCloseWindows(const TArray<UTBDebugWindow_Base*>& CloseWindows, FTBDebugWindowsRequestEvent Callback = FTBDebugWindowsRequestEvent());

	/// @brief Immediately closes and removes all open windows from the debug system.
	/// @note DO NOT USE THIS WITHIN WINDOW DRAW CODE. (It will error due to modifying the window count during the draw loop)
	/// Instead use RequestCloseAllWindows and use the callback to react to the window closing/removal if need-be.
	void CloseAllWindows();
	
	/// @brief Request all windows to be closed/removed at the end of the next draw frame.
	void RequestCloseAllWindows(FTBDebugWindowsRequestEvent Callback = FTBDebugWindowsRequestEvent());

	/// @brief Return array containing all open window instances.
	const TArray<UTBDebugWindow_Base*>& GetOpenWindows() const;

	/// Broadcasts on tick right before debug windows are drawn to the screen.
	/// @note Only runs when the debugger is enabled/visible.
	FTBDebugWindowEvent OnPreDraw;

	/// Broadcasts on tick right after all debug windows have been drawn to the screen.
	/// @note Only runs when the debugger is enabled/visible.
	FTBDebugWindowEvent OnPostDraw;
	
protected:

	/// @brief Called from the debug subsystem when the debugger is enabled/disabled.
	void OnDebugStateChanged(bool bState);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTBDebugWindow_Base>> DebugWindows;

	UPROPERTY(Transient)
	TArray<FTBDebugCreateWindowRequest> DebugWindowsPendingAdd;

	UPROPERTY(Transient)
	TArray<FTBDebugRemoveWindowRequest> DebugWindowsPendingRemoval;
};