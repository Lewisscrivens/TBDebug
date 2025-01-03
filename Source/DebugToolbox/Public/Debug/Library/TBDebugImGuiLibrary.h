// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

class UObject;
class UWorld;
class UPlayerInput;
class ULocalPlayer;
class UGameInstance;
class APlayerController;

class ATBDebugServerLiaison;
class UTBDebugThemeManager;
class UTBDebugWindowManager;
class UTBDebugLayoutManager;
class UTBDebugMenuBar;

struct FGameplayTagNode;

class DEBUGTOOLBOX_API UTBDebugImGuiLibrary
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
	
	/// @brief Get the debug server liaison actor.
	static ATBDebugServerLiaison* GetDebugServerLiaison();

	/// @brief Get the debug theme management object.
	static UTBDebugThemeManager* GetThemeManager();

	/// @brief Get the debug window management object.
	static UTBDebugWindowManager* GetWindowManager();

	/// @brief Get the debug layout management object.
	static UTBDebugLayoutManager* GetLayoutManager();

	/// @brief Get the debug menu bar object.
	static UTBDebugMenuBar* GetMenuBar();

	/// @brief Get the ImGui Main Viewport Widget for this session.
	static TSharedPtr<SWidget> GetMainViewportWidget();

	/// @brief Returns true if the game is being ran as standalone without networking.
	static bool IsStandalone();

	/// @breif Returns name of object with its net and owners context.
	/// @param bWithOwnerContext, Should also include owners/outers name.
	///
	/// In editor there is extra info when running under a single process.
	/// @note Editor example: [S][Auth] SomeObjectsName (SomeOwner)
	/// This denotes an object that exists on the server with local role authority.
	///
	/// @note Non-Editor example: [Sim] SomeObjectsName (SomeOwner)
	///	This denotes an object that exists locally with the local role simulated proxy.
	/// 
	/// @note In standalone worlds it will just return the objects name.
	static FString GetObjectNameWithContext(const UObject* Object, bool bWithOwnerContext = true);

	/// @brief Sorts an object list sorted in alphabetical/numerical order.
	static void SortObjectList(TArray<UObject*>& ObjectList);

	/// @brief Returns true if the engine is focused on the OS. False otherwise.
	static bool IsGameViewportForegroundWindow();

	/// @brief Returns an array of all the gameplay tag strings registered.
	static TArray<FString> GetAllGameplayTagStrings();

	/// @brief Returns the current frame rate.
	static float GetCurrentFrameRate();

private:

	/// @brief will add the current gameplay tag node strings to the array and
	/// call itself on their children tags if they have any.
	static void GetTagStringRecursive_Internal(const TArray<TSharedPtr<FGameplayTagNode>>& TagNodes, TArray<FString>& OutTagStrings);
};