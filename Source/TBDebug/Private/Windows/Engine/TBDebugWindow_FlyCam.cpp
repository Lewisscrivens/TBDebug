// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_FlyCam.h"

#include <Algo/BinarySearch.h>
#include <Blueprint/UserWidget.h>
#include <Blueprint/WidgetBlueprintLibrary.h>
#include <Camera/CameraActor.h>
#include <Camera/CameraComponent.h>
#include <Camera/PlayerCameraManager.h>
#include <CollisionQueryParams.h>
#include <Components/SceneCaptureComponent2D.h>
#include <CoreGlobals.h>
#include <Engine/GameViewportClient.h>
#include <Engine/LocalPlayer.h>
#include <Engine/PostProcessUtils.h>
#include <Engine/World.h>
#include <Framework/Application/SlateApplication.h>
#include <GameFramework/HUD.h>
#include <GameFramework/Pawn.h>
#include <GameFramework/PlayerController.h>
#include <GameFramework/WorldSettings.h>
#include <Kismet/GameplayStatics.h>
#include <Misc/OutputDeviceRedirector.h>
#include <SceneView.h>
#include <Widgets/SViewport.h>

#include <TBImGuiTypes.h>
#include <TBImGuiUtils.h>

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugViewportLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Subsystems/TBDebugSubsystem.h"
#include "Types/TBDebugInputTypes.h"
#include "Utils/TBDebugUtils.h"

// If the camera moves further than this in a single frame, treat it as a camera cut.
constexpr double CameraCutDistance = 1000.0;

static const ImU32 PathColor = IM_COL32(90, 180, 255, 255);
static const ImU32 SelectedKeyColor = IM_COL32(255, 190, 60, 255);
static const ImU32 PlayHeadColor = IM_COL32(255, 90, 90, 255);

float FTBDebugFlyCamShot::GetLength() const
{
	return Keys.IsEmpty() ? 0.0f : Keys.Last().Time;
}

int32 FTBDebugFlyCamShot::FindKey(float InTime) const
{
	return Algo::UpperBoundBy(Keys, InTime, &FTBDebugFlyCamKey::Time) - 1;
}

int32 FTBDebugFlyCamShot::FindKeyAt(float InTime) const
{
	constexpr float Tolerance = 0.01f;
	return Keys.FindLastByPredicate([InTime] (const FTBDebugFlyCamKey& Key)
	{
		return FMath::IsNearlyEqual(Key.Time, InTime, Tolerance);
	});
}

int32 FTBDebugFlyCamShot::AddKey(const FTBDebugFlyCamKey& InKey)
{
	return Keys.Insert(InKey, FindKey(InKey.Time) + 1);
}

int32 FTBDebugFlyCamShot::MoveKey(int32 InIndex, float InTime)
{
	FTBDebugFlyCamKey Key = Keys[InIndex];
	Key.Time = FMath::Max(InTime, 0.0f);

	Keys.RemoveAt(InIndex);
	return AddKey(Key);
}

void FTBDebugFlyCamShot::MoveKeysFrom(int32 InIndex, float InTime)
{
	const float FirstTime = InIndex > 0 ? Keys[InIndex - 1].Time : 0.0f;
	const float Offset = FMath::Max(InTime, FirstTime) - Keys[InIndex].Time;
	for (int32 i = InIndex; i < Keys.Num(); ++i)
	{
		Keys[i].Time += Offset;
	}
}

void FTBDebugFlyCamShot::SetLength(float InLength)
{
	const float Length = GetLength();
	if (Length <= 0.0f || InLength <= 0.0f)
	{
		return;
	}

	const float Scale = InLength / Length;
	for (FTBDebugFlyCamKey& Key : Keys)
	{
		Key.Time *= Scale;
		Key.Velocity /= Scale;
	}
}

void FTBDebugFlyCamShot::EvenOutSpeed()
{
	constexpr int32 StepsPerKey = 32;
	constexpr double MinDistance = 1.0;

	// Distance from each key to the next one. This is 0 when the time should be kept.
	TArray<double> Distances;
	double MoveDistance = 0.0;
	float MoveTime = 0.0f;
	for (int32 i = 0; i < Keys.Num() - 1; ++i)
	{
		double Distance = 0.0;
		if (Keys[i].Interpolation != ETBDebugFlyCamInterpolation::Cut)
		{
			FVector PreviousLocation = Keys[i].View.Location;
			for (int32 Step = 1; Step <= StepsPerKey; ++Step)
			{
				FVector Location;
				FRotator Rotation;
				float FieldOfView;
				GetCamera(FMath::Lerp(Keys[i].Time, Keys[i + 1].Time, static_cast<float>(Step) / StepsPerKey), Location, Rotation, FieldOfView);
				Distance += FVector::Dist(PreviousLocation, Location);
				PreviousLocation = Location;
			}
		}

		if (Distance < MinDistance)
		{
			Distances.Add(0.0);
			continue;
		}

		Distances.Add(Distance);
		MoveDistance += Distance;
		MoveTime += Keys[i + 1].Time - Keys[i].Time;
	}

	if (MoveDistance <= 0.0)
	{
		return;
	}

	float PreviousTime = Keys[0].Time;
	for (int32 i = 0; i < Distances.Num(); ++i)
	{
		const float OldDuration = Keys[i + 1].Time - PreviousTime;
		const float Duration = Distances[i] > 0.0 ? static_cast<float>(MoveTime * Distances[i] / MoveDistance) : OldDuration;
		PreviousTime = Keys[i + 1].Time;
		Keys[i + 1].Time = Keys[i].Time + Duration;
	}
}

float FTBDebugFlyCamShot::GetProgress(int32 InIndex, float InTime) const
{
	if (!Keys.IsValidIndex(InIndex + 1) || Keys[InIndex].Interpolation == ETBDebugFlyCamInterpolation::Cut)
	{
		return 0.0f;
	}

	const float Duration = Keys[InIndex + 1].Time - Keys[InIndex].Time;
	return Duration > 0.0f ? FMath::Clamp((InTime - Keys[InIndex].Time) / Duration, 0.0f, 1.0f) : 0.0f;
}

void FTBDebugFlyCamShot::GetCamera(float InTime, FVector& OutLocation, FRotator& OutRotation, float& OutFieldOfView) const
{
	if (Keys.IsEmpty())
	{
		return;
	}

	const int32 Index = FMath::Max(FindKey(InTime), 0);
	const FTBDebugFlyCamKey& From = Keys[Index];
	OutLocation = From.View.Location;
	OutRotation = From.View.Rotation;
	OutFieldOfView = From.View.FieldOfView;

	const float Progress = GetProgress(Index, InTime);
	if (Progress <= 0.0f)
	{
		return;
	}

	const FTBDebugFlyCamKey& To = Keys[Index + 1];
	if (From.Interpolation != ETBDebugFlyCamInterpolation::Smooth)
	{
		const float Alpha = From.Interpolation == ETBDebugFlyCamInterpolation::Ease ? FMath::SmoothStep(0.0f, 1.0f, Progress) : Progress;
		OutLocation = FMath::Lerp(From.View.Location, To.View.Location, Alpha);
		OutRotation = FMath::Lerp(From.View.Rotation, To.View.Rotation, Alpha).GetNormalized();
		OutFieldOfView = FMath::Lerp(From.View.FieldOfView, To.View.FieldOfView, Alpha);
		return;
	}

	FVector FromVelocity, FromTurn, ToVelocity, ToTurn;
	float FromZoom, ToZoom;
	GetKeyVelocity(Index, FromVelocity, FromTurn, FromZoom);
	GetKeyVelocity(Index + 1, ToVelocity, ToTurn, ToZoom);

	// Interpolate the angles instead of a quaternion, as that would tilt the horizon on the way.
	const float Duration = To.Time - From.Time;
	const FVector TurnToNext = (To.View.Rotation - From.View.Rotation).GetNormalized().Euler();
	const FVector Turn = FMath::CubicInterp(FVector::ZeroVector, FromTurn * Duration, TurnToNext, ToTurn * Duration, Progress);

	OutLocation = FMath::CubicInterp(From.View.Location, FromVelocity * Duration, To.View.Location, ToVelocity * Duration, Progress);
	OutRotation = (From.View.Rotation + FRotator::MakeFromEuler(Turn)).GetNormalized();
	OutFieldOfView = FMath::CubicInterp(From.View.FieldOfView, FromZoom * Duration, To.View.FieldOfView, ToZoom * Duration, Progress);
}

FTBDebugFlyCamKey FTBDebugFlyCamShot::Evaluate(float InTime) const
{
	if (Keys.IsEmpty())
	{
		return FTBDebugFlyCamKey();
	}

	const int32 Index = FMath::Max(FindKey(InTime), 0);
	FTBDebugFlyCamKey Result = Keys[Index];
	Result.Time = InTime;
	Result.bCustomVelocity = false;
	GetCamera(InTime, Result.View.Location, Result.View.Rotation, Result.View.FieldOfView);

	const float Progress = GetProgress(Index, InTime);
	if (Progress > 0.0f)
	{
		const FTBDebugFlyCamKey& To = Keys[Index + 1];
		const float Alpha = Result.Interpolation == ETBDebugFlyCamInterpolation::Linear ? Progress : FMath::SmoothStep(0.0f, 1.0f, Progress);
		Result.TimeDilation = FMath::Lerp(Result.TimeDilation, To.TimeDilation, Alpha);
		Result.Fade = FMath::Lerp(Result.Fade, To.Fade, Alpha);
		FPostProcessUtils::BlendPostProcessSettings(Result.View.PostProcess, To.View.PostProcess, Alpha);
	}

	return Result;
}

