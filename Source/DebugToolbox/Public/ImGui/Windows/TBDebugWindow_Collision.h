// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "ImGui/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Collision.generated.h"

/// @brief Debug Window that allows collision query debugging of anything around the player
/// or what they are looking at.
UCLASS()
class DEBUGTOOLBOX_API UTBDebugWindow_Collision : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Collision();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

private:

	void DrawInfoTab();
	void DrawQueryTab();

	/// @brief Draws hit result out in a table view.
	void DrawHitResult(const FHitResult& HitResult);

	/// @brief Draws overlap result out in a table view.
	void DrawOverlapResult(const FOverlapResult& OverlapResult);

#pragma region Trace

	ECollisionChannel TraceChannel = ECollisionChannel::ECC_Visibility;
	float TraceDistance = 5000.0f;
	bool bDrawHitNormal = true;
	bool bTraceComplex = true;

#pragma endregion

#pragma region Query

	ECollisionChannel QueryChannel = ECollisionChannel::ECC_Visibility;
	float QueryRadius = 250.0f;
	bool bDrawQuery = true;
	bool bDrawOverlappedActorBounds = true;

#pragma endregion
};