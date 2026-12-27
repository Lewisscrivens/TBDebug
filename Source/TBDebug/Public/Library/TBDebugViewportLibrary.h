// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Types/TBDebugTypes.h"

#include <CollisionQueryParams.h>

class SWidget;
class AActor;
class USceneCaptureComponent2D;

struct FHitResult;
struct FPostProcessSettings;

/// @brief Game and ImGui viewport utility functions.
class TBDEBUG_API FTBDebugViewportLibrary
{
	
public:

	/// @brief Get the ImGui Main Viewport Widget for this session.
	static TSharedPtr<SWidget> GetMainViewportWidget();
	
	/// @brief Focus the main ImGui viewport if possible.
	static void TryFocusImGuiViewport();
	
	/// @brief Focus the game viewport if possible.
	static void TryFocusGameViewport();
	
	/// @brief Returns true if the engine is focused on the OS. False otherwise.
	static bool IsGameViewportForegroundWindow();
	
	/// @brief Get the scale to apply to sizes that were set up on a 4K display at 150% DPI scale.
	/// @note Always 1.0 when bUseViewportWindowScaling is disabled in the project settings.
	static float GetViewportScale();
	
	/// @brief Get position based off the EImGuiPosition with the given size and position values.
	/// @param InPositionOffset Position offset within InPosition and InSize.
	/// @param InPosition Base position to find positional offset for. (This should be the top left corner for ImGui)
	/// @param InSize Size of area to get position with in. (This should be the relative offset from InPosition to the bottom right corner for ImGui)
	/// @returns 2D Co-ordinates for the given position offset.
	static FVector2D GetPosition(const EImGuiPositionOffset InPositionOffset, const FVector2D& InPosition, const FVector2D& InSize);
	
	/// @brief Get the screen-space position based off the EImGuiPosition within the ImGui viewport.
	/// @param InPositionOffset Offset position to get within the viewport.
	/// @returns Viewports screen-space position for the InPositionOffset.
	static FVector2D GetViewportPosition(const EImGuiPositionOffset InPositionOffset);

	/// @brief Get the window-space position based off the EImGuiPosition within the ImGui viewport.
	/// @param InPositionOffset Offset position to get within window.
	/// @returns Active windows screen-space position for the InPositionOffset.
	static FVector2D GetWindowPosition(const EImGuiPositionOffset InPositionOffset);

	/// @brief Calculates the position of text with padding based on the specified position offset.
	/// @param InText The text to calculate the position for.
	/// @param InPosition The base position to calculate the text position from.
	/// @param InPositionOffset The offset to apply to the base position.
	/// @param InEdgePadding The padding to apply to the text position.
	/// @returns The calculated position of the text with the specified padding.
	static FVector2D GetTextPosition(const FString& InText, const FVector2D& InPosition, const EImGuiPositionOffset InPositionOffset, float InEdgePadding = 5.0f);

	/// @brief Draws ImGui text with optional shadow and screen location.
	/// @param InText String to draw on screen.
	/// @param InPositionOffset Offset location within window to draw the text.
	/// @param InColor Color to draw the text.
	/// @param bShadow Draw shadow behind the text to make it more visible against backgrounds of the same color.
	/// @param InEdgePadding Padding from the position offset.
	static void DrawScreenSpaceText(const FString& InText, const EImGuiPositionOffset InPositionOffset, const FColor& InColor = FColor::Red, bool bShadow = true, float InEdgePadding = 5.0f);
	
	/// @brief Draws ImGui text with optional shadow and screen location.
	/// @param InText String to draw on screen within the ImGui viewport.
	/// @param InPosition 2D screen-space offset to draw the text.
	/// @param InColor Color to draw the text.
	/// @param bShadow Draw shadow behind the text to make it more visible against backgrounds of the same color.
	static void DrawScreenSpaceText(const FString& InText, const FVector2D& InPosition, const FColor& InColor = FColor::Red, bool bShadow = true);

	/// @brief Draws ImGui text with optional shadow and window location.
	/// @note This will draw using the active windows draw list.
	/// @param InText String to draw on screen within the active window.
	/// @param InPositionOffset Offset location within window to draw the text.
	/// @param InColor Color to draw the text.
	/// @param bShadow Draw shadow behind the text to make it more visible against backgrounds of the same color.
	/// @param InEdgePadding Padding from the position offset.
	static void DrawWindowSpaceText(const FString& InText, const EImGuiPositionOffset InPositionOffset, const FColor& InColor = FColor::Red, bool bShadow = true, float InEdgePadding = 5.0f);
	
	/// @brief Draws ImGui text with optional shadow and window location.
	/// @note This will draw using the active windows draw list.
	/// @param InText String to draw on screen within the active window.
	/// @param InPosition 2D window-space offset to draw the text.
	/// @param InColor Color to draw the text.
	/// @param bShadow Draw shadow behind the text to make it more visible against backgrounds of the same color.
	static void DrawWindowSpaceText(const FString& InText, const FVector2D& InPosition, const FColor& InColor = FColor::Red, bool bShadow = true);

	/// @brief Draws ImGui text with optional shadow and screen location to a given draw list.
	/// @param InText String to draw on screen.
	/// @param InPosition 2D screen-space offset to draw the text.
	/// @param InColor Color to draw the text.
	/// @param bShadow Draw shadow behind the text to make it more visible against backgrounds of the same color.
	/// @param InDrawList ImGui draw list to add the text to.
	static void DrawText(const FString& InText, const FVector2D& InPosition, const FColor& InColor, bool bShadow, ImDrawList* InDrawList);
	
