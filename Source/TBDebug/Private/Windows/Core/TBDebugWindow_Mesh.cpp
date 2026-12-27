// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Core/TBDebugWindow_Mesh.h"

#include <Components/PoseableMeshComponent.h>
#include <Components/SceneCaptureComponent2D.h>
#include <Components/SkeletalMeshComponent.h>
#include <Components/StaticMeshComponent.h>
#include <Engine/Engine.h>
#include <Engine/SkeletalMesh.h>
#include <Engine/SkinnedAsset.h>
#include <Engine/SkinnedAssetCommon.h>
#include <Engine/StaticMesh.h>
#include <Engine/TextureCube.h>
#include <Engine/TextureRenderTarget2D.h>
#include <Engine/World.h>
#include <EngineDefines.h>
#include <HAL/PlatformApplicationMisc.h>
#include <Materials/MaterialInterface.h>
#include <PreviewScene.h>
#include <ReferenceSkeleton.h>
#include <Rendering/SkeletalMeshRenderData.h>
#include <RenderingThread.h>
#include <ShaderCore.h>
#include <SkeletalMeshTypes.h>
#include <StaticMeshResources.h>

#include "Library/TBDebugWidgetLibrary.h"
#include "Utils/TBDebugUtils.h"

static FBoxSphereBounds GetMeshBounds(const UStreamableRenderAsset* InMesh)
{
	if (const UStaticMesh* const IsStaticMesh = Cast<UStaticMesh>(InMesh))
	{
		return IsStaticMesh->GetBounds();
	}

	const USkinnedAsset* const SkinnedAsset = Cast<USkinnedAsset>(InMesh);
	return IsValid(SkinnedAsset) ? SkinnedAsset->GetBounds() : FBoxSphereBounds(ForceInit);
}

void UTBDebugWindow_Mesh::DrawWindowTabs()
{
	if (IsValid(GetObject()) && ImGui::BeginTabItem("View"))
	{
		DrawViewTab(GetViewMesh());
		ImGui::EndTabItem();
	}

	Super::DrawWindowTabs();
}

UStreamableRenderAsset* UTBDebugWindow_Mesh::FindMesh(UObject* InObject)
{
	if (const UStaticMeshComponent* const IsStaticMeshComponent = Cast<UStaticMeshComponent>(InObject))
	{
		return IsStaticMeshComponent->GetStaticMesh();
	}

	if (const USkinnedMeshComponent* const IsSkinnedMeshComponent = Cast<USkinnedMeshComponent>(InObject))
	{
		return IsSkinnedMeshComponent->GetSkinnedAsset();
	}

	if (UStaticMesh* const IsStaticMesh = Cast<UStaticMesh>(InObject))
	{
		return IsStaticMesh;
	}

	return Cast<USkinnedAsset>(InObject);
}

void UTBDebugWindow_Mesh::SetMeshMaterial(UStreamableRenderAsset* InMesh, int32 InSlotIndex, UMaterialInterface* InMaterial)
{
	// Recreate the render state of any component using this mesh, so that they pick up the new material.
	if (UStaticMesh* const IsStaticMesh = Cast<UStaticMesh>(InMesh))
	{
		const FStaticMeshComponentRecreateRenderStateContext RecreateContext(IsStaticMesh, false);
		TArray<FStaticMaterial> Materials = IsStaticMesh->GetStaticMaterials();
		Materials[InSlotIndex].MaterialInterface = InMaterial;
		IsStaticMesh->SetStaticMaterials(Materials);
	}
	else if (USkeletalMesh* const IsSkeletalMesh = Cast<USkeletalMesh>(InMesh))
	{
		const FSkinnedMeshComponentRecreateRenderStateContext RecreateContext(IsSkeletalMesh);
		TArray<FSkeletalMaterial> Materials = IsSkeletalMesh->GetMaterials();
		Materials[InSlotIndex].MaterialInterface = InMaterial;
		IsSkeletalMesh->SetMaterials(Materials);
	}
}

