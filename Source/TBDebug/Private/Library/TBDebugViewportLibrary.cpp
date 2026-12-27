// Copyright Lewis Scrivens. All Rights Reserved.

#include "Library/TBDebugViewportLibrary.h"

#include <Camera/PlayerCameraManager.h>
#include <Components/SceneCaptureComponent2D.h>
#include <Engine/Engine.h>
#include <Engine/TextureRenderTarget2D.h>
#include <Framework/Application/SlateApplication.h>
#include <GameFramework/PlayerController.h>
#include <HAL/IConsoleManager.h>

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
THIRD_PARTY_INCLUDES_END

#include <TBImGuiContext.h>
#include <TBImGuiUtils.h>

#include "TBDebugSettings.h"
#include "Engine/GameViewportClient.h"
#include "Library/TBDebugLibrary.h"
#include "Kismet/GameplayStatics.h"

TSharedPtr<SWidget> FTBDebugViewportLibrary::GetMainViewportWidget()
{
	const FTBImGuiContextScope ContextScope;
	if (ContextScope.IsValid())
	{
		return FTBImGuiUtils::GetViewportWidget(ImGui::GetMainViewport());
	}

	return nullptr;
}

void FTBDebugViewportLibrary::TryFocusImGuiViewport()
{
	if (FSlateApplication::IsInitialized())
	{
		TSharedPtr<SWidget> ImGuiMainViewportWidget = GetMainViewportWidget();
		if (ImGuiMainViewportWidget.IsValid())
		{
			FSlateApplication& SlateApp = FSlateApplication::Get();
			SlateApp.SetUserFocus(0, ImGuiMainViewportWidget.ToSharedRef());
		}
	}
}

void FTBDebugViewportLibrary::TryFocusGameViewport()
{
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication& SlateApp = FSlateApplication::Get();
		SlateApp.SetUserFocusToGameViewport(0);
	}
}

bool FTBDebugViewportLibrary::IsGameViewportForegroundWindow()
{
	if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
	{
		return GEngine->GameViewport->Viewport->IsForegroundWindow();
	}

	return false;
}

float FTBDebugViewportLibrary::GetViewportScale()
{
	const UTBDebugSettings* const DebugSettings = UTBDebugSettings::Get();
	if (IsValid(DebugSettings) && !DebugSettings->bUseViewportWindowScaling)
	{
		return 1.0f;
	}

	constexpr float ReferenceWidth = 3840.0f;
	constexpr float ReferenceHeight = 2160.0f;
	constexpr float ReferenceDpiScale = 1.5f;

	const ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	const float ResolutionScale = FMath::Min(Viewport->Size.x / ReferenceWidth, Viewport->Size.y / ReferenceHeight);

	// Text scales with the DPI instead of the resolution, so never make the window smaller than the text needs.
	return FMath::Max(ResolutionScale, Viewport->DpiScale / ReferenceDpiScale);
}

FVector2D FTBDebugViewportLibrary::GetPosition(const EImGuiPositionOffset InPositionOffset, const FVector2D& InPosition, const FVector2D& InSize)
{
	switch (InPositionOffset)
	{
		case EImGuiPositionOffset::TopLeft:
		{
			return FVector2D(InPosition.X, InPosition.Y);
		}
		case EImGuiPositionOffset::TopRight:
		{
			return FVector2D(InPosition.X + InSize.X, InPosition.Y);
		}
		case EImGuiPositionOffset::TopMiddle:
		{
			return FVector2D(InPosition.X + (InSize.X / 2.0f), InPosition.Y);
		}
		case EImGuiPositionOffset::MiddleLeft:
		{
			return FVector2D(InPosition.X, InPosition.Y + (InSize.Y / 2.0f));
		}
		case EImGuiPositionOffset::MiddleRight:
		{
			return FVector2D(InPosition.X + InSize.X, InPosition.Y + (InSize.Y / 2.0f));
		}
		case EImGuiPositionOffset::Middle:
		{
			return FVector2D(InPosition.X + (InSize.X / 2.0f), InPosition.Y + (InSize.Y / 2.0f));
		}
		case EImGuiPositionOffset::BottomLeft:
		{
			return FVector2D(InPosition.X, InPosition.Y + InSize.Y);
		}
		case EImGuiPositionOffset::BottomRight:
		{
			return FVector2D(InPosition.X + InSize.X, InPosition.Y + InSize.Y);
		}
		case EImGuiPositionOffset::BottomMiddle:
		{
			return FVector2D(InPosition.X + (InSize.X / 2.0f), InPosition.Y + InSize.Y);
		}
	}
	
	return FVector2D::ZeroVector;
}

