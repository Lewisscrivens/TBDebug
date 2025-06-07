// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Types/TBDebugTypes.h"

class UObject;
class UWorld;
class UPlayerInput;
class ULocalPlayer;
class UGameInstance;
class APlayerController;
class UFunction;

class ATBDebugServerManager;
class ATBDebugServerLiaison;
class UTBDebugThemeManager;
class UTBDebugWindowManager;
class UTBDebugLayoutManager;
class UTBDebugMenuBarManager;
class UTBDebugWindow_Base;

struct FGameplayTag;
struct FGameplayTagContainer;

/// @brief Collection of miscellaneous utility functions used across TBDebug.
class TBDEBUG_API FTBDebugLibrary
{
	
public:

	/// @brief Get the current engines game instance.
	static UGameInstance* GetGameInstance();
	
	/// @brief Get the world using the game's viewport.
	static UWorld* GetWorld();

	/// @brief Get the active game viewport world's time in seconds.
	static float GetWorldTimeSeconds();

	/// @brief Get the local player using the game viewports world.
	static ULocalPlayer* GetLocalPlayer();
	
	/// @brief Get the player input using the game viewports world.
	static UPlayerInput* GetPlayerInput();
	
	/// @brief Get the player controller using the game viewports world.
	static APlayerController* GetLocalPlayerController();

	/// @brief Get the pawn using the game viewports world.
	static APawn* GetLocalPawn();

	/// @brief Get the debug subsystems server management actor.
	static ATBDebugServerManager* GetServerManager();
	
	/// @brief Get the local users debug liaison actor.
	static ATBDebugServerLiaison* GetLocalServerLiaison();

	/// @brief Get the debug theme management object.
	static UTBDebugThemeManager* GetThemeManager();

	/// @brief Get the debug window management object.
	static UTBDebugWindowManager* GetWindowManager();

	/// @brief Get the debug layout management object.
	static UTBDebugLayoutManager* GetLayoutManager();

	/// @brief Get the debug menu bar object.
	static UTBDebugMenuBarManager* GetMenuBarManager();

	/// @brief Get the ImGui Main Viewport Widget for this session.
	static TSharedPtr<SWidget> GetMainViewportWidget();

	/// @brief Focus the main ImGui viewport if possible.
	static void TryFocusImGuiViewport();

	/// @brief Focus the game viewport if possible.
	static void TryFocusGameViewport();

	/// @brief Returns true if the code path is running on standalone.
	static bool IsStandalone();

	/// @brief Returns true if the code path is running on a client.
	static bool IsClient();

	/// @brief Returns true if the code path is running on the server.
	static bool IsServer();

	/// @brief Flush the local players input for any pressed keys.
	static void FlushPlayerInput();
	
	/// @breif Returns name of object with its net and owners context.
	/// @param InObject Object to return the name for.
	/// @param InContextLevel Options for showing name under package path etc.
	/// See ETBNameContextLevel definition.
	///
	/// In editor there is extra info when running under a single process.
	/// @note Editor example: [S][Auth] SomeObjectsName (SomeOwner)
	/// This denotes an object that exists on the server with local role authority.
	///
	/// @note Non-Editor example: [Sim] SomeObjectsName (SomeOwner)
	///	This denotes an object that exists locally with the local role simulated proxy.
	/// 
	/// @note In standalone worlds it will just return the objects name.
	static FString GetObjectNameWithContext(const UObject* InObject, ETBNameContextLevel InContextLevel = ETBNameContextLevel::Partial);

	/// @brief Sorts an object list sorted in alphabetical/numerical order.
	static void SortObjectList(TArray<UObject*>& InObjects);

	/// @brief Returns true if the engine is focused on the OS. False otherwise.
	static bool IsGameViewportForegroundWindow();

	/// @brief Get an list of all the registered gameplay tags as strings.
	static TArray<FString> GetAllGameplayTagStrings();

	/// @brief Get a gameplay tag container for all the root gameplay tags.
	static FGameplayTagContainer GetAllGameplayRootTags();

	/// @brief Get a gameplay tags child tags. If bRecursive is enabled it will return all tags beneath the parent tag.
	static FGameplayTagContainer GetAllGameplayChildTags(const FGameplayTag InTag, bool bRecursive = true);

	/// @brief Gets the distance in terms of inheritance between two classes.
	/// @note Returns -1 if there is no inheritance / invalid classes are passed in.
	static int32 GetClassInheritanceDistance(const UClass* Child, const UClass* Parent);

	/// @brief Gets the distance in terms of inheritance between two struct types.
	/// @note Returns -1 if there is no inheritance / invalid structs are passed in.
	static int32 GetStructInheritanceDistance(const UScriptStruct* Child, const UScriptStruct* Parent);
	
	/// @brief Get the current frame rate of the application.
	static float GetCurrentFrameRate();

	/// @brief Check if a collision channel is valid.
	/// @returns Returns true if the given ECollisionChannel is implemented. False if not.
	static bool IsCollisionChannelValid(const ECollisionChannel Channel);

	/// @brief Get a functions full string including parameters.
	static FString GetFunctionString(const UFunction* InFunction);

	/// @brief Get a list of objects in the current play world.
	/// @param InClassType The class type to find (inclusive with child classes).
	/// @param InFilter Where valid objects will be retrieved from.
	/// @param bSort Should the returned list be sorted alphabetically in ascending order based off the object's name?
	/// @returns List of objects found of the given class type.
	static TArray<UObject*> GetObjectList(const TSubclassOf<UObject>& InClassType = UObject::StaticClass(), const ETBObjectFilter InFilter = ETBObjectFilter::All, bool bSort = true);