void UTBDebugWindow_Mesh::OnWindowRemoved()
{
	DestroyScene();

	Super::OnWindowRemoved();
}

UStreamableRenderAsset* UTBDebugWindow_Mesh::GetViewMesh()
{
	return FindMesh(GetObject());
}

void UTBDebugWindow_Mesh::DrawViewTab(UStreamableRenderAsset* InMesh)
{
	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	if (ImGui::BeginChild("##MeshView", ImVec2(0.0f, AvailableHeight * (1.0f - InfoHeightRatio))))
	{
		DrawView(InMesh);
	}

	ImGui::EndChild();

	ImGui::VerticalSplitter("##MeshInfoSplitter", AvailableHeight, InfoHeightRatio);

	if (ImGui::BeginChild("##MeshInfo"))
	{
		DrawInfo(InMesh);
	}

	ImGui::EndChild();
}

void UTBDebugWindow_Mesh::DrawView(UStreamableRenderAsset* InMesh)
{
	if (!PreviewScene.IsValid())
	{
		CreateScene();
	}

	DrawViewOptions(InMesh);

	if (!IsValid(InMesh))
	{
		ImGui::TextDisabled("No mesh to show.");
		return;
	}

	constexpr int32 MinViewSize = 16;
	const ImVec2 Available = ImGui::GetContentRegionAvail();
	const FIntPoint ViewSize(FMath::Max(FMath::FloorToInt32(Available.x), MinViewSize), FMath::Max(FMath::FloorToInt32(Available.y), MinViewSize));
	if (RenderTarget->SizeX != ViewSize.X || RenderTarget->SizeY != ViewSize.Y)
	{
		RenderTarget->ResizeTarget(ViewSize.X, ViewSize.Y);

		// Wait for the render thread to create the texture, otherwise a missing texture would flash on the screen.
		FlushRenderingCommands();
	}

	UpdateMeshComponent(InMesh);
	UpdateCamera(InMesh, ViewSize);

	// Capture every frame so that the pose is live and streamed textures show up.
	PreviewScene->UpdateCaptureContents();
	CaptureComponent->CaptureScene();

	const ImVec2 ViewPosition = ImGui::GetCursorScreenPos();
	const ImVec2 ImageSize(static_cast<float>(ViewSize.X), static_cast<float>(ViewSize.Y));
	ImGui::Image(ImTextureRef(RenderTarget), ImageSize);

	// Use an invisible button to stop the window from moving when dragging the image.
	ImGui::SetCursorScreenPos(ViewPosition);
	ImGui::InvisibleButton("##MeshViewInput", ImageSize, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);

	const ImGuiIO& IO = ImGui::GetIO();
	if (ImGui::IsItemHovered() && IO.MouseWheel != 0.0f)
	{
		Zoom = FMath::Clamp(Zoom * (IO.MouseWheel > 0.0f ? 1.25f : 0.8f), 0.1f, 64.0f);
	}

	if (!ImGui::IsItemActive())
	{
		return;
	}

	if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
	{
		constexpr double DegreesPerPixel = 0.4;
		constexpr double MaxPitch = 89.0;
		CameraRotation.Yaw = FRotator::NormalizeAxis(CameraRotation.Yaw + IO.MouseDelta.x * DegreesPerPixel);
		CameraRotation.Pitch = FMath::Clamp(CameraRotation.Pitch - IO.MouseDelta.y * DegreesPerPixel, -MaxPitch, MaxPitch);
	}
	else if (ImGui::IsMouseDown(ImGuiMouseButton_Right))
	{
		// Keep the mesh under the cursor while panning.
		const float HalfFOV = FMath::DegreesToRadians(CaptureComponent->FOVAngle * 0.5f);
		const double UnitsPerPixel = 2.0 * CameraDistance * FMath::Tan(HalfFOV) / ViewSize.X;
		CameraOffset -= CaptureComponent->GetRightVector() * IO.MouseDelta.x * UnitsPerPixel;
		CameraOffset += CaptureComponent->GetUpVector() * IO.MouseDelta.y * UnitsPerPixel;
	}
}