FVector2D FTBDebugViewportLibrary::GetViewportPosition(const EImGuiPositionOffset InPositionOffset)
{
	ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	if (Viewport == nullptr)
	{
		return FVector2D::ZeroVector;
	}

	return GetPosition(InPositionOffset, Viewport->Pos, Viewport->Size);
}

FVector2D FTBDebugViewportLibrary::GetWindowPosition(const EImGuiPositionOffset InPositionOffset)
{
	const ImVec2 Pos = ImGui::GetWindowPos();
	const ImVec2 Size = ImGui::GetWindowSize();
	return GetPosition(InPositionOffset, Pos, Size);
}

FVector2D FTBDebugViewportLibrary::GetTextPosition(const FString& InText, const FVector2D& InPosition, const EImGuiPositionOffset InPositionOffset, float InEdgePadding)
{
	FVector2D TextPositionWithPadding = FVector2D();
	const ImVec2 TextSize = ImGui::CalcTextSize(TCHAR_TO_UTF8(*InText));
	
	switch (InPositionOffset)
	{
		case EImGuiPositionOffset::TopLeft:
		{
			TextPositionWithPadding = FVector2D(InPosition.X + InEdgePadding, InPosition.Y + InEdgePadding);
			break;
		}
		case EImGuiPositionOffset::TopRight:
		{
			TextPositionWithPadding = FVector2D(InPosition.X - TextSize.x - InEdgePadding, InPosition.Y + InEdgePadding);
			break;
		}
		case EImGuiPositionOffset::TopMiddle:
		{
			TextPositionWithPadding = FVector2D(InPosition.X - (TextSize.x / 2.0f), InPosition.Y + InEdgePadding);
			break;
		}
		case EImGuiPositionOffset::MiddleLeft:
		{
			TextPositionWithPadding = FVector2D(InPosition.X + InEdgePadding, InPosition.Y - (TextSize.y / 2.0f));
			break;
		}
		case EImGuiPositionOffset::MiddleRight:
		{
			TextPositionWithPadding = FVector2D(InPosition.X - TextSize.x - InEdgePadding, InPosition.Y - (TextSize.y / 2.0f));
			break;
		}
		case EImGuiPositionOffset::Middle:
		{
			TextPositionWithPadding = FVector2D(InPosition.X - (TextSize.x / 2.0f), InPosition.Y - (TextSize.y / 2.0f));
			break;
		}
		case EImGuiPositionOffset::BottomLeft:
		{
			TextPositionWithPadding = FVector2D(InPosition.X + InEdgePadding, InPosition.Y - TextSize.y - InEdgePadding);
			break;
		}
		case EImGuiPositionOffset::BottomRight:
		{
			TextPositionWithPadding = FVector2D(InPosition.X - TextSize.x - InEdgePadding, InPosition.Y - TextSize.y - InEdgePadding);
			break;
		}
		case EImGuiPositionOffset::BottomMiddle:
		{
			TextPositionWithPadding = FVector2D(InPosition.X - (TextSize.x / 2.0f), InPosition.Y - TextSize.y - InEdgePadding);
			break;
		}
	}

	return TextPositionWithPadding;
}