void FTBDebugFlyCamShot::GetKeyVelocity(int32 InIndex, FVector& OutLocation, FVector& OutRotation, float& OutFieldOfView) const
{
	const FTBDebugFlyCamKey& Key = Keys[InIndex];
	OutLocation = Key.bCustomVelocity ? Key.Velocity : FVector::ZeroVector;
	OutRotation = FVector::ZeroVector;
	OutFieldOfView = 0.0f;

	// A cut starts a new move, so ignore the key on the other side of it.
	const bool bHasPrevious = InIndex > 0 && Keys[InIndex - 1].Interpolation != ETBDebugFlyCamInterpolation::Cut;
	const bool bHasNext = InIndex < Keys.Num() - 1 && Key.Interpolation != ETBDebugFlyCamInterpolation::Cut;
	const FTBDebugFlyCamKey& Previous = bHasPrevious ? Keys[InIndex - 1] : Key;
	const FTBDebugFlyCamKey& Next = bHasNext ? Keys[InIndex + 1] : Key;

	// Eased moves start and end with the camera standing still.
	const bool bEased = (bHasPrevious && Previous.Interpolation == ETBDebugFlyCamInterpolation::Ease) || (bHasNext && Key.Interpolation == ETBDebugFlyCamInterpolation::Ease);
	const bool bEndOfMove = !bHasPrevious || !bHasNext;
	const float Duration = Next.Time - Previous.Time;
	if (Duration <= 0.0f || bEased || (bEndOfMove && !bFullSpeedEnds))
	{
		return;
	}

	if (!Key.bCustomVelocity)
	{
		OutLocation = (Next.View.Location - Previous.View.Location) / Duration;
	}

	// Get the turns relative to this key, so that both sides take the shortest way round.
	const FVector TurnFromPrevious = (Key.View.Rotation - Previous.View.Rotation).GetNormalized().Euler();
	const FVector TurnToNext = (Next.View.Rotation - Key.View.Rotation).GetNormalized().Euler();
	OutRotation = (TurnFromPrevious + TurnToNext) / Duration;
	OutFieldOfView = (Next.View.FieldOfView - Previous.View.FieldOfView) / Duration;
}

float FTBDebugFlyCamShot::GetHandleTime(int32 InIndex) const
{
	constexpr float MinTime = 0.01f;
	const int32 FromIndex = Keys.IsValidIndex(InIndex + 1) ? InIndex : InIndex - 1;
	if (!Keys.IsValidIndex(FromIndex))
	{
		return 1.0f;
	}

	return FMath::Max((Keys[FromIndex + 1].Time - Keys[FromIndex].Time) / 3.0f, MinTime);
}

UTBDebugWindow_FlyCam::UTBDebugWindow_FlyCam()
{
	WindowSettings.WindowTitle = "Fly Cam";
	WindowSettings.MenuTitle = "Fly Cam";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Fly a camera around, key frame shots and play them back to capture";
	WindowSettings.WindowSize = FVector2D(900.0, 600.0);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_FlyCam::OnWindowCreated()
{
	Super::OnWindowCreated();

	LoadShots();
	SelectLevelShot();
}

void UTBDebugWindow_FlyCam::OnWindowRemoved()
{
	StopPlaying();
	ExitFlyCam();
	RemovePreview();

	Shots.RemoveAll([] (const FTBDebugFlyCamShot& Shot)
	{
		return Shot.Keys.IsEmpty();
	});

	SaveShots();

	Super::OnWindowRemoved();
}

void UTBDebugWindow_FlyCam::OnWorldInitialized(UWorld* InWorld)
{
	Super::OnWorldInitialized(InWorld);

	SelectLevelShot();
}

void UTBDebugWindow_FlyCam::OnWorldDestroy(UWorld* InWorld)
{
	StopPlaying();
	ExitFlyCam();
	RemovePreview();

	Super::OnWorldDestroy(InWorld);
}

void UTBDebugWindow_FlyCam::OnDebugStateChanged(bool bEnabled)
{
	Super::OnDebugStateChanged(bEnabled);

	if (!bEnabled)
	{
		SetFlying(false);
	}

	// You can close the debugger to control the player while a shot plays, so give the mouse back to the game.
	if (bPlaying && bCleanView)
	{
		SetMouseCaptured(bEnabled);
	}
}

void UTBDebugWindow_FlyCam::TickWindow(float DeltaSeconds)
{
	Super::TickWindow(DeltaSeconds);

	// Save once the change is finished, instead of while it's being dragged.
	if (bShotsModified && !bFlying && !bPlaying && !ImGui::IsAnyItemActive() && !ImGui::IsMouseDown(ImGuiMouseButton_Left))
	{
		SaveShots();
	}

	ShakeTime += DeltaSeconds * GetShot().ShakeSpeed;
	if (!bActive)
	{
		if (bPlaying)
		{
			TickPlayback(DeltaSeconds);
		}

		return;
	}

	APlayerController* const PlayerController = FTBDebugLibrary::GetViewingPlayerController();
	if (!IsValid(PlayerController) || !IsValid(PlayerController->PlayerCameraManager) || !IsValid(CameraActor))
	{
		ExitFlyCam();
		return;
	}

	FVector2D MouseDelta = FVector2D::ZeroVector;
	if (MouseCapture.IsValid())
	{
		MouseCapture->KeepAlive();

		// Make this the active item so that nothing else in ImGui reacts to the keyboard.
		if (ImGuiWindow* const Window = ImGui::FindWindowByName(TCHAR_TO_UTF8(*GetWindowName())))
		{
			ImGui::SetActiveID(Window->GetID("##FlyCamControl"), Window);
		}

		// Stop flying when the window loses focus, so that the cursor isn't captured again when it comes back.
		FSlateApplication& SlateApp = FSlateApplication::Get();
		const bool bLeftClicked = MouseCapture->ConsumeLeftClick();
		const bool bRightClicked = MouseCapture->ConsumeRightClick();
		if (bFlying && (bRightClicked || !SlateApp.IsActive()))
		{
			SetFlying(false);
		}
		else if (!bFlying && (bLeftClicked || bRightClicked || ImGui::IsKeyPressed(ImGuiKey_Space, false) || !SlateApp.IsActive()))
		{
			StopPlaying();
		}
		else
		{
			MouseDelta = SlateApp.GetCursorPos() - HeldCursorPosition;
			SlateApp.SetCursorPos(HeldCursorPosition);
		}
	}
	else if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) && IsMouseOverGame())
	{
		SetFlying(true);
	}

	if (bPlaying)
	{
		TickPlayback(DeltaSeconds);
	}

	if (bFlying)
	{
		TickFlight(DeltaSeconds, MouseDelta);
	}

	ApplyView(PlayerController, DeltaSeconds);
}

void UTBDebugWindow_FlyCam::EnterFlyCam()
{
	APlayerController* const PlayerController = FTBDebugLibrary::GetViewingPlayerController();
	if (bActive || !IsValid(PlayerController) || !IsValid(PlayerController->PlayerCameraManager))
	{
		return;
	}

	UWorld* const CurrentWorld = PlayerController->GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.ObjectFlags |= RF_Transient;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	CameraActor = CurrentWorld->SpawnActor<ACameraActor>(SpawnParameters);
	if (!IsValid(CameraActor))
	{
		return;
	}

	UpdatePlayerView();
	View.Location = PlayerView.Location;
	View.Rotation = PlayerView.Rotation;
	View.FieldOfView = PlayerView.FieldOfView;

	// Start with the player's post process settings, and keep any changes for the next time the fly cam is entered.
	if (!bHasPostProcess)
	{
		View.PostProcess = PlayerView.PostProcess;
	}

	bHasPostProcess = true;

	const AWorldSettings* const WorldSettings = CurrentWorld->GetWorldSettings();
	SavedTimeDilation = IsValid(WorldSettings) ? WorldSettings->TimeDilation : 1.0f;
	if (bPlaying)
	{
		// The shot is changing the time dilation, so save the value from before it started playing.
		SavedTimeDilation = PlayTimeDilation;
	}

	// Give all of the input to the debugger while it's open, so that the player doesn't move or shoot along with the camera.
	const FTBImGuiContextScope ContextScope;
	if (ContextScope.IsValid())
	{
		FTBImGuiUtils::DisableGameViewportInputPassthrough();
	}

	bActive = true;
}

void UTBDebugWindow_FlyCam::ExitFlyCam()
{
	if (!bActive)
	{
		return;
	}

	StopPlaying();
	SetFlying(false);
	SetTimeDilation(SavedTimeDilation);
	bActive = false;

	const FTBImGuiContextScope ContextScope;
	if (ContextScope.IsValid())
	{
		FTBImGuiUtils::EnableGameViewportInputPassthrough();
	}

	APlayerController* const PlayerController = FTBDebugLibrary::GetViewingPlayerController();
	if (IsValid(PlayerController) && IsValid(CameraActor) && PlayerController->GetViewTarget() == CameraActor.Get())
	{
		AActor* const ViewTarget = SavedViewTargetWeak.IsValid() ? SavedViewTargetWeak.Get() : PlayerController->GetPawn();
		PlayerController->SetViewTarget(ViewTarget);

		if (APlayerCameraManager* const CameraManager = GetValid(PlayerController->PlayerCameraManager))
		{
			CameraManager->StopCameraFade();
			CameraManager->SetGameCameraCutThisFrame();
			PlayerController->UpdateCameraManager(0.0f);
		}
	}

	if (IsValid(CameraActor))
	{
		CameraActor->Destroy();
	}

	CameraActor = nullptr;
}

void UTBDebugWindow_FlyCam::StartPlaying()
{
	const float Length = GetShot().GetLength();
	if (bPlaying || Length <= 0.0f)
	{
		return;
	}

	// Start again if it has finished playing.
	if (PlayTime >= Length)
	{
		PlayTime = 0.0f;
	}

	const UWorld* const CurrentWorld = FTBImGuiUtils::GetWorld();
	const AWorldSettings* const WorldSettings = IsValid(CurrentWorld) ? CurrentWorld->GetWorldSettings() : nullptr;
	PlayTimeDilation = IsValid(WorldSettings) ? WorldSettings->TimeDilation : 1.0f;
	bPlaying = true;
	if (!IsLookingThrough())
	{
		return;
	}

	bCameraCut = true;
	SetFlying(false);
	if (bHideUIWhilePlaying)
	{
		SetCleanView(true);
		SetMouseCaptured(true);
	}
}

void UTBDebugWindow_FlyCam::StopPlaying()
{
	if (!bPlaying)
	{
		return;
	}

	bPlaying = false;
	Fade = 0.0f;
	SetTimeDilation(PlayTimeDilation);
	if (!bFlying)
	{
		SetCleanView(false);
		SetMouseCaptured(false);
	}
}

