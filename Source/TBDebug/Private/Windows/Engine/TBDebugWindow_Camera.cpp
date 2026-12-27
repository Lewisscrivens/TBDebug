// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Camera.h"

#include <Camera/CameraTypes.h>
#include <CoreGlobals.h>
#include <Engine/World.h>
#include <Components/SceneCaptureComponent2D.h>
#include <GameFramework/Actor.h>
#include <GameFramework/PlayerController.h>
#include <Framework/Application/SlateApplication.h>

#include "Library/TBDebugDrawLibrary.h"
#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugViewportLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Types/TBDebugInputTypes.h"

UTBDebugWindow_Camera::UTBDebugWindow_Camera()
{
	WindowSettings.WindowTitle = "Camera";
	WindowSettings.MenuTitle = "Camera";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Virtual camera view for viewing scene from another perspective";
	WindowSettings.WindowSize = FVector2D(500.0, 500.0);
	WindowSettings.bCloseOnWorldCleanup = true;
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
}

void UTBDebugWindow_Camera::OnWindowCreated()
{
	Super::OnWindowCreated();
	
	SetupCameraComponents();
	
	AttachmentSelector.SetObjectClassType(AActor::StaticClass());
	AttachmentSelector.SetDrawSelectionButton(false);
}

void UTBDebugWindow_Camera::OnWindowRemoved()
{
	if (bControllingCamera)
	{
		bControllingCamera = false;
		SetCameraInputEnabled(false);
	}

	Super::OnWindowRemoved();
}

