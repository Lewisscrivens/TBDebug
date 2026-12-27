// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Engine/Scene.h>

#include "Widgets/TBDebugWidget_SearchBar.h"
#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_FlyCam.generated.h"

class AActor;
class ACameraActor;
class AHUD;
class APlayerController;
class ULocalPlayer;
class USceneCaptureComponent2D;
class UUserWidget;

class FTBDebugMouseCapture;

enum class ESlateVisibility : uint8;

/// @brief How the camera moves from a key to the next one.
UENUM()
enum class ETBDebugFlyCamInterpolation : uint8
{
	Smooth UMETA(ToolTip = "Curve through the keys without stopping at them."),
	Ease UMETA(ToolTip = "Straight line to the next key that starts and stops gently."),
	Linear UMETA(ToolTip = "Straight line to the next key at one speed."),
	Cut UMETA(ToolTip = "Stay at this key, then jump to the next one.")
};

/// @brief What the gizmo of the selected key changes.
UENUM()
enum class ETBDebugFlyCamGizmo : uint8
{
	None UMETA(ToolTip = "No gizmo is drawn."),
	Location UMETA(ToolTip = "Drag the location of the key."),
	Rotation UMETA(ToolTip = "Drag the rotation of the key."),
	Curve UMETA(ToolTip = "Drag the handle that bends the path at the key, which is used by Smooth.")
};

/// @brief Where the fly cam is and how it sees the world.
USTRUCT()
struct FTBDebugFlyCamView
{
	GENERATED_BODY()

	UPROPERTY(Config)
	FVector Location = FVector::ZeroVector;

	UPROPERTY(Config)
	FRotator Rotation = FRotator::ZeroRotator;

	UPROPERTY(Config)
	float FieldOfView = 90.0f;

	/// @note Saved by the key as PostProcessText.
	UPROPERTY(Transient)
	FPostProcessSettings PostProcess;
};

/// @brief The fly cam at a time in a shot.
USTRUCT()
struct FTBDebugFlyCamKey
{
	GENERATED_BODY()

	/// Time from the start of the shot in seconds.
	UPROPERTY(Config)
	float Time = 0.0f;

	UPROPERTY(Config)
	FTBDebugFlyCamView View;

	/// How the camera moves from this key to the next one.
	UPROPERTY(Config)
	ETBDebugFlyCamInterpolation Interpolation = ETBDebugFlyCamInterpolation::Smooth;

	/// How fast time passes in the world.
	UPROPERTY(Config)
	float TimeDilation = 1.0f;

	/// How far the screen is faded to black, from 0 to 1.
	UPROPERTY(Config)
	float Fade = 0.0f;

	/// Has the velocity been set by hand? It is worked out from the keys either side if not.
	UPROPERTY(Config)
	bool bCustomVelocity = false;

	/// Velocity of the camera as it passes the key, which bends the path.
	UPROPERTY(Config)
	FVector Velocity = FVector::ZeroVector;

	/// The post process settings of the view that are not the default.
	UPROPERTY(Config)
	FString PostProcessText = "";
};

/// @brief A camera move made of keys in the order of their time.
USTRUCT()
struct FTBDebugFlyCamShot
{
	GENERATED_BODY()

	/// @brief Get the time of the last key.
	float GetLength() const;

	/// @brief Find the last key at or before a time.
	/// @returns INDEX_NONE if there is no key before the time.
	int32 FindKey(float InTime) const;

	/// @brief Find the key at a time.
	/// @returns INDEX_NONE if there is no key at the time.
	int32 FindKeyAt(float InTime) const;

	/// @brief Add a key where its time puts it.
	/// @returns Index of the key.
	int32 AddKey(const FTBDebugFlyCamKey& InKey);

	/// @brief Change the time of a key, which can move it past other keys.
	/// @returns New index of the key.
	int32 MoveKey(int32 InIndex, float InTime);

	/// @brief Change the time of a key and move every key after it by the same amount.
	void MoveKeysFrom(int32 InIndex, float InTime);

	/// @brief Stretch the keys over a new length.
	void SetLength(float InLength);

	/// @brief Change the times of the keys so the camera moves at the same speed between them.
	/// @note Cuts and turns on the spot keep the time they have.
	void EvenOutSpeed();

	/// @brief Get the camera at a time, without its post process settings.
	void GetCamera(float InTime, FVector& OutLocation, FRotator& OutRotation, float& OutFieldOfView) const;

	/// @brief Get everything about the shot at a time, blended between the keys either side.
	FTBDebugFlyCamKey Evaluate(float InTime) const;

	/// @brief Get how fast the camera moves, turns and zooms as it passes a key.
	void GetKeyVelocity(int32 InIndex, FVector& OutLocation, FVector& OutRotation, float& OutFieldOfView) const;

	/// @brief Get the time ahead of a key that the handle of its curve is drawn at.
	float GetHandleTime(int32 InIndex) const;

	UPROPERTY(Config)
	FString Name = "";

