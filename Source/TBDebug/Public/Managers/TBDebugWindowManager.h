// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include "Types/TBDebugTypes.h"

#include "TBDebugWindowManager.generated.h"

class UTBDebugWindow_Base;

DECLARE_MULTICAST_DELEGATE(FTBDebugWindowManagerEvent);
DECLARE_MULTICAST_DELEGATE_OneParam(FTBDebugWindowManagerTickEvent, float /* DeltaSeconds */);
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

UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugWindowManager : public UObject
{
	GENERATED_BODY()

	friend class UTBDebugSubsystem;
	
protected:
	
	void Initialize();
	void Deinitialize();
	
	/// @brief Register layout and other window-based actions in the debug menu.
	void RegisterMenuItems();
	
	/// @brief Tick any debug windows.
	void Tick(float DeltaSeconds);
	
	/// @brief Draw the debug windows to the screen. If bHidden, only tick the windows.
	void DrawWindows(bool bHidden);
	
	/// @brief Called from the debug subsystem when the debugger is enabled/disabled.
	void OnDebugStateChanged(bool bState);
	
	/// @brief Call all window functions for post-world actors initialized.
	void OnWorldPostInitialize(const FActorsInitializedParams& InParams);
	
	/// @brief Call all window functions for a world being destroyed.
	void OnWorldFinishDestroy(UWorld* InWorld);

	/// @brief Check if a world belongs to the game instance this debugger runs in.
	bool IsOwnedWorld(const UWorld* InWorld) const;
	
public:
	
	/// @brief Open an instance of the debug window class.
	/// @note DO NOT USE THIS WITHIN WINDOW DRAW CODE. (It will error due to modifying the window count during the draw loop)
	/// Instead, use RequestWindow and use the callback to react to the window opening if need-be.
	/// @param InWindowClass Window to create.
	/// @param InWindowParams Optional new windows settings.
	/// @returns The created window instance if successful, nullptr otherwise.
	UTBDebugWindow_Base* TryCreateWindow(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass, const TOptional<FTBDebugWindowSettings> InWindowParams = {});
	
	/// @brief Request a new instance of the debug window class at the start of the debug tick.
	/// @param InWindowClass Window to request creation for.
	/// @param InWindowParams Optional new windows settings.
	/// @param InCallback Callback event ran when the window is created and returns the created window instance.
	void RequestCreateWindow(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass, const TOptional<FTBDebugWindowSettings> InWindowParams = {}, const FTBDebugWindowRequestEvent& InCallback = FTBDebugWindowRequestEvent());

	/// @brief Request new instances of the debug window classes at the start of debug tick.
	/// @param InWindowClasses List of windows to request creation for.
	/// @param InCallback Called for each window when they are created and returns the created window instance.
	void RequestCreateWindows(const TArray<TSubclassOf<UTBDebugWindow_Base>>& InWindowClasses, const FTBDebugWindowsRequestEvent& InCallback = FTBDebugWindowsRequestEvent());

	/// @brief Request a new instance of a UTBDebugWindow_Custom at the start of debug tick.
	/// @param InDrawDelegate Called to draw the custom window being requested.
	/// @param InWindowParams Optional new windows settings.
	void RequestCustomWindow(FTBDebugWindowEvent InDrawDelegate, const TOptional<FTBDebugWindowSettings> InWindowParams = {});

	/// @brief Immediately closes and removes a window from the debug subsystem.
	/// @note DO NOT USE THIS WITHIN WINDOW DRAW CODE. (It will error due to modifying the window count during the draw loop)
	/// Instead, use RequestCloseWindow and use the callback to react to the window close/removal if need-be.
	/// @param InWindow The window instance to close.
	void CloseWindow(UTBDebugWindow_Base* InWindow);
	
	/// @brief Marks a window as pending removal, these are closed/removed at the end of the subsystems tick.
	/// @param InWindow The window instance requesting closure/removal.
	/// @param InCallback Called on successful closure/removal of the given window instance.
	void RequestCloseWindow(UTBDebugWindow_Base* InWindow, const FTBDebugWindowRequestEvent& InCallback = FTBDebugWindowRequestEvent());

	/// @brief Marks a list of windows as pending removal, these are closed/removed at the end of the subsystems tick.
	/// @param InWindows List of window instances requesting closure/removal.
	/// @param InCallback Called for each window when they are successfully closed/removed.
	void RequestCloseWindows(const TArray<UTBDebugWindow_Base*>& InWindows, const FTBDebugWindowsRequestEvent& InCallback = FTBDebugWindowsRequestEvent());

	/// @brief Immediately closes and removes all open windows from the debug system.
	/// @note DO NOT USE THIS WITHIN WINDOW DRAW CODE. (It will error due to modifying the window count during the draw loop)
	/// Instead, use RequestCloseAllWindows and use the callback to react to the window closing/removal if need-be.
	void CloseAllWindows();
	
	/// @brief Request all windows to be closed/removed at the end of the next draw frame.
	/// @param InCallback Called for each window when they are successfully closed/removed.
	void RequestCloseAllWindows(const FTBDebugWindowsRequestEvent& InCallback = FTBDebugWindowsRequestEvent());

	/// @returns List containing all open window instances.
	const TArray<UTBDebugWindow_Base*>& GetOpenWindows() const;

	/// @brief Return a debug window of the give class type.
	/// @param InWindowClass Window class type to find.
	/// @param InWindowName Windows instance unique name being queried.
	/// @note WindowID is the registered ImGui window name, if left blank, it will return the first instance of the windows class type if it exists.
	/// @returns Window instance found, nullptr otherwise.
	UTBDebugWindow_Base* FindWindow(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass, const FString& InWindowName = "");

	/// @brief Get a list of debug windows of the give class type.
	/// @param InWindowClass Window class type to find.
	TArray<UTBDebugWindow_Base*> FindWindows(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass);

	/// @brief Focus the first open window of the given class type that passes a test.
	/// @param InWindowClass Window class type to look for.
	/// @param InPredicate Returns true for the window to focus.
	/// @returns True if a window was focused, false if none passed or the instance limits are ignored.
	bool TryFocusWindow(const TSubclassOf<UTBDebugWindow_Base>& InWindowClass, const TFunctionRef<bool(const UTBDebugWindow_Base*)>& InPredicate);

	/// @brief Perform a given function in each registered window instance.
	void ForEachRegisteredWindow(TFunctionRef<void(TSubclassOf<UTBDebugWindow_Base>&)> InFunction);

	/// @brief Perform a given function in each open window instance.
	void ForEachOpenWindow(TFunctionRef<void(UTBDebugWindow_Base&)> InFunction);
	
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
	
	/// Called on tick right before debug windows are drawn to the screen.
	/// @note Only runs when the debugger is enabled/visible.
	FTBDebugWindowManagerEvent& OnPreDraw();

	/// Called on tick right after all debug windows have been drawn to the screen.
	/// @note Only runs when the debugger is enabled/visible.
	FTBDebugWindowManagerEvent& OnPostDraw();

	/// Called when a window is opened.
	FTBDebugWindowManagerWindowEvent& OnWindowCreated();

	/// Called when a window is closed.
	FTBDebugWindowManagerWindowEvent& OnWindowClosed();
	
	/// Called when the window manager is ticked.
	FTBDebugWindowManagerTickEvent& OnTick();
	
protected:

	/// All registered windows.
	UPROPERTY(Transient)
	TArray<TSubclassOf<UTBDebugWindow_Base>> RegisteredDebugWindows;

	/// All open windows.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTBDebugWindow_Base>> DebugWindows;

	/// All windows pending to be created/opened.
	UPROPERTY(Transient)
	TArray<FTBDebugCreateWindowRequest> DebugWindowsPendingAdd;

	/// All windows pending to be removed/closed.
	UPROPERTY(Transient)
	TArray<FTBDebugRemoveWindowRequest> DebugWindowsPendingRemoval;

	/// Ignore window instance limits.
	/// Allows you to open as many of any windows you want.
	UPROPERTY(Config)
	bool bIgnoreWindowInstanceLimits = false;
	
	FTBDebugWindowManagerEvent OnPreDrawEvent;
	FTBDebugWindowManagerEvent OnPostDrawEvent;
	FTBDebugWindowManagerWindowEvent OnWindowCreatedEvent;
	FTBDebugWindowManagerWindowEvent OnWindowClosedEvent;
	FTBDebugWindowManagerTickEvent OnTickEvent;
	
private:
	
	FDelegateHandle OnWorldPostInitializeHandle;
	FDelegateHandle OnWorldFinishDestroyHandle;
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
	return TSubclassOf<T>(GetRegisteredDebugWindowOfType(T::StaticClass()).Get());
}