void UTBDebugWindow_Camera::DrawMenuBar()
{
	if (ImGui::BeginMenuBar())
	{
		if (ImGui::BeginMenu("Options"))
		{
			ImGui::AlignTextToFramePadding();
			if (ImGui::MenuItem("Reset Camera View"))
			{
				ResetCameraTransform();
				UpdateAttachmentOffset();
				SceneCaptureComponent->CustomNearClippingPlane = 0.0f;
				SceneCaptureComponent->MaxViewDistanceOverride = 0.0f;
				SceneCaptureComponent->bOverride_CustomNearClippingPlane = false;
			}
			ImGui::HoveredTooltip("Reset the camera to the local players camera view.");

			ImGui::AlignTextToFramePadding();
			if (ImGui::MenuItem("Copy Player Camera Settings"))
			{
				MatchPlayerView();
			}
			ImGui::HoveredTooltip("Copy the local players camera post process, view etc.");

			ImGui::Separator();

			if (ImGui::BeginTable("##CameraOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
			{
				ImGui::TableSetupColumn("");
				ImGui::TableSetupColumn("");
			
				ImGui::TableNextRowFirstColumn();

				ImGui::TextAligned("Projection Mode");
				ImGui::TableNextColumn();

				UWorld* const CurrentWorld = GetWorld();
				check(CurrentWorld);
				
				FMinimalViewInfo ViewInfo;
				const float DeltaTime = CurrentWorld->GetDeltaSeconds();
				SceneCaptureComponent->GetCameraView(DeltaTime, ViewInfo);
				ImGui::SetNextItemSpan();
				FTBDebugWidgetLibrary::DrawEnumComboBox(ViewInfo.ProjectionMode);

				ImGui::TableNextRowFirstColumn();

				if (ViewInfo.ProjectionMode == ECameraProjectionMode::Type::Orthographic)
				{
					ImGui::TextAligned("Ortho Width");
					ImGui::TableNextColumn();
				
					ImGui::SetNextItemSpan();
					ImGui::DragFloat("##OrthoWidth", &ViewInfo.OrthoWidth, 1.0f, 1.0f, 10000.0f);
					
					ImGui::TableNextRowFirstColumn();
				}
				else
				{
					ImGui::TextAligned("FOV");
					ImGui::TableNextColumn();
				
					ImGui::SetNextItemSpan();
					ImGui::DragFloat("##FOV", &ViewInfo.FOV, 1.0f, 1.0f, 179.0f);

					ImGui::TableNextRowFirstColumn();

					ImGui::TextAligned("Near Clip Plane");
					ImGui::TableNextColumn();
					
					ImGui::SetNextItemSpan();
					if (ImGui::DragFloat("##CustomNearClippingPlane", &SceneCaptureComponent->CustomNearClippingPlane, 1.0f, 0.0f, UE_OLD_WORLD_MAX))
					{
						if (FMath::IsNearlyEqual(SceneCaptureComponent->CustomNearClippingPlane, 0.0f))
						{
							SceneCaptureComponent->bOverride_CustomNearClippingPlane = false;
						}
						else
						{
							SceneCaptureComponent->bOverride_CustomNearClippingPlane = true;
						}
					}
					
					ImGui::HoveredTooltip("Set to a negative value to use the default global value of GNearClippingPlane.");
					
					ImGui::TableNextRowFirstColumn();
				}
				
				SceneCaptureComponent->SetCameraView(ViewInfo);
				
				ImGui::TextAligned("Render Distance");
				ImGui::TableNextColumn();
				
				ImGui::SetNextItemSpan();
				ImGui::DragFloat("##MaxViewDistanceOverride", &SceneCaptureComponent->MaxViewDistanceOverride, 1.0f, -1.0f, UE_OLD_WORLD_MAX);
				ImGui::HoveredTooltip("Set to -1 to have no max distance and render via primitive distance values.");
				
				ImGui::TableNextRowFirstColumn();
				
				ImGui::TextAligned("Render Scale");
				ImGui::TableNextColumn();
				
				ImGui::SetNextItemSpan();
				ImGui::DragFloat("##RenderScale", &RenderScale, 0.01f, 0.1f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
				ImGui::HoveredTooltip("Scale of the resolution the camera renders at. 1.0 renders at the size of the window.");
				
				ImGui::TableNextRowFirstColumn();
				
				ImGui::TextAligned("Camera Speed");
				ImGui::TableNextColumn();
				
				ImGui::SetNextItemSpan();
				ImGui::DragFloat("##CameraSpeed", &CameraSpeed, 1.0f, 0.0f, 100000.0f);
				
				ImGui::TableNextRowFirstColumn();
				
				ImGui::TextAligned("Camera Sensitivity");
				ImGui::TableNextColumn();
				
				ImGui::SetNextItemSpan();
				ImGui::DragFloat("##CameraSensitivity", &CameraSensitivity, 1.0f, 0.0f, 500.0f);
				
				ImGui::EndTable();
			}

			ImGui::AlignTextToFramePadding();
			ImGui::MenuItem("Draw Camera Location", nullptr, &bDrawCameraLocation);
			
			ImGui::AlignTextToFramePadding();
			ImGui::MenuItem("Draw Frustum", nullptr, &bDrawFrustum);

			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Attachment"))
		{
			if (ImGui::MenuItem("Select Attachment"))
			{
				AttachmentSelector.ToggleSelectionMode();
			}
			ImGui::HoveredTooltip("Enter actor selection mode for camera attachment.");

			if (ImGui::BeginTable("##CameraAttachmentTable", 2, ImGuiTableFlags_SizingFixedSame))
			{
				ImGui::TableSetupColumn("");
				ImGui::TableSetupColumn("");
				
				ImGui::TableNextRowFirstColumn();
				
				ImGui::TextAligned("Attachment Actor");
				ImGui::TableNextColumn();
				AttachmentSelector.Draw();

				ImGui::EndTable();
			}

			if (ImGui::MenuItem("Lock Rotation", nullptr, &bLockRotation))
			{
				UpdateAttachmentOffset();
			}
			ImGui::HoveredTooltip("Lock the rotation as-well as the location on attachment. If false we use bAbsoluteRotation for the camera.");

			ImGui::EndMenu();
		}
		
		ImGui::EndMenuBar();
	}
}

void UTBDebugWindow_Camera::DrawWindowContents()
{
	if (!IsValid(SceneCaptureComponent))
	{
		ImGui::Text("Lost scene capture component!");
		return;
	}
	
	UWorld* const CurrentWorld = SceneCaptureComponent->GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return;
	}

	DrawMenuBar();

	// Check/Update if attachment has changed?
	AActor* const Attachment = AttachmentSelector.GetSelectedActor();
	if (IsValid(Attachment))
	{
		if (AttachComponent != Attachment->GetRootComponent())
		{
			AttachComponent = Attachment->GetRootComponent();
			UpdateAttachmentOffset();
		}
	}
	else
	{
		AttachComponent = nullptr;
	}
	
	// Draw camera settings.
	const float DeltaTime = CurrentWorld->GetDeltaSeconds();
	DrawDebugComponents(DeltaTime);

	// Draw camera view.
	FTBDebugWidgetLibrary::DrawSceneCapture(SceneCaptureComponent, ImGui::GetContentRegionAvail(), RenderScale);
	
	// We return early here if the game viewport or current ImGui context window is not focused.
	if (!FTBDebugViewportLibrary::IsGameViewportForegroundWindow() && !ImGui::IsForegroundWindow(ImGui::GetCurrentWindow()))
	{
		// Stop controlling the camera when the window loses focus, so that the cursor isn't captured again when it comes back.
		if (bControllingCamera)
		{
			bControllingCamera = false;
			SetCameraInputEnabled(false);
		}

		return;
	}
	
	// Make this the active item so that nothing else in ImGui reacts to the mouse or keyboard.
	const ImGuiID ControlID = ImGui::GetID("##CameraControl");
	if (bControllingCamera)
	{
		MouseCapture->KeepAlive();
		ImGui::SetActiveID(ControlID, ImGui::GetCurrentWindow());

		FTBDebugViewportLibrary::DrawWindowSpaceText("Camera Control Active. [RMB] Exit", EImGuiPositionOffset::BottomMiddle, FColor::Red, true, 15.0f);
		const FVector2D MouseAcceleration = FSlateApplication::Get().GetCursorPos() - SavedCursorPosition;
		FSlateApplication::Get().SetCursorPos(SavedCursorPosition);
		
		MoveCamera(DeltaTime);
		ControlCamera(DeltaTime, MouseAcceleration);
		UpdateAttachmentOffset();
		
		if (MouseCapture->ConsumeRightClick())
		{
			bControllingCamera = false;
			SetCameraInputEnabled(false);
		}
	}
	else if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
	{
		bControllingCamera = true;
		SavedCursorPosition = FSlateApplication::Get().GetCursorPos();
		SetCameraInputEnabled(true);
		ImGui::SetActiveID(ControlID, ImGui::GetCurrentWindow());
		ImGui::FocusWindow(ImGui::GetCurrentWindow());
	}

	MarkAttachmentDirty();
}

void UTBDebugWindow_Camera::ResetCameraTransform()
{
	APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return;
	}
	
	FVector Location;
	FRotator Rotation;
	PlayerController->GetActorEyesViewPoint(Location, Rotation);
	SceneCaptureComponent->SetWorldLocationAndRotation(Location, Rotation);
}

void UTBDebugWindow_Camera::MatchPlayerView()
{
	FTBDebugViewportLibrary::MatchPlayerView(SceneCaptureComponent);
}

void UTBDebugWindow_Camera::DrawDebugComponents(float DeltaTime)
{
	const FVector CameraLocation = SceneCaptureComponent->GetComponentLocation();
	const FQuat CameraQuat = SceneCaptureComponent->GetComponentQuat();

	if (bDrawCameraLocation)
	{
		constexpr float LocationSize = 5.0f;
		FTBDebugDrawLibrary::DrawWireSphere(SceneCaptureComponent->GetWorld(), CameraLocation, CameraQuat, LocationSize);

		const FVector DirectionLocation = CameraLocation + (CameraQuat.GetForwardVector() * LocationSize);
		FTBDebugDrawLibrary::DrawAxisAsArrow(SceneCaptureComponent->GetWorld(), DirectionLocation, CameraQuat, ETBDebugAxis::Forward, 3.0f, 0.5f, { .Thickness = 0.25f });
	}
	
	if (bDrawFrustum)
	{
		FMinimalViewInfo ViewInfo;
		SceneCaptureComponent->GetCameraView(DeltaTime, ViewInfo);

		const float NearPlane = SceneCaptureComponent->bOverride_CustomNearClippingPlane ?  SceneCaptureComponent->CustomNearClippingPlane : GNearClippingPlane;
		const float FarPlane = SceneCaptureComponent->MaxViewDistanceOverride > 0.0f ? SceneCaptureComponent->MaxViewDistanceOverride : 1000.0f;

		if (ViewInfo.ProjectionMode == ECameraProjectionMode::Perspective)
		{
			FTBDebugDrawLibrary::DrawPerspectiveFrustum(SceneCaptureComponent->GetWorld(), CameraLocation, CameraQuat, NearPlane, FarPlane, ViewInfo.FOV, ViewInfo.AspectRatio);
		}
		else
		{
			FTBDebugDrawLibrary::DrawOrthographicFrustum(SceneCaptureComponent->GetWorld(), CameraLocation, CameraQuat, NearPlane, FarPlane, ViewInfo.OrthoWidth, ViewInfo.AspectRatio);
		}
	}
}

void UTBDebugWindow_Camera::SetCameraInputEnabled(bool bEnabled)
{
	if (MouseCapture.IsValid() && FSlateApplication::IsInitialized())
	{
		MouseCapture->Release();
		FSlateApplication::Get().UnregisterInputPreProcessor(MouseCapture);
	}

	MouseCapture.Reset();

	if (bEnabled)
	{
		MouseCapture = MakeShared<FTBDebugMouseCapture>();
		MouseCapture->KeepAlive();
		FSlateApplication::Get().RegisterInputPreProcessor(MouseCapture);
	}

	const FTBImGuiContextScope ContextScope;
	if (ContextScope.IsValid())
	{
		ImGui::FlushInput();
		ImGui::FlushGameInput();
	}
}

void UTBDebugWindow_Camera::MoveCamera(float DeltaTime)
{
	FVector MovementInput = FVector::ZeroVector;
	if (ImGui::IsKeyDown(ImGuiKey_W))
	{
		MovementInput.X += 1.0f;
	}
	if (ImGui::IsKeyDown(ImGuiKey_S))
	{
		MovementInput.X -= 1.0f;
	}
	if (ImGui::IsKeyDown(ImGuiKey_D))
	{
		MovementInput.Y += 1.0f;
	}
	if (ImGui::IsKeyDown(ImGuiKey_A))
	{
		MovementInput.Y -= 1.0f;
	}
	if (ImGui::IsKeyDown(ImGuiKey_Space))
	{
		MovementInput.Z += 1.0f;
	}
	if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl))
	{
		MovementInput.Z -= 1.0f;
	}

	float ActiveCameraSpeed = CameraSpeed;
	if (ImGui::IsKeyDown(ImGuiKey_LeftShift))
	{
		ActiveCameraSpeed *= 3.0f;
	}
	
	FVector CombinedMovement = MovementInput.X * SceneCaptureComponent->GetForwardVector() * ActiveCameraSpeed * DeltaTime;
	CombinedMovement += MovementInput.Y * SceneCaptureComponent->GetRightVector() * ActiveCameraSpeed * DeltaTime;
	CombinedMovement += MovementInput.Z * FVector::UpVector * ActiveCameraSpeed * DeltaTime;
	if (!CombinedMovement.IsNearlyZero())
	{
		SceneCaptureComponent->AddWorldOffset(CombinedMovement);
	}
}

