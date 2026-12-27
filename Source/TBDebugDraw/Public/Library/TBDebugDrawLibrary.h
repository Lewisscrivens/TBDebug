// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Kismet/BlueprintFunctionLibrary.h>
#include <CollisionShape.h>
#include <Logging/LogCategory.h>
#include <Logging/LogVerbosity.h>

#if ENABLE_VISUAL_LOG
#include <VisualLogger/VisualLogger.h>
#endif

#include "TBDebugDrawLibrary.generated.h"

/// 1 in builds with debug drawing, which is all of them except Shipping.
/// @note The engine's ENABLE_DRAW_DEBUG is also 0 in Test.
#ifndef WITH_TB_DEBUG_DRAW
#define WITH_TB_DEBUG_DRAW (!UE_BUILD_SHIPPING || WITH_EDITOR)
#endif

class UWorld;
class UObject;
class UPrimitiveComponent;
class USkeletalMeshComponent;

struct FKAggregateGeom;

USTRUCT(BlueprintType)
struct TBDEBUGDRAW_API FTBDebugDrawParams
{
	GENERATED_BODY()
	
	/// Color of the debug element.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FLinearColor Color = FLinearColor::Red;

	/// Draw with persistent lines?
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bPersistent = false;

	/// Time in seconds for the debug to last. Leave as -1.0f for it to last until the next frame.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float LifeTime = -1.0f;

	/// Thickness of any debug lines drawn, in world units.
	/// @note Lines are always at least one pixel wide, so that they can be seen from far away.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float Thickness = 0.5f;

	/// Draw on top of the world, so it can be seen through walls.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bForeground = false;

	/// Optional on-screen debug text to draw.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TOptional<FString> ContextString = {};

	/// Debug text color.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FLinearColor ContextStringColor = FLinearColor::White;

	/// Debug text size.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float ContextStringSize = 1.0f;

	/// Defaulted draw params.
	static FTBDebugDrawParams DefaultParams;
};

USTRUCT(BlueprintType)
struct TBDEBUGDRAW_API FTBDebugDrawTraceParams : public FTBDebugDrawParams
{
	GENERATED_BODY()
	
	/// Color of the hit trace point/shape
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FLinearColor HitColor = FLinearColor::Green;

	/// Color of the impact point.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FLinearColor ImpactPointColor = FLinearColor::Blue;
	
	/// Draw trace direction arrows and start trace location?
	/// If false, the only thing drawn will be the hit location debug info.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bDrawTrace = true;
	
	/// Should draw impact point?
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bDrawImpactPoint = true;

	/// Should draw impact point?
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bDrawImpactNormal = true;

	/// Defaulted trace params.
	static FTBDebugDrawTraceParams DefaultTraceParams;

	/// Trace params with draw impact normal and point disabled.
	static FTBDebugDrawTraceParams TraceOnly;
};

USTRUCT(BlueprintType)
struct TBDEBUGDRAW_API FTBVisualLogTraceParams
{
	GENERATED_BODY()
	
	/// Color of the hit trace point/shape
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FLinearColor TraceColor = FLinearColor::Red;
	
	/// Color of the hit trace point/shape
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FLinearColor HitColor = FLinearColor::Green;

	/// Color of the log message drawn in world-space.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FLinearColor LogColor = FLinearColor::Red;

	/// Color of the impact point.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FLinearColor ImpactPointColor = FLinearColor::Blue;

	/// Should draw impact point?
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bDrawImpactPoint = true;

	/// Should draw impact point?
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bDrawImpactNormal = true;

	/// Thickness of the debug lines.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float Thickness = 1.0f;

	/// Defaulted trace params.
	static FTBVisualLogTraceParams DefaultTraceParams;

	/// Trace params with draw impact normal and point disabled.
	static FTBVisualLogTraceParams TraceOnly;
};

USTRUCT(BlueprintType)
struct TBDEBUGDRAW_API FTBDebugDrawSkeletalMeshParams : public FTBDebugDrawParams
{
	GENERATED_BODY()

	/// Color to draw the sockets.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FLinearColor SocketColor = FLinearColor::Green;

	/// Color to draw the collision shapes.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FLinearColor ShapeColor = FLinearColor::Blue;
	
	/// Should draw the bones of the skeletal mesh.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bDrawBones = true;

	/// Should draw the sockets of the skeletal mesh.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bDrawSockets = true;

	/// Should draw the body instances for each bone on the skeletal mesh.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bDrawShapes = true;

	/// Are these draw params valid?
	bool IsValid() const;
};

/// @brief Wrapper for log categories so we can pass either a name of the log
/// category for the vlogging functions.
USTRUCT(BlueprintType)
struct TBDEBUGDRAW_API FTBVisualLogCategory
{
	GENERATED_BODY()
	
	FTBVisualLogCategory() = default;
	FTBVisualLogCategory(const FName InLogCategoryName)
		: LogCategoryName(InLogCategoryName)
	{}
	
	FTBVisualLogCategory(const FLogCategoryBase& InLogCategory)
		: LogCategoryName(InLogCategory.GetCategoryName())
	{}

	/// The visual logging category to log to.
	UPROPERTY(EditDefaultsOnly)
	FName LogCategoryName = NAME_None;
};

/// @brief The axes that can be drawn.
UENUM(BlueprintType)
enum class ETBDebugAxis : uint8
{
	Forward,
	Right,
	Up,
	All
};

/// Visual logging extra functions for drawing traces, components, shapes, etc. with ease.

#if ENABLE_VISUAL_LOG
#define UE_VLOG_LINETRACE(LogOwner, Category, Verbosity, HitResult, TraceParams, Format, ...) if(FVisualLogger::IsRecording()) FTBDebugDrawLibrary::VLogLineTrace(LogOwner, Category, ELogVerbosity::Verbosity, HitResult, TraceParams, Format, ##__VA_ARGS__)
#define UE_CVLOG_LINETRACE(Condition, LogOwner, Category, Verbosity, HitResult, TraceParams, Format, ...) if(FVisualLogger::IsRecording() && Condition) { UE_VLOG_LINETRACE(LogOwner, Category, Verbosity, HitResult, TraceParams, Format, ##__VA_ARGS__); } 

#define UE_VLOG_LINETRACE_MULTI(LogOwner, Category, Verbosity, HitResults, TraceParams, Format, ...) if(FVisualLogger::IsRecording()) FTBDebugDrawLibrary::VLogLineTraceMulti(LogOwner, Category, ELogVerbosity::Verbosity, HitResults, TraceParams, Format, ##__VA_ARGS__)
#define UE_CVLOG_LINETRACE_MULTI(Condition, LogOwner, Category, Verbosity, HitResults, TraceParams, Format, ...) if(FVisualLogger::IsRecording() && Condition) { UE_VLOG_LINETRACE_MULTI(LogOwner, Category, Verbosity, HitResults, TraceParams, Format, ##__VA_ARGS__); }