void UTBDebugWindow_FlyCam::SetFlying(bool bFly)
{
	if (bFlying == bFly || !bActive)
	{
		return;
	}

	if (bFly && IsLookingThrough())
	{
		StopPlaying();
	}

	bFlying = bFly;
	Fade = 0.0f;
	FlyVelocity = FVector::ZeroVector;
	TargetRotation = View.Rotation;
	TargetFieldOfView = View.FieldOfView;

	SetMouseCaptured(bFly);
	if (!bFly)
	{
		SetCleanView(false);
	}
}

void UTBDebugWindow_FlyCam::SetCleanView(bool bClean)
{
	if (bCleanView == bClean)
	{
		return;
	}

	bCleanView = bClean;

	UTBDebugSubsystem* const DebugSubsystem = GetTypedOuter<UTBDebugSubsystem>();
	if (IsValid(DebugSubsystem))
	{
		DebugSubsystem->SetHideDebugger(bClean);
	}

	if (bClean)
	{
		bHadScreenMessages = GAreScreenMessagesEnabled;
		GAreScreenMessagesEnabled = false;

		const APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
		AHUD* const HUD = IsValid(PlayerController) ? PlayerController->GetHUD() : nullptr;
		if (IsValid(HUD) && HUD->bShowHUD)
		{
			HUD->bShowHUD = false;
			HiddenHUDWeak = HUD;
		}

		TArray<UUserWidget*> Widgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(PlayerController, Widgets, UUserWidget::StaticClass(), true);
		for (UUserWidget* const Widget : Widgets)
		{
			HiddenWidgets.Add(Widget, Widget->GetVisibility());
			Widget->SetVisibility(ESlateVisibility::Hidden);
		}

		return;
	}

	GAreScreenMessagesEnabled = bHadScreenMessages;
	if (HiddenHUDWeak.IsValid())
	{
		HiddenHUDWeak->bShowHUD = true;
	}

	for (const TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>& HiddenWidget : HiddenWidgets)
	{
		if (HiddenWidget.Key.IsValid())
		{
			HiddenWidget.Key->SetVisibility(HiddenWidget.Value);
		}
	}

	HiddenHUDWeak.Reset();
	HiddenWidgets.Empty();
}

void UTBDebugWindow_FlyCam::SetMouseCaptured(bool bCaptured)
{
	if (MouseCapture.IsValid() == bCaptured || !FSlateApplication::IsInitialized())
	{
		return;
	}

	FSlateApplication& SlateApp = FSlateApplication::Get();
	if (bCaptured)
	{
		MouseCapture = MakeShared<FTBDebugMouseCapture>();
		MouseCapture->KeepAlive();
		SlateApp.RegisterInputPreProcessor(MouseCapture);
		SavedCursorPosition = SlateApp.GetCursorPos();

		// Lock the cursor to the middle of the game, so that a click never lands on another window while it's hidden.
		const UWorld* const CurrentWorld = IsValid(CameraActor) ? CameraActor->GetWorld() : nullptr;
		const UGameViewportClient* const ViewportClient = IsValid(CurrentWorld) ? CurrentWorld->GetGameViewport() : nullptr;
		const TSharedPtr<SViewport> ViewportWidget = IsValid(ViewportClient) ? ViewportClient->GetGameViewportWidget() : nullptr;
		if (ViewportWidget.IsValid())
		{
			const FVector2D ViewportCenter = ViewportWidget->GetTickSpaceGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f));
			SlateApp.SetCursorPos(ViewportCenter);
		}

		HeldCursorPosition = SlateApp.GetCursorPos();
		FTBDebugViewportLibrary::TryFocusImGuiViewport();
	}
	else
	{
		MouseCapture->Release();
		SlateApp.UnregisterInputPreProcessor(MouseCapture);
		MouseCapture.Reset();

		if (SlateApp.IsActive())
		{
			SlateApp.SetCursorPos(SavedCursorPosition);
		}
	}

	const FTBImGuiContextScope ContextScope;
	if (ContextScope.IsValid())
	{
		ImGui::FlushInput();
		ImGui::FlushGameInput();
	}
}

void UTBDebugWindow_FlyCam::SetTimeDilation(float InTimeDilation)
{
	const UWorld* const CurrentWorld = FTBImGuiUtils::GetWorld();
	const AWorldSettings* const WorldSettings = IsValid(CurrentWorld) ? CurrentWorld->GetWorldSettings() : nullptr;

	if (!IsValid(WorldSettings))
	{
		return;
	}

	// Only set this when it changes, as clients have to ask the server for it.
	// Also check the last value we set, as the server might not have answered yet.
	if (!FMath::IsNearlyEqual(WorldSettings->TimeDilation, InTimeDilation) || !FMath::IsNearlyEqual(LastTimeDilation, InTimeDilation))
	{
		LastTimeDilation = InTimeDilation;
		FTBDebugLibrary::SetTimeDilation(CurrentWorld, InTimeDilation);
	}
}

void UTBDebugWindow_FlyCam::TickFlight(float DeltaSeconds, const FVector2D& InMouseDelta)
{
	constexpr float FastScale = 3.0f;
	constexpr float WheelScale = 1.2f;
	constexpr float RollSpeed = 45.0f;
	constexpr float ZoomSpeed = 30.0f;

	if (ImGui::IsKeyPressed(ImGuiKey_K, false))
	{
		AddKey();
	}
	if (ImGui::IsKeyPressed(ImGuiKey_F, false))
	{
		FocusView(View);
	}
	if (ImGui::IsKeyPressed(ImGuiKey_H, false))
	{
		SetCleanView(!bCleanView);
	}
	if (ImGui::IsKeyPressed(ImGuiKey_R, false))
	{
		FlySpeed = DefaultFlySpeed;
		TargetRotation.Roll = 0.0;
		TargetFieldOfView = PlayerView.FieldOfView;
		View.PostProcess.bOverride_DepthOfFieldFocalDistance = false;
		View.PostProcess.DepthOfFieldFocalDistance = 0.0f;
	}

	// Returns 1 if the first key is down and -1 if the second one is.
	auto GetAxis = [] (ImGuiKey InPositiveKey, ImGuiKey InNegativeKey)
	{
		return (ImGui::IsKeyDown(InPositiveKey) ? 1.0f : 0.0f) - (ImGui::IsKeyDown(InNegativeKey) ? 1.0f : 0.0f);
	};

	// Get how far to blend towards a value this frame, to follow it over the given time.
	auto GetFollowAlpha = [DeltaSeconds] (float InSmoothing)
	{
		return InSmoothing > 0.0f ? 1.0f - FMath::Exp(-DeltaSeconds / InSmoothing) : 1.0f;
	};

	FlySpeed = FMath::Clamp(FlySpeed * FMath::Pow(WheelScale, MouseCapture->ConsumeWheelDelta()), 1.0f, 100000.0f);

	const FVector ForwardInput = FVector(GetAxis(ImGuiKey_W, ImGuiKey_S), GetAxis(ImGuiKey_D, ImGuiKey_A), 0.0);
	const FVector UpInput = FVector(0.0, 0.0, GetAxis(ImGuiKey_Space, ImGuiKey_LeftCtrl));
	const FVector Direction = (View.Rotation.RotateVector(ForwardInput) + UpInput).GetClampedToMaxSize(1.0);
	const float Speed = ImGui::IsKeyDown(ImGuiKey_LeftShift) ? FlySpeed * FastScale : FlySpeed;
	FlyVelocity = FMath::Lerp(FlyVelocity, Direction * Speed, GetFollowAlpha(MoveSmoothing));
	View.Location += FlyVelocity * DeltaSeconds;

	TargetFieldOfView = FMath::Clamp(TargetFieldOfView + GetAxis(ImGuiKey_C, ImGuiKey_Z) * ZoomSpeed * DeltaSeconds, 5.0f, 170.0f);
	View.FieldOfView = FMath::Lerp(View.FieldOfView, TargetFieldOfView, GetFollowAlpha(MoveSmoothing));

	// Turn slower when zoomed in.
	const double TurnScale = LookSensitivity * View.FieldOfView / 90.0f;
	TargetRotation.Yaw += InMouseDelta.X * TurnScale;
	TargetRotation.Pitch = FMath::Clamp(TargetRotation.Pitch - InMouseDelta.Y * TurnScale, -89.0, 89.0);
	TargetRotation.Roll += GetAxis(ImGuiKey_E, ImGuiKey_Q) * RollSpeed * DeltaSeconds;
	View.Rotation = FMath::Lerp(View.Rotation, TargetRotation, GetFollowAlpha(LookSmoothing)).GetNormalized();
}

void UTBDebugWindow_FlyCam::TickPlayback(float DeltaSeconds)
{
	const FTBDebugFlyCamShot& Shot = GetShot();
	const float Length = Shot.GetLength();
	if (Length <= 0.0f)
	{
		StopPlaying();
		return;
	}

	const int32 PreviousKey = Shot.FindKey(PlayTime);
	PlayTime += DeltaSeconds;

	const bool bReachedEnd = PlayTime >= Length;
	if (bReachedEnd)
	{
		PlayTime = Shot.bLoop ? FMath::Fmod(PlayTime, Length) : Length;
	}

	const FTBDebugFlyCamKey Frame = Shot.Evaluate(PlayTime);
	SetTimeDilation(Frame.TimeDilation);
	if (IsLookingThrough())
	{
		const int32 CurrentKey = Shot.FindKey(PlayTime);
		const bool bPassedCut = CurrentKey > PreviousKey && Shot.Keys.IsValidIndex(PreviousKey) && Shot.Keys[PreviousKey].Interpolation == ETBDebugFlyCamInterpolation::Cut;
		bCameraCut |= bPassedCut || CurrentKey < PreviousKey;
		View = Frame.View;
		Fade = Frame.Fade;
	}

	if (bReachedEnd && !Shot.bLoop)
	{
		StopPlaying();
	}
}