void UTBDebugWindow_Camera::ControlCamera(float DeltaTime, const FVector2D& InMouseAcceleration)
{
	const FRotator YawRotation = FRotator(0.0f, InMouseAcceleration.X * CameraSensitivity * DeltaTime, 0.0f);
	SceneCaptureComponent->AddWorldRotation(YawRotation);

	FRotator PitchRotation = SceneCaptureComponent->GetComponentRotation();
	PitchRotation.Pitch -= InMouseAcceleration.Y * CameraSensitivity * DeltaTime;
	PitchRotation.Pitch = FMath::Clamp(PitchRotation.Pitch, -89.0f, 89.0f);
	SceneCaptureComponent->SetWorldRotation(PitchRotation);
}

void UTBDebugWindow_Camera::UpdateAttachmentOffset()
{
	if (IsValid(AttachComponent))
	{
		const FTransform AttachmentTransform = AttachComponent->GetComponentTransform();
		if (bLockRotation)
		{
			RelativeAttachmentLocation = AttachmentTransform.InverseTransformPositionNoScale(SceneCaptureComponent->GetComponentLocation());
			RelativeAttachmentQuat = AttachmentTransform.InverseTransformRotation(SceneCaptureComponent->GetComponentQuat());
		}
		else
		{
			RelativeAttachmentLocation = SceneCaptureComponent->GetComponentLocation() - AttachmentTransform.GetLocation();
		}
	}
}

void UTBDebugWindow_Camera::MarkAttachmentDirty()
{
	if (!IsValid(AttachComponent))
	{
		return;
	}

	const FTransform AttachmentTransform = AttachComponent->GetComponentTransform();
	FVector AttachedWorldLocation = FVector::ZeroVector;
	if (bLockRotation)
	{
		AttachedWorldLocation = AttachmentTransform.TransformPositionNoScale(RelativeAttachmentLocation);
	}
	else
	{
		AttachedWorldLocation = AttachmentTransform.GetLocation() + RelativeAttachmentLocation;
	}

	SceneCaptureComponent->SetWorldLocation(AttachedWorldLocation);

	if (bLockRotation)
	{
		SceneCaptureComponent->SetWorldRotation(AttachmentTransform.TransformRotation(RelativeAttachmentQuat));
	}
}

void UTBDebugWindow_Camera::SetupCameraComponents()
{
	SceneCaptureComponent = FTBDebugViewportLibrary::CreateSceneCapture(WindowSettings.WindowSize.IntPoint());
	if (IsValid(SceneCaptureComponent))
	{
		ResetCameraTransform();
	}
}
