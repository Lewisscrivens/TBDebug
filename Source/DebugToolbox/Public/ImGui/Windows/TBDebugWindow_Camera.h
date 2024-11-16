// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "ImGui/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Camera.generated.h"

class AActor;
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
	virtual void Initialise() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Reset the camera location/rotation to the owning pawns eye view location/rotation.
	void ResetCameraTransform();

protected:

	/// @brief Draw the settings bar and contents for the scene capture components settings.
	void DrawCameraOptions(float DeltaTime);

	/// @brief Checks if attachment settings for the camera being attached to a given actor.
	void DrawAttachmentOptions();
	
	/// @brief Listens for ImGui input to add world location to the scene capture component for moving.
	void MoveCamera(float DeltaTime);
	
	/// @brief Listens for ImGui input to add world location to the scene capture component for rotating.
	void ControlCamera(float DeltaTime, const FVector2D& MouseAcceleration);
	
	UPROPERTY(Transient)
	TObjectPtr<USceneCaptureComponent2D> SceneCaptureComponent = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugComponent_ActorSelector> AttachmentSelector = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AActor> LastAttachmentActor = nullptr;

private:
	
	float FieldOfView = 90.0f;
	float CameraSensitivity = 20.0f;
	float CameraSpeed = 500.0f;
	
	bool bCameraFocus = false;
	bool bLockRotation = true;
	
	FVector2D SavedCursorPosition = FVector2D::ZeroVector;
};