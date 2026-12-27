// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Camera/CameraModifier.h>
#include <Camera/CameraTypes.h>
#include <Engine/Scene.h>

#include "Widgets/TBDebugWidget_SearchBar.h"
#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Player.generated.h"

class APlayerCameraManager;
class APlayerController;
class UCheatManager;

/// @brief Overrides parts of the local player's camera view with the values set in the player window.
UCLASS()
class UTBDebugCameraModifier : public UCameraModifier
{
	GENERATED_BODY()

public:

	UTBDebugCameraModifier();

	/// Begin UCameraModifier Override
	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;
	/// End UCameraModifier Override

	TOptional<float> FieldOfView = TOptional<float>();
	TOptional<float> OrthoWidth = TOptional<float>();
	TOptional<float> NearClipPlane = TOptional<float>();
	TOptional<float> AspectRatio = TOptional<float>();
	TOptional<float> PostProcessWeight = TOptional<float>();
	TOptional<bool> bConstrainAspectRatio = TOptional<bool>();

	/// Post process settings blended over everything else.
	UPROPERTY(Transient)
	FPostProcessSettings PostProcessSettings;
};

/// @brief Shows the local player, its cheats, camera and post process settings.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Player : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Player();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowRemoved() override;
	/// End UTBDebugWindow Override

	/// @brief Draw the local player's objects and pawn state.
	void DrawPlayerTab(APlayerController* InPlayerController);

	/// @brief Draw every cheat of the cheat manager and its extensions, where each of them can be run.
	void DrawCheatsTab(UCheatManager* InCheatManager);

	/// @brief Draw the table rows of a cheat, one for each of its inputs.
	/// @param OutCommand Set to the console command that runs the cheat when its button is pressed.
	void DrawCheat(UFunction* InCheat, FString& OutCommand);

	/// @brief Draw the camera's tools, view and modifiers.
	void DrawCameraTab(APlayerCameraManager* InCameraManager);

	/// @brief Draw the table of camera tools.
	void DrawCameraTools(const FMinimalViewInfo& InView);

	/// @brief Draw the camera view, where some values can be edited.
	void DrawCameraView(APlayerCameraManager* InCameraManager);

	/// @brief Trace along the camera's view, then draw what it hits in the world and in a table.
	void DrawLookAt(const APlayerCameraManager* InCameraManager);

	/// @brief Draw the frustum of the view that culling is frozen at.
	void DrawFrozenFrustum(const UWorld* InWorld) const;

	/// @brief Draw the table of camera modifiers.
	void DrawCameraModifiers(APlayerCameraManager* InCameraManager);

	/// @brief Get the modifier that applies the edited camera values, adding it to the camera the first time.
	UTBDebugCameraModifier* FindOrAddCameraModifier(APlayerCameraManager* InCameraManager);

	/// @brief Toggle the engine's FreezeRendering on the local player's view.
	void ToggleFreezeRendering();

	/// @brief Draw every post process setting of the camera, where each of them can be edited.
	void DrawPostProcessTab(APlayerCameraManager* InCameraManager);

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugCameraModifier> CameraModifier = nullptr;

	FTBDebugWidget_SearchBar CheatsSearchFilter;
	FTBDebugWidget_SearchBar PostProcessSearchFilter;

	/// View of the local player's camera at the moment the frustum was frozen.
	FMinimalViewInfo FrozenView;

	/// True while culling is frozen and the frozen view's frustum is drawn in the world.
	bool bFreezeFrustum = false;

	/// True while the camera's line of sight is traced and drawn in the world.
	bool bDrawLookAt = false;
};