#define UE_VLOG_SWEEPTRACE(LogOwner, Category, Verbosity, HitResult, CollisionShape, ShapeRotation, TraceParams, Format, ...) if(FVisualLogger::IsRecording()) FTBDebugDrawLibrary::VLogSweepTrace(LogOwner, Category, ELogVerbosity::Verbosity, HitResult, CollisionShape, ShapeRotation, TraceParams, Format, ##__VA_ARGS__)
#define UE_CVLOG_SWEEPTRACE(Condition, LogOwner, Category, Verbosity, HitResult, CollisionShape, ShapeRotation, TraceParams, Format, ...) if(FVisualLogger::IsRecording() && Condition) { UE_VLOG_SWEEPTRACE(LogOwner, Category, Verbosity, HitResult, CollisionShape, ShapeRotation, TraceParams, Format, ##__VA_ARGS__); } 

#define UE_VLOG_SWEEPTRACE_MULTI(LogOwner, Category, Verbosity, HitResults, CollisionShape, ShapeRotation, TraceParams, Format, ...) if(FVisualLogger::IsRecording()) FTBDebugDrawLibrary::VLogSweepTraceMulti(LogOwner, Category, ELogVerbosity::Verbosity, HitResults, CollisionShape, ShapeRotation, TraceParams, Format, ##__VA_ARGS__)
#define UE_CVLOG_SWEEPTRACE_MULTI(Condition, LogOwner, Category, Verbosity, HitResults, CollisionShape, ShapeRotation, TraceParams, Format, ...) if(FVisualLogger::IsRecording() && Condition) { UE_VLOG_SWEEPTRACE_MULTI(LogOwner, Category, Verbosity, HitResults, CollisionShape, ShapeRotation, TraceParams, Format, ##__VA_ARGS__); }

#define UE_VLOG_WPLANE(LogOwner, Category, Verbosity, Location, Rotation, Size, Color, Format, ...) if(FVisualLogger::IsRecording()) FTBDebugDrawLibrary::VLogWirePlane(LogOwner, Category, ELogVerbosity::Verbosity, Location, Rotation, Size, Color, Format, ##__VA_ARGS__)
#define UE_CVLOG_WPLANE(Condition, LogOwner, Category, Verbosity, Location, Rotation, Size, Color, Format, ...) if(FVisualLogger::IsRecording() && Condition) { UE_VLOG_WPLANE(LogOwner, Category, Verbosity, Location, Rotation, Size, Color, Format, ##__VA_ARGS__); } 

#define UE_VLOG_SHAPE(LogOwner, Category, Verbosity, Location, Rotation, CollisionShape, Color, Format, ...) if(FVisualLogger::IsRecording()) FTBDebugDrawLibrary::VLogCollisionShape(LogOwner, Category, ELogVerbosity::Verbosity, Location, Rotation, CollisionShape, Color, Format, ##__VA_ARGS__)
#define UE_CVLOG_SHAPE(Condition, LogOwner, Category, Verbosity, Location, Rotation, CollisionShape, Color, Format, ...) if(FVisualLogger::IsRecording() && Condition) { UE_VLOG_SHAPE(LogOwner, Category, Verbosity, Location, Rotation, CollisionShape, Color, Format, ##__VA_ARGS__); } 

#define UE_VLOG_PRIMITIVE(LogOwner, Category, Verbosity, PrimitiveComponent, Color, Format, ...) if(FVisualLogger::IsRecording()) FTBDebugDrawLibrary::VLogPrimitiveComponent(LogOwner, Category, ELogVerbosity::Verbosity, PrimitiveComponent, Color, Format, ##__VA_ARGS__)
#define UE_CVLOG_PRIMITIVE(Condition, LogOwner, Category, Verbosity, PrimitiveComponent, Color, Format, ...) if(FVisualLogger::IsRecording() && Condition) { UE_VLOG_PRIMITIVE(LogOwner, Category, Verbosity, PrimitiveComponent, Color, Format, ##__VA_ARGS__); } 

#define UE_VLOG_DISTANCE(LogOwner, Category, Verbosity, Start, End, Color, Format, ...) if(FVisualLogger::IsRecording()) FTBDebugDrawLibrary::VLogDistance(LogOwner, Category, ELogVerbosity::Verbosity, Start, End, Color, Format, ##__VA_ARGS__)
#define UE_CVLOG_DISTANCE(Condition, LogOwner, Category, Verbosity, Start, End, Color, Format, ...) if(FVisualLogger::IsRecording() && Condition) { UE_VLOG_DISTANCE(LogOwner, Category, Verbosity, Start, End, Color, Format, ##__VA_ARGS__); } 
#else
#define UE_VLOG_LINETRACE(LogOwner, Category, Verbosity, HitResult, TraceParams, Format, ...)
#define UE_CVLOG_LINETRACE(Condition, LogOwner, Category, Verbosity, HitResult, TraceParams, Format, ...)

#define UE_VLOG_LINETRACE_MULTI(LogOwner, Category, Verbosity, HitResults, TraceParams, Format, ...)
#define UE_CVLOG_LINETRACE_MULTI(Condition, LogOwner, Category, Verbosity, HitResults, TraceParams, Format, ...)

#define UE_VLOG_SWEEPTRACE(LogOwner, Category, Verbosity, HitResult, CollisionShape, ShapeRotation, TraceParams, Format, ...)
#define UE_CVLOG_SWEEPTRACE(Condition, LogOwner, Category, Verbosity, HitResult, CollisionShape, ShapeRotation, TraceParams, Format, ...)

#define UE_VLOG_SWEEPTRACE_MULTI(LogOwner, Category, Verbosity, HitResults, CollisionShape, ShapeRotation, TraceParams, Format, ...)
#define UE_CVLOG_SWEEPTRACE_MULTI(Condition, LogOwner, Category, Verbosity, HitResults, CollisionShape, ShapeRotation, TraceParams, Format, ...)

#define UE_VLOG_WPLANE(LogOwner, Category, Verbosity, Location, Rotation, Size, Color, Format, ...)
#define UE_CVLOG_WPLANE(Condition, LogOwner, Category, Verbosity, Location, Rotation, Size, Color, Format, ...)

#define UE_VLOG_SHAPE(LogOwner, Category, Verbosity, Location, Rotation, CollisionShape, Color, Format, ...)
#define UE_CVLOG_SHAPE(Condition, LogOwner, Category, Verbosity, Location, Rotation, CollisionShape, Color, Format, ...)

#define UE_VLOG_PRIMITIVE(LogOwner, Category, Verbosity, PrimitiveComponent, Color, Format, ...)
#define UE_CVLOG_PRIMITIVE(Condition, LogOwner, Category, Verbosity, PrimitiveComponent, Color, Format, ...)

#define UE_VLOG_DISTANCE(LogOwner, Category, Verbosity, Start, End, Color, Format, ...)
#define UE_CVLOG_DISTANCE(Condition, LogOwner, Category, Verbosity, Start, End, Color, Format, ...)
#endif

/// @brief Library containing extra draw functions for world-space debug drawing and visual logging.
class TBDEBUGDRAW_API FTBDebugDrawLibrary
{
	
public:

