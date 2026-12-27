// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/Core/TBDebugWindow_Mesh.h"

#include "TBDebugWindow_Material.generated.h"

class UMaterialInterface;
class UStaticMesh;

struct FMaterialParameterInfo;
struct FMaterialParameterValue;

/// @brief The mesh a material is shown on.
UENUM()
enum class ETBDebugMaterialShape : uint8
{
	Sphere,
	Cube,
	Plane,
	Torus,
	CustomMesh
};

/// @brief Object window for materials, with a 3D view of the material on a mesh and the details of the material under it.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Material : public UTBDebugWindow_Mesh
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Material();

	/// Begin UTBDebugWindow_Object Override
	virtual UClass* GetObjectClassType() const override;
	/// End UTBDebugWindow_Object Override

protected:

	/// Begin UTBDebugWindow_Mesh Override
	virtual UStreamableRenderAsset* GetViewMesh() override;
	virtual void DrawViewOptions(UStreamableRenderAsset* InMesh) override;
	virtual void DrawInfo(UStreamableRenderAsset* InMesh) override;
	virtual void UpdateMeshComponent(UStreamableRenderAsset* InMesh) override;
	/// End UTBDebugWindow_Mesh Override

	/// @brief Draw the options for what the material is shown on as rows.
	void DrawPreviewMesh();

	/// @brief Draw the textures the material samples as rows under a tree node.
	void DrawTextures(const UMaterialInterface* InMaterial);

	/// @brief Draw the parameters of the material as rows under tree nodes, where an instance can have them changed.
	void DrawParameters(UMaterialInterface* InMaterial);

	/// @brief Set a scalar, vector or texture parameter of a material instance.
	/// @note Instances that are assets can only be changed in the editor, and are not saved by this.
	static void SetParameterValue(UMaterialInterface* InMaterial, const FMaterialParameterInfo& InParameter, const FMaterialParameterValue& InValue);

	/// @brief Build a torus, as the engine does not come with one.
	static UStaticMesh* CreateTorus();

	/// Cached mesh for each shape. Null if the mesh does not exist in this build.
	UPROPERTY(Transient)
	TMap<ETBDebugMaterialShape, TObjectPtr<UStaticMesh>> ShapeMeshes;

	/// Static or skeletal mesh picked to show the material on in place of a shape.
	UPROPERTY(Transient)
	TObjectPtr<UStreamableRenderAsset> CustomMesh = nullptr;

	ETBDebugMaterialShape Shape = ETBDebugMaterialShape::Sphere;
};