	/// Level the shot was made in.
	UPROPERTY(Config)
	FString LevelName = "";

	UPROPERTY(Config)
	TArray<FTBDebugFlyCamKey> Keys;

	UPROPERTY(Config)
	bool bLoop = false;

	/// Does the camera start and stop at full speed? It eases in and out if not.
	UPROPERTY(Config)
	bool bFullSpeedEnds = false;

	UPROPERTY(Config)
	bool bLetterbox = false;

	/// Width of the picture for a height of 1 while it is letterboxed.
	UPROPERTY(Config)
	float LetterboxRatio = 2.39f;

	/// Degrees the camera shakes by, as if it was held by hand.
	UPROPERTY(Config)
	float ShakeStrength = 0.0f;

	UPROPERTY(Config)
	float ShakeSpeed = 1.0f;

private:

	/// @brief Get how far a time is from a key to the next one, from 0 to 1.
	/// @returns 0 if the camera stays at the key.
	float GetProgress(int32 InIndex, float InTime) const;
};

/// @brief Fly a camera around the world, add keys along the way and play them back as a smooth shot.
UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugWindow_FlyCam : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_FlyCam();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindow() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief See the world through the fly cam, starting from the player's view.
	void EnterFlyCam();

	/// @brief Go back to the player's view and put back everything the fly cam changed.
	void ExitFlyCam();

	/// @brief Play the shot from the play head.
	/// @note The player only sees through its camera while the fly cam is in use and looking through the shot.
	void StartPlaying();

	/// @brief Stop playing the shot, leaving the play head where it is.
	void StopPlaying();

protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void OnWindowRemoved() override;
	virtual void OnWorldInitialized(UWorld* InWorld) override;
	virtual void OnWorldDestroy(UWorld* InWorld) override;
	virtual void TickWindow(float DeltaSeconds) override;
	virtual void OnDebugStateChanged(bool bEnabled) override;
	/// End UTBDebugWindow Override

	/// @brief Start or stop flying the camera with the mouse and keyboard.
	void SetFlying(bool bFly);

	/// @brief Hide or show the debugger, the game's UI and the engine's screen messages.
	void SetCleanView(bool bClean);

	/// @brief Hide the cursor and keep the mouse from the game and the debugger.
	void SetMouseCaptured(bool bCaptured);

	/// @brief Set how fast time passes in the world of the fly cam.
	void SetTimeDilation(float InTimeDilation);

	/// @brief Move the camera with the mouse and keyboard.
	/// @param InMouseDelta Pixels the mouse has moved since the last tick.
	void TickFlight(float DeltaSeconds, const FVector2D& InMouseDelta);

	/// @brief Move the play head along and take the camera from the shot.
	void TickPlayback(float DeltaSeconds);

	/// @brief Give the player the view of the fly cam.
	void ApplyView(APlayerController* InPlayerController, float DeltaSeconds);

	/// @brief Set the focus distance of a view to what is in the middle of it.
	void FocusView(FTBDebugFlyCamView& OutView) const;

	/// @brief Returns true if the player sees the shot through its camera.
	bool IsLookingThrough() const;

	/// @brief Get how far the shake of the shot turns the camera right now.
	FRotator GetShake();

	/// @brief Stop capturing the preview and remove its scene capture.
	void RemovePreview();

	/// @brief Returns true if the mouse is over the game and not a debug window.
	bool IsMouseOverGame() const;

	/// @brief Get the player's own view again, which is kept as it was while the fly cam is in use.
	void UpdatePlayerView();

	/// @brief Load the saved shots.
	void LoadShots();

	/// @brief Save every shot and the options of the window.
	void SaveShots();

	/// @brief Select the first shot of the current level, adding one if there is none.
	void SelectLevelShot();

	/// @brief Select a shot and go to its start.
	void SelectShot(int32 InIndex);

	/// @brief Add an empty shot for the current level and select it.
	void AddShot();

	/// @brief Get the selected shot.
	FTBDebugFlyCamShot& GetShot();

	/// @brief Get the view that is being edited, which is the camera's while no key is selected.
	FTBDebugFlyCamView& GetEditedView();

	/// @brief Move the play head, taking the camera with it while looking through the shot.
	void SetPlayTime(float InTime);

	/// @brief Show the whole shot in the timeline.
	void FitTimeline();

	/// @brief Select a key and move the play head to it.
	/// @param InIndex Index of the key, INDEX_NONE to select nothing.
	void SelectKey(int32 InIndex);

	/// @brief Add a key at the play head, or after the key that is already there.
	void AddKey();
	
	/// @brief Get the time to add a key at to have it follow another one.
	float GetTimeAfterKey(int32 InIndex);

	/// @brief Draw the menu bar with the shots and options.
	void DrawMenuBar();

	/// @brief Draw the controls for playing the shot and for its keys.
	void DrawToolbar();

	/// @brief Draw the keys of the shot over time, where they can be dragged and the play head moved.
	void DrawTimeline(float InHeight);

	/// @brief Draw the values of the selected key, or of the camera if there is none.
	void DrawCameraTab();

	/// @brief Draw the post process settings of the selected key, or of the camera if there is none.
	void DrawPostProcessTab();

	/// @brief Draw the settings of the whole shot.
	void DrawShotTab();

	/// @brief Draw what the camera of the shot sees at the play head.
	void DrawPreviewTab();

	/// @brief Draw the path and keys of the shot in the world.
	void DrawPath();

	/// @brief Draw the gizmo of the selected key.
	void DrawGizmo(const ULocalPlayer* InLocalPlayer);

	/// Shots of every level.
	UPROPERTY(Config)
	TArray<FTBDebugFlyCamShot> Shots;

	static constexpr float DefaultFlySpeed = 500.0f;

	UPROPERTY(Config)
	float FlySpeed = DefaultFlySpeed;

	/// Degrees the camera turns for each pixel the mouse moves.
	UPROPERTY(Config)
	float LookSensitivity = 0.1f;

	/// Seconds the camera takes to follow the keyboard.
	UPROPERTY(Config)
	float MoveSmoothing = 0.25f;

	/// Seconds the camera takes to follow the mouse.
	UPROPERTY(Config)
	float LookSmoothing = 0.1f;

	/// Seconds between the last key and a new one.
	UPROPERTY(Config)
	float KeySpacing = 2.0f;

	UPROPERTY(Config)
	bool bShowPath = true;

	UPROPERTY(Config)
	bool bShowControls = true;

	UPROPERTY(Config)
	bool bHideUIWhilePlaying = true;

	/// The player's view while the fly cam is in use.
	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> CameraActor = nullptr;

	/// Captures what is drawn in the preview tab.
	UPROPERTY(Transient)
	TObjectPtr<USceneCaptureComponent2D> PreviewCapture = nullptr;

	/// The camera as it is now.
	UPROPERTY(Transient)
	FTBDebugFlyCamView View;

	/// The view of the player without the fly cam.
	UPROPERTY(Transient)
	FTBDebugFlyCamView PlayerView;

	/// Post process settings that were copied to be pasted to another key.
	UPROPERTY(Transient)
	FPostProcessSettings CopiedPostProcess;