	/// @brief Get a list of objects in the current play world of type T.
	/// @param InFilter Where valid objects will be retrieved from.
	/// @param bSort Should the returned list be sorted alphabetically in ascending order based off the object's name?
	/// @returns List of objects found of the given class type T.
	template<typename T UE_REQUIRES(TIsDerivedFrom<T, UObject>::Value)>
	static TArray<T*> GetTypedObjectList(const ETBObjectFilter InFilter = ETBObjectFilter::All, bool bSort = true);
	
	/// @brief Get a list of classes that are subclasses of the given base class.
	/// @note If no base class is provided, all classes are returned.
	static TArray<UClass*> GetClassList(const UClass* BaseClass = nullptr);

	/// @brief Get a list of bound function names for the given FMulticastScriptDelegate.
	/// @note Since the invocation list is private/protected, we have to deconstruct the string to rebuild the function names.
	static TArray<FString> GetMulticastDelegateFunctionNames(FMulticastScriptDelegate* InDelegate);
	
	/// @brief Open the Actor debug window for a given actor.
	/// @param InActor Actor to open in a new TBDebugWindow_Actor instance.
	/// @param bReadOnly Will the parameters in the actor window be read-only? 
	static void OpenActorWindow(AActor* InActor, bool bReadOnly = false);
	
	/// @brief Open the Object debug window for a given object.
	/// @param InObject Object to open in a new TBDebugWindow_Object instance.
	/// @param bReadOnly Will the parameters in the object window be read-only? 
	static void OpenObjectWindow(UObject* InObject, bool bReadOnly = false);
	
	/// @brief Open the Struct debug window for a given script struct and memory.
	/// @param InScriptStruct Struct type to open in a new TBDebugWindow_Struct instance.
	/// @param InStructMemory Struct memory to view in the struct window.
	/// @param bReadOnly Will the parameters in the struct window be read-only? 
	static void OpenStructWindow(const UScriptStruct* InScriptStruct, void* InStructMemory, bool bReadOnly = false);

	/// @brief Open the Function debug window for a given object.
	/// @param InOwner Owning object of the function.
	/// @param InFunction Function to open in a new TBDebugWindow_Function instance.
	static void OpenFunctionWindow(UObject* InOwner, UFunction* InFunction);

	/// @brief Open the Function debug window for a given object.
	/// @param InDelegate Delegate to open in a new TBDebugWindow_Delegate instance.
	/// @param InFunction Template function so properties can be drawn in the delegate window.
	static void OpenDelegateWindow(FMulticastScriptDelegate* InDelegate, UFunction* InFunction);
	
	/// @brief Open Asset Registry debug window for the given AssetData.
	/// @param InAssetData Asset data to view in a TBDebugWindow_Asset instance.
	static void OpenAssetWindow(const FAssetData& InAssetData);
	
	/// @brief Open an operating systems file browser and return a selected file(s).
	/// @param InWindowTitle Title of the file browser window to open.
	/// @param InStartPath Path to navigate the file browser to when opened.
	/// @param InFileTypes File types that are selectable in the file browser.
	/// @param OutFilePaths Selected file paths.
	/// @return True if files was successfully selected, false otherwise.
	static bool OpenFileBrowserWindow(const FString& InWindowTitle, const FString& InStartPath, const FString& InFileTypes, TArray<FString>& OutFilePaths);

private:

	/// @brief Return the closest debug window class type in terms of inheritance for the given object.
	/// @param InObject Object to find the correct window type for.
	static TSubclassOf<UTBDebugWindow_Base> FindObjectWindowClass(UObject* InObject);

	/// @brief Return the closest debug window class type in terms of inheritance for the given struct.
	/// @param InScriptStruct Struct type to find the correct window for.
	static TSubclassOf<UTBDebugWindow_Base> FindStructWindowClass(const UScriptStruct* InScriptStruct);

	/// @brief Does the object pass the current object filter for the given world context.
	/// @param InObject Object to check.
	/// @param InClassType Class type filtering for.
	/// @param InFilter Filter to check against objects owning world.
	/// @param InWorldContext World context to check against.
	/// @returns True if passes filter, false otherwise.
	static bool PassesObjectFilter(const UObject* InObject, const TSubclassOf<UObject>& InClassType, const ETBObjectFilter InFilter, const UWorld* InWorldContext);
};

template <typename T UE_REQUIRES_DEFINITION(TIsDerivedFrom<T, UObject>::Value)>
TArray<T*> FTBDebugLibrary::GetTypedObjectList(const ETBObjectFilter InFilter, bool bSort)
{
	const UWorld* const WorldContext = GetWorld();
	if (!IsValid(WorldContext))
	{
		return {};
	}
	
	TArray<T*> TypedObjectList = {};
	for (TObjectIterator<T> It; It; ++It)
	{
		T* const TypedObject = *It;
		if (!PassesObjectFilter(TypedObject, T::StaticClass(), InFilter, WorldContext))
		{
			continue;
		}
		
		if (TypedObjectList.Contains(TypedObject))
		{
			continue;
		}
		
		TypedObjectList.Add(TypedObject);
	}
	
	TypedObjectList.Sort([](const T& First, const T& Second)
	{
		return GetNameSafe(&First) < GetNameSafe(&Second);
	});

	return TypedObjectList;	
}