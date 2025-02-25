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

struct FGameplayTag;
struct FGameplayTagContainer;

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
	
	/// @brief Get the pawn using the game viewports world.
	static ATBDebugServerLiaison* GetLocalDebugLiaison();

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

	/// @brief Focus the main ImGui viewport if possible.
	static void TryFocusImGuiViewport();

	/// @brief Focus the game viewport if possible.
	static void TryFocusGameViewport();

	/// @brief Returns true if the game is being ran as standalone without networking.
	static bool IsStandalone();

	/// @brief Flush the local players input for any pressed keys.
	static void FlushPlayerInput();
	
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

	/// @brief Returns a gameplay tag container for all the root gameplay tags.
	static FGameplayTagContainer GetAllGameplayRootTags();

	/// @brief Returns a gameplay tags child tags. If bRecursive is enabled it will return all tags beneath the parent tag.
	static FGameplayTagContainer GetAllGameplayChildTags(const FGameplayTag ParentTag, bool bRecursive = true);

	/// @brief Returns the current frame rate.
	static float GetCurrentFrameRate();

	/// @brief Returns true if the given ECollisionChannel is implemented. False if not.
	static bool IsCollisionChannelValid(const ECollisionChannel Channel);
};