	/// @brief Draw a debug line between two points.
	/// @param World Which world to draw the debug line in.
	/// @param Start Start point in world-space for the line.
	/// @param End End point in world-space for the line.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn offset 10 units above the start of the line.
	static void DrawLine(const UWorld* World, const FVector& Start, const FVector& End, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a line between two points and show the distance as text above the start of the line.
	/// @param World Which world to draw the debug line in.
	/// @param Start Start point in world-space for the line.
	/// @param End End point in world-space for the line.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be combined with the distance value.
	static void DrawDistance(const UWorld* World, const FVector& Start, const FVector& End, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a 2D circle in world-space.
	/// @param World Which world to draw the debug 2D circle in.
	/// @param Location center point of the circle in world-space.
	/// @param ForwardVector Forward direction of the circle in world-space.
	/// @param Radius Radius of the circle.
	/// @param Segments How many segments to use when drawing the circle.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the 2D circle.
	static void DrawCircle(const UWorld* World, const FVector& Location, const FVector& ForwardVector, float Radius = 3.0f, int32 Segments = 24, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a line trace result.
	/// @param World Which world to draw the line trace components in.
	/// @param HitResult Result of the line trace.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the line trace between start and hit location.
	static void DrawLineTrace(const UWorld* World, const FHitResult& HitResult, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw line trace multi results.
	/// @param World Which world to draw the line trace multi components in.
	/// @param HitResults Results of the line trace multi.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the line trace multi between start and hit location of the first hit.
	static void DrawLineTraceMulti(const UWorld* World, const TArray<FHitResult>& HitResults, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw a sweep trace result.
	/// @param World Which world to draw the sweep trace components in.
	/// @param HitResult Result of the sweep trace.
	/// @param CollisionShape Collider for the sweep.
	/// @param ShapeRotation Rotation of the collision shape being swept.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the sweep trace between start and hit location.
	static void DrawSweepTrace(const UWorld* World, const FHitResult& HitResult, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation = FQuat::Identity, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw sweep multi-trace results.
	/// @param World Which world to draw the sweep trace multi components in.
	/// @param HitResults Results of the sweep multi trace.
	/// @param CollisionShape Collider for the sweep.
	/// @param ShapeRotation Rotation of the collision shape being swept.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the sweep multi trace between start and hit location of the first hit.
	static void DrawSweepTraceMulti(const UWorld* World, const TArray<FHitResult>& HitResults, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation = FQuat::Identity, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw a hit result. Calls DrawLineTrace to draw the trace itself, then optionally draws the hit component and owners name.
	/// @param World Which world to draw the hit results debug components in.
	/// @param HitResult Result to draw.
	/// @param bDrawComponent Should draw the hit component?
	/// @param bDrawOwnersName Should draw the hit actors' name?
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string is not implemented here.
	static void DrawHitResult(const UWorld* World, const FHitResult& HitResult, bool bDrawComponent = true, bool bDrawOwnersName = false, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Loop over and draw hit results. Calls DrawHitResult on each FHitResult.
	/// @param World Which world to draw each hit results debug component in.
	/// @param HitResults Results to draw.
	/// @param bDrawComponents Should draw the hit component for each hit result?
	/// @param bDrawOwnerNames Should draw the hit actors name for each hit result?
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string is not implemented here.
	static void DrawHitResults(const UWorld* World, const TArray<FHitResult>& HitResults, bool bDrawComponents = true, bool bDrawOwnerNames = false, const FTBDebugDrawTraceParams& DebugDrawParams = FTBDebugDrawTraceParams());
	
	/// @brief Draw a box made up of lines.
	/// @param World Which world to draw the debug box in.
	/// @param Location center point of the box in world-space.
	/// @param Extent Extent of the box in world-space.
	/// @param Rotation Rotation at the center of the box in world-space.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the box.
	static void DrawWireBox(const UWorld* World, const FVector& Location, const FVector& Extent, const FQuat& Rotation = FQuat::Identity, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a solid box.
	/// @param World Which world to draw the debug box in.
	/// @param Location center point of the box in world-space.
	/// @param Extent Extent of the box in world-space.
	/// @param Rotation Rotation at the center of the box in world-space.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the box.
	static void DrawSolidBox(const UWorld* World, const FVector& Location, const FVector& Extent, const FQuat& Rotation = FQuat::Identity, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a sphere made up of 2D circles.
	/// @param World Which world to draw the debug sphere in.
	/// @param Location center point of the sphere in world-space.
	/// @param Rotation Rotation at the center of the sphere in world-space.
	/// @param Radius Radius of the sphere.
	/// @param Segments How many segments to use for the 2D circles to build the wire sphere.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the sphere.
	static void DrawWireSphere(const UWorld* World, const FVector& Location, const FQuat& Rotation = FQuat::Identity, float Radius = 5.0f, float Segments = 24.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a sphere made up of lines.
	/// @param World Which world to draw the debug sphere in.
	/// @param Location center point of the sphere in world-space.
	/// @param Rotation Rotation at the center of the sphere in world-space.
	/// @param Radius Radius of the sphere.
	/// @param Segments How many segments to use for the sphere.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the sphere.
	static void DrawSphere(const UWorld* World, const FVector& Location, const FQuat& Rotation = FQuat::Identity, float Radius = 5.0f, float Segments = 24.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a location point as a wire sphere of a given size.
	/// @param World Which world to draw the debug location in.
	/// @param Location Point in world-space.
	/// @param Size Size of the debug location point drawn.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the given location.
	static void DrawLocation(const UWorld* World, const FVector& Location, float Size = 10.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a capsule.
	/// @param World Which world to draw the debug capsule in.
	/// @param Location center point of the capsule in world-space.
	/// @param Rotation Rotation at the center of the capsule in world-space.
	/// @param HalfHeight Half of the total height of the capsule.
	/// @param Radius Radius of the capsule.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the capsule.
	static void DrawCapsule(const UWorld* World, const FVector& Location, const FQuat& Rotation = FQuat::Identity, float HalfHeight = 88.0f, float Radius = 32.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw an overlap result. Calls DrawPrimitiveComponent on the overlapped component.
	/// @param World Which world to draw the overlapped primitive in.
	/// @param OverlapResult The overlap result to draw.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the overlapped components collision shape.
	static void DrawOverlap(const UWorld* World, const FOverlapResult& OverlapResult, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draws overlap results. Calls DrawPrimitiveComponent on the overlapped component for each FOverlapResult.
	/// @param World Which world to draw the overlapped primitives in for each overlap result.
	/// @param OverlapResults The overlap results to draw.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the overlapped components collision shape for each overlap result.
	static void DrawOverlaps(const UWorld* World, const TArray<FOverlapResult>& OverlapResults, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw the bounds of the object's owner in screen space.
	/// @param Object Bounds to draw if valid.
	/// @param Color Color of the object bounds drawn.
	static void TryDrawObjectBounds(UObject* Object, const FColor& Color = FColor::Red);
	
	/// @brief Draw an actors' bounds.
	/// @param World Which world to draw the shape in.
	/// @param Actor The actor to draw the bounds for.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the actor.
	static void DrawActor(const UWorld* World, const AActor* Actor, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a shape that best represents the given primitive component.
	/// @param World Which world to draw the shape in.
	/// @param PrimitiveComponent The component to draw the collision shape of.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the primitive components collision shape.
	static void DrawPrimitiveComponent(const UWorld* World, const UPrimitiveComponent* PrimitiveComponent, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw the simple collision shapes of a primitive component.
	/// @param World Which world to draw the shapes in.
	/// @param PrimitiveComponent The component to draw the collision shapes of.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @returns False if the component has no simple collision shapes or uses its complex collision as simple, theres no collision to draw in this case.
	/// @note A skeletal mesh component draws the bodies of its physics asset in its current pose.
	static bool DrawPrimitiveComponentCollision(const UWorld* World, const UPrimitiveComponent* PrimitiveComponent, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw the triangles of a primitive component's complex collision that are near a location.
	/// @param World Which world to draw the triangles in.
	/// @param PrimitiveComponent The component to draw the complex collision of.
	/// @param Location World-space location the drawn triangles are around.
	/// @param Radius Triangles within this distance of the location are drawn.
	/// @param MaxTriangles The most triangles drawn, each one is three debug lines.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @returns False if the component has no complex collision triangles, nothing is drawn then.
	/// @note Context string will be drawn at the location.
	static bool DrawPrimitiveComponentComplexCollision(const UWorld* World, const UPrimitiveComponent* PrimitiveComponent, const FVector& Location, float Radius = 1000.0f, int32 MaxTriangles = 10000, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a skeletal mesh components bones and collision bodies in its current pose.
	/// @param World Which world to draw the shape in.
	/// @param SkeletalMeshComponent The skeletal mesh component to draw the collision shapes for.
	/// @param OptionalRootBone Only bones under the OptionalRootBone hierarchy will be drawn.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn above the mesh.
	/// @note Collision bodies are drawn with DrawAggregateGeometry.
	static void DrawSkeletalMeshComponent(const UWorld* World, const USkeletalMeshComponent* SkeletalMeshComponent, const FName OptionalRootBone = NAME_None, const FTBDebugDrawSkeletalMeshParams& DebugDrawParams = FTBDebugDrawSkeletalMeshParams());

	/// @brief Draw the spheres, boxes, capsules and convex hulls of an aggregate geometry.
	/// @param World Which world to draw the shapes in.
	/// @param AggregateGeometry The simple collision shapes to draw.
	/// @param Transform World-space transform the shapes are relative to, its scale is applied to them.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the location of the transform.
	static void DrawAggregateGeometry(const UWorld* World, const FKAggregateGeom& AggregateGeometry, const FTransform& Transform, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a collision shape.
	/// @param World Which world to draw the shape in.
	/// @param Location Location to draw the collision shape in world-space.
	/// @param Rotation Rotation at the center location to draw the collision shape in world-space.
	/// @param CollisionShape The collision shape to be drawn.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the collision shape.
	static void DrawCollisionShape(const UWorld* World, const FVector& Location, const FQuat& Rotation, const FCollisionShape& CollisionShape, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a plane made up of debug lines.
	/// @param World Which world to draw the plane in.
	/// @param Location Location to draw the plane at in world-space.
	/// @param Rotation Rotation at the center location to draw the plane in world-space.
	/// @param Size The XY size of the plane.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the plane.
	static void DrawWirePlane(const UWorld* World, const FVector& Location, const FQuat& Rotation, const FVector2D& Size, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawWirePlane(const UWorld* World, const FVector& Location, const FQuat& Rotation, float Size, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a solid plane.
	/// @param World Which world to draw the plane in.
	/// @param Location Location to draw the plane at in world-space.
	/// @param Rotation Rotation at the center location to draw the plane in world-space.
	/// @param Size The XY size of the plane.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the plane.
	static void DrawSolidPlane(const UWorld* World, const FVector& Location, const FQuat& Rotation, const FVector2D& Size, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	static void DrawSolidPlane(const UWorld* World, const FVector& Location, const FQuat& Rotation, float Size, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a debug frustum for perspective-based camera.
	/// @param World Which world to draw the frustum in.
	/// @param Location Location to draw the frustum at in world-space.
	/// @param Rotation Rotation to draw the frustum at in world-space.
	/// @param NearPlane Near clipping plane offset.
	/// @param FarPlane	Far clipping plane offset. (Purely for viewing purposes since this cannot be adjusted easily in unreal)
	/// @param FOV Field of view.
	/// @param AspectRatio Aspect ratio of the viewport.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the frustum.
	static void DrawPerspectiveFrustum(const UWorld* World, const FVector& Location, const FQuat& Rotation, float NearPlane, float FarPlane, float FOV, float AspectRatio, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a debug frustum for orthographic based camera.
	/// @param World Which world to draw the frustum in.
	/// @param Location Location to draw the frustum at in world-space.
	/// @param Rotation Rotation to draw the frustum at in world-space.
	/// @param NearPlane Near clipping plane offset.
	/// @param FarPlane	Far clipping plane offset. (Purely for viewing purposes since this cannot be adjusted easily in unreal)
	/// @param OrthoWidth Orthographic width being drawn.
	/// @param AspectRatio Aspect ratio of the viewport.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the frustum.
	static void DrawOrthographicFrustum(const UWorld* World, const FVector& Location, const FQuat& Rotation, float NearPlane, float FarPlane, float OrthoWidth, float AspectRatio, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw an axis from the given location and rotation using lines to represent axes.
	/// @param World Which world to draw the axis in.
	/// @param Location Location to draw the axis at in world-space.
	/// @param Rotation Rotation to draw the axis at in world-space.
	/// @param Axis The axes to draw. (X, Y, Z, ALL)
	/// @param Size Length of any drawn axes debug lines.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the location of the axes.
	/// @note Color is ignored and default axis colors are used.
	static void DrawAxis(const UWorld* World, const FVector& Location, const FQuat& Rotation, const ETBDebugAxis Axis, float Size = 5.0f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw an axis from the given location and rotation using arrows to represent axes.
	/// @param World Which world to draw the axis in.
	/// @param Location Location to draw the axis at in world-space.
	/// @param Rotation Rotation to draw the axis at in world-space.
	/// @param Axis The axes to draw. (X, Y, Z, ALL)
	/// @param Size Length of any drawn axes debug arrows.
	/// @param ArrowHeadSize Size of the arrow head drawn for any axes.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the location of the axes.
	/// @note Color is ignored and default axis colors are used.
	static void DrawAxisAsArrow(const UWorld* World, const FVector& Location, const FQuat& Rotation, const ETBDebugAxis Axis, float Size = 5.0f, float ArrowHeadSize = 1.5f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a debug arrow at a location given a size.
	/// @param World Which world to draw the arrow in.
	/// @param Location Location to draw the arrow at in world-space.
	/// @param Rotation Rotation to draw the arrow at in world-space.
	/// @param Length Length of the arrow.
	/// @param ArrowHeadSize Size of the arrow head.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn offset 10 units from the start Location.
	static void DrawArrow(const UWorld* World, const FVector& Location, const FQuat& Rotation, float Length = 5.0f, float ArrowHeadSize = 1.5f, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a debug arrow between two points.
	/// @param World Which world to draw the arrow in.
	/// @param Start Start location world-space to draw the arrow.
	/// @param End End location world-space to draw the arrow.
	/// @param ArrowHeadSize Size of the arrow head.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn offset 10 units from the start Location.
	static void DrawArrowBetween(const UWorld* World, const FVector& Start, const FVector& End, float ArrowHeadSize, const FTBDebugDrawParams& DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a debug string.
	/// @param World Which world to draw the text in.
	/// @param Location Location to draw the text in world-space.
	/// @param Text The string to draw.
	/// @param Color Color of the text.
	/// @param LifeTime Lifetime of the drawn text.
	/// @param Size Size of the text drawn.
	/// @param bShadow Draw a shadow behind the text to make it more visible.
	static void DrawText(const UWorld* World, const FVector& Location, const FString& Text, const FColor& Color = FColor::Red, float LifeTime = 0.0f, float Size = 1.0f, bool bShadow = true);

	/// @brief Returns location and collision shape for a given primitive component.
	/// @note It adjusts location and collision shape for a box on a primitive component so it's rotation is correct.
	static void GetPrimitiveCollisionShape(const UPrimitiveComponent* PrimitiveComponent, FVector& OutLocation, FCollisionShape& OutCollisionShape);
	
#if ENABLE_VISUAL_LOG
	/// @brief Add a visual log entry as a debug line trace.
	template<typename FmtType, typename... Types>
	static void VLogLineTrace(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const FHitResult& HitResult, const FTBVisualLogTraceParams& Params, const FmtType& Fmt, Types... Args);

	/// @brief Add a visual log entry as a multiple debug line traces.
	template<typename FmtType, typename... Types>
	static void VLogLineTraceMulti(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const TArray<FHitResult>& HitResults, const FTBVisualLogTraceParams& Params, const FmtType& Fmt, Types... Args);
	
	/// @brief Add a visual log entry as a debug sweep trace.
	template<typename FmtType, typename... Types>
	static void VLogSweepTrace(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const FHitResult& HitResult, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation, const FTBVisualLogTraceParams& Params, const FmtType& Fmt, Types... Args);

	/// @brief Add a visual log entry as a multiple debug sweep traces.
	template<typename FmtType, typename... Types>
	static void VLogSweepTraceMulti(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const TArray<FHitResult>& HitResults, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation, const FTBVisualLogTraceParams& Params, const FmtType& Fmt, Types... Args);
	
	/// @brief Add a visual log entry as a debug wire plane.
	template<typename FmtType, typename... Types>
	static void VLogWirePlane(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const FVector& Location, const FQuat& Rotation, const FVector2D& Size, const FColor& Color, const FmtType& Fmt, Types... Args);
	
	/// @brief Add a visual log entry for the given collision shape.
	/// @note These will default to wire-drawn shapes.
	template<typename FmtType, typename... Types>
	static void VLogCollisionShape(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const FVector& Location, const FQuat& Rotation, const FCollisionShape& CollisionShape, const FColor& Color, const FmtType& Fmt, Types... Args);

	/// @brief Add a visual log entry for the given primitive components collision shape.
	template<typename FmtType, typename... Types>
	static void VLogPrimitiveComponent(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const UPrimitiveComponent* PrimitiveComponent, const FColor& Color, const FmtType& Fmt, Types... Args);

	/// @brief Add a visual log entry as a line for the distance between two points.
	template<typename FmtType, typename... Types>
	static void VLogDistance(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const FVector& Start, const FVector& End, const FColor& Color, const FmtType& Fmt, Types... Args);
#endif
};

#if ENABLE_VISUAL_LOG
template<typename FmtType, typename ... Types>
void FTBDebugDrawLibrary::VLogLineTrace(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const FHitResult& HitResult, const FTBVisualLogTraceParams& Params, const FmtType& Fmt, Types... Args)
{
	const FName LogCategoryName = Category.LogCategoryName;

	const FVector TextLocation = HitResult.TraceStart + (HitResult.Location - HitResult.TraceStart) / 2.0f;
	FVisualLogger::LocationLogf(LogOwner, LogCategoryName, Verbosity, TextLocation, 0, Params.LogColor.ToFColor(true), Fmt, Args...);

	FVisualLogger::SphereLogf(LogOwner, LogCategoryName, Verbosity, HitResult.TraceStart, 3.0f, Params.ImpactPointColor.ToFColor(true), true, TEXT("Start Trace"));
	
	if (HitResult.bBlockingHit)
	{
		if (!HitResult.bStartPenetrating)
		{
			FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, HitResult.TraceStart, HitResult.Location, Params.HitColor.ToFColor(true), static_cast<uint16>(Params.Thickness), TEXT("Hit"));
		}

		if (Params.bDrawImpactPoint)
		{
			FVisualLogger::SphereLogf(LogOwner, LogCategoryName, Verbosity, HitResult.ImpactPoint, 3.0f, Params.ImpactPointColor.ToFColor(true), true , TEXT("Impact Point"));
		}

		if (Params.bDrawImpactNormal)
		{
			const FVector NormalEndLocation = HitResult.ImpactPoint + (HitResult.ImpactNormal * 6.0f);
			FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, HitResult.ImpactPoint, NormalEndLocation, Params.TraceColor.ToFColor(true), 0, TEXT("Hit"));
		}

		return;
	}

	FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, HitResult.TraceStart, HitResult.TraceEnd, Params.TraceColor.ToFColor(true), static_cast<uint16>(Params.Thickness), TEXT("No Hit"));
}

template<typename FmtType, typename ... Types>
void FTBDebugDrawLibrary::VLogLineTraceMulti(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const TArray<FHitResult>& HitResults, const FTBVisualLogTraceParams& Params, const FmtType& Fmt, Types... Args)
{
	if (HitResults.IsEmpty() || !HitResults.IsValidIndex(0))
	{
		return;
	}

	const FName LogCategoryName = Category.LogCategoryName;
	
	VLogLineTrace(LogOwner, Category, Verbosity, HitResults[0], Params, Fmt, Args...);
	
	for (int32 i = 1; i < HitResults.Num(); i++)
	{
		if (HitResults[i].bBlockingHit)
		{
			if (Params.bDrawImpactPoint)
			{
				FVisualLogger::SphereLogf(LogOwner, LogCategoryName, Verbosity, HitResults[i].ImpactPoint, 3.0f, Params.ImpactPointColor.ToFColor(true), true , TEXT("Impact Point (%i)"), i + 1);
			}

			if (Params.bDrawImpactNormal)
			{
				const FVector NormalEndLocation = HitResults[i].ImpactPoint + (HitResults[i].ImpactNormal * 6.0f);
				FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, HitResults[i].ImpactPoint, NormalEndLocation, Params.TraceColor.ToFColor(true), 0, TEXT("Impact Normal (%i)"), i + 1);
			}
		}
	}
}

template<typename FmtType, typename ... Types>
void FTBDebugDrawLibrary::VLogSweepTrace(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const FHitResult& HitResult, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation, const FTBVisualLogTraceParams& Params, const FmtType& Fmt, Types... Args)
{
	const FName LogCategoryName = Category.LogCategoryName;

	const FVector TextLocation = HitResult.TraceStart + (HitResult.Location - HitResult.TraceStart) / 2.0f;
	FVisualLogger::LocationLogf(LogOwner, LogCategoryName, Verbosity, TextLocation, 0, Params.LogColor.ToFColor(true), Fmt, Args...);

	VLogCollisionShape(LogOwner, LogCategoryName, Verbosity, HitResult.TraceStart, ShapeRotation, CollisionShape, Params.TraceColor.ToFColor(true), TEXT("Start Trace"));
	
	if (HitResult.bBlockingHit)
	{
		if (!HitResult.bStartPenetrating)
		{
			FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, HitResult.TraceStart, HitResult.Location, Params.HitColor.ToFColor(true), static_cast<uint16>(Params.Thickness), TEXT(""));
			VLogCollisionShape(LogOwner, LogCategoryName, Verbosity, HitResult.Location, ShapeRotation, CollisionShape, Params.HitColor.ToFColor(true), TEXT("Hit"));
		}

		if (Params.bDrawImpactPoint)
		{
			FVisualLogger::SphereLogf(LogOwner, LogCategoryName, Verbosity, HitResult.ImpactPoint, 3.0f, Params.ImpactPointColor.ToFColor(true), true , TEXT("Impact Point"));
		}

		if (Params.bDrawImpactNormal)
		{
			const FVector NormalEndLocation = HitResult.ImpactPoint + (HitResult.ImpactNormal * 6.0f);
			FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, HitResult.ImpactPoint, NormalEndLocation, Params.TraceColor.ToFColor(true), 0, TEXT("Hit"));
		}

		return;
	}

	FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, HitResult.TraceStart, HitResult.TraceEnd, Params.TraceColor.ToFColor(true), static_cast<uint16>(Params.Thickness), TEXT(""));
	VLogCollisionShape(LogOwner, LogCategoryName, Verbosity, HitResult.TraceEnd, ShapeRotation, CollisionShape, Params.TraceColor.ToFColor(true), TEXT("No Hit"));
}

template<typename FmtType, typename ... Types>
void FTBDebugDrawLibrary::VLogSweepTraceMulti(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const TArray<FHitResult>& HitResults, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation, const FTBVisualLogTraceParams& Params, const FmtType& Fmt, Types... Args)
{
	if (HitResults.IsEmpty() || !HitResults.IsValidIndex(0))
	{
		return;
	}

	const FName LogCategoryName = Category.LogCategoryName;

	VLogSweepTrace(LogOwner, Category, Verbosity, HitResults[0], CollisionShape, ShapeRotation, Params, Fmt, Args...);
	
	for (int32 i = 1; i < HitResults.Num(); i++)
	{
		if (HitResults[i].bBlockingHit)
		{
			VLogCollisionShape(LogOwner, LogCategoryName, Verbosity, HitResults[i].Location, ShapeRotation, CollisionShape, Params.HitColor.ToFColor(true), TEXT("Hit [%i]"), i);
			
			if (Params.bDrawImpactPoint)
			{
				FVisualLogger::SphereLogf(LogOwner, LogCategoryName, Verbosity, HitResults[i].ImpactPoint, 3.0f, Params.ImpactPointColor.ToFColor(true), true , TEXT("Impact Point (%i)"), i + 1);
			}

			if (Params.bDrawImpactNormal)
			{
				const FVector NormalEndLocation = HitResults[i].ImpactPoint + (HitResults[i].ImpactNormal * 6.0f);
				FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, HitResults[i].ImpactPoint, NormalEndLocation, Params.TraceColor.ToFColor(true), 0, TEXT("Impact Normal (%i)"), i + 1);
			}
		}
	}
}

template<typename FmtType, typename ... Types>
void FTBDebugDrawLibrary::VLogWirePlane(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const FVector& Location, const FQuat& Rotation, const FVector2D& Size, const FColor& Color, const FmtType& Fmt, Types... Args)
{
	const FName LogCategoryName = Category.LogCategoryName;
	
	FVisualLogger::LocationLogf(LogOwner, LogCategoryName, Verbosity, Location, 0, Color, Fmt, Args...);
	
	const FVector U = FVector::ForwardVector * Size.X;
	const FVector V = FVector::RightVector * Size.Y;
	const FVector Min = Rotation.RotateVector(U - V);
	const FVector Max = Rotation.RotateVector(U + V);

	TArray<FVector> Verts;
	Verts.AddUninitialized(4);
	Verts[0] = Location + Max;
	Verts[1] = Location - Max;
	Verts[2] = Location - Min;
	Verts[3] = Location + Min;

	FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, Verts[0], Verts[1], Color, 0, TEXT(""));
	FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, Verts[1], Verts[2], Color, 0, TEXT(""));
	FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, Verts[2], Verts[3], Color, 0, TEXT(""));
	FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, Verts[3], Verts[0], Color, 0, TEXT(""));
	FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, Verts[0], Verts[2], Color, 0, TEXT(""));
	FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, Verts[1], Verts[3], Color, 0, TEXT(""));
}

template<typename FmtType, typename ... Types>
void FTBDebugDrawLibrary::VLogCollisionShape(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const FVector& Location, const FQuat& Rotation, const FCollisionShape& CollisionShape, const FColor& Color, const FmtType& Fmt, Types... Args)
{
	const FName LogCategoryName = Category.LogCategoryName;
	
	switch (CollisionShape.ShapeType)
	{
		case ECollisionShape::Box:
		{
			// The matrix moves and rotates the box for us, so build it around the origin.
			const FVector BoxExtent = CollisionShape.GetExtent();
			const FBox QueryBox = FBox(-BoxExtent, BoxExtent);
			FVisualLogger::BoxLogf(LogOwner, LogCategoryName, Verbosity, QueryBox, FTransform(Rotation, Location).ToMatrixNoScale(), Color, true, Fmt, Args...);
			break;
		}
		case ECollisionShape::Sphere:
		{
			const float Radius = CollisionShape.GetSphereRadius();
			FVisualLogger::SphereLogf(LogOwner, LogCategoryName, Verbosity, Location, Radius, Color, true, Fmt, Args...);
			break;
		}
		case ECollisionShape::Capsule:
		{
			const float Radius = CollisionShape.GetCapsuleRadius();
			const float HalfHeight = CollisionShape.GetCapsuleHalfHeight();
			// The visual logger expects the base of the capsule and not its center.
			const FVector CapsuleBase = Location - Rotation.GetUpVector() * HalfHeight;
			FVisualLogger::CapsuleLogf(LogOwner, LogCategoryName, Verbosity, CapsuleBase, HalfHeight, Radius, Rotation, Color, true, Fmt, Args...);
			break;
		}
		default: break;
	}
}

template<typename FmtType, typename ... Types>
void FTBDebugDrawLibrary::VLogPrimitiveComponent(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const UPrimitiveComponent* PrimitiveComponent, const FColor& Color, const FmtType& Fmt, Types... Args)
{
	if (!IsValid(PrimitiveComponent))
	{
		return;
	}
	
	FVector Location;
	FCollisionShape OverlappedShape;
	GetPrimitiveCollisionShape(PrimitiveComponent, Location, OverlappedShape);

	const FName LogCategoryName = Category.LogCategoryName;
	VLogCollisionShape(LogOwner, LogCategoryName, Verbosity, Location, PrimitiveComponent->GetComponentQuat(), OverlappedShape, Color, Fmt, Args...);
}

template<typename FmtType, typename ... Types>
void FTBDebugDrawLibrary::VLogDistance(const UObject* LogOwner, const FTBVisualLogCategory& Category, const ELogVerbosity::Type Verbosity, const FVector& Start, const FVector& End, const FColor& Color, const FmtType& Fmt, Types... Args)
{
	const FName LogCategoryName = Category.LogCategoryName;

	// We can't add the distance to the format string, as formats are checked at compile time. Log it separately at the center of the line instead.
	FVisualLogger::SegmentLogf(LogOwner, LogCategoryName, Verbosity, Start, End, Color, 0, Fmt, Args...);
	FVisualLogger::LocationLogf(LogOwner, LogCategoryName, Verbosity, (Start + End) * 0.5f, 0, Color, TEXT("Distance: %.2f"), FVector::Dist(Start, End));
}
#endif

/// @brief Wrapper functions for calling UTBDebugDrawLibrary functions from blueprints.
UCLASS(meta = (ScriptName = "UTBDebugDrawBlueprintLibrary"))
class TBDEBUGDRAW_API UTBDebugDrawBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:

	/// @brief Draw a debug line between two points.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Start Start point in world-space for the line.
	/// @param End End point in world-space for the line.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn offset 10 units above the start of the line.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawLine(const UObject* WorldContextObject, const FVector Start, const FVector End, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a line between two points and show the distance as text above the start of the line.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Start Start point in world-space for the line.
	/// @param End End point in world-space for the line.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be combined with the distance value.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawDistance(const UObject* WorldContextObject, const FVector Start, const FVector End, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a 2D circle in world-space.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location center point of the circle in world-space.
	/// @param ForwardVector Forward direction of the circle in world-space.
	/// @param Radius Radius of the circle.
	/// @param Segments How many segments to use when drawing the circle.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the 2D circle.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawCircle(const UObject* WorldContextObject, const FVector Location, const FVector ForwardVector, float Radius = 3.0f, int32 Segments = 24, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a line trace result.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param HitResult Result of the line trace.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the line trace between start and hit location.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawLineTrace(const UObject* WorldContextObject, const FHitResult HitResult, const FTBDebugDrawTraceParams DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw line trace multi results.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param HitResults Results of the line trace multi.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the line trace multi between start and hit location of the first hit.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawLineTraceMulti(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, const FTBDebugDrawTraceParams DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw a box sweep trace result.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param HitResult Result of the sweep trace.
	/// @param HalfExtent Half-extent of the box in all directions XYZ.
	/// @param BoxRotation Rotation of the box being swept.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the sweep trace between start and hit location.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawBoxSweepTrace(const UObject* WorldContextObject, const FHitResult HitResult, const FVector HalfExtent, const FRotator BoxRotation, const FTBDebugDrawTraceParams DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw a sphere sweep trace result.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param HitResult Result of the sweep trace.
	/// @param Radius Radius of the sphere.
	/// @param SphereRotation Rotation of the sphere being swept.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the sweep trace between start and hit location.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawSphereSweepTrace(const UObject* WorldContextObject, const FHitResult HitResult, float Radius, const FRotator SphereRotation, const FTBDebugDrawTraceParams DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw a capsule sweep trace result.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param HitResult Result of the sweep trace.
	/// @param HalfHeight Half-height of the capsule.
	/// @param Radius Radius of the capsule.
	/// @param CapsuleRotation Rotation of the capsule being swept.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the sweep trace between start and hit location.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawCapsuleSweepTrace(const UObject* WorldContextObject, const FHitResult HitResult, float HalfHeight, float Radius, const FRotator CapsuleRotation, const FTBDebugDrawTraceParams DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw a box sweep multi-trace result.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param HitResults Results of the sweep trace multi.
	/// @param HalfExtent Half-extent of the box in all directions XYZ.
	/// @param BoxRotation Rotation of the box being swept.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the sweep multi trace between start and hit location of the first hit.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawBoxSweepTraceMulti(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, const FVector HalfExtent, const FRotator BoxRotation, const FTBDebugDrawTraceParams DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw a sphere sweep multi-trace result.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param HitResults Results of the sweep trace multi.
	/// @param Radius Radius of the sphere.
	/// @param SphereRotation Rotation of the sphere being swept.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the sweep multi trace between start and hit location of the first hit.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawSphereSweepTraceMulti(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, float Radius, const FRotator SphereRotation, const FTBDebugDrawTraceParams DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw a capsule sweep multi trace result.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param HitResults Results of the sweep trace multi.
	/// @param HalfHeight Half-height of the capsule.
	/// @param Radius Radius of the capsule.
	/// @param CapsuleRotation Rotation of the capsule being swept.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the sweep multi trace between start and hit location of the first hit.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawCapsuleSweepTraceMulti(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, float HalfHeight, float Radius, const FRotator CapsuleRotation, const FTBDebugDrawTraceParams DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw a hit result. Calls DrawLineTrace to draw the trace itself then optionally draws the hit component and owners name.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param HitResult Result to draw.
	/// @param bDrawComponent Should draw the hit component?
	/// @param bDrawOwnersName Should draw the hit actors name?
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string is not implemented here.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawHitResult(const UObject* WorldContextObject, const FHitResult HitResult, bool bDrawComponent = true, bool bDrawOwnersName = false, const FTBDebugDrawTraceParams DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Loop over and draw hit results. Calls DrawHitResult on each FHitResult.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param HitResults Results to draw.
	/// @param bDrawComponents Should draw the hit component for each hit result?
	/// @param bDrawOwnerNames Should draw the hit actors name for each hit result?
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string is not implemented here.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawHitResults(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, bool bDrawComponents = true, bool bDrawOwnerNames = false, const FTBDebugDrawTraceParams DebugDrawParams = FTBDebugDrawTraceParams());

	/// @brief Draw a box made up of lines.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location center point of the box in world-space.
	/// @param Extent Extent of the box in world-space.
	/// @param Rotation Rotation at the center of the box in world-space.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the box.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawWireBox(const UObject* WorldContextObject, const FVector Location, const FVector Extent, const FRotator Rotation, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a solid box.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location Center point of the box in world-space.
	/// @param Extent Extent of the box in world-space.
	/// @param Rotation Rotation at the center of the box in world-space.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the box.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawSolidBox(const UObject* WorldContextObject, const FVector Location, const FVector Extent, const FRotator Rotation, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a sphere made up of 2D circles.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location Center point of the sphere in world-space.
	/// @param Rotation Rotation at the center of the sphere in world-space.
	/// @param Radius Radius of the sphere.
	/// @param Segments How many segments to use for the 2D circles to build the wire sphere.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the sphere.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawWireSphere(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float Radius = 5.0f, float Segments = 24.0f, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a sphere made up of lines.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location Center point of the sphere in world-space.
	/// @param Rotation Rotation at the center of the sphere in world-space.
	/// @param Radius Radius of the sphere.
	/// @param Segments How many segments to use for the sphere.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the sphere.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawSphere(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float Radius = 5.0f, float Segments = 24.0f, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a location point as a wire sphere of a given size.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location Point in world-space.
	/// @param Size Size of the debug location point drawn.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the given location.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawLocation(const UObject* WorldContextObject, const FVector Location, float Size = 10.0f, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a capsule.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location Center point of the capsule in world-space.
	/// @param Rotation Rotation at the center of the capsule in world-space.
	/// @param HalfHeight Half of the total height of the capsule.
	/// @param Radius Radius of the capsule.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Optional context string will be drawn at the center of the capsule.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawCapsule(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float HalfHeight = 88.0f, float Radius = 32.0f, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a shape that best represents the given primitive component.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param PrimitiveComponent The component to draw the collision shape of.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the primitive components collision shape.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawPrimitiveComponent(const UObject* WorldContextObject, const UPrimitiveComponent* PrimitiveComponent, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw the bounds for the given actor.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Actor The actor to draw the bounds for.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the actor.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawActor(const UObject* WorldContextObject, const AActor* Actor, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());
	
	/// @brief Draw a skeletal mesh components bones and collision bodies in its current pose.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param SkeletalMeshComponent The skeletal mesh component to draw the collision shapes for.
	/// @param OptionalRootBone Only bones under the OptionalRootBone hierarchy will be drawn.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn above the mesh.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawSkeletalMeshComponent(const UObject* WorldContextObject, const USkeletalMeshComponent* SkeletalMeshComponent, const FName OptionalRootBone = NAME_None, const FTBDebugDrawSkeletalMeshParams DebugDrawParams = FTBDebugDrawSkeletalMeshParams());
	
	/// @brief Draw a plane made up of debug lines.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location Location to draw the plane at in world-space.
	/// @param Rotation Rotation at the center location to draw the plane in world-space.
	/// @param Size The XY size of the plane.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the plane.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawWirePlane(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, const FVector2D Size, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a solid plane.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location Location to draw the plane at in world-space.
	/// @param Rotation Rotation at the center location to draw the plane in world-space.
	/// @param Size The XY size of the plane.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the plane.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawSolidPlane(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, const FVector2D Size, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a debug frustum for perspective-based camera.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location Location to draw the frustum at in world-space.
	/// @param Rotation Rotation to draw the frustum at in world-space.
	/// @param NearPlane Near clipping plane offset.
	/// @param FarPlane	Far clipping plane offset. (Purely for viewing purposes since this cannot be adjusted easily in unreal)
	/// @param FOV Field of view.
	/// @param AspectRatio Aspect ratio of the viewport.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the frustum.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawPerspectiveFrustum(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float NearPlane, float FarPlane, float FOV, float AspectRatio, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a debug frustum for orthographic based camera.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location Location to draw the frustum at in world-space.
	/// @param Rotation Rotation to draw the frustum at in world-space.
	/// @param NearPlane Near clipping plane offset.
	/// @param FarPlane	Far clipping plane offset. (Purely for viewing purposes since this cannot be adjusted easily in unreal)
	/// @param OrthoWidth Orthographic width being drawn.
	/// @param AspectRatio Aspect ratio of the viewport.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the center of the frustum.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawOrthographicFrustum(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float NearPlane, float FarPlane, float OrthoWidth, float AspectRatio, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw an axis from the given location and rotation using lines to represent axes.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location Location to draw the axis at in world-space.
	/// @param Rotation Rotation to draw the axis at in world-space.
	/// @param Axis The axes to draw. (X, Y, Z, ALL)
	/// @param Size Length of any drawn axes debug lines.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the location of the axes.
	/// @note Color is ignored and default axis colors are used.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawAxis(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, const ETBDebugAxis Axis, float Size = 5.0f, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw an axis from the given location and rotation using arrows to represent axes.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location Location to draw the axis at in world-space.
	/// @param Rotation Rotation to draw the axis at in world-space.
	/// @param Axis The axes to draw. (X, Y, Z, ALL)
	/// @param Size Length of any drawn axes debug arrows.
	/// @param ArrowHeadSize Size of the arrow head drawn for any axes.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn at the location of the axes.
	/// @note Color is ignored and default axis colors are used.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawAxisAsArrow(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, const ETBDebugAxis Axis, float Size = 5.0f, float ArrowHeadSize = 1.5f, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a debug arrow at a location given a size.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location Location to draw the arrow at in world-space.
	/// @param Rotation Rotation to draw the arrow at in world-space.
	/// @param Length Length of the arrow.
	/// @param ArrowHeadSize Size of the arrow head.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn offset 10 units from the start Location.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawArrow(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float Length = 5.0f, float ArrowHeadSize = 1.5f, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a debug arrow between two points.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Start Start location world-space to draw the arrow.
	/// @param End End location world-space to draw the arrow.
	/// @param ArrowHeadSize Size of the arrow head.
	/// @param DebugDrawParams Collection of parameters like line color, optional text, etc.
	/// @note Context string will be drawn offset 10 units from the start Location.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawArrowBetween(const UObject* WorldContextObject, const FVector Start, const FVector End, float ArrowHeadSize, const FTBDebugDrawParams DebugDrawParams = FTBDebugDrawParams());

	/// @brief Draw a debug string.
	/// @param WorldContextObject Context object in the same world we wish to draw in.
	/// @param Location Location to draw the text in world-space.
	/// @param Text The string to draw.
	/// @param Color Color of the text.
	/// @param LifeTime Lifetime of the drawn text.
	/// @param Size Size of the text drawn.
	/// @param bShadow Draw a shadow behind the text to make it more visible.
	UFUNCTION(BlueprintCallable, Category = "Toolbox|Draw", meta=(WorldContext="WorldContextObject", DevelopmentOnly))
	static void DrawText(const UObject* WorldContextObject, const FVector Location, const FString Text, const FLinearColor Color = FLinearColor::Red, float LifeTime = 0.0f, float Size = 1.0f, bool bShadow = true);
};
