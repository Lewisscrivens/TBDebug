// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/Core/TBDebugWindow_Object.h"

#include "TBDebugWindow_Mesh.generated.h"

class FPreviewScene;
class UMaterialInterface;
class UMeshComponent;
class USceneCaptureComponent2D;
class USkinnedAsset;
class USkinnedMeshComponent;
class UStreamableRenderAsset;
class UTextureRenderTarget2D;

struct FReferenceSkeleton;

/// @brief Base object window for meshes and components that have one, which adds a tab with a 3D view of the mesh.
/// @note The view has a scene of its own, which is created the first time the tab is drawn.
UCLASS(Abstract)
class TBDEBUG_API UTBDebugWindow_Mesh : public UTBDebugWindow_Object
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow_Object Override
	virtual void DrawWindowTabs() override;
	/// End UTBDebugWindow_Object Override

protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowRemoved() override;
	/// End UTBDebugWindow Override

	/// @brief Get the static or skeletal mesh of an object.
	/// @returns Null if the object is not a mesh or a component that has one.
	static UStreamableRenderAsset* FindMesh(UObject* InObject);

	/// @brief Set the material in a slot of a mesh. This changes it for everything that uses the mesh.
	static void SetMeshMaterial(UStreamableRenderAsset* InMesh, int32 InSlotIndex, UMaterialInterface* InMaterial);

	/// @brief Get the mesh to show in the view.
	/// @returns Null if there is no mesh to show.
	virtual UStreamableRenderAsset* GetViewMesh();

	/// @brief Draw the 3D view with the info of the mesh under it.
	void DrawViewTab(UStreamableRenderAsset* InMesh);

	/// @brief Draw the view's options and the mesh, filling the space left.
	virtual void DrawView(UStreamableRenderAsset* InMesh);

	/// @brief Draw the buttons above the view.
	virtual void DrawViewOptions(UStreamableRenderAsset* InMesh);

	/// @brief Draw the table of details about the mesh.
	virtual void DrawInfo(UStreamableRenderAsset* InMesh);

	/// @brief Draw the mesh of a component as a row, where another one can be picked.
	void DrawComponentMesh(UMeshComponent* InComponent, UStreamableRenderAsset* InMesh);

	/// @brief Draw the material in each slot of the mesh as rows under a tree node, where another one can be picked.
	void DrawMaterials(UStreamableRenderAsset* InMesh);

	/// @brief Draw a skeleton's bones as rows under a tree node.
	static void DrawBones(const FReferenceSkeleton& InSkeleton);

	/// @brief Draw a bone with the bones attached to it.
	static void DrawBone_Recursive(const FReferenceSkeleton& InSkeleton, int32 InBoneIndex);

	/// @brief Create the scene with its lights and the camera that captures it.
	void CreateScene();

	/// @brief Destroy the scene along with everything in it.
	void DestroyScene();

	/// @brief Create the component that shows the mesh in the scene, replacing the last one.
	void CreateMeshComponent(UStreamableRenderAsset* InMesh);

	/// @brief Make the component that shows a skeletal mesh, before it is added to the scene.
	virtual USkinnedMeshComponent* MakeSkinnedMeshComponent(USkinnedAsset* InMesh);

	/// @brief Match the mesh, materials and pose of the object this window is for.
	virtual void UpdateMeshComponent(UStreamableRenderAsset* InMesh);

	/// @brief Place the camera, far enough away for the whole mesh to fit at the default zoom.
	void UpdateCamera(const UStreamableRenderAsset* InMesh, const FIntPoint& InViewSize);

	/// @brief Show the mesh as wireframe or lit, with or without its bones and collision.
	void UpdateViewMode();

	/// @brief Reset the camera to where it started.
	void ResetCamera();

	/// Scene the mesh is shown in, which has a world of its own.
	TSharedPtr<FPreviewScene> PreviewScene = nullptr;

	/// Copy of the mesh in the scene.
	UPROPERTY(Transient)
	TObjectPtr<UMeshComponent> MeshComponent = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USceneCaptureComponent2D> CaptureComponent = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget = nullptr;

	/// Angle the camera looks at the mesh from.
	FRotator CameraRotation = FRotator::ZeroRotator;

	/// How far the camera has been moved from the center of the mesh.
	FVector CameraOffset = FVector::ZeroVector;

	/// Distance from the camera to what it orbits.
	float CameraDistance = 0.0f;

	/// How far the view is zoomed in, where the whole mesh fits at 1.
	float Zoom = 1.0f;

	/// Zoom that the camera starts at and is reset to.
	float DefaultZoom = 1.0f;

	/// Share of the height given to the info under the view.
	float InfoHeightRatio = 0.35f;

	bool bWireframe = false;
	bool bDrawBones = false;
	bool bDrawCollision = false;
};

/// @brief Object window for static meshes.
UCLASS()
class TBDEBUG_API UTBDebugWindow_StaticMesh : public UTBDebugWindow_Mesh
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow_Object Override
	virtual UClass* GetObjectClassType() const override;
	/// End UTBDebugWindow_Object Override
};

/// @brief Object window for skeletal meshes.
UCLASS()
class TBDEBUG_API UTBDebugWindow_SkeletalMesh : public UTBDebugWindow_Mesh
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow_Object Override
	virtual UClass* GetObjectClassType() const override;
	/// End UTBDebugWindow_Object Override
};

/// @brief Object window for static mesh components.
UCLASS()
class TBDEBUG_API UTBDebugWindow_StaticMeshComponent : public UTBDebugWindow_Mesh
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow_Object Override
	virtual UClass* GetObjectClassType() const override;
	/// End UTBDebugWindow_Object Override
};

/// @brief Object window for skeletal mesh components.
UCLASS()
class TBDEBUG_API UTBDebugWindow_SkeletalMeshComponent : public UTBDebugWindow_Mesh
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow_Object Override
	virtual UClass* GetObjectClassType() const override;
	/// End UTBDebugWindow_Object Override
};