void UTBDebugWindow_FlyCam::ApplyView(APlayerController* InPlayerController, float DeltaSeconds)
{
	const FTBDebugFlyCamShot& Shot = GetShot();

	// The game can change the view target while we're flying, such as when respawning. Save it so we can go back to it.
	if (InPlayerController->GetViewTarget() != CameraActor.Get())
	{
		SavedViewTargetWeak = InPlayerController->GetViewTarget();
		InPlayerController->SetViewTarget(CameraActor);
		bCameraCut = true;
	}

	CameraActor->SetActorLocationAndRotation(View.Location, View.Rotation + GetShake());

	UCameraComponent* const CameraComponent = CameraActor->GetCameraComponent();
	CameraComponent->SetFieldOfView(View.FieldOfView);
	CameraComponent->SetConstraintAspectRatio(Shot.bLetterbox);
	CameraComponent->SetAspectRatio(Shot.LetterboxRatio);
	CameraComponent->PostProcessSettings = View.PostProcess;

	APlayerCameraManager* const CameraManager = InPlayerController->PlayerCameraManager;
	CameraManager->SetManualCameraFade(Fade, FLinearColor::Black, false);
	if (bCameraCut)
	{
		CameraManager->SetGameCameraCutThisFrame();
		bCameraCut = false;
	}

	// The world has already updated its cameras this frame and doesn't while it's paused, so update it again.
	InPlayerController->UpdateCameraManager(0.0f);
}

void UTBDebugWindow_FlyCam::FocusView(FTBDebugFlyCamView& OutView) const
{
	constexpr double FocusRange = 100000.0;
	const UWorld* const CurrentWorld = IsValid(CameraActor) ? CameraActor->GetWorld() : nullptr;
	if (!IsValid(CurrentWorld))
	{
		return;
	}

	FHitResult Hit;
	const FCollisionQueryParams QueryParams = FCollisionQueryParams(SCENE_QUERY_STAT(TBDebugFlyCamFocus), true);
	const FVector End = OutView.Location + OutView.Rotation.Vector() * FocusRange;
	if (CurrentWorld->LineTraceSingleByChannel(Hit, OutView.Location, End, ECC_Visibility, QueryParams))
	{
		OutView.PostProcess.bOverride_DepthOfFieldFocalDistance = true;
		OutView.PostProcess.DepthOfFieldFocalDistance = Hit.Distance;
	}
}

bool UTBDebugWindow_FlyCam::IsLookingThrough() const
{
	return bActive && bLookThrough;
}

FRotator UTBDebugWindow_FlyCam::GetShake()
{
	// Offset each axis so that they don't all shake the same way.
	const FRotator Shake = FRotator(FMath::PerlinNoise1D(ShakeTime), FMath::PerlinNoise1D(ShakeTime + 33.3f), FMath::PerlinNoise1D(ShakeTime + 66.6f) * 0.5f);
	return Shake * GetShot().ShakeStrength;
}

void UTBDebugWindow_FlyCam::RemovePreview()
{
	if (IsValid(PreviewCapture))
	{
		PreviewCapture->DestroyComponent();
	}

	PreviewCapture = nullptr;
}

bool UTBDebugWindow_FlyCam::IsMouseOverGame() const
{
	const ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	return !ImGui::GetCurrentContext()->HoveredWindow && ImGui::IsMouseHoveringRect(Viewport->Pos, Viewport->Pos + Viewport->Size, false);
}

void UTBDebugWindow_FlyCam::UpdatePlayerView()
{
	const APlayerController* const PlayerController = FTBDebugLibrary::GetViewingPlayerController();
	if (bActive || !IsValid(PlayerController) || !IsValid(PlayerController->PlayerCameraManager))
	{
		return;
	}

	const FMinimalViewInfo& CameraView = PlayerController->PlayerCameraManager->GetCameraCacheView();
	PlayerView.Location = CameraView.Location;
	PlayerView.Rotation = CameraView.Rotation;
	PlayerView.FieldOfView = CameraView.FOV;
	PlayerView.PostProcess = CameraView.PostProcessBlendWeight > 0.0f ? CameraView.PostProcessSettings : FPostProcessSettings();
}

void UTBDebugWindow_FlyCam::LoadShots()
{
	LoadConfig();

	const UScriptStruct* const SettingsStruct = FPostProcessSettings::StaticStruct();
	for (FTBDebugFlyCamShot& Shot : Shots)
	{
		for (FTBDebugFlyCamKey& Key : Shot.Keys)
		{
			if (!Key.PostProcessText.IsEmpty())
			{
				SettingsStruct->ImportText(*Key.PostProcessText, &Key.View.PostProcess, nullptr, PPF_None, GLog, SettingsStruct->GetName());
			}
		}
	}
}

void UTBDebugWindow_FlyCam::SaveShots()
{
	bShotsModified = false;

	const FPostProcessSettings DefaultSettings = FPostProcessSettings();
	for (FTBDebugFlyCamShot& Shot : Shots)
	{
		for (FTBDebugFlyCamKey& Key : Shot.Keys)
		{
			Key.PostProcessText.Empty();
			FPostProcessSettings::StaticStruct()->ExportText(Key.PostProcessText, &Key.View.PostProcess, &DefaultSettings, nullptr, PPF_None, nullptr);
		}
	}

	SaveConfig();
}

void UTBDebugWindow_FlyCam::SelectLevelShot()
{
	const FString LevelName = UGameplayStatics::GetCurrentLevelName(FTBImGuiUtils::GetWorld());
	const int32 LevelShot = Shots.IndexOfByPredicate([&LevelName] (const FTBDebugFlyCamShot& Shot)
	{
		return Shot.LevelName == LevelName;
	});

	if (LevelShot == INDEX_NONE)
	{
		AddShot();
		return;
	}

	SelectShot(LevelShot);
}

void UTBDebugWindow_FlyCam::SelectShot(int32 InIndex)
{
	StopPlaying();
	CurrentShot = InIndex;
	SelectedKey = INDEX_NONE;
	PlayTime = 0.0f;
	FitTimeline();
}

void UTBDebugWindow_FlyCam::AddShot()
{
	FTBDebugFlyCamShot NewShot;
	NewShot.LevelName = UGameplayStatics::GetCurrentLevelName(FTBImGuiUtils::GetWorld());

	int32 LevelShots = 0;
	for (const FTBDebugFlyCamShot& Shot : Shots)
	{
		LevelShots += Shot.LevelName == NewShot.LevelName ? 1 : 0;
	}

	NewShot.Name = FString::Printf(TEXT("Shot %i"), LevelShots + 1);
	SelectShot(Shots.Add(NewShot));
}

FTBDebugFlyCamShot& UTBDebugWindow_FlyCam::GetShot()
{
	return Shots[CurrentShot];
}

FTBDebugFlyCamView& UTBDebugWindow_FlyCam::GetEditedView()
{
	FTBDebugFlyCamShot& Shot = GetShot();
	return Shot.Keys.IsValidIndex(SelectedKey) ? Shot.Keys[SelectedKey].View : View;
}

void UTBDebugWindow_FlyCam::SetPlayTime(float InTime)
{
	const FTBDebugFlyCamShot& Shot = GetShot();
	PlayTime = InTime;
	if (!IsLookingThrough() || bFlying || Shot.Keys.IsEmpty())
	{
		return;
	}

	const FTBDebugFlyCamKey Frame = Shot.Evaluate(PlayTime);
	bCameraCut |= FVector::Dist(View.Location, Frame.View.Location) > CameraCutDistance;
	View = Frame.View;
	Fade = Frame.Fade;
}

void UTBDebugWindow_FlyCam::FitTimeline()
{
	constexpr float MinLength = 5.0f;
	TimelineStart = 0.0f;
	TimelineLength = FMath::Max(GetShot().GetLength() * 1.1f, MinLength);
}

void UTBDebugWindow_FlyCam::SelectKey(int32 InIndex)
{
	const FTBDebugFlyCamShot& Shot = GetShot();
	SelectedKey = InIndex;
	if (Shot.Keys.IsValidIndex(SelectedKey))
	{
		SetPlayTime(Shot.Keys[SelectedKey].Time);
	}
}

void UTBDebugWindow_FlyCam::AddKey()
{
	FTBDebugFlyCamShot& Shot = GetShot();

	// Add the key at the play head, or after the key that's already there.
	const int32 CurrentKey = Shot.FindKeyAt(PlayTime);
	const float Time = Shot.Keys.IsValidIndex(CurrentKey) ? GetTimeAfterKey(CurrentKey) : PlayTime;

	// Get everything except the view from the shot, so that adding a key doesn't change how it plays.
	FTBDebugFlyCamKey NewKey = Shot.Evaluate(Time);
	NewKey.Time = Time;
	if (bActive)
	{
		NewKey.View = View;
	}
	else if (Shot.Keys.IsEmpty())
	{
		UpdatePlayerView();
		NewKey.View = PlayerView;
	}

	SelectedKey = Shot.AddKey(NewKey);
	PlayTime = Time;
	bShotsModified = true;
}

float UTBDebugWindow_FlyCam::GetTimeAfterKey(int32 InIndex)
{
	const FTBDebugFlyCamShot& Shot = GetShot();
	const float Time = Shot.Keys[InIndex].Time;
	return Shot.Keys.IsValidIndex(InIndex + 1) ? (Time + Shot.Keys[InIndex + 1].Time) * 0.5f : Time + KeySpacing;
}

void UTBDebugWindow_FlyCam::DrawWindow()
{
	Super::DrawWindow();

	if (bShowPath && !(bPlaying && IsLookingThrough()))
	{
		DrawPath();
	}

	if (bFlying && bShowControls)
	{
		const FString ControlsText = "[WASD] Move  [Space / Ctrl] Up / Down  [Shift] Faster  [Wheel] Speed  [Q / E] Roll  [Z / C] Zoom  [F] Focus  [K] Add Key  [R] Reset View [H] Hide UI  [RMB] Stop Flying";
		FTBDebugViewportLibrary::DrawScreenSpaceText(ControlsText, EImGuiPositionOffset::BottomMiddle, FColor::White, true, 15.0f);
	}
}