void FTBDebugViewportLibrary::DrawScreenSpaceText(const FString& InText, const EImGuiPositionOffset InPositionOffset, const FColor& InColor, bool bShadow, float InEdgePadding)
{
	const ImVec2 TextPositionWithPadding = GetTextPosition(InText, GetViewportPosition(InPositionOffset), InPositionOffset, InEdgePadding);
	DrawScreenSpaceText(InText, TextPositionWithPadding, InColor, bShadow);
}

void FTBDebugViewportLibrary::DrawScreenSpaceText(const FString& InText, const FVector2D& InPosition, const FColor& InColor, bool bShadow)
{
	ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	if (Viewport == nullptr)
	{
		return;
	}

	DrawText(InText, InPosition, InColor, bShadow, ImGui::GetBackgroundDrawList(Viewport));
}

void FTBDebugViewportLibrary::DrawWindowSpaceText(const FString& InText, const EImGuiPositionOffset WindowPosition, const FColor& InColor, bool bShadow, float InEdgePadding)
{
	const ImVec2 TextPositionWithPadding = GetTextPosition(InText, GetWindowPosition(WindowPosition), WindowPosition, InEdgePadding);
	DrawWindowSpaceText(InText, TextPositionWithPadding, InColor, bShadow);
}

void FTBDebugViewportLibrary::DrawWindowSpaceText(const FString& InText, const FVector2D& InPosition, const FColor& InColor, bool bShadow)
{
	DrawText(InText, InPosition, InColor, bShadow, ImGui::GetWindowDrawList());
}

void FTBDebugViewportLibrary::DrawText(const FString& InText, const FVector2D& InPosition, const FColor& InColor, bool bShadow, ImDrawList* InDrawList)
{
	if (!InDrawList)
	{
		return;
	}

	const FTCHARToUTF8 TextUtf8(*InText);
	if (bShadow)
	{
		InDrawList->AddText(ImVec2(InPosition.X - 1.0f, InPosition.Y + 1.0f), IM_COL32(0, 0, 0, 128), TextUtf8.Get());
	}
	
	InDrawList->AddText(InPosition, ImGui::ToImU32(InColor), TextUtf8.Get());
}

FVector2D FTBDebugViewportLibrary::WorldSpaceToScreenSpace(const FVector& InLocation)
{
	const APlayerController* const PlayerController = FTBDebugLibrary::GetViewingPlayerController();
	if (!IsValid(PlayerController))
	{
		return FVector2D(-1.0f);
	}
	
	FVector2D ScreenLocation = FVector2D::ZeroVector;
	if (PlayerController->ProjectWorldLocationToScreen(InLocation, ScreenLocation, false))
	{
		return ScreenLocation;
	}
	
	return FVector2D(-1.0f);
}

bool FTBDebugViewportLibrary::IsValidScreenPosition(const FVector2D& InLocation)
{
	ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	if (!Viewport)
	{
		return false;
	}
	
	if (InLocation.X < Viewport->Pos.x
	||	InLocation.Y < Viewport->Pos.y
	||	InLocation.X > Viewport->Pos.x + Viewport->Size.x
	||	InLocation.Y > Viewport->Pos.y + Viewport->Size.y)
	{
		return false;
	}
	
	return true;
}

bool FTBDebugViewportLibrary::IsPointOnScreen(const FVector& InLocation)
{
	return IsValidScreenPosition(WorldSpaceToScreenSpace(InLocation));
}