void UTBDebugWindow_Mesh::DrawViewOptions(UStreamableRenderAsset* InMesh)
{
	if (ImGui::Button(ICON_FA_ROTATE_LEFT "###ResetCamera", ImVec2(ImGui::GetFrameHeight(), 0.0f)))
	{
		ResetCamera();
	}
	ImGui::HoveredTooltip("Reset the camera.");

	auto DrawViewToggle = [this] (const char* InIcon, const char* InTooltip, bool& bOutEnabled, float InWidth = ImGui::GetFrameHeight())
	{
		ImGui::SameLine();
		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(bOutEnabled ? ImGuiCol_Text : ImGuiCol_TextDisabled));
		const bool bPressed = ImGui::Button(InIcon, ImVec2(InWidth, 0.0f));
		ImGui::PopStyleColor();
		ImGui::HoveredTooltip("%s", InTooltip);

		if (bPressed)
		{
			bOutEnabled = !bOutEnabled;
			UpdateViewMode();
		}
	};

	// Packaged builds don't include what is needed to draw wireframes.
	if (AllowDebugViewmodes())
	{
		DrawViewToggle(ICON_FA_DRAW_POLYGON, "Wireframe", bWireframe);
	}

	const bool bSkinnedMesh = IsValid(Cast<USkinnedAsset>(InMesh));

	// The engine doesn't draw these for skeletal meshes in Test and Shipping, even with debug drawing turned on.
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (bSkinnedMesh)
	{
		DrawViewToggle(ICON_FA_BONE, "Bones", bDrawBones, 0.0f);
		DrawViewToggle(ICON_FA_CUBE, "Simple Collision", bDrawCollision);
	}
#endif

#if UE_ENABLE_DEBUG_DRAWING
	if (!bSkinnedMesh)
	{
		DrawViewToggle(ICON_FA_CUBE, "Simple Collision", bDrawCollision);
	}
#endif

	ImGui::SameLine();
	ImGui::AlignTextToFramePadding();
	ImGui::TextDisabled("Drag to orbit, right drag to pan, scroll to zoom.");
}

