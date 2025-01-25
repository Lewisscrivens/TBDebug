// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Camera.generated.h"

class USceneComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UTBDebugComponent_ActorSelector;

/// @brief Debug Window that creates a scene capture component to view the world from another perspective.
UCLASS()
class DEBUGTOOLBOX_API UTBDebugWindow_Camera : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Camera();

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void DrawMenuBar() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Reset the camera location/rotation to the current pawns view location/rotation.
	void ResetCameraTransform();

protected:

	/// @brief Called to draw the camera's location and frustum in world.
	void DrawDebugComponents(float DeltaTime);
	
	/// @brief Update the attachment state of the camera.
	void UpdateAttachment();
	
	/// @brief Listens for ImGui input to add world location to the scene capture component for moving.
	void MoveCamera(float DeltaTime);
	
	/// @brief Listens for ImGui input to add world location to the scene capture component for rotating.
	void ControlCamera(float DeltaTime, const FVector2D& MouseAcceleration);
	
	/// @brief Update the offset from the AttachComponent for the camera.
	void UpdateAttachmentOffset();
	
	UPROPERTY(Transient)
	TObjectPtr<USceneCaptureComponent2D> SceneCaptureComponent = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugComponent_ActorSelector> AttachmentSelector = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> AttachComponent = nullptr;

private:
	
	float CameraSensitivity = 20.0f;
	float CameraSpeed = 500.0f;
	
	bool bCameraFocus = false;
	bool bLockRotation = true;

	bool bDrawCameraLocation = false;
	bool bDrawFrustem = false;

	FVector RelativeAttachmentLocation = FVector::ZeroVector;
	FQuat RelativeAttachmentQuat = FQuat::Identity;
	
	FVector2D SavedCursorPosition = FVector2D::ZeroVector;
};