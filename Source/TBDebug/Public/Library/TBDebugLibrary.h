// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Engine/EngineTypes.h>
#include <Engine/EngineBaseTypes.h>

#include "Types/TBDebugTypes.h"

class UObject;
class UWorld;
class UPlayerInput;
class ULocalPlayer;
class UGameInstance;
class USceneComponent;
class APlayerController;
class UNetConnection;
class AActor;
class APawn;
class UFunction;

struct FGameplayTag;
struct FGameplayTagContainer;

class ATBDebugServerProxy;
class UTBDebugServerLiaisonComponent;
class UTBDebugThemeManager;
class UTBDebugPerformanceManager;
class UTBDebugWatchManager;
class UTBDebugGraphManager;
class UTBDebugNetManager;
class UTBDebugAudioManager;
class UTBDebugLoadManager;
class UTBDebugInputManager;
class UTBDebugWindowManager;
class UTBDebugLayoutManager;
class UTBDebugMenuBarManager;
class UTBDebugWindow_Base;

#define GET_STRUCT_NAME(StructName) ((void)sizeof(StructName), TEXT(#StructName))

/// @brief Collection of miscellaneous utility functions used across TBDebug.
class TBDEBUG_API FTBDebugLibrary
{
	
public:
	
	/// @brief Get the active world's time in seconds.
	static float GetWorldTimeSeconds();

	/// @brief Get the local player using the game viewports world.
	static ULocalPlayer* GetLocalPlayer();
	
	/// @brief Set the time dilation of a world. If we are on a client, this asks the server to change it.
	static void SetTimeDilation(const UWorld* InWorld, float InTimeDilation);

	/// @brief Set the gravity of a world. If we are on a client, this asks the server to change it.
	/// @param InGravityZ Gravity in cm/s^2, where a negative value is down.
	static void SetGravity(const UWorld* InWorld, float InGravityZ);

	/// @brief Get the name of the native function at an address, with its file and line.
	/// @returns The address as text if the function has no debug symbols.
	/// @note Names are looked up on another thread as it can take seconds, until then "Resolving..." is returned.
	static FString GetFunctionName(uint64 InProgramCounter);

	/// @brief Get the player input using the game viewports world.
	static UPlayerInput* GetPlayerInput();
	
	/// @brief Get the player controller using the game viewports world.
	static APlayerController* GetLocalPlayerController();

	/// @brief Get the player controller that the local player is viewing the world from.
	/// @note This is the debug camera's controller while it's active. Use GetLocalPlayerController to always get the one possessing the local pawn.
	static APlayerController* GetViewingPlayerController();

	/// @brief Get the net connection of the local player.
	/// @returns Null if the player has no connection, such as in standalone or as the host.
	static UNetConnection* GetLocalNetConnection();

	/// @brief Get the pawn using the game viewports world.
	static APawn* GetLocalPawn();

	/// @brief Teleport the local player to the ground at a world X and Y. If we are on a client, this asks the server to do it.
	/// @param InWorld World the player is in.
	/// @param InLocation World X and Y to teleport to.
	/// @param InTraceHeight World Z to start tracing down from to find the ground.
	/// @returns True if there was ground to teleport to, false otherwise.
	static bool TeleportLocalPlayerToGround(const UWorld* InWorld, const FVector2D& InLocation, double InTraceHeight);

	/// @brief Get the debug subsystems server proxy actor.
	static ATBDebugServerProxy* GetServerProxy();
	
	/// @brief Get the local users debug liaison actor.
	static UTBDebugServerLiaisonComponent* GetLocalServerLiaison();

	/// @brief Get the debug theme management object.
	static UTBDebugThemeManager* GetThemeManager();

	/// @brief Get the debug performance management object.
	static UTBDebugPerformanceManager* GetPerformanceManager();

	/// @brief Get the debug watch management object.
	static UTBDebugWatchManager* GetWatchManager();

	/// @brief Get the debug graph management object.
	static UTBDebugGraphManager* GetGraphManager();

	/// @brief Get the debug net management object.
	static UTBDebugNetManager* GetNetManager();

	/// @brief Get the debug audio management object.
	static UTBDebugAudioManager* GetAudioManager();

	/// @brief Get the debug load management object.
	static UTBDebugLoadManager* GetLoadManager();

	/// @brief Get the debug input management object.
	static UTBDebugInputManager* GetInputManager();

	/// @brief Get the debug window management object.
	static UTBDebugWindowManager* GetWindowManager();