void UTBDebugWindow_Mesh::DrawInfo(UStreamableRenderAsset* InMesh)
{
	if (!ImGui::BeginTable("##MeshInfoTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

	UMeshComponent* const SourceComponent = GetTypedObject<UMeshComponent>();
	if (IsValid(SourceComponent))
	{
		DrawComponentMesh(SourceComponent, InMesh);
	}

	if (!IsValid(InMesh))
	{
		ImGui::EndTable();
		return;
	}

	if (const UStaticMesh* const IsStaticMesh = Cast<UStaticMesh>(InMesh))
	{
		FTBDebugWidgetLibrary::DrawDetailsRow("Triangles", FString::FormatAsNumber(IsStaticMesh->GetNumTriangles(0)), true);
		FTBDebugWidgetLibrary::DrawDetailsRow("Vertices", FString::FormatAsNumber(IsStaticMesh->GetNumVertices(0)), true);
		FTBDebugWidgetLibrary::DrawDetailsRow("LODs", FString::FromInt(IsStaticMesh->GetNumLODs()), true);
		FTBDebugWidgetLibrary::DrawDetailsRow("Nanite", BOOL_STRING(IsStaticMesh->HasValidNaniteData()), true);
	}
	else if (const USkinnedAsset* const IsSkinnedAsset = Cast<USkinnedAsset>(InMesh))
	{
		const FSkeletalMeshRenderData* const RenderData = IsSkinnedAsset->GetResourceForRendering();
		if (RenderData && !RenderData->LODRenderData.IsEmpty())
		{
			FTBDebugWidgetLibrary::DrawDetailsRow("Triangles", FString::FormatAsNumber(RenderData->LODRenderData[0].GetTotalFaces()), true);
			FTBDebugWidgetLibrary::DrawDetailsRow("Vertices", FString::FormatAsNumber(static_cast<int32>(RenderData->LODRenderData[0].GetNumVertices())), true);
		}

		FTBDebugWidgetLibrary::DrawDetailsRow("LODs", FString::FromInt(IsSkinnedAsset->GetLODNum()), true);
	}

	const FVector MeshSize = GetMeshBounds(InMesh).BoxExtent * 2.0;
	FTBDebugWidgetLibrary::DrawDetailsRow("Size", FString::Printf(TEXT("%.0f x %.0f x %.0f (cm)"), MeshSize.X, MeshSize.Y, MeshSize.Z), true);

	DrawMaterials(InMesh);
	if (const USkinnedAsset* const IsSkinnedAsset = Cast<USkinnedAsset>(InMesh))
	{
		DrawBones(IsSkinnedAsset->GetRefSkeleton());
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Mesh::DrawComponentMesh(UMeshComponent* InComponent, UStreamableRenderAsset* InMesh)
{
	IMGUI_ID_SCOPE("ComponentMesh");

	UStaticMeshComponent* const StaticMeshComponent = Cast<UStaticMeshComponent>(InComponent);
	USkinnedMeshComponent* const SkinnedMeshComponent = Cast<USkinnedMeshComponent>(InComponent);

	// You can't change the mesh of a static component once the game has started.
	const bool bReadOnly = bReadObjectOnly || (IsValid(StaticMeshComponent) && StaticMeshComponent->Mobility == EComponentMobility::Static);

	UObject* Mesh = InMesh;
	FTBDebugWidgetLibrary::BeginDetailsRow("Mesh", true);
	ImGui::SetNextItemSpan();
	if (!FTBDebugWidgetLibrary::DrawObject(Mesh, IsValid(StaticMeshComponent) ? UStaticMesh::StaticClass() : USkeletalMesh::StaticClass(), bReadOnly))
	{
		return;
	}

	if (IsValid(StaticMeshComponent))
	{
		StaticMeshComponent->SetStaticMesh(Cast<UStaticMesh>(Mesh));
	}
	else if (IsValid(SkinnedMeshComponent))
	{
		SkinnedMeshComponent->SetSkinnedAssetAndUpdate(Cast<USkinnedAsset>(Mesh));
	}
}

void UTBDebugWindow_Mesh::DrawMaterials(UStreamableRenderAsset* InMesh)
{
	TArray<TPair<FName, UMaterialInterface*>> Slots;
	if (const UStaticMesh* const IsStaticMesh = Cast<UStaticMesh>(InMesh))
	{
		for (const FStaticMaterial& Slot : IsStaticMesh->GetStaticMaterials())
		{
			Slots.Emplace(Slot.MaterialSlotName, Slot.MaterialInterface.Get());
		}
	}
	else if (const USkinnedAsset* const IsSkinnedAsset = Cast<USkinnedAsset>(InMesh))
	{
		for (const FSkeletalMaterial& Slot : IsSkinnedAsset->GetMaterials())
		{
			Slots.Emplace(Slot.MaterialSlotName, Slot.MaterialInterface.Get());
		}
	}

	ImGui::TableNextRowFirstColumn();
	const bool bOpen = ImGui::TreeNodeEx("Materials", ImGuiTreeNodeFlags_FramePadding);
	ImGui::TableNextColumn();
	ImGui::TextAligned("%d", Slots.Num());
	if (!bOpen)
	{
		return;
	}

	// Components can override the materials of their mesh.
	UMeshComponent* const SourceComponent = GetTypedObject<UMeshComponent>();
	for (int32 SlotIdx = 0; SlotIdx < Slots.Num(); ++SlotIdx)
	{
		IMGUI_ID_SCOPE(SlotIdx);

		UObject* Material = IsValid(SourceComponent) ? SourceComponent->GetMaterial(SlotIdx) : Slots[SlotIdx].Value;
		const FString SlotLabel = FString::Printf(TEXT("[%i] %s"), SlotIdx, *Slots[SlotIdx].Key.ToString());

		FTBDebugWidgetLibrary::BeginDetailsRow(TCHAR_TO_UTF8(*SlotLabel), true);
		ImGui::SetNextItemSpan();
		if (!FTBDebugWidgetLibrary::DrawObject(Material, UMaterialInterface::StaticClass(), bReadObjectOnly))
		{
			continue;
		}

		if (IsValid(SourceComponent))
		{
			SourceComponent->SetMaterial(SlotIdx, Cast<UMaterialInterface>(Material));
		}
		else
		{
			SetMeshMaterial(InMesh, SlotIdx, Cast<UMaterialInterface>(Material));
		}
	}

	ImGui::TreePop();
}

void UTBDebugWindow_Mesh::DrawBones(const FReferenceSkeleton& InSkeleton)
{
	ImGui::TableNextRowFirstColumn();
	const bool bOpen = ImGui::TreeNodeEx("Bones", ImGuiTreeNodeFlags_FramePadding);
	ImGui::TableNextColumn();
	ImGui::TextAligned("%d", InSkeleton.GetNum());
	if (!bOpen)
	{
		return;
	}

	for (int32 BoneIdx = 0; BoneIdx < InSkeleton.GetNum(); ++BoneIdx)
	{
		if (InSkeleton.GetParentIndex(BoneIdx) == INDEX_NONE)
		{
			DrawBone_Recursive(InSkeleton, BoneIdx);
		}
	}

	ImGui::TreePop();
}

void UTBDebugWindow_Mesh::DrawBone_Recursive(const FReferenceSkeleton& InSkeleton, int32 InBoneIndex)
{
	TArray<int32> ChildBones;
	InSkeleton.GetDirectChildBones(InBoneIndex, ChildBones);

	ImGuiTreeNodeFlags BoneFlags = ImGuiTreeNodeFlags_FramePadding;
	if (ChildBones.IsEmpty())
	{
		BoneFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
	}

	IMGUI_ID_SCOPE(InBoneIndex);

	const FString BoneName = InSkeleton.GetBoneName(InBoneIndex).ToString();
	ImGui::TableNextRowFirstColumn();
	const bool bOpen = ImGui::TreeNodeEx("##Bone", BoneFlags, "%s", TCHAR_TO_UTF8(*BoneName));
	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Copy Bone Name"))
		{
			FPlatformApplicationMisc::ClipboardCopy(*BoneName);
		}

		ImGui::EndPopup();
	}

	ImGui::TableNextColumn();
	ImGui::TextAligned("[%d]", InBoneIndex);

	if (!bOpen || ChildBones.IsEmpty())
	{
		return;
	}

	for (const int32 ChildBone : ChildBones)
	{
		DrawBone_Recursive(InSkeleton, ChildBone);
	}

	ImGui::TreePop();
}

void UTBDebugWindow_Mesh::CreateScene()
{
	PreviewScene = MakeShared<FPreviewScene>(FPreviewScene::ConstructionValues().SetEditor(false).SetTransactional(false).SetCreatePhysicsScene(false));

	// Nothing in this world needs to tick, we only use it for drawing.
	PreviewScene->GetWorld()->SetShouldTick(false);

	// Light up the sides that the sun doesn't reach. Packaged builds only have this if the game uses it.
	PreviewScene->SetSkyCubemap(LoadObject<UTextureCube>(nullptr, TEXT("/Engine/MapTemplates/Sky/DaylightAmbientCubemap.DaylightAmbientCubemap"), nullptr, LOAD_NoWarn | LOAD_Quiet));

	constexpr int32 InitialSize = 16;
	RenderTarget = NewObject<UTextureRenderTarget2D>(this);
	RenderTarget->TargetGamma = GEngine->GetDisplayGamma();
	RenderTarget->InitCustomFormat(InitialSize, InitialSize, PF_FloatR11G11B10, true);
	RenderTarget->UpdateResourceImmediate(true);

	CaptureComponent = NewObject<USceneCaptureComponent2D>(GetTransientPackage(), NAME_None, RF_Transient);
	CaptureComponent->bCaptureEveryFrame = false;
	CaptureComponent->bCaptureOnMovement = false;
	CaptureComponent->bAlwaysPersistRenderingState = true;
	CaptureComponent->CaptureSource = SCS_FinalColorLDR;
	CaptureComponent->FOVAngle = 45.0f;
	CaptureComponent->TextureTarget = RenderTarget;
	PreviewScene->AddComponent(CaptureComponent, FTransform::Identity);

	// Registering the component resets its show flags, so set them afterward. Turning off eye adaptation keeps the exposure fixed.
	CaptureComponent->ShowFlags.DisableAdvancedFeatures();
	CaptureComponent->ShowFlags.SetTemporalAA(true);

	ResetCamera();
	UpdateViewMode();
}

void UTBDebugWindow_Mesh::DestroyScene()
{
	PreviewScene.Reset();
	MeshComponent = nullptr;
	CaptureComponent = nullptr;
	RenderTarget = nullptr;
}

void UTBDebugWindow_Mesh::CreateMeshComponent(UStreamableRenderAsset* InMesh)
{
	if (IsValid(MeshComponent))
	{
		PreviewScene->RemoveComponent(MeshComponent);
		MeshComponent = nullptr;
	}

	if (UStaticMesh* const IsStaticMesh = Cast<UStaticMesh>(InMesh))
	{
		UStaticMeshComponent* const StaticMeshComponent = NewObject<UStaticMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
		StaticMeshComponent->SetStaticMesh(IsStaticMesh);
		MeshComponent = StaticMeshComponent;
	}
	else if (USkinnedAsset* const IsSkinnedAsset = Cast<USkinnedAsset>(InMesh))
	{
		MeshComponent = MakeSkinnedMeshComponent(IsSkinnedAsset);
	}

	if (IsValid(MeshComponent))
	{
		// The collision is only drawn when it's enabled.
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		PreviewScene->AddComponent(MeshComponent, FTransform::Identity);
		UpdateViewMode();
	}
}

USkinnedMeshComponent* UTBDebugWindow_Mesh::MakeSkinnedMeshComponent(USkinnedAsset* InMesh)
{
	// Use a poseable mesh so that we can copy the pose without running any animation.
	UPoseableMeshComponent* const PoseableMeshComponent = NewObject<UPoseableMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
	PoseableMeshComponent->SetSkinnedAssetAndUpdate(InMesh);
	return PoseableMeshComponent;
}

void UTBDebugWindow_Mesh::UpdateMeshComponent(UStreamableRenderAsset* InMesh)
{
	if (FindMesh(MeshComponent) != InMesh)
	{
		CreateMeshComponent(InMesh);
	}

	UMeshComponent* const SourceComponent = GetTypedObject<UMeshComponent>();
	if (!IsValid(SourceComponent) || !IsValid(MeshComponent))
	{
		return;
	}

	for (int32 MaterialIdx = 0; MaterialIdx < SourceComponent->GetNumMaterials(); ++MaterialIdx)
	{
		UMaterialInterface* const Material = SourceComponent->GetMaterial(MaterialIdx);
		if (MeshComponent->GetMaterial(MaterialIdx) != Material)
		{
			MeshComponent->SetMaterial(MaterialIdx, Material);
		}
	}

	// If this component follows another one, then get the pose from that instead.
	USkinnedMeshComponent* PoseComponent = Cast<USkinnedMeshComponent>(SourceComponent);
	if (IsValid(PoseComponent) && PoseComponent->LeaderPoseComponent.IsValid())
	{
		PoseComponent = PoseComponent->LeaderPoseComponent.Get();
	}

	USkeletalMeshComponent* const SkeletalMeshComponent = Cast<USkeletalMeshComponent>(PoseComponent);
	UPoseableMeshComponent* const PoseableMeshComponent = Cast<UPoseableMeshComponent>(MeshComponent);
	if (IsValid(SkeletalMeshComponent) && IsValid(SkeletalMeshComponent->GetSkinnedAsset()) && IsValid(PoseableMeshComponent))
	{
		PoseableMeshComponent->CopyPoseFromSkeletalComponent(SkeletalMeshComponent);
		PoseableMeshComponent->RefreshBoneTransforms();
	}
}

void UTBDebugWindow_Mesh::UpdateCamera(const UStreamableRenderAsset* InMesh, const FIntPoint& InViewSize)
{
	const FBoxSphereBounds MeshBounds = GetMeshBounds(InMesh);

	// Use the narrower side of the view so that the whole mesh fits.
	const float HalfFOV = FMath::DegreesToRadians(CaptureComponent->FOVAngle * 0.5f);
	const float HalfVerticalFOV = FMath::Atan(FMath::Tan(HalfFOV) * InViewSize.Y / InViewSize.X);
	const float MeshRadius = FMath::Max(static_cast<float>(MeshBounds.SphereRadius), 1.0f);
	CameraDistance = MeshRadius / (FMath::Sin(FMath::Min(HalfFOV, HalfVerticalFOV)) * Zoom);

	// Move the near plane closer, as the default would cut into small meshes.
	CaptureComponent->bOverride_CustomNearClippingPlane = true;
	CaptureComponent->CustomNearClippingPlane = CameraDistance * 0.01f;
	CaptureComponent->SetWorldLocationAndRotation(MeshBounds.Origin + CameraOffset - CameraRotation.Vector() * CameraDistance, CameraRotation);
}

void UTBDebugWindow_Mesh::UpdateViewMode()
{
	if (!IsValid(CaptureComponent))
	{
		return;
	}

	CaptureComponent->ShowFlags.SetWireframe(bWireframe);
	CaptureComponent->ShowFlags.SetMaterials(!bWireframe);
	CaptureComponent->ShowFlags.SetLighting(!bWireframe);
	CaptureComponent->ShowFlags.SetPostProcessing(!bWireframe);

	// If complex is used as simple, then the collision is drawn using the triangles of the mesh.
	CaptureComponent->ShowFlags.SetBones(bDrawBones);
	CaptureComponent->ShowFlags.SetCollision(bDrawCollision);

	// Nanite has no wireframe, so show the fallback mesh instead.
	if (UStaticMeshComponent* const IsStaticMeshComponent = Cast<UStaticMeshComponent>(MeshComponent))
	{
		IsStaticMeshComponent->SetForceDisableNanite(bWireframe);
	}
	else if (USkinnedMeshComponent* const IsSkinnedMeshComponent = Cast<USkinnedMeshComponent>(MeshComponent))
	{
		IsSkinnedMeshComponent->SetForceDisableNanite(bWireframe);
	}
}

void UTBDebugWindow_Mesh::ResetCamera()
{
	CameraRotation = FRotator(-20.0, -135.0, 0.0);
	CameraOffset = FVector::ZeroVector;
	Zoom = DefaultZoom;
}

UClass* UTBDebugWindow_StaticMesh::GetObjectClassType() const
{
	return UStaticMesh::StaticClass();
}

UClass* UTBDebugWindow_SkeletalMesh::GetObjectClassType() const
{
	return USkinnedAsset::StaticClass();
}

UClass* UTBDebugWindow_StaticMeshComponent::GetObjectClassType() const
{
	return UStaticMeshComponent::StaticClass();
}

UClass* UTBDebugWindow_SkeletalMeshComponent::GetObjectClassType() const
{
	return USkinnedMeshComponent::StaticClass();
}