void FTBDebugViewportLibrary::DrawScreenSpaceBox(const FVector& InLocation, const FVector& InExtent, const FColor& InColor, const FString& InContext)
{
	ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	if (!Viewport)
	{
		return;
	}
	
	ImDrawList* const BackgroundDrawList = ImGui::GetBackgroundDrawList(Viewport);
	if (!BackgroundDrawList)
	{
		return;
	}
	
	TArray<FVector> BoxVertices;
	BoxVertices.Add(FVector(InExtent.X, InExtent.Y, InExtent.Z));
	BoxVertices.Add(FVector(-InExtent.X, InExtent.Y, InExtent.Z));
	BoxVertices.Add(FVector(-InExtent.X, -InExtent.Y, InExtent.Z));
	BoxVertices.Add(FVector(-InExtent.X, -InExtent.Y, -InExtent.Z));
	BoxVertices.Add(FVector(InExtent.X, -InExtent.Y, -InExtent.Z));
	BoxVertices.Add(FVector(InExtent.X, InExtent.Y, -InExtent.Z));
	BoxVertices.Add(FVector(-InExtent.X, InExtent.Y, -InExtent.Z));
	BoxVertices.Add(FVector(InExtent.X, -InExtent.Y, InExtent.Z));
	
	FVector2D Min = FVector2D(TNumericLimits<float>::Max());
	FVector2D Max = FVector2D(TNumericLimits<float>::Min());
	for (const FVector& Vertex : BoxVertices)
	{
		const FVector2D ScreenSpaceLocation = WorldSpaceToScreenSpace(InLocation + Vertex);
		Min.X = FMath::Min(ScreenSpaceLocation.X, Min.X);
		Min.Y = FMath::Min(ScreenSpaceLocation.Y, Min.Y);
		Max.X = FMath::Max(ScreenSpaceLocation.X, Max.X);
		Max.Y = FMath::Max(ScreenSpaceLocation.Y, Max.Y);
	}

	if (Min == Max || !IsValidScreenPosition(Min) && !IsValidScreenPosition(Max))
	{
		return;
	}

	const FVector2D ViewportPos = Viewport->Pos;
	const FVector2D RectMin = Min + ViewportPos;
	const FVector2D RectMax = Max + ViewportPos;
	BackgroundDrawList->AddRect(RectMin, RectMax, ImGui::ToImU32(InColor), 0.0f, 0.0f, 0);
	
	if (!InContext.IsEmpty())
	{
		const ImVec2 TextSize = ImGui::CalcTextSize(TCHAR_TO_UTF8(*InContext));
		DrawScreenSpaceText(InContext, FVector2D(RectMin.X, RectMin.Y - TextSize.y - 2.0f));
	}
}

void FTBDebugViewportLibrary::DrawActorScreenSpaceBox(const AActor* InActor, const FColor& InColor, const FString& InContext)
{
	if (!IsValid(InActor))
	{
		return;
	}
	
	FVector ActorOrigin;
	FVector ActorExtent;
	InActor->GetActorBounds(false, ActorOrigin, ActorExtent);
	if (!ActorExtent.IsNearlyZero())
	{
		DrawScreenSpaceBox(ActorOrigin, ActorExtent, InColor, InContext);
	}
}

bool FTBDebugViewportLibrary::GetImGuiMouseWorldPositionAndDirection(FVector& OutMouseWorldLocation, FVector& OutMouseWorldDirection)
{
	OutMouseWorldLocation = FVector::ZeroVector;
	OutMouseWorldDirection = FVector::ZeroVector;
	
	APlayerController* const PlayerController = FTBDebugLibrary::GetViewingPlayerController();
	if (!IsValid(PlayerController))
	{
		return false;
	}
	
	ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	if (!Viewport)
	{
		return false;
	}
	
	const FVector2D MousePosition = ImGui::GetMousePos();
	const FVector2D ViewportPosition = Viewport->Pos;
	const FVector2D ScreenPosition = MousePosition - ViewportPosition;
	return UGameplayStatics::DeprojectScreenToWorld(PlayerController, ScreenPosition, OutMouseWorldLocation, OutMouseWorldDirection);
}

bool FTBDebugViewportLibrary::GetGameMouseWorldPositionAndDirection(FVector& OutMouseWorldLocation, FVector& OutMouseWorldDirection)
{
	OutMouseWorldLocation = FVector::ZeroVector;
	OutMouseWorldDirection = FVector::ZeroVector;
	
	APlayerController* const PlayerController = FTBDebugLibrary::GetViewingPlayerController();
	if (!IsValid(PlayerController))
	{
		return false;
	}

	float MouseX, MouseY;
	if (!PlayerController->GetMousePosition(MouseX, MouseY))
	{
		return false;
	}

	return UGameplayStatics::DeprojectScreenToWorld(PlayerController, FVector2D(MouseX, MouseY), OutMouseWorldLocation, OutMouseWorldDirection);
}