	/// @brief Get the debug layout management object.
	static UTBDebugLayoutManager* GetLayoutManager();

	/// @brief Get the debug menu bar object.
	static UTBDebugMenuBarManager* GetMenuBarManager();
	
	/// @brief Return the storage registry for static widget data.
	static FTBDebugDataRegistry& GetDataRegistry();
	
	/// @brief Enter selection debug mode and call the callback function when an actor is selected.
	static bool TryEnterSelectionMode(const FTBDebugObjectFilter& InSelectionFilter, const FTBDebugSelectionEvent& InSelectionCallback);
	
	/// @brief Exit selection mode.
	static void ExitSelectionMode();
	
	/// @brief Get the net mode from the current play world.
	static ENetMode GetNetMode();
	
	/// @brief Returns name of an object with its net and owners context.
	/// @param InObject Object to return the name for.
	/// @param InContextLevel Options for showing the name under a package path.
	/// See ETBNameContextLevel definition.
	///
	/// In the editor, there is extra info when running under a single process.
	/// @note Editor example: [S][Auth] SomeObjectsName (SomeOwner)
	/// This denotes an object that exists on the server with local role authority.
	///
	/// @note Non-Editor example: [Sim] SomeObjectsName (SomeOwner)
	///	This denotes an object that exists locally with the local role simulated proxy.
	/// 
	/// @note In standalone worlds it will just return the object name.
	static FString GetObjectNameWithContext(const UObject* InObject, ETBNameContextLevel InContextLevel = ETBNameContextLevel::Partial);

	/// @brief Sorts an object list sorted in alphabetical/numerical order.
	static void SortObjectList(TArray<TObjectPtr<UObject>>& InObjects);

	/// @brief Sorts a class list sorted in alphabetical/numerical order, including class prefixes if a native class.
	static void SortClassList(TArray<TObjectPtr<UClass>>& InClasses);

	/// @brief Sorts an asset list sorted in alphabetical/numerical order, including class prefixes if a native class.
	static void SortAssetList(TArray<FAssetData>& InAssets);

	/// @brief Get an list of all the registered gameplay tags as strings.
	static TArray<FString> GetAllGameplayTagStrings();

	/// @brief Get a gameplay tag container for all the root gameplay tags.
	static FGameplayTagContainer GetAllGameplayRootTags();

	/// @brief Get a gameplay tags child tags. If bRecursive is enabled, it will return all tags beneath the parent tag.
	static FGameplayTagContainer GetAllGameplayChildTags(const FGameplayTag InTag, bool bRecursive = true);

	/// @brief Gets the distance in terms of inheritance between two classes.
	/// @note Returns -1 if there is no inheritance / invalid classes are passed in.
	static int32 GetClassInheritanceDistance(const UClass* Child, const UClass* Parent);

	/// @brief Gets the distance in terms of inheritance between two struct types.
	/// @note Returns -1 if there is no inheritance / invalid structs are passed in.
	static int32 GetStructInheritanceDistance(const UScriptStruct* Child, const UScriptStruct* Parent);
	
	/// @brief Get the current frame rate of the application.
	static float GetCurrentFrameRate();

	/// @brief Get the transform component for the given object if it has one.
	/// @param InObject The object to retrieve the transform component for.
	/// @note For an actor-based object, this will return the root component, for anything else it
	/// will be cast to a USceneComponent and null if it is not a USceneComponent.
	static USceneComponent* GetTransformComponent(UObject* InObject);

	/// @brief Check if a collision channel is valid.
	/// @returns Returns true if the given ECollisionChannel is implemented. False if not.
	static bool IsCollisionChannelValid(const ECollisionChannel Channel);

	/// @brief Get a function full string including its parameters.
	static FString GetFunctionString(const UFunction* InFunction);

	/// @brief Returns a list of all functions for the given object that pass an optional search filter.
	/// @param InObject Object to find all functions for.
	/// @param InSearchFilter Filter string against all functions returned.
	static TArray<UFunction*> GetFunctions(const UObject* InObject, const FString& InSearchFilter = "");
	
	/// @brief Get a list of objects in the current play world using the given filter.
	/// @param InFilter The filter options for the objects being gathered.
	/// @param bForceRefresh Should we cache a fresh list of objects?
	/// @returns List of objects found that pass the given filter.
	static const TArray<UObject*>& GetObjects(const FTBDebugObjectFilter& InFilter, bool bForceRefresh = false);

