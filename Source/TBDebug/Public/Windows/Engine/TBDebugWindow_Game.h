// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Widgets/TBDebugWidget_SearchBar.h"
#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Game.generated.h"

class APawn;
class APlayerState;

/// @brief Shows the games general information, the players in the game and the available maps.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Game : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Game();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	/// End UTBDebugWindow Override

	/// @brief Draw the general information about the games current state.
	void DrawInfoTab();

	/// @brief Draw the table of every player in the game.
	void DrawPlayersTab();

	/// @brief Draw a player's right click menu.
	void DrawPlayerMenu(APlayerState* InPlayerState);

	/// @brief Teleport a pawn next to another, asking the server to do it when this is a client.
	void TeleportPawnToPawn(APawn* InPawn, const APawn* InTargetPawn);

	/// @brief Kick a player from the game, asking the server to do it when this is a client.
	void KickPlayer(APlayerState* InPlayerState);

	/// @brief Draw the levels that can be opened.
	void DrawMapsTab();

	/// @brief Move the server and its players to another level, asking the server to do it when this is a client.
	void ServerTravel(const FString& InLevelPath);

	/// @brief Find every level in the asset registry.
	void RefreshMaps();

	/// Time dilation while it is being dragged.
	TOptional<float> DraggedTimeDilation = TOptional<float>();

	FTBDebugWidget_SearchBar MapsSearchFilter;

	/// Package paths of the levels that can be opened.
	TArray<FString> MapPaths;
};