private:

	bool bActive = false;
	bool bFlying = false;
	bool bPlaying = false;
	bool bCleanView = false;

	/// Does the fly cam follow the play head?
	bool bLookThrough = true;

	bool bCameraCut = false;
	bool bShotsModified = false;
	bool bHasPostProcess = false;
	bool bHasCopiedPostProcess = false;

	int32 CurrentShot = 0;
	int32 SelectedKey = INDEX_NONE;
	int32 DraggedKey = INDEX_NONE;
	ETBDebugFlyCamGizmo GizmoMode = ETBDebugFlyCamGizmo::Location;

	/// Time of the play head in the shot.
	float PlayTime = 0.0f;

	/// First second that is shown in the timeline.
	float TimelineStart = 0.0f;

	/// Number of seconds that are shown in the timeline.
	float TimelineLength = 5.0f;

	/// Time the play head was last drawn at, to follow it when it moves out of view.
	float ShownPlayTime = 0.0f;

	/// Share of the height the tabs under the timeline take up.
	float TabsHeightRatio = 0.8f;

	float Fade = 0.0f;
	float ShakeTime = 0.0f;

	/// Time dilation to go back to when the shot stops.
	float PlayTimeDilation = 1.0f;

	/// Time dilation from before the fly cam was entered.
	float SavedTimeDilation = 1.0f;

	/// View target from before the fly cam was entered.
	TWeakObjectPtr<AActor> SavedViewTargetWeak = nullptr;

	/// Time dilation that we last set. On a client, the world won't have this value until the server answers.
	float LastTimeDilation = 1.0f;

	/// Time dilation while it is being dragged.
	TOptional<float> DraggedTimeDilation = TOptional<float>();

	/// Current velocity of the camera while flying, which is smoothed.
	FVector FlyVelocity = FVector::ZeroVector;

	/// Rotation and field of view that the camera is being smoothed towards while flying.
	FRotator TargetRotation = FRotator::ZeroRotator;
	float TargetFieldOfView = 90.0f;

	/// Everything that was hidden for a clean view, so that it can be shown again.
	TMap<TWeakObjectPtr<UUserWidget>, ESlateVisibility> HiddenWidgets;
	TWeakObjectPtr<AHUD> HiddenHUDWeak = nullptr;
	bool bHadScreenMessages = false;

	/// Position of the cursor before it was captured.
	FVector2D SavedCursorPosition = FVector2D::ZeroVector;

	/// Position the cursor is locked to while it is captured.
	FVector2D HeldCursorPosition = FVector2D::ZeroVector;
	TSharedPtr<FTBDebugMouseCapture> MouseCapture = nullptr;

	FTBDebugWidget_SearchBar PostProcessSearchFilter;
};
