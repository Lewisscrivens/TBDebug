// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/TBDebugWindow_Base.h"

#include "Widgets/TBDebugWidget_ObjectSelector.h"

#include "TBDebugWindow_Camera.generated.h"

class USceneComponent;
class USceneCaptureComponent2D;

class UTBDebugComponent_ActorSelector;
class FTBDebugMouseCapture;

/// @brief Renders a scene capture component to view the world from another perspective.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Camera : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Camera();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Reset the camera location/rotation to the current pawns view location/rotation.
	void ResetCameraTransform();

	/// @brief Update the attachment state of the camera.
	void MarkAttachmentDirty();

	/// @brief Copy the local player's post process, projection, field of view and show flags to the camera.
	void MatchPlayerView();
	
protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void OnWindowRemoved() override;
	/// End UTBDebugWindow Override
	
	/// @brief Set up the world objects for the camera.
	void SetupCameraComponents();

	/// @brief Draw the menu bar for camera settings and attachment settings.
	void DrawMenuBar();
	
	/// @brief Called to draw the camera's location and frustum in the world.
	void DrawDebugComponents(float DeltaTime);

	/// @brief Enable/Disable input control for the camera window.
	void SetCameraInputEnabled(bool bEnabled);
	
	/// @brief Listens for ImGui input to add world location to the scene capture component for moving.
	void MoveCamera(float DeltaTime);
	
	/// @brief Listens for ImGui input to add world location to the scene capture component for rotating.
	void ControlCamera(float DeltaTime, const FVector2D& InMouseAcceleration);
	
	/// @brief Update the offset from the AttachComponent for the camera.
	void UpdateAttachmentOffset();
	
	UPROPERTY(Transient)
	TObjectPtr<USceneCaptureComponent2D> SceneCaptureComponent = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> AttachComponent = nullptr;
	
	UPROPERTY(Transient)
	FTBDebugWidget_ActorSelector AttachmentSelector;

private:
	
	float CameraSensitivity = 20.0f;
	float CameraSpeed = 500.0f;

	/// Scale of the render target against the size of the window, 1.0 renders at the size of the window.
	float RenderScale = 1.0f;
	
	bool bControllingCamera = false;
	bool bLockRotation = true;
	bool bDrawCameraLocation = false;
	bool bDrawFrustum = false;
	
	FVector RelativeAttachmentLocation = FVector::ZeroVector;
	FQuat RelativeAttachmentQuat = FQuat::Identity;
	FVector2D SavedCursorPosition = FVector2D::ZeroVector;

	/// Keeps the mouse to the camera while it is being controlled.
	TSharedPtr<FTBDebugMouseCapture> MouseCapture = nullptr;
};
