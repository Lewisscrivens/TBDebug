// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include "Debug/Types/TBDebugTypes.h"

#include "TBDebugWindowManager.generated.h"

class UTBDebugWindow_Base;

DECLARE_MULTICAST_DELEGATE(FTBDebugWindowManagerEvent);
DECLARE_MULTICAST_DELEGATE_OneParam(FTBDebugWindowManagerWindowEvent, UTBDebugWindow_Base* /* Window */);

DECLARE_DELEGATE_OneParam(FTBDebugWindowRequestEvent, UTBDebugWindow_Base* /* Window */);
DECLARE_DELEGATE_OneParam(FTBDebugWindowsRequestEvent, TArray<UTBDebugWindow_Base*> /* Windows */);

USTRUCT()
struct FTBDebugCreateWindowRequest
{
	GENERATED_BODY()
	
	UPROPERTY(Transient)
	TSubclassOf<UTBDebugWindow_Base> WindowClass = nullptr;

	TOptional<FTBDebugWindowSettings> WindowSettings = {};
	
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
class TBDEBUG_API UTBDebugWindowManager : public UObject
{
	GENERATED_BODY()

public:
	
	void Initialize();
	void Deinitialize();

	/// @brief Ran after all other management classes have been initialized.
	void PostInitialize() {}

	/// @brief Register layout and other window-based actions in the debug menu.
	void RegisterMenuItems();
	
	/// @brief Draw the Debug windows to the screen. If bHidden, only tick the windows.
	void DrawWindows(bool bHidden);

	/// @brief Open an instance of the debug window class.
	/// @note DO NOT USE THIS WITHIN WINDOW DRAW CODE. (It will error due to modifying the window count during the draw loop)
	/// Instead use RequestWindow and use the callback to react to the window opening if need-be.
	/// @param InWindowClass Window to create.
	/// @param InWindowParams Optional new windows settings.
	/// @returns The created window instance if successful, nullptr otherwise.
	UTBDebugWindow_Base* TryCreateWindow(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass, const TOptional<FTBDebugWindowSettings> InWindowParams = {});
	
	/// @brief Request new instance of the debug window class at the start of the debug tick.
	/// @param InWindowClass Window to request creation for.
	/// @param InWindowParams Optional new windows settings.
	/// @param InCallback Callback event ran when the window is created and returns the created window instance.
	void RequestCreateWindow(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass, const TOptional<FTBDebugWindowSettings> InWindowParams = {}, const FTBDebugWindowRequestEvent& InCallback = FTBDebugWindowRequestEvent());

	/// @brief Request new instances of the debug window classes at the start of debug tick.
	/// @param InWindowClasses List of windows to request creation for.
	/// @param InCallback Called for each window when they are created and returns the created window instance.
	void RequestCreateWindows(const TArray<TSubclassOf<UTBDebugWindow_Base>>& InWindowClasses, const FTBDebugWindowsRequestEvent& InCallback = FTBDebugWindowsRequestEvent());

	/// @brief Request new instance of a UTBDebugWindow_Custom at the start of debug tick.
	/// @param InDrawDelegate Called to draw the custom window being requested.
	/// @param InWindowParams Optional new windows settings.
	void RequestCustomWindow(FTBDebugWindowEvent InDrawDelegate, const TOptional<FTBDebugWindowSettings> InWindowParams = {});

	/// @brief Immediately closes and removes a window from the debug subsystem.
	/// @note DO NOT USE THIS WITHIN WINDOW DRAW CODE. (It will error due to modifying the window count during the draw loop)
	/// Instead use RequestCloseWindow and use the callback to react to the window close/removal if need-be.
	/// @param InWindow The window instance to close.
	void CloseWindow(UTBDebugWindow_Base* InWindow);
	
	/// @brief Marks window as pending removal, these are closed/removed at the end of the subsystems tick.
	/// @param InWindow The window instance requesting closure/removal.
	/// @param InCallback Called on successful closure/removal of the given window instance.
	void RequestCloseWindow(UTBDebugWindow_Base* InWindow, const FTBDebugWindowRequestEvent& InCallback = FTBDebugWindowRequestEvent());

	/// @brief Marks list of windows as pending removal, these are closed/removed at the end of the subsystems tick.
	/// @param InWindows List of window instances requesting closure/removal.
	/// @param InCallback Called for each window when they are successfully closed/removed.
	void RequestCloseWindows(const TArray<UTBDebugWindow_Base*>& InWindows, const FTBDebugWindowsRequestEvent& InCallback = FTBDebugWindowsRequestEvent());

	/// @brief Immediately closes and removes all open windows from the debug system.
	/// @note DO NOT USE THIS WITHIN WINDOW DRAW CODE. (It will error due to modifying the window count during the draw loop)
	/// Instead use RequestCloseAllWindows and use the callback to react to the window closing/removal if need-be.
	void CloseAllWindows();
	
