// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Core/TBDebugWindow_Material.h"

#include <AssetRegistry/ARFilter.h>
#include <AssetRegistry/AssetData.h>
#include <Components/SkinnedMeshComponent.h>
#include <Components/StaticMeshComponent.h>
#include <Engine/SkeletalMesh.h>
#include <Engine/StaticMesh.h>
#include <Engine/Texture.h>
#include <MaterialDomain.h>
#include <Materials/Material.h>
#include <Materials/MaterialInstance.h>
#include <Materials/MaterialInstanceConstant.h>
#include <Materials/MaterialInstanceDynamic.h>
#include <Materials/MaterialParameters.h>
#include <PhysicalMaterials/PhysicalMaterial.h>
#include <StaticMeshAttributes.h>
#include <UObject/Package.h>

#include "Library/TBDebugWidgetLibrary.h"
#include "Utils/TBDebugUtils.h"

UTBDebugWindow_Material::UTBDebugWindow_Material()
{
	// Zoom out a little, otherwise the shapes would take up the whole view.
	DefaultZoom = 0.66f;
}

UClass* UTBDebugWindow_Material::GetObjectClassType() const
{
	return UMaterialInterface::StaticClass();
}

UStreamableRenderAsset* UTBDebugWindow_Material::GetViewMesh()
{
	if (Shape == ETBDebugMaterialShape::CustomMesh)
	{
		return CustomMesh;
	}

	if (const TObjectPtr<UStaticMesh>* const FoundMesh = ShapeMeshes.Find(Shape))
	{
		return *FoundMesh;
	}

	UStaticMesh* ShapeMesh = nullptr;
	switch (Shape)
	{
		case ETBDebugMaterialShape::Sphere:
		{
			ShapeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			break;
		}
		case ETBDebugMaterialShape::Cube:
		{
			ShapeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			break;
		}
		case ETBDebugMaterialShape::Plane:
		{
			ShapeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			break;
		}
		case ETBDebugMaterialShape::Torus:
		{
			ShapeMesh = CreateTorus();
			break;
		}
		default: break;
	}

	ShapeMeshes.Add(Shape, ShapeMesh);
	return ShapeMesh;
}

void UTBDebugWindow_Material::DrawViewOptions(UStreamableRenderAsset* InMesh)
{
	Super::DrawViewOptions(InMesh);

	const UMaterialInterface* const Material = GetTypedObject<UMaterialInterface>();
	const UMaterial* const BaseMaterial = IsValid(Material) ? Material->GetMaterial() : nullptr;
	if (IsValid(BaseMaterial) && BaseMaterial->MaterialDomain != MD_Surface)
	{
		ImGui::TextDisabled("Only surface materials can be shown on a mesh, so this is the default material.");
	}
}

