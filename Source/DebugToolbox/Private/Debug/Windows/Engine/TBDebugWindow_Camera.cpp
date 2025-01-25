// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_Camera.h"

#include <Components/SceneCaptureComponent2D.h>
#include <Engine/TextureRenderTarget2D.h>

#include <imgui.h>
#include <imgui_internal.h>
#include <ImGuiContext.h>

#include "Debug/Components/TBDebugComponent_ActorSelector.h"
#include "Debug/Library/TBDebugDrawLibrary.h"
#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"

static const FString CameraControlWhitelistName = "CameraControl";
static const TArray<FKey> CameraControlKeys
{
	EKeys::W,
	EKeys::A,
	EKeys::S,
	EKeys::D,
	EKeys::LeftControl,
	EKeys::LeftShift,
	EKeys::SpaceBar,
	EKeys::RightMouseButton
};

UTBDebugWindow_Camera::UTBDebugWindow_Camera()
{
	WindowSettings.WindowTitle = "Camera";
	WindowSettings.MenuTitle = "Camera";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.WindowSize = FVector2D(500.0f, 500.0f);
	WindowSettings.MenuTooltip = "Virtual camera view for viewing scene from another perspective";
	WindowSettings.bEnableMenuBar = true;
	WindowSettings.bAllowMultipleInstances = true;
}

void UTBDebugWindow_Camera::OnWindowCreated()
{
	APlayerController* const PlayerController = UTBDebugLibrary::GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return;
	}
	
	RenderTarget = NewObject<UTextureRenderTarget2D>(this);
	if (!IsValid(RenderTarget))
	{
		return;
	}
	
	RenderTarget->InitAutoFormat(WindowSettings.WindowSize.X, WindowSettings.WindowSize.Y);
	RenderTarget->UpdateResourceImmediate(true);
	SceneCaptureComponent = NewObject<USceneCaptureComponent2D>(PlayerController, USceneCaptureComponent2D::StaticClass());
	if (IsValid(SceneCaptureComponent))
	{
		SceneCaptureComponent->CaptureSource = SCS_SceneColorSceneDepth;
		SceneCaptureComponent->TextureTarget = RenderTarget;
		SceneCaptureComponent->RegisterComponent();
		ResetCameraTransform();
	}
	
	AttachmentSelector = NewObject<UTBDebugComponent_ActorSelector>();
	AttachmentSelector->SetObjectClassType(AActor::StaticClass());
	AttachmentSelector->SetShowServerObjects(false);
	AttachmentSelector->SetDrawSelectionButton(false);
	RegisterDebugComponent(AttachmentSelector);
}