void UTBDebugWindow_FlyCam::DrawWindowContents()
{
	DrawMenuBar();
	DrawToolbar();

	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	DrawTimeline(AvailableHeight * (1.0f - TabsHeightRatio));
	ImGui::VerticalSplitter("##TimelineSplitter", AvailableHeight, TabsHeightRatio);

	if (!ImGui::BeginTabBar("##FlyCamTabs"))
	{
		return;
	}

	if (ImGui::BeginTabItem("Shot"))
	{
		if (ImGui::BeginChild("##ShotContents"))
		{
			DrawShotTab();
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Camera"))
	{
		if (ImGui::BeginChild("##CameraContents"))
		{
			DrawCameraTab();
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Post Process"))
	{
		if (ImGui::BeginChild("##PostProcessContents", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
		{
			DrawPostProcessTab();
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Preview"))
	{
		DrawPreviewTab();
		ImGui::EndTabItem();
	}

	ImGui::EndTabBar();
}

void UTBDebugWindow_FlyCam::DrawMenuBar()
{
	if (!ImGui::BeginMenuBar())
	{
		return;
	}

	if (ImGui::MenuItem(bActive ? "Exit Fly Cam###ToggleFlyCam" : "Enter Fly Cam###ToggleFlyCam"))
	{
		if (bActive)
		{
			ExitFlyCam();
		}
		else
		{
			EnterFlyCam();
			SetFlying(true);
		}
	}
	ImGui::HoveredTooltip("%s", bActive ? "Go back to the player's camera." : "Fly away from the player's camera.\nRight click the game to stop flying, and again to carry on.");

	if (ImGui::BeginMenu("Shots"))
	{
		// Change the selected shot after drawing the list, as it can add or remove shots.
		int32 NewShot = INDEX_NONE;
		for (int32 i = 0; i < Shots.Num(); ++i)
		{
			IMGUI_ID_SCOPE(i);

			if (Shots[i].LevelName == GetShot().LevelName && ImGui::MenuItem(TCHAR_TO_UTF8(*Shots[i].Name), nullptr, i == CurrentShot))
			{
				NewShot = i;
			}
		}

		if (NewShot != INDEX_NONE)
		{
			SelectShot(NewShot);
		}

		ImGui::Separator();

		if (ImGui::MenuItem("New Shot"))
		{
			AddShot();
		}

		if (ImGui::MenuItem("Duplicate Shot"))
		{
			FTBDebugFlyCamShot Copy = GetShot();
			Copy.Name += " Copy";
			SelectShot(Shots.Add(Copy));
			bShotsModified = true;
		}

		if (ImGui::MenuItem("Delete Shot"))
		{
			StopPlaying();
			Shots.RemoveAt(CurrentShot);
			SelectLevelShot();
			bShotsModified = true;
		}

		ImGui::EndMenu();
	}

	if (ImGui::BeginMenu("Options"))
	{
		if (ImGui::BeginTable("##FlyCamOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
		{
			ImGui::TableSetupColumn("");
			ImGui::TableSetupColumn("");

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Fly Speed");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			ImGui::DragFloat("##FlySpeed", &FlySpeed, 1.0f, 1.0f, 100000.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::HoveredTooltip("The mouse wheel changes this while flying.");

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Look Sensitivity");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			ImGui::DragFloat("##LookSensitivity", &LookSensitivity, 0.001f, 0.001f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Move Smoothing");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			ImGui::DragFloat("##MoveSmoothing", &MoveSmoothing, 0.01f, 0.0f, 5.0f, "%.2f (s)", ImGuiSliderFlags_AlwaysClamp);
			ImGui::HoveredTooltip("Time the camera takes to get up to speed and to stop.");

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Look Smoothing");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			ImGui::DragFloat("##LookSmoothing", &LookSmoothing, 0.01f, 0.0f, 5.0f, "%.2f (s)", ImGuiSliderFlags_AlwaysClamp);
			ImGui::HoveredTooltip("Time the camera takes to follow the mouse.");

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Key Spacing");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			ImGui::DragFloat("##KeySpacing", &KeySpacing, 0.05f, 0.1f, 60.0f, "%.2f (s)", ImGuiSliderFlags_AlwaysClamp);
			ImGui::HoveredTooltip("Time between the last key and a new one added after it.");

			ImGui::EndTable();
		}

		ImGui::AlignTextToFramePadding();
		ImGui::MenuItem("Show Path", nullptr, &bShowPath);
		ImGui::HoveredTooltip("Draw the path and keys of the shot in the world.");

		ImGui::AlignTextToFramePadding();
		ImGui::MenuItem("Show Controls", nullptr, &bShowControls);
		ImGui::HoveredTooltip("Draw the controls at the bottom of the screen while flying.");

		ImGui::AlignTextToFramePadding();
		ImGui::MenuItem("Hide UI While Playing", nullptr, &bHideUIWhilePlaying);
		ImGui::HoveredTooltip("Hide the cursor, the debugger and the game's UI while the shot plays.\nClick or press space to stop, or close the debugger to control the player.");

		ImGui::EndMenu();
	}

	ImGui::EndMenuBar();
}

void UTBDebugWindow_FlyCam::DrawToolbar()
{
	FTBDebugFlyCamShot& Shot = GetShot();

	{
		IMGUI_DISABLE_CONDITION_SCOPE(Shot.GetLength() <= 0.0f);

		const char* PlayTooltip = "Play";
		if (bPlaying)
		{
			PlayTooltip = "Pause";
		}
		else if (IsLookingThrough() && bHideUIWhilePlaying)
		{
			PlayTooltip = "Play. Click or press space to stop.";
		}

		if (ImGui::Button(bPlaying ? ICON_FA_PAUSE "###PlayShot" : ICON_FA_PLAY "###PlayShot"))
		{
			if (bPlaying)
			{
				StopPlaying();
			}
			else
			{
				StartPlaying();
			}
		}
		ImGui::HoveredTooltip("%s", PlayTooltip);

		ImGui::SameLine();
		if (ImGui::Button(ICON_FA_BACKWARD_STEP "###RestartShot"))
		{
			SetPlayTime(0.0f);
		}
		ImGui::HoveredTooltip("Go To Start");
	}

	ImGui::SameLine();
	if (ImGui::Button(ICON_FA_ARROWS_LEFT_RIGHT "###FitTimeline"))
	{
		FitTimeline();
	}
	ImGui::HoveredTooltip("Fit the whole shot in the timeline.");

	ImGui::SameLine();
	if (ImGui::Checkbox("Loop", &Shot.bLoop))
	{
		bShotsModified = true;
	}

	ImGui::SameLine();
	{
		IMGUI_DISABLE_CONDITION_SCOPE(!bActive);

		if (ImGui::Checkbox("Look Through", &bLookThrough) && bLookThrough)
		{
			SetPlayTime(PlayTime);
		}
		ImGui::HoveredTooltip("See the shot through its camera while in the fly cam. Turn this off to watch it from somewhere else while you change the path.");
	}

	if (bActive)
	{
		ImGui::SameLine();
		if (ImGui::Button(ICON_FA_PLUS "###AddKey"))
		{
			AddKey();
		}
		ImGui::HoveredTooltip("Add a key with the camera as it is now. [K] while flying.");
	}

	if (Shot.Keys.IsValidIndex(SelectedKey))
	{
		if (bActive)
		{
			ImGui::SameLine();
			if (ImGui::Button(ICON_FA_CAMERA "###UpdateKey"))
			{
				Shot.Keys[SelectedKey].View = View;
				bShotsModified = true;
			}
			ImGui::HoveredTooltip("Change the selected key to the camera as it is now.");
		}

		ImGui::SameLine();
		if (ImGui::Button(ICON_FA_TRASH "###DeleteKey"))
		{
			Shot.Keys.RemoveAt(SelectedKey);
			SelectedKey = INDEX_NONE;
			bShotsModified = true;
		}
		ImGui::HoveredTooltip("Delete the selected key.");

#if WITH_IMGUIZMO
		if (bShowPath)
		{
			ImGui::SameLine();
			ImGui::TextAligned("Gizmo");
			ImGui::SameLine();
			ImGui::SetNextItemWidth(ImGui::GetFontSize() * 8.0f);
			FTBDebugWidgetLibrary::DrawEnumComboBox(GizmoMode);
		}
#endif
	}

	const FString TimeText = FString::Printf(TEXT("%.2f / %.2f (s)"), PlayTime, Shot.GetLength());
	ImGui::SameLine();
	ImGui::RightAlignItem(ImGui::CalcTextSize(TCHAR_TO_UTF8(*TimeText)).x);
	ImGui::TextAligned("%s", TCHAR_TO_UTF8(*TimeText));
}

void UTBDebugWindow_FlyCam::DrawTimeline(float InHeight)
{
	constexpr float KeyRadius = 7.0f;
	constexpr float MinTickWidth = 60.0f;
	constexpr float MinLength = 0.5f;
	constexpr float MaxLength = 3600.0f;
	constexpr float ZoomScale = 1.2f;
	constexpr float EdgeScrollSpeed = 4.0f;

	FTBDebugFlyCamShot& Shot = GetShot();
	const ImGuiIO& IO = ImGui::GetIO();
	const ImVec2 Start = ImGui::GetCursorScreenPos();
	const ImVec2 Size(FMath::Max(ImGui::GetContentRegionAvail().x, 1.0f), FMath::Max(InHeight, ImGui::GetFrameHeight()));
	const ImVec2 End = Start + Size;
	ImGui::InvisibleButton("##Timeline", Size, ImGuiButtonFlags_MouseButtonMask_);
	ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY);

	const bool bHovered = ImGui::IsItemHovered();
	const bool bHeld = ImGui::IsItemActive();
	const bool bLeftHeld = bHeld && ImGui::IsMouseDown(ImGuiMouseButton_Left);
	const bool bLeftPressed = ImGui::IsItemActivated() && ImGui::IsMouseClicked(ImGuiMouseButton_Left);

	const float StartX = Start.x + KeyRadius * 2.0f;
	const float EndX = FMath::Max(End.x - KeyRadius * 2.0f, StartX + 1.0f);
	const float RulerY = Start.y + ImGui::GetTextLineHeight();
	const float KeysY = (RulerY + End.y) * 0.5f;
	const float MouseX = FMath::Clamp(IO.MousePos.x, StartX, EndX);
	float PixelsPerSecond = (EndX - StartX) / TimelineLength;

	if (bHovered && IO.MouseWheel != 0.0f)
	{
		// Zoom around the mouse, so that the time under it stays where it is.
		const float ZoomTime = TimelineStart + (MouseX - StartX) / PixelsPerSecond;
		TimelineLength = FMath::Clamp(TimelineLength * FMath::Pow(ZoomScale, -IO.MouseWheel), MinLength, MaxLength);
		PixelsPerSecond = (EndX - StartX) / TimelineLength;
		TimelineStart = FMath::Max(ZoomTime - (MouseX - StartX) / PixelsPerSecond, 0.0f);
	}

	if (bLeftHeld)
	{
		// Scroll the timeline while dragging past its edge. The further past it, the faster it scrolls.
		const float PixelsPastEdge = IO.MousePos.x - MouseX;
		TimelineStart = FMath::Max(TimelineStart + PixelsPastEdge / PixelsPerSecond * EdgeScrollSpeed * IO.DeltaTime, 0.0f);
	}
	else if (bHeld)
	{
		TimelineStart = FMath::Max(TimelineStart - IO.MouseDelta.x / PixelsPerSecond, 0.0f);
	}

	// Follow the play head when it moves out of view, such as when the shot is playing or a key is added.
	if (PlayTime != ShownPlayTime && !bHeld && (PlayTime < TimelineStart || PlayTime > TimelineStart + TimelineLength))
	{
		TimelineStart = FMath::Max(PlayTime - TimelineLength * 0.1f, 0.0f);
	}

	ShownPlayTime = PlayTime;

	const float MouseTime = TimelineStart + (MouseX - StartX) / PixelsPerSecond;
	auto GetTimeX = [this, StartX, PixelsPerSecond] (float InTime)
	{
		return StartX + (InTime - TimelineStart) * PixelsPerSecond;
	};

	int32 HoveredKey = INDEX_NONE;
	if (bHovered && IO.MousePos.y > RulerY)
	{
		for (int32 i = 0; i < Shot.Keys.Num(); ++i)
		{
			if (FMath::Abs(GetTimeX(Shot.Keys[i].Time) - IO.MousePos.x) <= KeyRadius)
			{
				HoveredKey = i;
			}
		}
	}

	if (!bHeld)
	{
		DraggedKey = INDEX_NONE;
	}

	if (bLeftPressed)
	{
		DraggedKey = HoveredKey;
		SelectKey(HoveredKey);
	}

	if (bLeftHeld && !Shot.Keys.IsValidIndex(DraggedKey))
	{
		SetPlayTime(MouseTime);
	}
	else if (bLeftHeld && ImGui::IsMouseDragging(ImGuiMouseButton_Left))
	{
		if (IO.KeyShift)
		{
			Shot.MoveKeysFrom(DraggedKey, MouseTime);
		}
		else
		{
			DraggedKey = Shot.MoveKey(DraggedKey, MouseTime);
		}

		SelectKey(DraggedKey);
		bShotsModified = true;
	}

	// Don't open the menu after dragging, as that moves the timeline.
	if (bHovered && ImGui::IsMouseReleased(ImGuiMouseButton_Right) && ImLengthSqr(ImGui::GetMouseDragDelta(ImGuiMouseButton_Right)) == 0.0f)
	{
		if (HoveredKey != INDEX_NONE)
		{
			SelectKey(HoveredKey);
			ImGui::OpenPopup("##KeyMenu");
		}
		else if (Shot.FindKeyAt(PlayTime) == INDEX_NONE)
		{
			ImGui::OpenPopup("##TimelineMenu");
		}
	}

	if (HoveredKey != INDEX_NONE && !bHeld)
	{
		ImGui::HoveredTooltip("Drag to change when the camera gets here.\nHold shift to move the keys after it as well.");
	}

	if (ImGui::BeginPopup("##TimelineMenu"))
	{
		if (ImGui::Selectable("Add Key At Play Head"))
		{
			AddKey();
		}

		ImGui::EndPopup();
	}

	if (Shot.Keys.IsValidIndex(SelectedKey) && ImGui::BeginPopup("##KeyMenu"))
	{
		if (ImGui::Selectable("Duplicate"))
		{
			FTBDebugFlyCamKey Copy = Shot.Keys[SelectedKey];
			Copy.Time = GetTimeAfterKey(SelectedKey);
			SelectKey(Shot.AddKey(Copy));
			bShotsModified = true;
		}
		ImGui::HoveredTooltip("Add the same key again after this one, which holds the camera there.");

		if (ImGui::Selectable("Delete"))
		{
			Shot.Keys.RemoveAt(SelectedKey);
			SelectedKey = INDEX_NONE;
			bShotsModified = true;
		}

		ImGui::EndPopup();
	}

	const ImU32 TextColor = ImGui::GetColorU32(ImGuiCol_TextDisabled);
	ImDrawList* const DrawList = ImGui::GetWindowDrawList();
	DrawList->PushClipRect(Start, End, true);
	DrawList->AddRectFilled(Start, End, ImGui::GetColorU32(ImGuiCol_FrameBg), ImGui::GetStyle().FrameRounding);

	// Use the smallest step that has enough space for its text.
	static const TArray<float> TickSteps = { 0.05f, 0.1f, 0.25f, 0.5f, 1.0f, 2.0f, 5.0f, 10.0f, 30.0f, 60.0f, 300.0f };
	const float* const FoundStep = TickSteps.FindByPredicate([PixelsPerSecond] (float Step)
	{
		return Step * PixelsPerSecond >= MinTickWidth;
	});

	const float TickStep = FoundStep ? *FoundStep : TickSteps.Last();
	for (int32 i = FMath::FloorToInt32(TimelineStart / TickStep); GetTimeX(i * TickStep) <= End.x; ++i)
	{
		const float TickX = GetTimeX(i * TickStep);
		DrawList->AddLine(ImVec2(TickX, Start.y), ImVec2(TickX, RulerY), TextColor);
		DrawList->AddText(ImVec2(TickX + 4.0f, Start.y), TextColor, ImGui::FormatTemp("%g", i * TickStep));
	}

	// Connect the keys with a line, and leave a gap for any cuts.
	for (int32 i = 0; i < Shot.Keys.Num() - 1; ++i)
	{
		if (Shot.Keys[i].Interpolation != ETBDebugFlyCamInterpolation::Cut)
		{
			DrawList->AddLine(ImVec2(GetTimeX(Shot.Keys[i].Time), KeysY), ImVec2(GetTimeX(Shot.Keys[i + 1].Time), KeysY), PathColor, 2.0f);
		}
	}

	for (int32 i = 0; i < Shot.Keys.Num(); ++i)
	{
		DrawList->AddNgonFilled(ImVec2(GetTimeX(Shot.Keys[i].Time), KeysY), KeyRadius, i == SelectedKey ? SelectedKeyColor : PathColor, 4);
	}

	const float PlayHeadX = GetTimeX(PlayTime);
	DrawList->AddLine(ImVec2(PlayHeadX, Start.y), ImVec2(PlayHeadX, End.y), PlayHeadColor, 2.0f);
	DrawList->PopClipRect();
}

void UTBDebugWindow_FlyCam::DrawCameraTab()
{
	FTBDebugFlyCamShot& Shot = GetShot();
	FTBDebugFlyCamKey* const Key = Shot.Keys.IsValidIndex(SelectedKey) ? &Shot.Keys[SelectedKey] : nullptr;
	FTBDebugFlyCamView& EditedView = GetEditedView();
	FPostProcessSettings& PostProcess = EditedView.PostProcess;

	if (!ImGui::BeginTable("##CameraTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

	auto BeginRow = [] (const char* InLabel)
	{
		FTBDebugWidgetLibrary::BeginDetailsRow(InLabel);
		ImGui::SetNextItemSpan();
	};

	const ImVec2 ButtonSize(ImGui::GetFrameHeight(), 0.0f);
	const float ButtonSpace = ButtonSize.x + ImGui::GetStyle().ItemSpacing.x;
	bool bModified = false;
	float KeyTime = Key ? Key->Time : 0.0f;
	if (Key)
	{
		BeginRow("Time");
		ImGui::DragFloat("##Time", &KeyTime, 0.01f, 0.0f, 3600.0f, "%.2f (s)", ImGuiSliderFlags_AlwaysClamp);

		BeginRow("Interpolation");
		bModified |= FTBDebugWidgetLibrary::DrawEnumComboBox(Key->Interpolation);
	}

	BeginRow("Location");
	bModified |= FTBDebugWidgetLibrary::DrawVector(EditedView.Location);

	BeginRow("Rotation");
	bModified |= FTBDebugWidgetLibrary::DrawRotator(EditedView.Rotation);

	if (Key && Key->Interpolation == ETBDebugFlyCamInterpolation::Smooth)
	{
		IMGUI_ID_SCOPE("Velocity");

		FVector Velocity, Turn;
		float Zoom;
		Shot.GetKeyVelocity(SelectedKey, Velocity, Turn, Zoom);

		BeginRow("Velocity");
		if (Key->bCustomVelocity)
		{
			ImGui::SetNextItemWidth(-ButtonSpace);
		}

		if (FTBDebugWidgetLibrary::DrawVector(Velocity))
		{
			Key->bCustomVelocity = true;
			Key->Velocity = Velocity;
			bModified = true;
		}
		ImGui::HoveredTooltip("Direction and speed of the camera as it passes this key, which bends the path. The Curve gizmo changes this.");

		if (Key->bCustomVelocity)
		{
			ImGui::SameLine();
			if (ImGui::Button(ICON_FA_ROTATE_LEFT "###ResetVelocity", ButtonSize))
			{
				Key->bCustomVelocity = false;
				bModified = true;
			}
			ImGui::HoveredTooltip("Go back to the velocity worked out from the keys either side.");
		}
	}

	BeginRow("Field Of View");
	bModified |= ImGui::DragFloat("##FieldOfView", &EditedView.FieldOfView, 0.1f, 5.0f, 170.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);

	{
		IMGUI_ID_SCOPE("FocusDistance");

		const bool bOverridden = PostProcess.bOverride_DepthOfFieldFocalDistance;
		float FocusDistance = bOverridden ? PostProcess.DepthOfFieldFocalDistance : 0.0f;
		FTBDebugWidgetLibrary::BeginOverrideRow("Focus Distance", bOverridden);
		if (bActive)
		{
			ImGui::SetNextItemWidth(-ButtonSpace);
		}

		if (ImGui::DragFloat("##Value", &FocusDistance, 1.0f, 0.0f, 100000.0f, FocusDistance > 0.0f ? "%.0f" : "Off", ImGuiSliderFlags_AlwaysClamp))
		{
			PostProcess.bOverride_DepthOfFieldFocalDistance = FocusDistance > 0.0f;
			PostProcess.DepthOfFieldFocalDistance = FocusDistance;
			bModified = true;
		}
		ImGui::HoveredTooltip("Distance to what is in focus, everything else is blurred.");

		if (FTBDebugWidgetLibrary::DrawOverrideMenu(bOverridden))
		{
			PostProcess.bOverride_DepthOfFieldFocalDistance = false;
			PostProcess.DepthOfFieldFocalDistance = 0.0f;
			bModified = true;
		}

		if (bActive)
		{
			ImGui::SameLine();
			if (ImGui::Button(ICON_FA_CROSSHAIRS "###FocusView", ButtonSize))
			{
				FocusView(EditedView);
				bModified = true;
			}
			ImGui::HoveredTooltip("Focus on what is in the middle of the view. [F] while flying.");
		}
	}

	if (PostProcess.bOverride_DepthOfFieldFocalDistance)
	{
		IMGUI_ID_SCOPE("Aperture");

		const bool bOverridden = PostProcess.bOverride_DepthOfFieldFstop;
		FTBDebugWidgetLibrary::BeginOverrideRow("Aperture", bOverridden);
		if (ImGui::DragFloat("##Value", &PostProcess.DepthOfFieldFstop, 0.05f, 1.0f, 32.0f, "f/%.1f", ImGuiSliderFlags_AlwaysClamp))
		{
			PostProcess.bOverride_DepthOfFieldFstop = true;
			bModified = true;
		}
		ImGui::HoveredTooltip("Lower values blur more.");

		if (FTBDebugWidgetLibrary::DrawOverrideMenu(bOverridden))
		{
			PostProcess.bOverride_DepthOfFieldFstop = false;
			PostProcess.DepthOfFieldFstop = FPostProcessSettings().DepthOfFieldFstop;
			bModified = true;
		}
	}

	const UWorld* const CurrentWorld = FTBImGuiUtils::GetWorld();
	const AWorldSettings* const WorldSettings = IsValid(CurrentWorld) ? CurrentWorld->GetWorldSettings() : nullptr;
	if (IsValid(WorldSettings) && (Key || bActive))
	{
		IMGUI_ID_SCOPE("TimeDilation");

		// The shot controls the time dilation while it's playing.
		IMGUI_DISABLE_CONDITION_SCOPE(!Key && bPlaying);

		// Clients have to wait for the server to change this, so keep our own value while it's being dragged.
		float TimeDilation = Key ? Key->TimeDilation : DraggedTimeDilation.Get(WorldSettings->TimeDilation);
		const bool bOverridden = !FMath::IsNearlyEqual(TimeDilation, 1.0f);
		FTBDebugWidgetLibrary::BeginOverrideRow("Time Dilation", bOverridden);
		bool bChanged = ImGui::DragFloat("##Value", &TimeDilation, 0.01f, WorldSettings->MinGlobalTimeDilation, WorldSettings->MaxGlobalTimeDilation, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		DraggedTimeDilation = !Key && ImGui::IsItemActive() ? TimeDilation : TOptional<float>();
		ImGui::HoveredTooltip("%s", Key ? "How fast time passes in the world once the shot gets here. The camera is not slowed down." : "How fast time passes in the world now. Exiting the fly cam puts it back.");

		if (FTBDebugWidgetLibrary::DrawOverrideMenu(bOverridden))
		{
			TimeDilation = 1.0f;
			bChanged = true;
		}

		if (bChanged && Key)
		{
			Key->TimeDilation = TimeDilation;
			bModified = true;
		}
		else if (bChanged)
		{
			SetTimeDilation(TimeDilation);
		}
	}

	if (Key)
	{
		BeginRow("Fade");
		bModified |= ImGui::SliderFloat("##Fade", &Key->Fade, 0.0f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::HoveredTooltip("Fade the screen to black.");
	}

	ImGui::EndTable();

	// Change the time last, as it can move the key to another place in the list.
	if (Key && KeyTime != Key->Time)
	{
		SelectKey(Shot.MoveKey(SelectedKey, KeyTime));
		bModified = true;
	}

	if (Key && bModified)
	{
		SetPlayTime(PlayTime);
		bShotsModified = true;
	}
}

void UTBDebugWindow_FlyCam::DrawPostProcessTab()
{
	FTBDebugFlyCamShot& Shot = GetShot();
	FPostProcessSettings& PostProcess = GetEditedView().PostProcess;
	const bool bKeySelected = Shot.Keys.IsValidIndex(SelectedKey);
	bool bModified = false;

	if (ImGui::BeginMenuBar())
	{
		if (ImGui::BeginMenu("Options"))
		{
			if (ImGui::MenuItem("Copy Settings"))
			{
				CopiedPostProcess = PostProcess;
				bHasCopiedPostProcess = true;
			}
			ImGui::HoveredTooltip("Copy every post process setting of the %s.", bKeySelected ? "selected key" : "camera");

			if (bHasCopiedPostProcess)
			{
				if (ImGui::MenuItem("Paste Settings"))
				{
					PostProcess = CopiedPostProcess;
					bModified = true;
				}
				ImGui::HoveredTooltip("Replace every post process setting of the %s with the copied ones.", bKeySelected ? "selected key" : "camera");
			}

			if (ImGui::MenuItem("Reset Settings"))
			{
				UpdatePlayerView();
				PostProcess = PlayerView.PostProcess;
				bModified = true;
			}
			ImGui::HoveredTooltip("Go back to the post process settings of the player's camera.");

			if (!Shot.Keys.IsEmpty())
			{
				if (ImGui::MenuItem("Copy To All Keys"))
				{
					const FPostProcessSettings Settings = PostProcess;
					for (FTBDebugFlyCamKey& Key : Shot.Keys)
					{
						FPostProcessSettings& KeySettings = Key.View.PostProcess;
						const bool bHadFocus = KeySettings.bOverride_DepthOfFieldFocalDistance;
						const float FocusDistance = KeySettings.DepthOfFieldFocalDistance;
						KeySettings = Settings;
						KeySettings.bOverride_DepthOfFieldFocalDistance = bHadFocus;
						KeySettings.DepthOfFieldFocalDistance = FocusDistance;
					}

					bShotsModified = true;
				}
				ImGui::HoveredTooltip("Give every key in the shot these settings. Each key keeps its own focus distance.");
			}

			ImGui::EndMenu();
		}

		ImGui::SetNextItemSpan();
		PostProcessSearchFilter.Draw();

		ImGui::EndMenuBar();
	}

	// Settings that aren't changed use the values from the level, and show the engine's default.
	bModified |= FTBDebugWidgetLibrary::DrawPostProcessSettings(PostProcess, FPostProcessSettings(), PostProcessSearchFilter.ToString());
	if (bModified && bKeySelected)
	{
		SetPlayTime(PlayTime);
		bShotsModified = true;
	}
}

void UTBDebugWindow_FlyCam::DrawShotTab()
{
	if (!ImGui::BeginTable("##ShotTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

	auto BeginRow = [] (const char* InLabel)
	{
		FTBDebugWidgetLibrary::BeginDetailsRow(InLabel);
		ImGui::SetNextItemSpan();
	};

	FTBDebugFlyCamShot& Shot = GetShot();
	bool bModified = false;

	char NameBuffer[128] = "";
	ImStrncpy(NameBuffer, TCHAR_TO_UTF8(*Shot.Name), IM_ARRAYSIZE(NameBuffer));
	BeginRow("Name");
	if (ImGui::InputText("##Name", NameBuffer, IM_ARRAYSIZE(NameBuffer)))
	{
		Shot.Name = UTF8_TO_TCHAR(NameBuffer);
		bModified = true;
	}

	FTBDebugWidgetLibrary::DrawDetailsRow("Level", Shot.LevelName);

	float Length = Shot.GetLength();
	if (Length > 0.0f)
	{
		BeginRow("Length");
		if (ImGui::DragFloat("##Length", &Length, 0.05f, 0.1f, 3600.0f, "%.2f (s)", ImGuiSliderFlags_AlwaysClamp))
		{
			PlayTime *= Length / Shot.GetLength();
			Shot.SetLength(Length);
			bModified = true;
		}
		ImGui::HoveredTooltip("Speeds up or slows down the whole shot by moving every key.");

		BeginRow("Speed");
		if (ImGui::Button("Even Out"))
		{
			Shot.EvenOutSpeed();
			SelectKey(SelectedKey);
			bModified = true;
		}
		ImGui::HoveredTooltip("Move the keys in time so the camera goes at the same speed between them.\nCuts and turns on the spot keep the time they have.");
	}

	bool bEaseEnds = !Shot.bFullSpeedEnds;
	BeginRow("Ease In And Out");
	if (ImGui::Checkbox("##EaseEnds", &bEaseEnds))
	{
		Shot.bFullSpeedEnds = !bEaseEnds;
		bModified = true;
	}
	ImGui::HoveredTooltip("Start and stop gently at the ends of the shot and either side of a cut. Used by Smooth keys.");

	BeginRow("Letterbox");
	bModified |= ImGui::Checkbox("##Letterbox", &Shot.bLetterbox);
	if (Shot.bLetterbox)
	{
		ImGui::SameLine();
		ImGui::SetNextItemSpan();
		bModified |= ImGui::DragFloat("##LetterboxRatio", &Shot.LetterboxRatio, 0.01f, 0.5f, 5.0f, "%.2f : 1", ImGuiSliderFlags_AlwaysClamp);
	}

	BeginRow("Shake");
	bModified |= ImGui::DragFloat("##ShakeStrength", &Shot.ShakeStrength, 0.01f, 0.0f, 10.0f, "%.2f (degrees)", ImGuiSliderFlags_AlwaysClamp);
	ImGui::HoveredTooltip("Turn the camera as if it was held by hand.");

	if (Shot.ShakeStrength > 0.0f)
	{
		BeginRow("Shake Speed");
		bModified |= ImGui::DragFloat("##ShakeSpeed", &Shot.ShakeSpeed, 0.01f, 0.1f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
	}

	ImGui::EndTable();

	if (bModified)
	{
		bShotsModified = true;
	}
}

void UTBDebugWindow_FlyCam::DrawPreviewTab()
{
	const FTBDebugFlyCamShot& Shot = GetShot();
	if (Shot.Keys.IsEmpty())
	{
		ImGui::TextDisabled("The shot has no keys.");
		return;
	}

	// Use the same aspect ratio as the game, as big as it can fit.
	const ImVec2 AvailableSize = ImGui::GetContentRegionAvail();
	const ImVec2 ViewportSize = ImGui::GetMainViewport()->Size;
	const float AspectRatio = Shot.bLetterbox ? Shot.LetterboxRatio : ViewportSize.x / FMath::Max(ViewportSize.y, 1.0f);
	const float Width = FMath::Min(AvailableSize.x, AvailableSize.y * AspectRatio);
	const ImVec2 Size(Width, Width / FMath::Max(AspectRatio, 0.1f));

	if (!IsValid(PreviewCapture))
	{
		PreviewCapture = FTBDebugViewportLibrary::CreateSceneCapture(FIntPoint(FMath::RoundToInt32(Size.x), FMath::RoundToInt32(Size.y)));
	}

	if (!IsValid(PreviewCapture) || Width <= 0.0f)
	{
		return;
	}

	const FTBDebugFlyCamKey Frame = Shot.Evaluate(PlayTime);
	PreviewCapture->bCameraCutThisFrame = FVector::Dist(PreviewCapture->GetComponentLocation(), Frame.View.Location) > CameraCutDistance;
	PreviewCapture->SetWorldLocationAndRotation(Frame.View.Location, Frame.View.Rotation + GetShake());
	PreviewCapture->ProjectionType = ECameraProjectionMode::Perspective;
	PreviewCapture->FOVAngle = Frame.View.FieldOfView;
	FTBDebugViewportLibrary::SetSceneCapturePostProcess(PreviewCapture, Frame.View.PostProcess);

	ImGui::SetCursorPos(ImGui::GetCursorPos() + (AvailableSize - Size) * 0.5f);
	const ImVec2 Start = ImGui::GetCursorScreenPos();
	FTBDebugWidgetLibrary::DrawSceneCapture(PreviewCapture, Size);

	// The player's camera draws the fade, so we need to draw it ourselves in the preview.
	const uint8 FadeAlpha = static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Frame.Fade, 0.0f, 1.0f) * 255.0f));
	ImGui::GetWindowDrawList()->AddRectFilled(Start, Start + Size, IM_COL32(0, 0, 0, FadeAlpha));
}

void UTBDebugWindow_FlyCam::DrawPath()
{
	constexpr int32 LinesPerKey = 24;
	constexpr float KeyRadius = 6.0f;

	const ULocalPlayer* const LocalPlayer = FTBDebugLibrary::GetLocalPlayer();
	FTBDebugFlyCamShot& Shot = GetShot();
	if (Shot.Keys.IsEmpty() || !IsValid(LocalPlayer) || !IsValid(LocalPlayer->ViewportClient))
	{
		return;
	}

	FSceneViewProjectionData ProjectionData;
	if (!LocalPlayer->GetProjectionData(LocalPlayer->ViewportClient->Viewport, ProjectionData))
	{
		return;
	}

	// Draw this using ImGui, as some builds don't have debug lines.
	ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	ImDrawList* const DrawList = ImGui::GetBackgroundDrawList(Viewport);
	const FMatrix ViewProjection = ProjectionData.ComputeViewProjectionMatrix();
	auto ProjectToScreen = [&ProjectionData, &ViewProjection, Viewport] (const FVector& InLocation, ImVec2& OutPosition)
	{
		FVector2D Position;
		if (!FSceneView::ProjectWorldToScreen(InLocation, ProjectionData.GetConstrainedViewRect(), ViewProjection, Position))
		{
			return false;
		}

		OutPosition = Viewport->Pos + ImVec2(Position);
		return true;
	};

	auto DrawWorldLine = [&ProjectToScreen, DrawList] (const FVector& InStart, const FVector& InEnd, ImU32 InColor)
	{
		ImVec2 LineStart, LineEnd;
		if (ProjectToScreen(InStart, LineStart) && ProjectToScreen(InEnd, LineEnd))
		{
			DrawList->AddLine(LineStart, LineEnd, InColor, 2.0f);
		}
	};

	auto DrawCamera = [&DrawWorldLine] (const FVector& InLocation, const FRotator& InRotation, float InFieldOfView, ImU32 InColor)
	{
		constexpr double Length = 40.0;
		const double Width = FMath::Min(Length * FMath::Tan(FMath::DegreesToRadians(InFieldOfView * 0.5)), Length * 2.0);
		const double Height = Width * 9.0 / 16.0;
		const FVector Corners[4] =
		{
			InLocation + InRotation.RotateVector(FVector(Length, -Width, -Height)),
			InLocation + InRotation.RotateVector(FVector(Length, Width, -Height)),
			InLocation + InRotation.RotateVector(FVector(Length, Width, Height)),
			InLocation + InRotation.RotateVector(FVector(Length, -Width, Height))
		};

		for (int32 i = 0; i < 4; ++i)
		{
			DrawWorldLine(InLocation, Corners[i], InColor);
			DrawWorldLine(Corners[i], Corners[(i + 1) % 4], InColor);
		}
	};

	FVector Location;
	FRotator Rotation;
	float FieldOfView;
	for (int32 i = 0; i < Shot.Keys.Num() - 1; ++i)
	{
		if (Shot.Keys[i].Interpolation == ETBDebugFlyCamInterpolation::Cut)
		{
			continue;
		}

		FVector PreviousLocation = Shot.Keys[i].View.Location;
		for (int32 Line = 1; Line <= LinesPerKey; ++Line)
		{
			Shot.GetCamera(FMath::Lerp(Shot.Keys[i].Time, Shot.Keys[i + 1].Time, static_cast<float>(Line) / LinesPerKey), Location, Rotation, FieldOfView);
			DrawWorldLine(PreviousLocation, Location, PathColor);
			PreviousLocation = Location;
		}
	}

	const bool bMouseOverGame = !bFlying && IsMouseOverGame();
	for (int32 i = 0; i < Shot.Keys.Num(); ++i)
	{
		const FTBDebugFlyCamView& KeyView = Shot.Keys[i].View;
		ImVec2 KeyPosition;
		if (!ProjectToScreen(KeyView.Location, KeyPosition))
		{
			continue;
		}

		if (bMouseOverGame && ImLengthSqr(ImGui::GetMousePos() - KeyPosition) <= FMath::Square(KeyRadius * 2.0f))
		{
			// Stop the game from getting this click, as it has the mouse while the fly cam isn't in use.
			ImGui::SetNextFrameWantCaptureMouse(true);

			// Only select the key. Going to it would move the camera away from where it's being looked at.
			if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
			{
				SelectedKey = i;
			}
		}

		const ImU32 KeyColor = i == SelectedKey ? SelectedKeyColor : PathColor;
		DrawCamera(KeyView.Location, KeyView.Rotation, KeyView.FieldOfView, KeyColor);
		DrawList->AddCircleFilled(KeyPosition, KeyRadius, KeyColor);
		DrawList->AddText(KeyPosition + ImVec2(KeyRadius * 2.0f, -KeyRadius), KeyColor, ImGui::FormatTemp("%i", i + 1));
	}

	if (!IsLookingThrough())
	{
		Shot.GetCamera(PlayTime, Location, Rotation, FieldOfView);
		DrawCamera(Location, Rotation, FieldOfView, PlayHeadColor);
	}

	if (bFlying || !Shot.Keys.IsValidIndex(SelectedKey))
	{
		return;
	}

	if (GizmoMode == ETBDebugFlyCamGizmo::Curve)
	{
		FVector Velocity, Turn;
		float Zoom;
		Shot.GetKeyVelocity(SelectedKey, Velocity, Turn, Zoom);

		const FVector KeyLocation = Shot.Keys[SelectedKey].View.Location;
		DrawWorldLine(KeyLocation, KeyLocation + Velocity * Shot.GetHandleTime(SelectedKey), SelectedKeyColor);
	}

	DrawGizmo(LocalPlayer);
}

void UTBDebugWindow_FlyCam::DrawGizmo(const ULocalPlayer* InLocalPlayer)
{
#if WITH_IMGUIZMO
	if (GizmoMode == ETBDebugFlyCamGizmo::None)
	{
		return;
	}

	FTBDebugFlyCamShot& Shot = GetShot();
	FTBDebugFlyCamKey& Key = Shot.Keys[SelectedKey];
	const float HandleTime = Shot.GetHandleTime(SelectedKey);
	FTransform Transform = FTransform(Key.View.Rotation, Key.View.Location);
	if (GizmoMode == ETBDebugFlyCamGizmo::Curve)
	{
		FVector Velocity, Turn;
		float Zoom;
		Shot.GetKeyVelocity(SelectedKey, Velocity, Turn, Zoom);
		Transform.AddToTranslation(Velocity * HandleTime);
	}

	const bool bRotate = GizmoMode == ETBDebugFlyCamGizmo::Rotation;
	if (!FTBImGuiUtils::DrawTransformGizmo(InLocalPlayer, Transform, bRotate ? ETBImGuiGizmoMode::Rotate : ETBImGuiGizmoMode::Translate, !bRotate))
	{
		return;
	}

	switch (GizmoMode)
	{
		case ETBDebugFlyCamGizmo::Location:
		{
			Key.View.Location = Transform.GetLocation();
			break;
		}
		case ETBDebugFlyCamGizmo::Rotation:
		{
			Key.View.Rotation = Transform.Rotator();
			break;
		}
		case ETBDebugFlyCamGizmo::Curve:
		{
			Key.bCustomVelocity = true;
			Key.Velocity = (Transform.GetLocation() - Key.View.Location) / HandleTime;
			break;
		}
		default: break;
	}

	bShotsModified = true;
#endif
}
