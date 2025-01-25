// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

class UWorld;
class UPrimitiveComponent;

struct DEBUGTOOLBOX_API FTBDebugDrawParams
{
	/// Color of the debug element.
	FColor Color = FColor::Red;

	/// Draw with persistent lines?
	bool bPersistent = false;

	/// Time in seconds for the debug to last. Leave as -1.0f for it to last until next frame.
	float LifeTime = -1.0f;

	/// Thickness of any debug lines drawn.
	float Thickness = 0.5f;

	/// Screen-space depth priority.
	uint8 DepthPriority = 0;

	/// Optional on screen debug text to draw.
	TOptional<FString> ContextString = {};

	/// Debug text color.
	FColor ContextStringColor = FColor::Red;

	/// Debug text size.
	float ContextStringSize = 1.0f;
};

struct DEBUGTOOLBOX_API FTBDebugDrawTraceParams : public FTBDebugDrawParams
{
	/// Color of the hit trace point/shape
	FColor HitColor = FColor::Green;

	/// Color of the impact point.
	FColor ImpactPointColor = FColor::Blue;
	
	/// Draw trace direction arrows and start trace location?
	/// If false the only thing drawn will be the hit location debug info.
	bool bDrawTrace = true;
	
	/// Should draw impact point?
	bool bDrawImpactPoint = true;

	/// Should draw impact point?
	bool bDrawImpactNormal = true;
};

enum class ETBDebugAxis : uint8
{
	Forward,
	Right,
	Up,
	All
};

class DEBUGTOOLBOX_API UTBDebugDrawLibrary
{
	
public:

