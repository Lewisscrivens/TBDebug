// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Core/TBDebugWindow_Animation.h"

#include <Animation/AnimSequenceBase.h>
#include <Animation/AnimSingleNodeInstance.h>
#include <Animation/Skeleton.h>
#include <AssetRegistry/ARFilter.h>
#include <AssetRegistry/AssetData.h>
#include <AssetRegistry/IAssetRegistry.h>
#include <Components/SkeletalMeshComponent.h>
#include <Engine/SkeletalMesh.h>
#include <UObject/Package.h>

#include "Library/TBDebugWidgetLibrary.h"
#include "Utils/TBDebugUtils.h"

void UTBDebugWindow_Animation::SetObject(UObject* InObject, bool bReadOnly)
{
	Super::SetObject(InObject, bReadOnly);

	PreviewMesh = FindPreviewMesh(GetTypedObject<UAnimSequenceBase>());
	AnimationTime = 0.0f;
	bPlaying = true;
}

UClass* UTBDebugWindow_Animation::GetObjectClassType() const
{
	return UAnimSequenceBase::StaticClass();
}

UStreamableRenderAsset* UTBDebugWindow_Animation::GetViewMesh()
{
	return PreviewMesh;
}

void UTBDebugWindow_Animation::DrawView(UStreamableRenderAsset* InMesh)
{
	// Leave some space under the view for the playback controls.
	if (ImGui::BeginChild("##AnimationView", ImVec2(0.0f, -ImGui::GetFrameHeightWithSpacing() - ImGui::GetFramePadding().x)))
	{
		Super::DrawView(InMesh);
	}
	
	ImGui::EndChild();

	const UAnimSequenceBase* const Animation = GetTypedObject<UAnimSequenceBase>();
	if (IsValid(Animation))
	{
		DrawPlaybackControls(Animation);
	}
}