void UTBDebugWindow_Camera::DrawMenuBar()
{
	ImGui::PushID(GetUniqueID());
	ON_SCOPE_EXIT
	{
		ImGui::PopID();
	};

	if (!ensureMsgf(IsValid(SceneCaptureComponent), TEXT("No scene component?! Cannot draw camera window!")))
	{
		return;
	}
	
	UWorld* const CurrentWorld = SceneCaptureComponent->GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return;
	}

	if (ImGui::BeginMenu("Options"))
	{
		if (ImGui::BeginTable("##CameraOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
		{
			ImGui::TableSetupColumn("");
			ImGui::TableSetupColumn("");
		
			ImGui::TableNextRowFirstColumn();
			
			ImGui::AlignTextToFramePadding();
			if (ImGui::Selectable("Reset Camera View", false, ImGuiSelectableFlags_SpanAllColumns))
			{
				ResetCameraTransform();
				UpdateAttachmentOffset();
				SceneCaptureComponent->CustomNearClippingPlane = 0.0f;
				SceneCaptureComponent->MaxViewDistanceOverride = 0.0f;
				SceneCaptureComponent->bOverride_CustomNearClippingPlane = false;
			}

			ImGui::TableNextRowFirstColumn();

			ImGui::TextAligned("Projection Mode:");
			ImGui::TableNextColumn();

			FMinimalViewInfo ViewInfo;
			const float DeltaTime = CurrentWorld->GetDeltaSeconds();
			SceneCaptureComponent->GetCameraView(DeltaTime, ViewInfo);
			ImGui::SetNextItemSpan();
			UTBDebugWidgetLibrary::DrawEnumComboBox(ViewInfo.ProjectionMode);

			ImGui::TableNextRowFirstColumn();

			if (ViewInfo.ProjectionMode == ECameraProjectionMode::Type::Orthographic)
			{
				ImGui::TextAligned("OrthoWidth:");
				ImGui::TableNextColumn();
			
				ImGui::SetNextItemSpan();
				ImGui::DragFloat("##OrthoWidth", &ViewInfo.OrthoWidth, 1.0f, 1.0f, 10000.0f);
				
				ImGui::TableNextRowFirstColumn();
			}
			else
			{
				ImGui::TextAligned("FOV:");
				ImGui::TableNextColumn();
			
				ImGui::SetNextItemSpan();
				ImGui::DragFloat("##FOV", &ViewInfo.FOV, 1.0f, 1.0f, 179.0f);

				ImGui::TableNextRowFirstColumn();

				ImGui::TextAligned("NearClipPlane:");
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
			
			ImGui::TextAligned("RenderDistance:");
			ImGui::TableNextColumn();

			ImGui::SetNextItemSpan();
			ImGui::DragFloat("##MaxViewDistanceOverride", &SceneCaptureComponent->MaxViewDistanceOverride, 1.0f, -1.0f, UE_OLD_WORLD_MAX);
			ImGui::HoveredTooltip("Set to -1 to have no max distance and render via primitive distance values.");

			ImGui::TableNextRowFirstColumn();

			ImGui::TextAligned("Camera Speed:");
			ImGui::TableNextColumn();
			
			ImGui::SetNextItemSpan();
			ImGui::DragFloat("##CameraSpeed", &CameraSpeed, 1.0f, 0.0f, 100000.0f);

			ImGui::TableNextRowFirstColumn();

			ImGui::TextAligned("Camera Sensitivity:");
			ImGui::TableNextColumn();
			
			ImGui::SetNextItemSpan();
			ImGui::DragFloat("##CameraSensitivity", &CameraSensitivity, 1.0f, 0.0f, 500.0f);

			ImGui::TableNextRowFirstColumn();
			
			ImGui::TextAligned("Draw Camera Location:");
			ImGui::TableNextColumn();

			ImGui::Checkbox("##DrawCameraLocationCheckbox", &bDrawCameraLocation);

			ImGui::TableNextRowFirstColumn();
			
			ImGui::TextAligned("Draw Frustum:");
			ImGui::TableNextColumn();

			ImGui::Checkbox("##DrawFrusumCheckbox", &bDrawFrustem);
			
			ImGui::EndTable();
		}
		
		ImGui::EndMenu();
	}

	if (ImGui::BeginMenu("Attachment"))
	{
		if (ImGui::BeginTable("##CameraAttachmentTable", 2, ImGuiTableFlags_SizingFixedSame))
		{
			ImGui::TableSetupColumn("");
			ImGui::TableSetupColumn("");
			
			ImGui::TableNextRowFirstColumn();
			
			ImGui::AlignTextToFramePadding();
			if (ImGui::Selectable("Select Attachment", false, ImGuiSelectableFlags_SpanAllColumns))
			{
				AttachmentSelector->ToggleSelectionMode();
			}
			
			ImGui::TableNextRowFirstColumn();
			
			ImGui::TextAligned("Attachment Actor:");
			ImGui::TableNextColumn();
			AttachmentSelector->Draw();
			
			ImGui::TableNextRowFirstColumn();
			
			ImGui::TextAligned("Lock Rotation:");
			ImGui::HoveredTooltip("Lock the rotation as-well as the location on attachment. If false we use bAbsoluteRotation for the camera.");
			
			ImGui::TableNextColumn();
			if (ImGui::Checkbox("##LockRotation", &bLockRotation))
			{
				UpdateAttachmentOffset();
			}

			ImGui::EndTable();
		}
		
		ImGui::EndMenu();
	}
}

void UTBDebugWindow_Camera::DrawWindowContents()
{
	ImGui::FScopedContext ScopedContext;
	if (!ScopedContext)
	{
		return;
	}
	
	if (!ensureMsgf(IsValid(SceneCaptureComponent), TEXT("No scene component?! Cannot draw camera window!")))
	{
		return;
	}
	
	UWorld* const CurrentWorld = SceneCaptureComponent->GetWorld();
	if (!IsValid(CurrentWorld) || !IsValid(RenderTarget))
	{
		return;
	}

	// Check/Update if attachment has changed?
	AActor* const Attachment = AttachmentSelector->GetSelectedActor();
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
	ImVec2 Size = ImGui::GetContentRegionAvail();
	if (Size.x > 0.0f && Size.y > 0.0f)
	{
		RenderTarget->ResizeTarget(Size.x, Size.y);
		SceneCaptureComponent->UpdateContent();
		ImGui::Image(RenderTarget, Size);
	}
	
	// We return early here if the game viewport or current ImGui context window is not focused.
	if (!UTBDebugLibrary::IsGameViewportForegroundWindow() && !ImGui::IsForegroundWindow(ImGui::GetCurrentWindow()))
	{
		return;
	}
	
	if (bCameraFocus)
	{
		UTBDebugWidgetLibrary::DrawWindowSpaceText("Camera Control Active. [RMB] Exit", EImGuiPosition::BottomMiddle, FColor::Red, true, 15.0f);
		const FVector2D MouseAcceleration = FSlateApplication::Get().GetCursorPos() - SavedCursorPosition;
		FSlateApplication::Get().SetCursorPos(SavedCursorPosition);
		
		MoveCamera(DeltaTime);
		ControlCamera(DeltaTime, MouseAcceleration);
		UpdateAttachmentOffset();
		
		if (ImGui::IsMouseClicked(ImGuiMouseButton_Right))
		{
			bCameraFocus = false;

			// Remove whitelist to stop ignoring all other input when camera focus ends.
			ScopedContext->RemoveInputWhitelist(CameraControlWhitelistName);
		}
	}
	else if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
	{
		bCameraFocus = true;
		SavedCursorPosition = FSlateApplication::Get().GetCursorPos();

		// Ignore all other input other than the camera control keys.
		ScopedContext->AddInputWhitelist(CameraControlWhitelistName, CameraControlKeys);
		ScopedContext->FlushInput();
		UTBDebugLibrary::FlushPlayerInput();
	}

	UpdateAttachment();
}

void UTBDebugWindow_Camera::ResetCameraTransform()
{
	APlayerController* const PlayerController = UTBDebugLibrary::GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return;
	}
	
	FVector Location;
	FRotator Rotation;
	PlayerController->GetActorEyesViewPoint(Location, Rotation);
	SceneCaptureComponent->SetWorldLocationAndRotation(Location, Rotation);
}

void UTBDebugWindow_Camera::DrawDebugComponents(float DeltaTime)
{
	const FVector CameraLocation = SceneCaptureComponent->GetComponentLocation();
	const FQuat CameraQuat = SceneCaptureComponent->GetComponentQuat();

	if (bDrawCameraLocation)
	{
		constexpr float LocationSize = 5.0f;
		UTBDebugDrawLibrary::DrawWireSphere(SceneCaptureComponent->GetWorld(), CameraLocation, CameraQuat, LocationSize);

		const FVector DirectionLocation = CameraLocation + (CameraQuat.GetForwardVector() * LocationSize);
		UTBDebugDrawLibrary::DrawAxisAsArrow(SceneCaptureComponent->GetWorld(), DirectionLocation, CameraQuat, ETBDebugAxis::Forward, 3.0f, 0.5f, { .Thickness = 0.25f });
	}
	
	if (bDrawFrustem)
	{
		FMinimalViewInfo ViewInfo;
		SceneCaptureComponent->GetCameraView(DeltaTime, ViewInfo);

		const float NearPlane = SceneCaptureComponent->bOverride_CustomNearClippingPlane ?  SceneCaptureComponent->CustomNearClippingPlane : GNearClippingPlane;
		const float FarPlane = SceneCaptureComponent->MaxViewDistanceOverride > 0.0f ? SceneCaptureComponent->MaxViewDistanceOverride : 1000.0f;

		if (ViewInfo.ProjectionMode == ECameraProjectionMode::Perspective)
		{
			UTBDebugDrawLibrary::DrawPerspectiveFrustem(SceneCaptureComponent->GetWorld(), CameraLocation, CameraQuat, NearPlane, FarPlane, ViewInfo.FOV, ViewInfo.AspectRatio);
		}
		else
		{
			UTBDebugDrawLibrary::DrawOrthographicFrustum(SceneCaptureComponent->GetWorld(), CameraLocation, CameraQuat, NearPlane, FarPlane, ViewInfo.OrthoWidth, ViewInfo.AspectRatio);
		}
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

void UTBDebugWindow_Camera::ControlCamera(float DeltaTime, const FVector2D& MouseAcceleration)
{
	const FRotator YawRotation = FRotator(0.0f, MouseAcceleration.X * CameraSensitivity * DeltaTime, 0.0f);
	SceneCaptureComponent->AddWorldRotation(YawRotation);

	FRotator PitchRotation = SceneCaptureComponent->GetComponentRotation();
	PitchRotation.Pitch -= MouseAcceleration.Y * CameraSensitivity * DeltaTime;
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

void UTBDebugWindow_Camera::UpdateAttachment()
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