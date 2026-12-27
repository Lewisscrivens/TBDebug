// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Player.h"

#include <Camera/CameraComponent.h>
#include <Camera/PlayerCameraManager.h>
#include <CollisionQueryParams.h>
#include <Components/SkeletalMeshComponent.h>
#include <Components/StaticMeshComponent.h>
#include <Engine/Engine.h>
#include <Engine/StaticMesh.h>
#include <Engine/World.h>
#include <GameFramework/CheatManager.h>
#include <GameFramework/HUD.h>
#include <GameFramework/Pawn.h>
#include <GameFramework/PlayerController.h>
#include <GameFramework/PlayerState.h>
#include <Materials/MaterialInterface.h>
#include <PhysicalMaterials/PhysicalMaterial.h>

#include "Library/TBDebugDrawLibrary.h"
#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugPropertyLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Managers/TBDebugGraphManager.h"
#include "Utils/TBDebugUtils.h"

UTBDebugCameraModifier::UTBDebugCameraModifier()
{
	// Modifiers with a higher number are applied last, so use the highest one to make our values win.
	Priority = 255;
}

bool UTBDebugCameraModifier::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	const bool bStopHere = Super::ModifyCamera(DeltaTime, InOutPOV);

	InOutPOV.FOV = FieldOfView.Get(InOutPOV.FOV);
	InOutPOV.OrthoWidth = OrthoWidth.Get(InOutPOV.OrthoWidth);
	InOutPOV.PerspectiveNearClipPlane = NearClipPlane.Get(InOutPOV.PerspectiveNearClipPlane);
	InOutPOV.AspectRatio = AspectRatio.Get(InOutPOV.AspectRatio);
	InOutPOV.PostProcessBlendWeight = PostProcessWeight.Get(InOutPOV.PostProcessBlendWeight);
	InOutPOV.bConstrainAspectRatio = bConstrainAspectRatio.Get(InOutPOV.bConstrainAspectRatio);

	if (IsValid(CameraOwner))
	{
		CameraOwner->AddCachedPPBlend(PostProcessSettings, 1.0f, VTBlendOrder_Override);
	}

	return bStopHere;
}

