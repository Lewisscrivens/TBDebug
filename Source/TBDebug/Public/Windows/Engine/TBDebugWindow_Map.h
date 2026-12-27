// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Map.generated.h"

class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

/// @brief The part of the level the map captures.
UENUM()
enum class ETBDebugMapArea : uint8
{
	WorldBounds UMETA(ToolTip = "The whole level."),
	Player UMETA(ToolTip = "An area around the local player, which it follows while Render Live is on."),
	FreePan UMETA(ToolTip = "An area that starts at the local player. A right drag moves it, and scrolling changes its width.")
};

/// @brief Draws a top-down capture of the level with a marker for every pawn.
UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugWindow_Map : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Map();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void OnWindowRemoved() override;
	virtual void OnWorldDestroy(UWorld* InWorld) override;
	/// End UTBDebugWindow Override

	/// @brief Draw the options menu.
	void DrawMenuBar(UWorld* InWorld);

	/// @brief Draw the captured map with its markers, and handle zooming, panning and the right click menu.
	void DrawMap(UWorld* InWorld);

	/// @brief Get the screen position of a world location on the map.
	/// @param InCanvasMin Screen position of the top left of the map.
	/// @param InCanvasSize Size of the map on screen.
	FVector2D GetCanvasPosition(const FVector& InLocation, const FVector2D& InCanvasMin, const FVector2D& InCanvasSize) const;

	/// @brief Work out the area to capture and start a new top-down capture of it.
	void CaptureMap(UWorld* InWorld);

	/// @brief Move the middle of the map to the local player, which shows the next time it is captured.
	void CenterOnPlayer();

	/// @brief Cut away everything above the capture height and capture the level.
	void UpdateCaptureHeight();

	/// @brief Capture the level straight away, from above the middle of the map.
	void CaptureLevel();

	/// @brief Get the world Z the level is cut at, which is the capture height kept inside the level.
	float GetCutHeight() const;

	/// @brief Destroy the capture component and drop the render target.
	void ReleaseMap();

	UPROPERTY(Transient)
	TObjectPtr<USceneCaptureComponent2D> CaptureComponent = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget = nullptr;

	TWeakObjectPtr<UWorld> CapturedWorldWeak = nullptr;

	/// World location of the middle of the captured area, and its size along the world X and Y.
	FVector2D MapCenter = FVector2D::ZeroVector;
	FVector2D MapSize = FVector2D(10000.0, 10000.0);

	/// Middle of the visible part of the map from 0 to 1, and how far it is zoomed in.
	FVector2f ViewCenter = FVector2f(0.5f, 0.5f);
	float Zoom = 1.0f;

	/// World X and Y the right click menu was opened at.
	FVector2D MenuLocation = FVector2D::ZeroVector;

	/// Size of the map capture in pixels, before it is scaled by ResolutionScale.
	int32 ResolutionX = 2048;
	int32 ResolutionY = 2048;
	float ResolutionScale = 1.0f;

	UPROPERTY(Config)
	ETBDebugMapArea CaptureArea = ETBDebugMapArea::WorldBounds;

	static constexpr float MinCaptureWidth = 1000.0f;
	static constexpr float MaxCaptureWidth = 1000000.0f;
	static constexpr float DefaultCaptureWidth = 10000.0f;

	/// World size of the captured area along X and Y, when it is not the whole level.
	UPROPERTY(Config)
	float CaptureWidth = DefaultCaptureWidth;

	static constexpr float DefaultCaptureHeight = 1000.0f;

	/// World Z that everything above is cut away from, so the inside of a building can be seen.
	UPROPERTY(Config)
	float CaptureHeight = DefaultCaptureHeight;

	/// Lowest capture height, which is the bottom of the level.
	float MinCaptureHeight = 0.0f;

	/// Highest capture height, which is just above the top of the level. The camera is placed here.
	float MaxCaptureHeight = 0.0f;

	/// Set when the captured area was moved or zoomed, so it is captured again.
	bool bMapMoved = false;

	bool bRenderLive = false;
	bool bLocalPlayerOnly = true;
	bool bDrawPlayerNames = true;
	bool bDrawShadows = true;
};
