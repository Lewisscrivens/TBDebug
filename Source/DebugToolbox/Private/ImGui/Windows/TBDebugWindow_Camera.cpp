// Copyright Lewis Scrivens. All Rights Reserved.

#include "ImGui/Windows/TBDebugWindow_Camera.h"

#include <Components/SceneCaptureComponent2D.h>
#include <Engine/TextureRenderTarget2D.h>

#include <imgui.h>
#include <ImGuiContext.h>
#include <imgui_internal.h>

#include "ImGui/Components/TBDebugComponent_ActorSelector.h"
#include "ImGui/Library/TBDebugImGuiLibrary.h"
#include "ImGui/Library/TBDebugWidgetLibrary.h"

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
}

void UTBDebugWindow_Camera::Initialise()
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
	AttachmentSelector->SetSelectedObject(UTBDebugImGuiLibrary::GetLocalPawn());
	RegisterDebugComponent(AttachmentSelector);
}

void UTBDebugWindow_Camera::DrawWindowContents()
{
	const UWorld* const CurrentWorld = SceneCaptureComponent->GetWorld();
	if (!IsValid(CurrentWorld) || !IsValid(SceneCaptureComponent) || !IsValid(RenderTarget))
	{
		return;
	}

	const float DeltaTime = CurrentWorld->GetDeltaSeconds();

	// Draw camera settings.
	DrawCameraOptions(DeltaTime);
	
	// Draw camera view.
	ImVec2 Size = ImGui::GetContentRegionAvail();
	if (Size.x > 0.0f && Size.y > 0.0f)
	{
		RenderTarget->ResizeTarget(Size.x, Size.y);
		SceneCaptureComponent->UpdateContent();
		ImGui::Image(RenderTarget, Size);
	}

	ImGui::FScopedContext ScopedContext;
	if (!ScopedContext)
	{
		return;
	}
	
	// We return early here if the engine/window is not focused.
	if (!UTBDebugImGuiLibrary::IsForegroundWindow() && !ScopedContext->IsForegroundWindow())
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
		
		if (ImGui::IsMouseClicked(ImGuiMouseButton_Right))
		{
			bCameraFocus = false;
			ScopedContext->SetEngineInputEnabled(true, true);
			ScopedContext->RemoveOverrideKeys(CameraControlKeys);
			return;
		}
		
		return;
	}

	if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
	{
		bCameraFocus = true;
		SavedCursorPosition = FSlateApplication::Get().GetCursorPos();
		ScopedContext->SetEngineInputEnabled(false, true);
		ScopedContext->AddOverrideKeys(CameraControlKeys);
	}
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

void UTBDebugWindow_Camera::DrawCameraOptions(float DeltaTime)
{
	ImGui::PushID(GetUniqueID());
	
	if (ImGui::TreeNodeEx("Camera Options", ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick))
	{
		ImGui::Spacing();
		
		if (ImGui::BeginTable("##CameraOptionsTable", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);
			
			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			ImGui::Text("Projection Mode:");
			ImGui::TableNextColumn();

			FMinimalViewInfo ViewInfo;
			SceneCaptureComponent->GetCameraView(DeltaTime, ViewInfo);
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			UTBDebugWidgetLibrary::DrawEnumComboBox(ViewInfo.ProjectionMode);

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			ImGui::Text("FOV:");
			ImGui::TableNextColumn();
			
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::DragFloat("##FOV", &ViewInfo.FOV, 1.0f, 1.0f, 179.0f);

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			ImGui::Text("OrthoWidth:");
			ImGui::TableNextColumn();
			
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::DragFloat("##OrthoWidth", &ViewInfo.OrthoWidth, 1.0f, 1.0f, 10000.0f);
			SceneCaptureComponent->SetCameraView(ViewInfo);

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			ImGui::Text("Camera Speed:");
			ImGui::TableNextColumn();
			
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::DragFloat("##CameraSpeed", &CameraSpeed, 1.0f, 0.0f, 100000.0f);

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			ImGui::Text("Camera Sensitivity:");
			ImGui::TableNextColumn();
			
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
			ImGui::DragFloat("##CameraSensitivity", &CameraSensitivity, 1.0f, 0.0f, 500.0f);

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			ImGui::Text("Reset Camera View:");
			ImGui::TableNextColumn();
			
			if (ImGui::Button("Reset"))
			{
				ResetCameraTransform();
			}

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			ImGui::Text("Attachment Actor:");
			ImGui::TableNextColumn();

			DrawAttachmentOptions();
			
			ImGui::EndTable();
		}
		
		ImGui::TreePop();
	}

	ImGui::Separator();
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
	
	const FVector DeltaForwardMovement = MovementInput.X * SceneCaptureComponent->GetForwardVector() * ActiveCameraSpeed * DeltaTime;
	const FVector DeltaRightMovement = MovementInput.Y * SceneCaptureComponent->GetRightVector() * ActiveCameraSpeed * DeltaTime;
	const FVector DeltaUpMovement = MovementInput.Z * FVector::UpVector * ActiveCameraSpeed * DeltaTime;
	SceneCaptureComponent->AddWorldOffset(DeltaForwardMovement + DeltaRightMovement + DeltaUpMovement);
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

void UTBDebugWindow_Camera::DrawAttachmentOptions()
{
	AttachmentSelector->Draw();
	AActor* const Attachment = AttachmentSelector->GetSelectedActor();
		
	if (ImGui::TreeNode("Attachment Rules"))
	{
		ImGui::Text("Lock Rotation");
		ImGui::SameLine();
		ImGui::Checkbox("##LockRotation", &bLockRotation);
			
		if (ImGui::IsItemHovered(ImGuiHoveredFlags_Stationary))
		{
			ImGui::SetTooltip("Lock the rotation as-well as the location on attachment. If false we use bAbsoluteRotation for the camera.");
		}

		ImGui::TreePop();
		ImGui::Spacing();
	}

	const bool bHasActiveAttachment = IsValid(Attachment);
	if (LastAttachmentActor != Attachment)
	{
		if (bHasActiveAttachment)
		{
			USceneComponent* const RootComponent = Attachment->GetRootComponent();
			if (IsValid(RootComponent))
			{
				SceneCaptureComponent->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepWorldTransform);
			}
		}
		else
		{
			SceneCaptureComponent->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		}
		
		LastAttachmentActor = Attachment;
	}

	if (bHasActiveAttachment)
	{
		if (bLockRotation)
		{
			if (SceneCaptureComponent->IsUsingAbsoluteRotation())
			{
				SceneCaptureComponent->SetUsingAbsoluteRotation(false);
			}
		}
		else if (!SceneCaptureComponent->IsUsingAbsoluteRotation())
		{
			SceneCaptureComponent->SetUsingAbsoluteRotation(true);
		}
	}
}