UTBDebugWindow_Player::UTBDebugWindow_Player()
{
	WindowSettings.WindowTitle = "Player";
	WindowSettings.MenuTitle = "Player";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Local player, its cheats, camera and post process settings";
	WindowSettings.WindowSize = FVector2D(600.0, 550.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_Player::OnWindowRemoved()
{
	if (bFreezeFrustum)
	{
		bFreezeFrustum = false;
		ToggleFreezeRendering();

		// Foliage culling is frozen globally, so make sure we don't leave it on when the player is gone.
		GEngine->Exec(nullptr, TEXT("foliage.UnFreeze"));
	}

	APlayerCameraManager* const CameraManager = IsValid(CameraModifier) ? CameraModifier->GetTypedOuter<APlayerCameraManager>() : nullptr;
	if (IsValid(CameraManager))
	{
		CameraManager->RemoveCameraModifier(CameraModifier);
	}

	CameraModifier = nullptr;

	Super::OnWindowRemoved();
}

void UTBDebugWindow_Player::DrawWindowContents()
{
	APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		ImGui::TextDisabled("No local player controller.");
		return;
	}

	if (!ImGui::BeginTabBar("##PlayerTabs"))
	{
		return;
	}

	if (ImGui::BeginTabItem("Player"))
	{
		if (ImGui::BeginChild("##PlayerContents"))
		{
			DrawPlayerTab(PlayerController);
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	UCheatManager* const CheatManager = PlayerController->CheatManager;
	if (IsValid(CheatManager) && ImGui::BeginTabItem("Cheats"))
	{
		DrawCheatsTab(CheatManager);
		ImGui::EndTabItem();
	}

	APlayerCameraManager* const CameraManager = PlayerController->PlayerCameraManager;
	if (IsValid(CameraManager) && ImGui::BeginTabItem("Camera"))
	{
		if (ImGui::BeginChild("##CameraContents"))
		{
			DrawCameraTab(CameraManager);
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	if (IsValid(CameraManager) && ImGui::BeginTabItem("Post Process"))
	{
		DrawPostProcessTab(CameraManager);
		ImGui::EndTabItem();
	}

	ImGui::EndTabBar();
}

void UTBDebugWindow_Player::DrawPlayerTab(APlayerController* InPlayerController)
{
	APawn* const Pawn = InPlayerController->GetPawn();
	if (ImGui::BeginTable("##PlayerObjectsTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		FTBDebugWidgetLibrary::DrawDetailsRow("Pawn", Pawn);
		FTBDebugWidgetLibrary::DrawDetailsRow("Player Controller", InPlayerController);
		FTBDebugWidgetLibrary::DrawDetailsRow("Player State", InPlayerController->PlayerState);
		FTBDebugWidgetLibrary::DrawDetailsRow("HUD", InPlayerController->GetHUD());
		FTBDebugWidgetLibrary::DrawDetailsRow("Camera Manager", InPlayerController->PlayerCameraManager);
		FTBDebugWidgetLibrary::DrawDetailsRow("Cheat Manager", InPlayerController->CheatManager);

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Cheats");
		ImGui::TableNextColumn();
		bool bCheatsEnabled = IsValid(InPlayerController->CheatManager);
		if (ImGui::Checkbox("##Cheats", &bCheatsEnabled))
		{
			if (bCheatsEnabled)
			{
				InPlayerController->EnableCheats();
			}
			else
			{
				// Turn off the debug camera first, as we need the cheat manager to get back out of it.
				if (FTBDebugLibrary::GetViewingPlayerController() != InPlayerController)
				{
					InPlayerController->CheatManager->ToggleDebugCamera();
				}

				InPlayerController->CheatManager = nullptr;
			}
		}

		ImGui::EndTable();
	}

	ImGui::SeparatorText("Pawn");

	if (!IsValid(Pawn))
	{
		ImGui::TextDisabled("No pawn possessed.");
	}
	else if (ImGui::BeginTable("##PlayerPawnTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		const FVector Velocity = Pawn->GetVelocity();

		FTBDebugWidgetLibrary::DrawDetailsRow("Location", Pawn->GetActorLocation().ToCompactString());
		FTBDebugWidgetLibrary::DrawDetailsRow("Rotation", Pawn->GetActorRotation().ToCompactString());
		FTBDebugWidgetLibrary::DrawDetailsRow("Control Rotation", InPlayerController->GetControlRotation().ToCompactString());
		FTBDebugWidgetLibrary::DrawDetailsRow("Velocity", Velocity.ToCompactString());
		FTBDebugWidgetLibrary::DrawDetailsRow("Speed", FString::Printf(TEXT("%.1f"), Velocity.Size()));

		ImGui::EndTable();
	}

	if (ImGui::TreeNodeEx("Velocity Graph", ImGuiTreeNodeFlags_Framed))
	{
		IMGUI_UNINDENT_SCOPE();

		constexpr float MinGraphHeight = 250.0f;
		if (ImGui::BeginChild("##VelocityGraph", ImVec2(0.0f, FMath::Max(MinGraphHeight, ImGui::GetContentRegionAvail().y))))
		{
			FTBDebugWidgetLibrary::DrawGraph(TBDebugGraphs::Graph_PlayerVelocity);
		}

		ImGui::EndChild();
		ImGui::TreePop();
	}
}

void UTBDebugWindow_Player::DrawCheatsTab(UCheatManager* InCheatManager)
{
	ImGui::SetNextItemSpan();
	CheatsSearchFilter.Draw();

	if (!ImGui::BeginTable("##CheatsTable", 4, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("Cheat", ImGuiTableColumnFlags_WidthStretch, 0.4f);
	ImGui::TableSetupColumn("Input", ImGuiTableColumnFlags_WidthStretch, 0.25f);
	ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.35f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	// The engine keeps the list of extensions protected annoyingly, so it is read through its property here instead.
	const FArrayProperty* const ExtensionsProperty = FindFProperty<FArrayProperty>(UCheatManager::StaticClass(), TEXT("CheatManagerExtensions"));
	check(ExtensionsProperty);

	TArray<UObject*> CheatObjects = { InCheatManager };
	for (UCheatManagerExtension* const Extension : *ExtensionsProperty->ContainerPtrToValuePtr<TArray<TObjectPtr<UCheatManagerExtension>>>(InCheatManager))
	{
		if (IsValid(Extension))
		{
			CheatObjects.Add(Extension);
		}
	}

	TArray<UFunction*> Cheats;
	for (const UObject* const CheatObject : CheatObjects)
	{
		for (UFunction* const Function : FTBDebugLibrary::GetFunctions(CheatObject, CheatsSearchFilter.ToString()))
		{
			// Skip overridden functions, as we would find them once for every class that has them.
			if (Function->HasAnyFunctionFlags(FUNC_Exec) && CheatObject->FindFunction(Function->GetFName()) == Function)
			{
				Cheats.Add(Function);
			}
		}
	}

	Cheats.Sort([] (const UFunction& First, const UFunction& Second)
	{
		return First.GetName() < Second.GetName();
	});

	FString Command = "";
	for (UFunction* const Cheat : Cheats)
	{
		DrawCheat(Cheat, Command);
	}

	ImGui::EndTable();

	// Run it the same way as the console does, so that cheats for the server are sent to it.
	if (!Command.IsEmpty())
	{
		InCheatManager->ProcessConsoleExec(*Command, *GLog, nullptr);
	}
}

void UTBDebugWindow_Player::DrawCheat(UFunction* InCheat, FString& OutCommand)
{
	IMGUI_ID_SCOPE(InCheat);

	ImGui::TableNextRowFirstColumn();
	ImGui::TextAligned("%s", TCHAR_TO_UTF8(*InCheat->GetName()));
#if WITH_METADATA
	const FString& Description = InCheat->GetMetaData(TEXT("ToolTip"));
	if (!Description.IsEmpty())
	{
		ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*Description));
	}
#endif

	ImGui::TableSetColumnIndex(3);
	const bool bPressed = ImGui::Button("Exec");

	TArray<const FProperty*> Inputs;
	for (TFieldIterator<FProperty> PropertyIt(InCheat); PropertyIt; ++PropertyIt)
	{
		if (PropertyIt->HasAnyPropertyFlags(CPF_Parm) && !PropertyIt->HasAnyPropertyFlags(CPF_ReturnParm))
		{
			Inputs.Add(*PropertyIt);
		}
	}

	FTBDebugFunctionParams& InputValues = FTBDebugLibrary::GetDataRegistry().FindOrAddData<FTBDebugFunctionParams>(ImGui::GetID("##InputValues"));
	uint8* const InputMemory = InputValues.FindOrAddMemory(InCheat);

	for (int32 i = 0; i < Inputs.Num(); ++i)
	{
		// The first input goes on the same row as the name.
		if (i > 0)
		{
			ImGui::TableNextRow();
		}

		ImGui::TableSetColumnIndex(1);
		ImGui::TextAligned("%s", TCHAR_TO_UTF8(*Inputs[i]->GetName()));

		ImGui::TableSetColumnIndex(2);
		ImGui::SetNextItemSpan();
		FTBDebugPropertyLibrary::DrawProperty(Inputs[i], InputMemory);
	}

	if (!bPressed)
	{
		return;
	}

	OutCommand = InCheat->GetName();
	for (const FProperty* const Input : Inputs)
	{
		// Wrap the value in quotes, so that one with spaces is still a single argument.
		FString Value = "";
		Input->ExportTextItem_InContainer(Value, InputMemory, nullptr, nullptr, PPF_None);
		OutCommand += FString::Printf(TEXT(" \"%s\""), *Value.ReplaceCharWithEscapedChar());
	}
}

void UTBDebugWindow_Player::DrawCameraTab(APlayerCameraManager* InCameraManager)
{
	ImGui::SeparatorText("Tools");
	DrawCameraTools(InCameraManager->GetCameraCacheView());

	ImGui::SeparatorText("View");
	DrawCameraView(InCameraManager);

	if (bFreezeFrustum)
	{
		DrawFrozenFrustum(InCameraManager->GetWorld());
	}

	if (bDrawLookAt)
	{
		DrawLookAt(InCameraManager);
	}

	if (ImGui::TreeNodeEx("Camera Modifiers", ImGuiTreeNodeFlags_Framed))
	{
		IMGUI_UNINDENT_SCOPE();
		DrawCameraModifiers(InCameraManager);
		ImGui::TreePop();
	}
}

void UTBDebugWindow_Player::DrawCameraTools(const FMinimalViewInfo& InView)
{
	if (!ImGui::BeginTable("##CameraToolsTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

	ImGui::TableNextRowFirstColumn();
	ImGui::TextAligned("Freeze Frustum");
	ImGui::TableNextColumn();
	if (ImGui::Checkbox("##FreezeFrustum", &bFreezeFrustum))
	{
		FrozenView = InView;
		ToggleFreezeRendering();
	}
	ImGui::HoveredTooltip("Freezes culling at the view as it is now and draws its frustum, so you can move away and see what was drawn.");

	ImGui::TableNextRowFirstColumn();
	ImGui::TextAligned("Draw Look At");
	ImGui::TableNextColumn();
	ImGui::Checkbox("##DrawLookAt", &bDrawLookAt);
	ImGui::HoveredTooltip("Traces from the camera along its view and shows what it hits.");

	ImGui::EndTable();
}

void UTBDebugWindow_Player::DrawCameraView(APlayerCameraManager* InCameraManager)
{
	if (!ImGui::BeginTable("##CameraViewTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

	const FMinimalViewInfo& View = InCameraManager->GetCameraCacheView();
	const bool bOrthographic = View.ProjectionMode == ECameraProjectionMode::Orthographic;

	AActor* const ViewTarget = InCameraManager->GetViewTarget();
	UCameraComponent* const CameraComponent = IsValid(ViewTarget) ? ViewTarget->FindComponentByClass<UCameraComponent>() : nullptr;

	FTBDebugWidgetLibrary::DrawDetailsRow("View Target", ViewTarget);
	FTBDebugWidgetLibrary::DrawDetailsRow("Camera Component", CameraComponent);
	FTBDebugWidgetLibrary::DrawDetailsRow("Camera Style", InCameraManager->CameraStyle.ToString());
	FTBDebugWidgetLibrary::DrawDetailsRow("Location", View.Location.ToCompactString());
	FTBDebugWidgetLibrary::DrawDetailsRow("Rotation", View.Rotation.ToCompactString());
	FTBDebugWidgetLibrary::DrawDetailsRow("Pitch Limits", FString::Printf(TEXT("%.1f to %.1f"), InCameraManager->ViewPitchMin, InCameraManager->ViewPitchMax));
	FTBDebugWidgetLibrary::DrawDetailsRow("Yaw Limits", FString::Printf(TEXT("%.1f to %.1f"), InCameraManager->ViewYawMin, InCameraManager->ViewYawMax));
	FTBDebugWidgetLibrary::DrawDetailsRow("Projection", bOrthographic ? "Orthographic" : "Perspective");

	// Edited values are stored in our camera modifier. We only add it to the camera once something has been edited.
	auto DrawFloatRow = [this, InCameraManager] (const char* InLabel, TOptional<float> UTBDebugCameraModifier::* InOverride, float InCurrentValue, float InSpeed, float InMin, float InMax)
	{
		IMGUI_ID_SCOPE(InLabel);

		const bool bOverridden = IsValid(CameraModifier) && (CameraModifier->*InOverride).IsSet();
		float Value = InCurrentValue;
		FTBDebugWidgetLibrary::BeginOverrideRow(InLabel, bOverridden);
		if (ImGui::DragFloat("##Value", &Value, InSpeed, InMin, InMax, "%.2f", ImGuiSliderFlags_AlwaysClamp))
		{
			FindOrAddCameraModifier(InCameraManager)->*InOverride = Value;
		}

		if (FTBDebugWidgetLibrary::DrawOverrideMenu(bOverridden))
		{
			(CameraModifier->*InOverride).Reset();
		}
	};

	if (bOrthographic)
	{
		DrawFloatRow("Ortho Width", &UTBDebugCameraModifier::OrthoWidth, View.OrthoWidth, 10.0f, 1.0f, 1000000.0f);
		FTBDebugWidgetLibrary::DrawDetailsRow("Ortho Clip Planes", FString::Printf(TEXT("%.1f to %.1f"), View.OrthoNearClipPlane, View.OrthoFarClipPlane));
	}
	else
	{
		const float NearClipPlane = View.PerspectiveNearClipPlane > 0.0f ? View.PerspectiveNearClipPlane : GNearClippingPlane;
		DrawFloatRow("Field Of View", &UTBDebugCameraModifier::FieldOfView, View.FOV, 0.1f, 1.0f, 170.0f);
		DrawFloatRow("Near Clip Plane", &UTBDebugCameraModifier::NearClipPlane, NearClipPlane, 0.1f, 0.01f, 100000.0f);
	}

	DrawFloatRow("Aspect Ratio", &UTBDebugCameraModifier::AspectRatio, View.AspectRatio, 0.01f, 0.1f, 10.0f);

	{
		IMGUI_ID_SCOPE("ConstrainAspectRatio");

		const bool bOverridden = IsValid(CameraModifier) && CameraModifier->bConstrainAspectRatio.IsSet();
		bool bConstrain = View.bConstrainAspectRatio;
		FTBDebugWidgetLibrary::BeginOverrideRow("Constrain Aspect Ratio", bOverridden);
		if (ImGui::Checkbox("##Value", &bConstrain))
		{
			FindOrAddCameraModifier(InCameraManager)->bConstrainAspectRatio = bConstrain;
		}

		ImGui::HoveredTooltip("The aspect ratio is only used while it is constrained.");
		if (FTBDebugWidgetLibrary::DrawOverrideMenu(bOverridden))
		{
			CameraModifier->bConstrainAspectRatio.Reset();
		}
	}

	DrawFloatRow("Post Process Weight", &UTBDebugCameraModifier::PostProcessWeight, View.PostProcessBlendWeight, 0.01f, 0.0f, 1.0f);

	if (View.bUseFirstPersonParameters)
	{
		FTBDebugWidgetLibrary::DrawDetailsRow("First Person FOV", FString::Printf(TEXT("%.2f"), View.FirstPersonFOV));
		FTBDebugWidgetLibrary::DrawDetailsRow("First Person Scale", FString::Printf(TEXT("%.2f"), View.FirstPersonScale));
	}

	FTBDebugWidgetLibrary::DrawDetailsRow("Use FOV For LOD", View.bUseFieldOfViewForLOD ? "Yes" : "No");
	FTBDebugWidgetLibrary::DrawDetailsRow("Off-Center Projection", View.OffCenterProjectionOffset.ToString());

	ImGui::EndTable();
}

void UTBDebugWindow_Player::DrawLookAt(const APlayerCameraManager* InCameraManager)
{
	const UWorld* const CurrentWorld = InCameraManager->GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return;
	}

	constexpr double LookAtDistance = 100000.0;
	const FMinimalViewInfo& View = InCameraManager->GetCameraCacheView();
	const FVector TraceEnd = View.Location + View.Rotation.Vector() * LookAtDistance;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(TBDebugCameraLookAt), true);
	QueryParams.bReturnPhysicalMaterial = true;
	QueryParams.AddIgnoredActor(InCameraManager->GetViewTarget());

	FHitResult LookAtHit;
	const bool bHit = CurrentWorld->LineTraceSingleByChannel(LookAtHit, View.Location, TraceEnd, ECC_Visibility, QueryParams);

	ImGui::SeparatorText("Look At");
	if (!bHit)
	{
		ImGui::TextDisabled("Nothing within %.0f m.", LookAtDistance / 100.0);
		return;
	}

	// Scale the size by the distance, so that it looks the same size on screen.
	const float SphereRadius = FMath::Clamp(LookAtHit.Distance * 0.01f, 2.0f, 100.0f);
	FTBDebugDrawLibrary::DrawWireSphere(CurrentWorld, LookAtHit.ImpactPoint, FQuat::Identity, SphereRadius, 16.0f, { .Color = FLinearColor::Green });

	if (!ImGui::BeginTable("##CameraLookAtTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

	UPrimitiveComponent* const HitComponent = LookAtHit.GetComponent();
	const UStaticMeshComponent* const StaticMeshComponent = Cast<UStaticMeshComponent>(HitComponent);
	const USkinnedMeshComponent* const SkinnedMeshComponent = Cast<USkinnedMeshComponent>(HitComponent);

	UObject* Mesh = nullptr;
	if (IsValid(StaticMeshComponent))
	{
		Mesh = StaticMeshComponent->GetStaticMesh();
	}
	else if (IsValid(SkinnedMeshComponent))
	{
		Mesh = SkinnedMeshComponent->GetSkinnedAsset();
	}

	UMaterialInterface* Material = nullptr;
	if (IsValid(HitComponent))
	{
		// We only know which face was hit when the trace hits complex collision.
		int32 SectionIndex = 0;
		Material = HitComponent->GetMaterialFromCollisionFaceIndex(LookAtHit.FaceIndex, SectionIndex);
		if (!IsValid(Material))
		{
			Material = HitComponent->GetMaterial(0);
		}
	}

	FTBDebugWidgetLibrary::DrawDetailsRow("Actor", LookAtHit.GetActor());
	FTBDebugWidgetLibrary::DrawDetailsRow("Component", HitComponent);
	FTBDebugWidgetLibrary::DrawDetailsRow("Mesh", Mesh);
	FTBDebugWidgetLibrary::DrawDetailsRow("Material", Material);
	FTBDebugWidgetLibrary::DrawDetailsRow("Physical Material", LookAtHit.PhysMaterial.Get());
	FTBDebugWidgetLibrary::DrawDetailsRow("Component Path", GetPathNameSafe(HitComponent));
	FTBDebugWidgetLibrary::DrawDetailsRow("Mesh Path", GetPathNameSafe(Mesh));

	if (!LookAtHit.BoneName.IsNone())
	{
		FTBDebugWidgetLibrary::DrawDetailsRow("Bone", LookAtHit.BoneName.ToString());
	}

	FTBDebugWidgetLibrary::DrawDetailsRow("Distance", FString::Printf(TEXT("%.1f"), LookAtHit.Distance));
	FTBDebugWidgetLibrary::DrawDetailsRow("Impact Point", LookAtHit.ImpactPoint.ToCompactString());
	FTBDebugWidgetLibrary::DrawDetailsRow("Impact Normal", LookAtHit.ImpactNormal.ToCompactString());

	ImGui::EndTable();
}

void UTBDebugWindow_Player::DrawFrozenFrustum(const UWorld* InWorld) const
{
	constexpr float FrustumLength = 1000.0f;
	const float NearClipPlane = FrozenView.PerspectiveNearClipPlane > 0.0f ? FrozenView.PerspectiveNearClipPlane : GNearClippingPlane;
	const FQuat FrozenQuat = FrozenView.Rotation.Quaternion();

	if (FrozenView.ProjectionMode == ECameraProjectionMode::Perspective)
	{
		FTBDebugDrawLibrary::DrawPerspectiveFrustum(InWorld, FrozenView.Location, FrozenQuat, NearClipPlane, FrustumLength, FrozenView.FOV, FrozenView.AspectRatio);
	}
	else
	{
		FTBDebugDrawLibrary::DrawOrthographicFrustum(InWorld, FrozenView.Location, FrozenQuat, NearClipPlane, FrustumLength, FrozenView.OrthoWidth, FrozenView.AspectRatio);
	}
}

void UTBDebugWindow_Player::DrawCameraModifiers(APlayerCameraManager* InCameraManager)
{
	TArray<UCameraModifier*> Modifiers;
	InCameraManager->ForEachCameraModifier([&Modifiers] (UCameraModifier* InModifier)
	{
		if (IsValid(InModifier))
		{
			Modifiers.Add(InModifier);
		}

		return true;
	});

	if (Modifiers.IsEmpty())
	{
		ImGui::TextDisabled("None");
		return;
	}

	if (!ImGui::BeginTable("##CameraModifiersTable", 2, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg))
	{
		return;
	}

	ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.7f);
	ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 0.3f);
	ImGui::TableHeadersRow();

	for (UCameraModifier* const Modifier : Modifiers)
	{
		IMGUI_ID_SCOPE(Modifier);

		const bool bDisabled = Modifier->IsDisabled();

		ImGui::TableNextRowFirstColumn();
		ImGui::TableRowHighlightOnHovered();
		ImGui::TextUnformatted(TCHAR_TO_UTF8(*Modifier->GetName()));

		ImGui::TableNextColumn();
		ImGui::TextUnformatted(bDisabled ? "Disabled" : "Enabled");

		if (ImGui::TableRowBeginPopupContextItem("##CameraModifierMenu"))
		{
			if (ImGui::Selectable(bDisabled ? "Enable" : "Disable"))
			{
				Modifier->ToggleModifier();
			}

			if (ImGui::Selectable("Open"))
			{
				FTBDebugLibrary::OpenObjectWindow(Modifier);
			}

			ImGui::EndPopup();
		}
	}

	ImGui::EndTable();
}

UTBDebugCameraModifier* UTBDebugWindow_Player::FindOrAddCameraModifier(APlayerCameraManager* InCameraManager)
{
	// The camera manager is recreated with each new player controller, so make sure our modifier belongs to this one.
	if (!IsValid(CameraModifier) || CameraModifier->GetTypedOuter<APlayerCameraManager>() != InCameraManager)
	{
		CameraModifier = Cast<UTBDebugCameraModifier>(InCameraManager->AddNewCameraModifier(UTBDebugCameraModifier::StaticClass()));
		checkf(IsValid(CameraModifier), TEXT("Failed to add the debug camera modifier!"));
	}

	return CameraModifier;
}

void UTBDebugWindow_Player::ToggleFreezeRendering()
{
	APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return;
	}

	PlayerController->ConsoleCommand("FreezeRendering");
}

void UTBDebugWindow_Player::DrawPostProcessTab(APlayerCameraManager* InCameraManager)
{
	ImGui::SetNextItemSpan();
	PostProcessSearchFilter.Draw();

	// Show the camera's own settings until one is edited, then use the ones stored in our camera modifier.
	const FPostProcessSettings& CameraSettings = InCameraManager->GetCameraCacheView().PostProcessSettings;
	FPostProcessSettings EditedSettings = IsValid(CameraModifier) ? CameraModifier->PostProcessSettings : FPostProcessSettings();
	if (FTBDebugWidgetLibrary::DrawPostProcessSettings(EditedSettings, CameraSettings, PostProcessSearchFilter.ToString()))
	{
		FindOrAddCameraModifier(InCameraManager)->PostProcessSettings = EditedSettings;
	}
}