void UTBDebugWindow_Animation::DrawInfo(UStreamableRenderAsset* InMesh)
{
	const UAnimSequenceBase* const Animation = GetTypedObject<UAnimSequenceBase>();
	if (!IsValid(Animation) || !ImGui::BeginTable("##AnimationInfoTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

	UObject* Mesh = PreviewMesh;
	FTBDebugWidgetLibrary::BeginDetailsRow("Preview Mesh");
	ImGui::SetNextItemSpan();
	if (FTBDebugWidgetLibrary::DrawObject(Mesh, USkeletalMesh::StaticClass()))
	{
		PreviewMesh = Cast<USkeletalMesh>(Mesh);
	}

	FTBDebugWidgetLibrary::DrawDetailsRow("Skeleton", Animation->GetSkeleton(), false, bReadObjectOnly);
	FTBDebugWidgetLibrary::DrawDetailsRow("Length", FString::Printf(TEXT("%.2f (s)"), Animation->GetPlayLength()));
	FTBDebugWidgetLibrary::DrawDetailsRow("Frames", FString::FromInt(Animation->GetNumberOfSampledKeys()));
	FTBDebugWidgetLibrary::DrawDetailsRow("Frame Rate", FString::Printf(TEXT("%.0f (fps)"), Animation->GetSamplingFrameRate().AsDecimal()));
	FTBDebugWidgetLibrary::DrawDetailsRow("Rate Scale", FString::Printf(TEXT("%.2f"), Animation->RateScale));
	FTBDebugWidgetLibrary::DrawDetailsRow("Additive", BOOL_STRING(Animation->IsValidAdditive()));
	FTBDebugWidgetLibrary::DrawDetailsRow("Root Motion", BOOL_STRING(Animation->HasRootMotion()));

	ImGui::EndTable();
}

USkinnedMeshComponent* UTBDebugWindow_Animation::MakeSkinnedMeshComponent(USkinnedAsset* InMesh)
{
	USkeletalMeshComponent* const SkeletalMeshComponent = NewObject<USkeletalMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
	SkeletalMeshComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	SkeletalMeshComponent->SetSkinnedAssetAndUpdate(InMesh);

	// Turn off anything that gets simulated, as the preview scene doesn't tick.
	SkeletalMeshComponent->bDisableClothSimulation = true;
	SkeletalMeshComponent->SetDisablePostProcessBlueprint(true);
	return SkeletalMeshComponent;
}

void UTBDebugWindow_Animation::UpdateMeshComponent(UStreamableRenderAsset* InMesh)
{
	Super::UpdateMeshComponent(InMesh);

	UAnimSequenceBase* const Animation = GetTypedObject<UAnimSequenceBase>();
	USkeletalMeshComponent* const SkeletalMeshComponent = Cast<USkeletalMeshComponent>(MeshComponent);
	const UAnimSingleNodeInstance* const AnimInstance = IsValid(SkeletalMeshComponent) ? SkeletalMeshComponent->GetSingleNodeInstance() : nullptr;
	if (!IsValid(Animation) || !IsValid(AnimInstance))
	{
		return;
	}

	if (AnimInstance->GetAnimationAsset() != Animation)
	{
		SkeletalMeshComponent->SetAnimation(Animation);
	}

	// Set the pose from the time instead of playing it, so that scrubbing works and notifies are never triggered.
	SkeletalMeshComponent->SetPosition(AnimationTime, false);
	SkeletalMeshComponent->TickAnimation(0.0f, false);
	SkeletalMeshComponent->RefreshBoneTransforms();
}

USkeletalMesh* UTBDebugWindow_Animation::FindPreviewMesh(const UAnimSequenceBase* InAnimation)
{
	const USkeleton* const Skeleton = IsValid(InAnimation) ? InAnimation->GetSkeleton() : nullptr;
	if (!IsValid(Skeleton))
	{
		return nullptr;
	}

	// Try the preview meshes set in the animation editor first. These don't exist in builds.
	if (USkeletalMesh* const AnimationMesh = GetValid(InAnimation->GetPreviewMesh()))
	{
		return AnimationMesh;
	}

	if (USkeletalMesh* const SkeletonMesh = GetValid(Skeleton->GetPreviewMesh()))
	{
		return SkeletonMesh;
	}

	FARFilter MeshFilter;
	MeshFilter.ClassPaths.Add(USkeletalMesh::StaticClass()->GetClassPathName());
	MeshFilter.TagsAndValues.Add(USkeletalMesh::GetSkeletonMemberName(), FAssetData(Skeleton).GetExportTextName());

	TArray<FAssetData> MeshAssets;
	IAssetRegistry::GetChecked().GetAssets(MeshFilter, MeshAssets);
	return MeshAssets.IsEmpty() ? nullptr : Cast<USkeletalMesh>(MeshAssets[0].GetAsset());
}

void UTBDebugWindow_Animation::DrawPlaybackControls(const UAnimSequenceBase* InAnimation)
{
	const float AnimationLength = InAnimation->GetPlayLength();
	const ImVec2 ButtonSize(ImGui::GetFrameHeight(), 0.0f);
	if (ImGui::Button(bPlaying ? ICON_FA_PAUSE "###PlayAnimation" : ICON_FA_PLAY "###PlayAnimation", ButtonSize))
	{
		bPlaying = !bPlaying;

		// Start again if it has finished playing.
		if (bPlaying && AnimationTime >= AnimationLength)
		{
			AnimationTime = 0.0f;
		}
	}
	ImGui::HoveredTooltip("%s", bPlaying ? "Pause" : "Play");

	ImGui::SameLine();
	if (ImGui::Button(ICON_FA_BACKWARD_STEP "###RestartAnimation", ButtonSize))
	{
		AnimationTime = 0.0f;
		bPlaying = true;
	}
	ImGui::HoveredTooltip("Restart");

	ImGui::SameLine();
	ImGui::Checkbox("Loop", &bLoop);

	ImGui::SameLine();
	const ImVec2 BarPosition = ImGui::GetCursorScreenPos();
	const ImVec2 BarSize(FMath::Max(ImGui::GetContentRegionAvail().x, 1.0f), ImGui::GetFrameHeight());
	const float Progress = AnimationLength > 0.0f ? AnimationTime / AnimationLength : 0.0f;
	ImGui::ProgressBar(Progress, BarSize, ImGui::FormatTemp("%.2f / %.2f (s)", AnimationTime, AnimationLength));

	// Use an invisible button to stop the window from moving when dragging the bar.
	ImGui::SetCursorScreenPos(BarPosition);
	ImGui::InvisibleButton("##AnimationProgress", BarSize);
	if (ImGui::IsItemActive())
	{
		const float MouseProgress = (ImGui::GetIO().MousePos.x - BarPosition.x) / BarSize.x;
		AnimationTime = FMath::Clamp(MouseProgress, 0.0f, 1.0f) * AnimationLength;
		return;
	}

	if (!bPlaying)
	{
		return;
	}

	AnimationTime += ImGui::GetIO().DeltaTime * InAnimation->RateScale;
	if (bLoop)
	{
		AnimationTime = FMath::Wrap(AnimationTime, 0.0f, AnimationLength);
	}
	else if (AnimationTime >= AnimationLength)
	{
		AnimationTime = AnimationLength;
		bPlaying = false;
	}
}