bool FTBDebugViewportLibrary::ViewportLineTraceByChannel(FHitResult& OutHit, float InTraceDistance, ECollisionChannel InTraceChannel, const FCollisionQueryParams& InParams, const FCollisionResponseParams& InResponseParam)
{
	// Trace in the same world as the controller used to deproject the mouse.
	const APlayerController* const PlayerController = FTBDebugLibrary::GetViewingPlayerController();
	UWorld* const CurrentWorld = IsValid(PlayerController) ? PlayerController->GetWorld() : nullptr;
	if (!IsValid(CurrentWorld))
	{
		return false;
	}
	
	FVector MouseWorldLocation;
	FVector MouseWorldDirection;
	if (!GetGameMouseWorldPositionAndDirection(MouseWorldLocation, MouseWorldDirection))
	{
		return false;
	}
	
	const FVector EndLocation = MouseWorldLocation + MouseWorldDirection * InTraceDistance;
	return CurrentWorld->LineTraceSingleByChannel(OutHit, MouseWorldLocation, EndLocation, InTraceChannel, InParams, InResponseParam);
}

bool FTBDebugViewportLibrary::ViewportLineTraceByChannel(FHitResult& OutHit, float InTraceDistance, const FCollisionObjectQueryParams& InObjectQueryParams, const FCollisionQueryParams& InParams)
{
	// Trace in the same world as the controller used to deproject the mouse.
	const APlayerController* const PlayerController = FTBDebugLibrary::GetViewingPlayerController();
	UWorld* const CurrentWorld = IsValid(PlayerController) ? PlayerController->GetWorld() : nullptr;
	if (!IsValid(CurrentWorld))
	{
		return false;
	}
	
	FVector MouseWorldLocation;
	FVector MouseWorldDirection;
	if (!GetGameMouseWorldPositionAndDirection(MouseWorldLocation, MouseWorldDirection))
	{
		return false;
	}
	
	const FVector EndLocation = MouseWorldLocation + MouseWorldDirection * InTraceDistance;
	return CurrentWorld->LineTraceSingleByObjectType(OutHit, MouseWorldLocation, EndLocation, InObjectQueryParams, InParams);
}

bool FTBDebugViewportLibrary::ViewportLineTraceByChannel(FHitResult& OutHit, float InTraceDistance, FName InProfileName, const FCollisionQueryParams& InParams)
{
	// Trace in the same world as the controller used to deproject the mouse.
	const APlayerController* const PlayerController = FTBDebugLibrary::GetViewingPlayerController();
	UWorld* const CurrentWorld = IsValid(PlayerController) ? PlayerController->GetWorld() : nullptr;
	if (!IsValid(CurrentWorld))
	{
		return false;
	}
	
	FVector MouseWorldLocation;
	FVector MouseWorldDirection;
	if (!GetGameMouseWorldPositionAndDirection(MouseWorldLocation, MouseWorldDirection))
	{
		return false;
	}

	const FVector EndLocation = MouseWorldLocation + MouseWorldDirection * InTraceDistance;
	return CurrentWorld->LineTraceSingleByProfile(OutHit, MouseWorldLocation, EndLocation, InProfileName, InParams);
}