	// TODO: VISUAL LOGGER DRAW FUNCTIONS TO MATCH THESE.
	// TODO: Option to replicated these draw functions.
	// TODO: Arrow function.
	
#if ENABLE_DRAW_DEBUG
	/// @brief Draw a line between two points.
	static void DrawLine(UWorld* World, const FVector& Start, const FVector& End, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a 2D circle in world-space.
	static void DrawCircle(UWorld* World, const FVector& Location, const FVector& UpAxis, float Radius, int32 Segments = 24.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw sweep trace result.
	static void DrawSweepTrace(UWorld* World, const FHitResult& HitResult, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation = FQuat::Identity, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw sweep multi trace results.
	static void DrawSweepTraceMulti(UWorld* World, const TArray<FHitResult>& HitResults, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation = FQuat::Identity, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());
	
	/// @brief Draw a wire box.
	static void DrawWireBox(UWorld* World, const FVector& Location, const FVector& Extent, const FQuat& Rotation = FQuat::Identity, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a solid box.
	static void DrawSolidBox(UWorld* World, const FVector& Location, const FVector& Extent, const FQuat& Rotation = FQuat::Identity, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a sphere.
	static void DrawWireSphere(UWorld* World, const FVector& Location, const FQuat& Rotation = FQuat::Identity, float Radius = 5.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a sphere.
	static void DrawSphere(UWorld* World, const FVector& Location, const FQuat& Rotation = FQuat::Identity, float Radius = 5.0f, float Segments = 24.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a capsule.
	static void DrawCapsule(UWorld* World, const FVector& Location, const FQuat& Rotation = FQuat::Identity, float HalfHeight = 88.0f, float Radius = 32.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw line trace result.
	static void DrawLineTrace(UWorld* World, const FHitResult& HitResult, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw line trace multi results.
	static void DrawLineTraceMulti(UWorld* World, const TArray<FHitResult>& HitResults, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw a hit result.
	static void DrawHitResult(UWorld* World, const FHitResult& HitResult, bool bDrawTrace = true,  bool bDrawComponent = true, bool bDrawOwnersName = false, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw hit results.
	static void DrawHitResults(UWorld* World, const TArray<FHitResult>& HitResults, bool bDrawTraces = true,  bool bDrawComponents = true, bool bDrawOwnerNames = false, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());
	
	/// @brief Draw debug info from an overlap result.
	static void DrawOverlap(UWorld* World, const FOverlapResult& OverlapResult, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw debug info from an overlap results.
	static void DrawOverlaps(UWorld* World, const TArray<FOverlapResult>& OverlapResults, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a shape that best represents the given primitive component.
	static void DrawPrimitiveComponent(UWorld* World, const UPrimitiveComponent* PrimitiveComponent, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a collision shape.
	static void DrawCollisionShape(UWorld* World, const FVector& Location, const FQuat& Rotation, const FCollisionShape& CollisionShape, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a plane made up of lines.
	static void DrawWirePlane(UWorld* World, const FVector& Location, const FQuat& Rotation, float Size, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawWirePlane(UWorld* World, const FVector& Location, const FQuat& Rotation, FVector2D Size, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a solid plane.
	static void DrawSolidPlane(UWorld* World, const FVector& Location, const FQuat& Rotation, float Size, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawSolidPlane(UWorld* World, const FVector& Location, const FQuat& Rotation, FVector2D Size, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a perspective camera's view frustem.
	static void DrawPerspectiveFrustem(UWorld* World, const FVector& Location, const FQuat& Rotation, float NearPlane, float FarPlane, float FOV, float AspectRatio, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw an orthographic camera's view frustem.
	static void DrawOrthographicFrustum(UWorld* World, const FVector& Location, const FQuat& Rotation, float NearPlane, float FarPlane, float FOV, float AspectRatio, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw an axis from the given location and rotation.
	/// @note Color is ignored in DebugDrawParams and default axis color's are used.
	static void DrawAxis(UWorld* World, const FVector& Location, const FQuat& Rotation, const ETBDebugAxis Axis, float Size = 5.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw an axis from the given location and rotation as an arrow.
	/// @note Color is ignored in DebugDrawParams and default axis color's are used.
	static void DrawAxisAsArrow(UWorld* World, const FVector& Location, const FQuat& Rotation, const ETBDebugAxis Axis, float Size = 5.0f, float ArrowHeadSize = 1.5f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a debug arrow.
	static void DrawArrow(UWorld* World, const FVector& Location, const FQuat& Rotation, float Length = 5.0f, float ArrowHeadSize = 1.5f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a debug arrow via a start and end location
	static void DrawArrow(UWorld* World, const FVector& Start, const FVector& End, float ArrowHeadSize, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a debug string.
	static void DrawText(UWorld* World, const FVector& Location, const FString& Text, const FColor& Color = FColor::Red, float LifeTime = 0.0f, float Size = 1.0f, bool bShadow = false);
	
#elif !defined(SHIPPING_DRAW_DEBUG_ERROR) || !SHIPPING_DRAW_DEBUG_ERROR
	static void DrawLine(UWorld* World, const FVector& Start, const FVector& End, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawCircle(UWorld* World, const FVector& Location, const FVector& UpAxis, float Radius, int32 Segments = 24.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawSweepTrace(UWorld* World, const FHitResult& HitResult, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation = FQuat::Identity, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());
	static void DrawSweepTraceMulti(UWorld* World, const TArray<FHitResult>& HitResults, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation = FQuat::Identity, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());
	static void DrawWireBox(UWorld* World, const FVector& Location, const FVector& Extent, const FQuat& Rotation = FQuat::Identity, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawSolidBox(UWorld* World, const FVector& Location, const FVector& Extent, const FQuat& Rotation = FQuat::Identity, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawWireSphere(UWorld* World, const FVector& Location, const FQuat& Rotation = FQuat::Identity, float Radius = 5.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawSphere(UWorld* World, const FVector& Location, const FQuat& Rotation = FQuat::Identity, float Radius = 5.0f, float Segments = 24.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawCapsule(UWorld* World, const FVector& Location, const FQuat& Rotation = FQuat::Identity, float HalfHeight = 88.0f, float Radius = 32.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawLineTrace(UWorld* World, const FHitResult& HitResult, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());
	static void DrawLineTraceMulti(UWorld* World, const TArray<FHitResult>& HitResults, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());
	static void DrawHitResult(UWorld* World, const FHitResult& HitResult, bool bDrawTrace = true,  bool bDrawComponent = true, bool bDrawOwnersName = false, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());
	static void DrawHitResults(UWorld* World, const TArray<FHitResult>& HitResults, bool bDrawTraces = true,  bool bDrawComponents = true, bool bDrawOwnerNames = false, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());
	static void DrawOverlap(UWorld* World, const FOverlapResult& OverlapResult, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawOverlaps(UWorld* World, const TArray<FOverlapResult>& OverlapResults, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawPrimitiveComponent(UWorld* World, const UPrimitiveComponent* PrimitiveComponent, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawCollisionShape(UWorld* World, const FVector& Location, const FQuat& Rotation, const FCollisionShape& CollisionShape, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawWirePlane(UWorld* World, const FVector& Location, const FQuat& Rotation, float Size, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawWirePlane(UWorld* World, const FVector& Location, const FQuat& Rotation, FVector2D Size, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawSolidPlane(UWorld* World, const FVector& Location, const FQuat& Rotation, float Size, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawSolidPlane(UWorld* World, const FVector& Location, const FQuat& Rotation, FVector2D Size, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawPerspectiveFrustem(UWorld* World, const FVector& Location, const FQuat& Rotation, float NearPlane, float FarPlane, float FOV, float AspectRatio, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawOrthographicFrustum(UWorld* World, const FVector& Location, const FQuat& Rotation, float NearPlane, float FarPlane, float FOV, float AspectRatio, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawAxis(UWorld* World, const FVector& Location, const FQuat& Rotation, const ETBDebugAxis Axis, float Size = 5.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawAxisAsArrow(UWorld* World, const FVector& Location, const FQuat& Rotation, const ETBDebugAxis Axis, float Size = 5.0f, float ArrowHeadSize = 1.5f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawArrow(UWorld* World, const FVector& Location, const FQuat& Rotation, float Length = 5.0f, float ArrowHeadSize = 1.5f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawArrow(UWorld* World, const FVector& Start, const FVector& End, float ArrowHeadSize, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawText(UWorld* World, const FVector& Location, const FString& Text, const FColor& Color = FColor::Red, float LifeTime = 0.0f, float Size = 1.0f, bool bShadow = false);
#endif
};