	/// @brief Get a list of classes using the given filter.
	/// @param InFilter The filter options for the classes being gathered.
	/// @param bForceRefresh Should we cache a fresh list of classes?
	/// @returns List of classes found that pass the given filter.
	static const TArray<UClass*>& GetClasses(const FTBDebugObjectFilter& InFilter, bool bForceRefresh = false);

	/// @brief Get a list of assets using the given filter.
	/// @param InFilter The filter options for the assets being gathered.
	/// @param bForceRefresh Should we cache a fresh list of assets?
	/// @returns List of assets found that pass the given filter.
	static const TArray<FAssetData>& GetAssets(const FTBDebugAssetFilter& InFilter, bool bForceRefresh = false);
	
	/// @brief Returns the class CPP name if native, Asset name otherwise.
	/// @param InClass The class to return the name for.
	/// @returns CPP or Asset class name.
	static FString GetClassName(const UClass* InClass);

	/// @brief Returns the correct owning levels name.
	/// @note Persistent level if in the main level or streamed world asset name if in a streamed level.
	/// @param InObject The object to return the owning level name for.
	/// @returns Owning level name.
	static FString GetOwningLevelName(const UObject* InObject);

	/// @brief Returns the objects owning an actor if it has one.
	/// @param InObject The object to return the owning actor for.
	static AActor* GetOwningActor(const UObject* InObject);

	/// @brief Get a list of bound function names for the given FMulticastScriptDelegate.
	/// @note Since the invocation list is private/protected, we have to deconstruct the string to rebuild the function names.
	static TArray<FString> GetMulticastDelegateFunctionNames(FMulticastScriptDelegate* InDelegate);

	/// @brief Open the Object debug window for a given object.
	/// @note If it is already open, its window is focused instead.
	/// @param InObject Object to open in a new TBDebugWindow_Object instance.
	/// @param bReadOnly Will the parameters in the object window be read-only? 
	static void OpenObjectWindow(UObject* InObject, bool bReadOnly = false);

	/// @brief Open the Function debug window for a given object.
	/// @note If it is already open, its window is focused instead.
	/// @param InOwner Owning the object of the function.
	/// @param InFunction Function to open in a new TBDebugWindow_Function instance.
	/// @param bReadOnly Should the opened window only allow viewing the function?
	static void OpenFunctionWindow(UObject* InOwner, UFunction* InFunction, bool bReadOnly = false);

	/// @brief Open the Delegate debug window for a given delegate.
	/// @note If it is already open, its window is focused instead.
	/// @param InDelegate Delegate to open in a new TBDebugWindow_Delegate instance.
	/// @param InFunction Template function so properties can be drawn in the delegate window.
	/// @param InDelegateOwner The object the delegate is a member of. When given, the window closes once that object is destroyed.
	/// @param bReadOnly Should the opened window only allow viewing the delegate bindings?
	static void OpenDelegateWindow(FMulticastScriptDelegate* InDelegate, UFunction* InFunction, UObject* InDelegateOwner = nullptr, bool bReadOnly = false);
	
	/// @brief Open the Asset Registry debug window for the given AssetData.
	/// @note If the window is already open, it goes to the asset instead.
	/// @param InAssetData Asset data to view in a TBDebugWindow_Asset instance.
	static void OpenAssetWindow(const FAssetData& InAssetData);
	
	/// @brief Open an operating systems file browser and return a selected file(s).
	/// @note Only available on desktop platforms. Always returns false elsewhere.
	/// @param InWindowTitle Title of the file browser window to open.
	/// @param InStartPath Path to navigate the file browser to when opened.
	/// @param InFileTypes File types that are selectable in the file browser.
	/// @param OutFilePaths Selected file paths.
	/// @returns True if files was successfully selected, false otherwise.
	static bool OpenFileBrowserWindow(const FString& InWindowTitle, const FString& InStartPath, const FString& InFileTypes, TArray<FString>& OutFilePaths);

	/// @brief Does the object pass the current object filter for the given world context?
	/// @param InObject Object to check.
	/// @param InFilter Filter to check against objects owning world.
	/// @returns True if passes filter, false otherwise.
	static bool PassesObjectFilter(const UObject* InObject, const FTBDebugObjectFilter& InFilter);
	
private:

	/// @brief Return the closest debug window class type in terms of inheritance for the given object.
	/// @param InObject Object to find the correct window type for.
	static TSubclassOf<UTBDebugWindow_Base> FindObjectWindowClass(UObject* InObject);
};
