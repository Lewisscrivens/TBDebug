// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/Core/TBDebugWindow_Mesh.h"

#include "TBDebugWindow_Animation.generated.h"

class UAnimSequenceBase;
class USkeletalMesh;

/// @brief Object window for animation sequences, montages and composites, with a 3D view of a mesh playing the animation.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Animation : public UTBDebugWindow_Mesh
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow_Object Override
	virtual void SetObject(UObject* InObject, bool bReadOnly = false) override;
	virtual UClass* GetObjectClassType() const override;
	/// End UTBDebugWindow_Object Override

protected:

	/// Begin UTBDebugWindow_Mesh Override
	virtual UStreamableRenderAsset* GetViewMesh() override;
	virtual void DrawView(UStreamableRenderAsset* InMesh) override;
	virtual void DrawInfo(UStreamableRenderAsset* InMesh) override;
	virtual USkinnedMeshComponent* MakeSkinnedMeshComponent(USkinnedAsset* InMesh) override;
	virtual void UpdateMeshComponent(UStreamableRenderAsset* InMesh) override;
	/// End UTBDebugWindow_Mesh Override

	/// @brief Find a mesh to play an animation on.
	/// @returns Null if there is no mesh that uses the skeleton of the animation.
	static USkeletalMesh* FindPreviewMesh(const UAnimSequenceBase* InAnimation);

	/// @brief Draw the play, restart and loop controls with the progress bar, and move the animation along while it plays.
	void DrawPlaybackControls(const UAnimSequenceBase* InAnimation);

	/// Mesh the animation is played on.
	UPROPERTY(Transient)
	TObjectPtr<USkeletalMesh> PreviewMesh = nullptr;

	/// How far through the animation the view is in seconds.
	float AnimationTime = 0.0f;

	bool bPlaying = true;
	bool bLoop = true;
};