	/// @brief Request all windows to be closed/removed at the end of the next draw frame.
	/// @param InCallback Called for each window when they are successfully closed/removed.
	void RequestCloseAllWindows(const FTBDebugWindowsRequestEvent& InCallback = FTBDebugWindowsRequestEvent());

	/// @returns List containing all open window instances.
	const TArray<UTBDebugWindow_Base*>& GetOpenWindows() const;

	/// @brief Return a debug window of the give class type.
	/// @param InWindowClass Window class type to find.
	/// @param InWindowID Windows instance ID being queried.
	/// @note WindowID is the registered ImGui window name, if left blank, it will return the first instance of the windows class type if it exists.
	/// @returns Window instance found, nullptr otherwise.
	UTBDebugWindow_Base* FindWindow(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass, const FString& InWindowID = "");

	/// @brief Get a list of debug windows of the give class type.
	/// @param InWindowClass Window class type to find.
	TArray<UTBDebugWindow_Base*> FindWindows(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass);

	/// @brief Get the number of windows that exist of the given class type.
	/// @param InWindowClass Window class type to find instance count for.
	int32 GetNumberOfWindows(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass) const;

	template<typename T UE_REQUIRES(TIsDerivedFrom<T, UTBDebugWindow_Base>::Value)>
	T* TryCreateWindow(const TOptional<FTBDebugWindowSettings> InWindowParams = {});
	
	template<typename T UE_REQUIRES(TIsDerivedFrom<T, UTBDebugWindow_Base>::Value)>
	void RequestCreateWindow(const TOptional<FTBDebugWindowSettings> InWindowParams = {}, const FTBDebugWindowRequestEvent& InCallback = FTBDebugWindowRequestEvent());

	/// @brief Returns a list of all available registered debug windows.
	const TArray<TSubclassOf<UTBDebugWindow_Base>>& GetRegisteredDebugWindows() const;

	/// @brief Returns a list of all available registered debug windows, of a given subtype.
	/// @param InWindowClass The window class type to find debug windows for.
	/// @param bInclusive Should include parent class in output?
	TArray<TSubclassOf<UTBDebugWindow_Base>> GetRegisteredDebugWindowsOfType(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass, bool bInclusive = true) const;
	
	/// @brief Returns a list of all available registered debug windows, of a given subtype.
	/// @param InWindowClass The window class type to find debug a window for.
	TSubclassOf<UTBDebugWindow_Base> GetRegisteredDebugWindowOfType(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass) const;
	
	template<typename T UE_REQUIRES(TIsDerivedFrom<T, UTBDebugWindow_Base>::Value)>
	TSubclassOf<T> GetRegisteredDebugWindowOfType() const;
	
protected:

	/// @brief Called from the debug subsystem when the debugger is enabled/disabled.
	void OnDebugStateChanged(bool bState);

public:
	
	/// Broadcasts on tick right before debug windows are drawn to the screen.
	/// @note Only runs when the debugger is enabled/visible.
	FTBDebugWindowManagerEvent OnPreDrawEvent;

	/// Broadcasts on tick right after all debug windows have been drawn to the screen.
	/// @note Only runs when the debugger is enabled/visible.
	FTBDebugWindowManagerEvent OnPostDrawEvent;

	/// Broadcasts when a window is opened.
	FTBDebugWindowManagerWindowEvent OnWindowCreatedEvent;

	/// Broadcasts when a window is closed.
	FTBDebugWindowManagerWindowEvent OnWindowClosedEvent;
	
protected:

	UPROPERTY(Transient)
	TArray<TSubclassOf<UTBDebugWindow_Base>> RegisteredDebugWindows;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTBDebugWindow_Base>> DebugWindows;

	UPROPERTY(Transient)
	TArray<FTBDebugCreateWindowRequest> DebugWindowsPendingAdd;

	UPROPERTY(Transient)
	TArray<FTBDebugRemoveWindowRequest> DebugWindowsPendingRemoval;
};

template<typename T UE_REQUIRES_DEFINITION(TIsDerivedFrom<T, UTBDebugWindow_Base>::Value)>
FORCEINLINE T* UTBDebugWindowManager::TryCreateWindow(const TOptional<FTBDebugWindowSettings> InWindowParams)
{
	return Cast<T>(TryCreateWindow(T::StaticClass(), InWindowParams));
}

template<typename T UE_REQUIRES_DEFINITION(TIsDerivedFrom<T, UTBDebugWindow_Base>::Value)>
FORCEINLINE void UTBDebugWindowManager::RequestCreateWindow(const TOptional<FTBDebugWindowSettings> InWindowParams, const FTBDebugWindowRequestEvent& InCallback)
{
	RequestCreateWindow(T::StaticClass(), InWindowParams, InCallback);
}

template<typename T UE_REQUIRES_DEFINITION(TIsDerivedFrom<T, UTBDebugWindow_Base>::Value)>
TSubclassOf<T> UTBDebugWindowManager::GetRegisteredDebugWindowOfType() const
{
	return Cast<T>(GetRegisteredDebugWindowOfType(T::StaticClass()));
}