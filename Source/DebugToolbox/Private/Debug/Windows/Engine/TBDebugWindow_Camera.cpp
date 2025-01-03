// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_Camera.h"

#include <Components/SceneCaptureComponent2D.h>
#include <Engine/TextureRenderTarget2D.h>

#include <imgui.h>
#include <imgui_internal.h>
#include <ImGuiContext.h>

#include "Debug/Components/TBDebugComponent_ActorSelector.h"
#include "Debug/Library/TBDebugImGuiLibrary.h"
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
}

void UTBDebugWindow_Camera::OnWindowCreated()
{
	APlayerController* const PlayerController = UTBDebugImGuiLibrary::GetLocalPlayerController();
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
	
	const UWorld* const CurrentWorld = SceneCaptureComponent->GetWorld();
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
	DrawCameraMenuBar(DeltaTime);
	
	// Draw camera view.
	ImVec2 Size = ImGui::GetContentRegionAvail();
	if (Size.x > 0.0f && Size.y > 0.0f)
	{
		RenderTarget->ResizeTarget(Size.x, Size.y);
		SceneCaptureComponent->UpdateContent();
		ImGui::Image(RenderTarget, Size);
	}
	
	// We return early here if the game viewport or current ImGui context window is not focused.
	if (!UTBDebugImGuiLibrary::IsGameViewportForegroundWindow() && !ImGui::IsForegroundWindow(ImGui::GetCurrentWindow()))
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
	}

	UpdateAttachment();
}

void UTBDebugWindow_Camera::ResetCameraTransform()
{
	APlayerController* const PlayerController = UTBDebugImGuiLibrary::GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return;
	}
	
	FVector Location;
	FRotator Rotation;
	PlayerController->GetActorEyesViewPoint(Location, Rotation);
	SceneCaptureComponent->SetWorldLocationAndRotation(Location, Rotation);
}

void UTBDebugWindow_Camera::DrawCameraMenuBar(float DeltaTime)
{
	ImGui::PushID(GetUniqueID());

	if (ImGui::BeginMenuBar())
	{
		if (ImGui::BeginMenu("Options"))
		{
			if (ImGui::BeginTable("##CameraOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
			{
				ImGui::TableSetupColumn("");
				ImGui::TableSetupColumn("");
			
				ImGui::TableNextRow();
				ImGui::TableNextColumn();

				if (ImGui::Selectable("Reset Camera View", false, ImGuiSelectableFlags_SpanAllColumns))
				{
					ResetCameraTransform();
					UpdateAttachmentOffset();
				}
				ImGui::Spacing();

				ImGui::TableNextRow();
				ImGui::TableNextColumn();

				ImGui::Text("Projection Mode:");
				ImGui::TableNextColumn();

				FMinimalViewInfo ViewInfo;
				SceneCaptureComponent->GetCameraView(DeltaTime, ViewInfo);
				ImGui::SetNextItemSpan();
				UTBDebugWidgetLibrary::DrawEnumComboBox(ViewInfo.ProjectionMode);

				ImGui::TableNextRow();
				ImGui::TableNextColumn();

				ImGui::Text("FOV:");
				ImGui::TableNextColumn();
				
				ImGui::SetNextItemSpan();
				ImGui::DragFloat("##FOV", &ViewInfo.FOV, 1.0f, 1.0f, 179.0f);

				ImGui::TableNextRow();
				ImGui::TableNextColumn();

				ImGui::Text("OrthoWidth:");
				ImGui::TableNextColumn();
				
				ImGui::SetNextItemSpan();
				ImGui::DragFloat("##OrthoWidth", &ViewInfo.OrthoWidth, 1.0f, 1.0f, 10000.0f);
				SceneCaptureComponent->SetCameraView(ViewInfo);

				ImGui::TableNextRow();
				ImGui::TableNextColumn();

				ImGui::Text("Camera Speed:");
				ImGui::TableNextColumn();
				
				ImGui::SetNextItemSpan();
				ImGui::DragFloat("##CameraSpeed", &CameraSpeed, 1.0f, 0.0f, 100000.0f);

				ImGui::TableNextRow();
				ImGui::TableNextColumn();

				ImGui::Text("Camera Sensitivity:");
				ImGui::TableNextColumn();
				
				ImGui::SetNextItemSpan();
				ImGui::DragFloat("##CameraSensitivity", &CameraSensitivity, 1.0f, 0.0f, 500.0f);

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
				
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				
				if (ImGui::Selectable("Select Attachment", false, ImGuiSelectableFlags_SpanAllColumns))
				{
					AttachmentSelector->ToggleSelectionMode();
				}
				ImGui::Spacing();
				
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				
				ImGui::Text("Attachment Actor:");
				ImGui::TableNextColumn();
				AttachmentSelector->Draw();
				
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				
				ImGui::Text("Lock Rotation:");
				if (ImGui::IsItemHovered(ImGuiHoveredFlags_Stationary))
				{
					ImGui::SetTooltip("Lock the rotation as-well as the location on attachment. If false we use bAbsoluteRotation for the camera.");
				}
				
				ImGui::TableNextColumn();
				if (ImGui::Checkbox("##LockRotation", &bLockRotation))
				{
					UpdateAttachmentOffset();
				}

				ImGui::EndTable();
			}
			
			ImGui::EndMenu();
		}
		
		ImGui::EndMenuBar();
	}
	
	ImGui::PopID();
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