USceneCaptureComponent2D* FTBDebugViewportLibrary::CreateSceneCapture(const FIntPoint& InSize)
{
	APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return nullptr;
	}

	USceneCaptureComponent2D* const SceneCapture = NewObject<USceneCaptureComponent2D>(PlayerController, USceneCaptureComponent2D::StaticClass());
	UTextureRenderTarget2D* const RenderTarget = NewObject<UTextureRenderTarget2D>(SceneCapture);
	RenderTarget->TargetGamma = GEngine->GetDisplayGamma();
	RenderTarget->InitCustomFormat(FMath::Max(InSize.X, 1), FMath::Max(InSize.Y, 1), PF_FloatR11G11B10, true);
	RenderTarget->UpdateResourceImmediate(true);

	// Lumen, auto exposure and TAA need the rendering state to be kept between captures.
	SceneCapture->bCaptureEveryFrame = false;
	SceneCapture->bAlwaysPersistRenderingState = true;
	SceneCapture->bUseRayTracingIfEnabled = true;
	SceneCapture->CaptureSource = SCS_FinalColorLDR;
	SceneCapture->TextureTarget = RenderTarget;
	SceneCapture->RegisterComponent();
	MatchPlayerView(SceneCapture);
	return SceneCapture;
}

void FTBDebugViewportLibrary::MatchPlayerView(USceneCaptureComponent2D* InSceneCapture)
{
	const APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	if (!IsValid(PlayerController) || !IsValid(InSceneCapture))
	{
		return;
	}

	const UWorld* const PlayerWorld = PlayerController->GetWorld();
	const UGameViewportClient* const ViewportClient = IsValid(PlayerWorld) ? PlayerWorld->GetGameViewport() : nullptr;
	if (IsValid(ViewportClient))
	{
		// The engine also turns these off for scene captures.
		FEngineShowFlags& ShowFlags = InSceneCapture->ShowFlags;
		ShowFlags = ViewportClient->EngineShowFlags;
		ShowFlags.SetMotionBlur(false);
		ShowFlags.SetSeparateTranslucency(false);
		ShowFlags.SetHMDDistortion(false);
		ShowFlags.SetOnScreenDebug(false);
	}

	const APlayerCameraManager* const CameraManager = PlayerController->PlayerCameraManager;
	if (!IsValid(CameraManager))
	{
		SetSceneCapturePostProcess(InSceneCapture, FPostProcessSettings());
		return;
	}

	const FMinimalViewInfo& PlayerView = CameraManager->GetCameraCacheView();
	InSceneCapture->ProjectionType = PlayerView.ProjectionMode;
	InSceneCapture->FOVAngle = PlayerView.FOV;
	InSceneCapture->OrthoWidth = PlayerView.OrthoWidth;

	// A weight of zero would drop the global illumination and reflections with the rest of the settings.
	if (PlayerView.PostProcessBlendWeight > 0.0f)
	{
		SetSceneCapturePostProcess(InSceneCapture, PlayerView.PostProcessSettings);
		InSceneCapture->PostProcessBlendWeight = PlayerView.PostProcessBlendWeight;
	}
	else
	{
		SetSceneCapturePostProcess(InSceneCapture, FPostProcessSettings());
	}
}

void FTBDebugViewportLibrary::SetSceneCapturePostProcess(USceneCaptureComponent2D* InSceneCapture, const FPostProcessSettings& InSettings)
{
	if (!IsValid(InSceneCapture))
	{
		return;
	}

	FPostProcessSettings& PostProcess = InSceneCapture->PostProcessSettings;
	PostProcess = InSettings;
	InSceneCapture->PostProcessBlendWeight = 1.0f;

	// Scene captures have no global illumination or reflections unless their post process sets the method.
	if (!PostProcess.bOverride_DynamicGlobalIlluminationMethod)
	{
		const int32 GlobalIlluminationMethod = IConsoleManager::Get().FindConsoleVariable(TEXT("r.DynamicGlobalIlluminationMethod"))->GetInt();
		PostProcess.bOverride_DynamicGlobalIlluminationMethod = true;
		PostProcess.DynamicGlobalIlluminationMethod = static_cast<EDynamicGlobalIlluminationMethod::Type>(GlobalIlluminationMethod);
	}

	if (!PostProcess.bOverride_ReflectionMethod)
	{
		const int32 ReflectionMethod = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ReflectionMethod"))->GetInt();
		PostProcess.bOverride_ReflectionMethod = true;
		PostProcess.ReflectionMethod = static_cast<EReflectionMethod::Type>(ReflectionMethod);
	}
}