	/// @brief Get ImGui screen position from world location.
	/// @param InLocation World location to convert to a screen-space 2D offset.
	/// @returns Screen-space 2D offset.
	static FVector2D WorldSpaceToScreenSpace(const FVector& InLocation);

	/// @brief Check if a screen-space position is valid.
	/// @param InLocation 2D screen-space location to check.
	/// @returns True if the screen position is valid, false otherwise.
	static bool IsValidScreenPosition(const FVector2D& InLocation);

	/// @brief Check if a given world location is on screen. (Even if it's behind something else)
	/// @param InLocation 3D world-space location to check.
	/// @returns True if the world location is on screen, false otherwise.
	static bool IsPointOnScreen(const FVector& InLocation);

	/// @brief Draw rect in screen-space from a given world location and box extent.
	/// @param InLocation World location to translate to screen-space.
	/// @param InExtent 2D extent for the calculated screen-space location to draw the box.
	/// @param InColor Color to draw the screen-space box.
	/// @param InContext Optional context string to draw at the centre of the box.
	static void DrawScreenSpaceBox(const FVector& InLocation, const FVector& InExtent, const FColor& InColor = FColor::Red, const FString& InContext = "");

	/// @brief Draw rect in screen-space for a given actor.
	/// @param InActor Actor to draw screen-space box for.
	/// @param InColor Color to draw the screen-space box.
	/// @param InContext Optional context string to draw at the centre of the box.
	static void DrawActorScreenSpaceBox(const AActor* InActor, const FColor& InColor = FColor::Red, const FString& InContext = "");

	/// @brief Get the mouse world position and direction from the ImGui viewport.
	/// @param OutMouseWorldLocation The mouse location projected into world-space.
	/// @param OutMouseWorldDirection The mouse direction projected into world-space.
	/// @returns True if it was a success, false otherwise.
	static bool GetImGuiMouseWorldPositionAndDirection(FVector& OutMouseWorldLocation, FVector& OutMouseWorldDirection);
	
	/// @brief Get the mouse world position and direction from the game viewport.
	/// @param OutMouseWorldLocation The mouse location projected into world-space.
	/// @param OutMouseWorldDirection The mouse direction projected into world-space.
	/// @returns True if it was a success, false otherwise.
	static bool GetGameMouseWorldPositionAndDirection(FVector& OutMouseWorldLocation, FVector& OutMouseWorldDirection);
	
	/// @brief Perform a line trace in the viewport using the mouse cursor projected onto the world by channel.
	/// @param OutHit First blocking hit found.
	/// @param InTraceDistance Distance from the mouse into the world to trace.
	/// @param InTraceChannel The 'channel' that this ray is in, used to determine which components to hit.
	/// @param InParams Additional parameters used for the trace.
	/// @param InResponseParam ResponseContainer to be used for this trace.
	/// @returns True if a blocking hit is found, false otherwise.
	static bool ViewportLineTraceByChannel(FHitResult& OutHit, float InTraceDistance, ECollisionChannel InTraceChannel, const FCollisionQueryParams& InParams = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams& InResponseParam = FCollisionResponseParams::DefaultResponseParam);

	/// @brief Perform a line trace in the viewport using the mouse cursor projected onto the world by object type.
	/// @param OutHit First blocking hit found.
	/// @param InTraceDistance Distance from the mouse into the world to trace.
	/// @param InObjectQueryParams List of object types it's looking for.
	/// @param InParams Additional parameters used for the trace.
	/// @returns True if a blocking hit is found, false otherwise.
	static bool ViewportLineTraceByChannel(FHitResult& OutHit, float InTraceDistance, const FCollisionObjectQueryParams& InObjectQueryParams, const FCollisionQueryParams& InParams = FCollisionQueryParams::DefaultQueryParam);

	/// @brief Perform a line trace in the viewport using the mouse cursor projected onto the world by collision profile.
	/// @param OutHit First blocking hit found.
	/// @param InTraceDistance Distance from the mouse into the world to trace.
	/// @param InProfileName The 'profile' used to determine which components to hit.
	/// @param InParams Additional parameters used for the trace.
	/// @returns True if a blocking hit is found, false otherwise.
	static bool ViewportLineTraceByChannel(FHitResult& OutHit, float InTraceDistance, FName InProfileName, const FCollisionQueryParams& InParams = FCollisionQueryParams::DefaultQueryParam);

	/// @brief Create a scene capture in the local player's world that has the look of their view.
	/// @note It is drawn and kept up to date with FTBDebugWidgetLibrary::DrawSceneCapture.
	/// @param InSize Size of the texture it captures to.
	/// @returns Null if there is no local player.
	static USceneCaptureComponent2D* CreateSceneCapture(const FIntPoint& InSize);

	/// @brief Copy the local player's post process, projection, field of view and show flags to a scene capture.
	static void MatchPlayerView(USceneCaptureComponent2D* InSceneCapture);

	/// @brief Set the post process settings of a scene capture, with the global illumination and reflections of the game.
	static void SetSceneCapturePostProcess(USceneCaptureComponent2D* InSceneCapture, const FPostProcessSettings& InSettings);
};