void UTBDebugWindow_Material::DrawInfo(UStreamableRenderAsset* InMesh)
{
	UMaterialInterface* const Material = GetTypedObject<UMaterialInterface>();
	if (!IsValid(Material) || !ImGui::BeginTable("##MaterialInfoTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		return;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

	DrawPreviewMesh();

	UMaterial* const BaseMaterial = Material->GetMaterial();
	if (const UMaterialInstance* const IsMaterialInstance = Cast<UMaterialInstance>(Material))
	{
		FTBDebugWidgetLibrary::DrawDetailsRow("Parent", IsMaterialInstance->Parent, true, bReadObjectOnly);
		FTBDebugWidgetLibrary::DrawDetailsRow("Base Material", BaseMaterial, true, bReadObjectOnly);
	}

	if (IsValid(BaseMaterial))
	{
		FTBDebugWidgetLibrary::DrawDetailsRow("Domain", BaseMaterial->MaterialDomain.GetValue(), true);
	}

	FTBDebugWidgetLibrary::DrawDetailsRow("Blend Mode", Material->GetBlendMode(), true);

	TArray<FString> ShadingModels;
	const FMaterialShadingModelField ShadingModelField = Material->GetShadingModels();
	for (int32 ModelIdx = 0; ModelIdx < MSM_NUM; ++ModelIdx)
	{
		if (ShadingModelField.HasShadingModel(static_cast<EMaterialShadingModel>(ModelIdx)))
		{
			ShadingModels.Add(StaticEnum<EMaterialShadingModel>()->GetDisplayNameTextByValue(ModelIdx).ToString());
		}
	}

	FTBDebugWidgetLibrary::DrawDetailsRow("Shading Model", FString::Join(ShadingModels, TEXT(", ")), true);
	FTBDebugWidgetLibrary::DrawDetailsRow("Two Sided", BOOL_STRING(Material->IsTwoSided()), true);
	if (Material->IsMasked())
	{
		FTBDebugWidgetLibrary::DrawDetailsRow("Opacity Mask Clip Value", FString::Printf(TEXT("%.2f"), Material->GetOpacityMaskClipValue()), true);
	}

	FTBDebugWidgetLibrary::DrawDetailsRow("Physical Material", Material->GetPhysicalMaterial(), true, bReadObjectOnly);

	DrawParameters(Material);
	DrawTextures(Material);

	ImGui::EndTable();
}

void UTBDebugWindow_Material::UpdateMeshComponent(UStreamableRenderAsset* InMesh)
{
	Super::UpdateMeshComponent(InMesh);

	UMaterialInterface* const Material = GetTypedObject<UMaterialInterface>();
	if (!IsValid(Material) || !IsValid(MeshComponent))
	{
		return;
	}

	// Turn off nanite, as it can only show materials that were made for it.
	if (UStaticMeshComponent* const IsStaticMeshComponent = Cast<UStaticMeshComponent>(MeshComponent))
	{
		IsStaticMeshComponent->SetForceDisableNanite(true);
	}
	else if (USkinnedMeshComponent* const IsSkinnedMeshComponent = Cast<USkinnedMeshComponent>(MeshComponent))
	{
		IsSkinnedMeshComponent->SetForceDisableNanite(true);
	}

	for (int32 MaterialIdx = 0; MaterialIdx < MeshComponent->GetNumMaterials(); ++MaterialIdx)
	{
		if (MeshComponent->GetMaterial(MaterialIdx) != Material)
		{
			MeshComponent->SetMaterial(MaterialIdx, Material);
		}
	}
}

void UTBDebugWindow_Material::DrawPreviewMesh()
{
	IMGUI_ID_SCOPE("PreviewMesh");

	FTBDebugWidgetLibrary::BeginDetailsRow("Preview Mesh Type", true);
	ImGui::SetNextItemSpan();
	FTBDebugWidgetLibrary::DrawEnumComboBox(Shape);

	if (Shape != ETBDebugMaterialShape::CustomMesh)
	{
		return;
	}

	FARFilter MeshFilter;
	MeshFilter.bRecursiveClasses = true;
	MeshFilter.ClassPaths.Add(UStaticMesh::StaticClass()->GetClassPathName());
	MeshFilter.ClassPaths.Add(USkeletalMesh::StaticClass()->GetClassPathName());

	FAssetData MeshAsset = IsValid(CustomMesh) ? FAssetData(CustomMesh.Get()) : FAssetData();
	FTBDebugWidgetLibrary::BeginDetailsRow("Custom Mesh Asset", true);
	ImGui::SetNextItemSpan();
	if (FTBDebugWidgetLibrary::DrawAssetComboBox(MeshAsset, MeshFilter))
	{
		CustomMesh = MeshAsset.IsValid() ? Cast<UStreamableRenderAsset>(MeshAsset.GetAsset()) : nullptr;
	}
}

void UTBDebugWindow_Material::DrawTextures(const UMaterialInterface* InMaterial)
{
	TArray<UTexture*> Textures;
	InMaterial->GetUsedTextures(Textures);

	ImGui::TableNextRowFirstColumn();
	const bool bOpen = ImGui::TreeNodeEx("Textures", ImGuiTreeNodeFlags_FramePadding);
	ImGui::TableNextColumn();
	ImGui::TextAligned("%d", Textures.Num());
	if (!bOpen)
	{
		return;
	}

	for (int32 TextureIdx = 0; TextureIdx < Textures.Num(); ++TextureIdx)
	{
		const FString TextureLabel = FString::Printf(TEXT("[%i]"), TextureIdx);
		FTBDebugWidgetLibrary::DrawDetailsRow(TCHAR_TO_UTF8(*TextureLabel), Textures[TextureIdx], true, bReadObjectOnly);
	}

	ImGui::TreePop();
}

void UTBDebugWindow_Material::DrawParameters(UMaterialInterface* InMaterial)
{
	// Only material instances can be changed, as the values of a material are compiled into its shaders.
	const bool bCanChange = InMaterial->IsA<UMaterialInstanceDynamic>() || (GIsEditor && InMaterial->IsA<UMaterialInstanceConstant>());
	const bool bReadOnly = bReadObjectOnly || !bCanChange;

	auto DrawParameterTree = [] (const char* InLabel, const TArray<FMaterialParameterInfo>& InParameters, const TFunctionRef<void(const FMaterialParameterInfo&)>& InDrawValue)
	{
		if (InParameters.IsEmpty())
		{
			return;
		}

		ImGui::TableNextRowFirstColumn();
		const bool bOpen = ImGui::TreeNodeEx(InLabel, ImGuiTreeNodeFlags_FramePadding | ImGuiTreeNodeFlags_DefaultOpen);
		ImGui::TableNextColumn();
		ImGui::TextAligned("%d", InParameters.Num());
		if (!bOpen)
		{
			return;
		}

		for (int32 ParameterIdx = 0; ParameterIdx < InParameters.Num(); ++ParameterIdx)
		{
			IMGUI_ID_SCOPE(ParameterIdx);
			FTBDebugWidgetLibrary::BeginDetailsRow(TCHAR_TO_UTF8(*InParameters[ParameterIdx].Name.ToString()), true);
			ImGui::SetNextItemSpan();
			InDrawValue(InParameters[ParameterIdx]);
		}

		ImGui::TreePop();
	};

	TArray<FGuid> ParameterIDs;
	TArray<FMaterialParameterInfo> Parameters;
	InMaterial->GetAllScalarParameterInfo(Parameters, ParameterIDs);
	DrawParameterTree("Scalar Parameters", Parameters, [InMaterial, bReadOnly] (const FMaterialParameterInfo& InParameter)
	{
		float Value = 0.0f;
		InMaterial->GetScalarParameterValue(InParameter, Value);

		IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);
		if (ImGui::DragFloat("##ScalarValue", &Value, 0.01f) && !bReadOnly)
		{
			SetParameterValue(InMaterial, InParameter, Value);
		}
	});

	Parameters.Empty();
	ParameterIDs.Empty();
	InMaterial->GetAllVectorParameterInfo(Parameters, ParameterIDs);
	DrawParameterTree("Vector Parameters", Parameters, [InMaterial, bReadOnly] (const FMaterialParameterInfo& InParameter)
	{
		FLinearColor Value = FLinearColor::Black;
		InMaterial->GetVectorParameterValue(InParameter, Value);
		if (FTBDebugWidgetLibrary::DrawLinearColor(Value, bReadOnly) && !bReadOnly)
		{
			SetParameterValue(InMaterial, InParameter, Value);
		}
	});

	Parameters.Empty();
	ParameterIDs.Empty();
	InMaterial->GetAllTextureParameterInfo(Parameters, ParameterIDs);
	DrawParameterTree("Texture Parameters", Parameters, [InMaterial, bReadOnly] (const FMaterialParameterInfo& InParameter)
	{
		UTexture* Texture = nullptr;
		InMaterial->GetTextureParameterValue(InParameter, Texture);

		UObject* TextureObject = Texture;
		if (FTBDebugWidgetLibrary::DrawObject(TextureObject, UTexture::StaticClass(), bReadOnly))
		{
			SetParameterValue(InMaterial, InParameter, Cast<UTexture>(TextureObject));
		}
	});
}

void UTBDebugWindow_Material::SetParameterValue(UMaterialInterface* InMaterial, const FMaterialParameterInfo& InParameter, const FMaterialParameterValue& InValue)
{
	if (UMaterialInstanceDynamic* const IsDynamicInstance = Cast<UMaterialInstanceDynamic>(InMaterial))
	{
		switch (InValue.Type)
		{
			case EMaterialParameterType::Scalar:
			{
				IsDynamicInstance->SetScalarParameterValueByInfo(InParameter, InValue.AsScalar());
				break;
			}
			case EMaterialParameterType::Vector:
			{
				IsDynamicInstance->SetVectorParameterValueByInfo(InParameter, InValue.AsLinearColor());
				break;
			}
			case EMaterialParameterType::Texture:
			{
				IsDynamicInstance->SetTextureParameterValueByInfo(InParameter, InValue.Texture);
				break;
			}
			default: break;
		}

		return;
	}

#if WITH_EDITOR
	UMaterialInstanceConstant* const ConstantInstance = Cast<UMaterialInstanceConstant>(InMaterial);
	if (!GIsEditor || !IsValid(ConstantInstance))
	{
		return;
	}

	switch (InValue.Type)
	{
		case EMaterialParameterType::Scalar:
		{
			ConstantInstance->SetScalarParameterValueEditorOnly(InParameter, InValue.AsScalar());
			break;
		}
		case EMaterialParameterType::Vector:
		{
			ConstantInstance->SetVectorParameterValueEditorOnly(InParameter, InValue.AsLinearColor());
			break;
		}
		case EMaterialParameterType::Texture:
		{
			ConstantInstance->SetTextureParameterValueEditorOnly(InParameter, InValue.Texture);
			break;
		}
		default: break;
	}

	// Update any instances that were made from this one. (e.g. dynamic instances on components)
	ConstantInstance->PostEditChange();
#endif
}

UStaticMesh* UTBDebugWindow_Material::CreateTorus()
{
	constexpr int32 NumSegments = 64;
	constexpr int32 NumSides = 32;
	constexpr float RingRadius = 35.0f;
	constexpr float TubeRadius = 15.0f;
	const FName SlotName = "Torus";

	FMeshDescription MeshDescription;
	FStaticMeshAttributes Attributes(MeshDescription);
	Attributes.Register();

	TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
	TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
	TVertexInstanceAttributesRef<FVector3f> Tangents = Attributes.GetVertexInstanceTangents();
	TVertexInstanceAttributesRef<float> BinormalSigns = Attributes.GetVertexInstanceBinormalSigns();
	TVertexInstanceAttributesRef<FVector2f> UVs = Attributes.GetVertexInstanceUVs();

	const FPolygonGroupID PolygonGroup = MeshDescription.CreatePolygonGroup();
	Attributes.GetPolygonGroupMaterialSlotNames()[PolygonGroup] = SlotName;

	// Add one extra segment and side, as the UVs need to start again where the ends meet.
	TArray<FVertexInstanceID> Corners;
	for (int32 SegmentIdx = 0; SegmentIdx <= NumSegments; ++SegmentIdx)
	{
		const float SegmentAngle = UE_TWO_PI * SegmentIdx / NumSegments;
		const FVector3f Outward(FMath::Cos(SegmentAngle), FMath::Sin(SegmentAngle), 0.0f);

		for (int32 SideIdx = 0; SideIdx <= NumSides; ++SideIdx)
		{
			const float SideAngle = UE_TWO_PI * SideIdx / NumSides;
			const FVector3f Normal = Outward * FMath::Cos(SideAngle) + FVector3f::UpVector * FMath::Sin(SideAngle);

			const FVertexID Vertex = MeshDescription.CreateVertex();
			Positions[Vertex] = Outward * RingRadius + Normal * TubeRadius;

			// The ring is about twice as long as the tube, so repeat the texture to stop it from stretching.
			const FVertexInstanceID Corner = MeshDescription.CreateVertexInstance(Vertex);
			Normals[Corner] = Normal;
			Tangents[Corner] = FVector3f(-Outward.Y, Outward.X, 0.0f);
			BinormalSigns[Corner] = 1.0f;
			UVs.Set(Corner, 0, FVector2f(2.0f * SegmentIdx / NumSegments, static_cast<float>(SideIdx) / NumSides));
			Corners.Add(Corner);
		}
	}

	for (int32 SegmentIdx = 0; SegmentIdx < NumSegments; ++SegmentIdx)
	{
		for (int32 SideIdx = 0; SideIdx < NumSides; ++SideIdx)
		{
			const int32 CornerIdx = SegmentIdx * (NumSides + 1) + SideIdx;
			const FVertexInstanceID Corner = Corners[CornerIdx];
			const FVertexInstanceID NextSide = Corners[CornerIdx + 1];
			const FVertexInstanceID NextSegment = Corners[CornerIdx + NumSides + 1];
			const FVertexInstanceID Opposite = Corners[CornerIdx + NumSides + 2];

			MeshDescription.CreateTriangle(PolygonGroup, { Corner, NextSide, NextSegment });
			MeshDescription.CreateTriangle(PolygonGroup, { Opposite, NextSegment, NextSide });
		}
	}

	UStaticMesh* const Torus = NewObject<UStaticMesh>(GetTransientPackage(), NAME_None, RF_Transient);
	Torus->SetStaticMaterials({ FStaticMaterial(nullptr, SlotName) });

	// Only fast builds work outside of the editor.
	UStaticMesh::FBuildMeshDescriptionsParams BuildParams;
	BuildParams.bFastBuild = true;
	BuildParams.bCommitMeshDescription = false;
	BuildParams.bMarkPackageDirty = false;
	Torus->BuildFromMeshDescriptions({ &MeshDescription }, BuildParams);
	return Torus;
}
