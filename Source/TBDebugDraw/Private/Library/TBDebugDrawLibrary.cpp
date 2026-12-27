// Copyright Lewis Scrivens. All Rights Reserved.

#include "Library/TBDebugDrawLibrary.h"

#include <Engine/Engine.h>
#include <Engine/GameViewportClient.h>
#include <Engine/World.h>
#include <Engine/SkeletalMesh.h>
#include <Engine/OverlapResult.h>
#include <Components/LineBatchComponent.h>
#include <Components/PrimitiveComponent.h>
#include <Components/SkeletalMeshComponent.h>
#include <Components/BoxComponent.h>
#include <BodySetupCore.h>
#include <GameFramework/HUD.h>
#include <GameFramework/PlayerController.h>
#include <GameFramework/WorldSettings.h>
#include <HAL/IConsoleManager.h>
#include <Chaos/TriangleMeshImplicitObject.h>
#include <PhysicsEngine/BodySetup.h>
#include <PhysicsEngine/SkeletalBodySetup.h>

#if WITH_EDITOR
// The tint of a dedicated server's drawing, set in the editor preferences.
extern ENGINE_API float GServerDrawDebugColorTintStrength;
extern ENGINE_API FLinearColor GServerDrawDebugColorTint;
#endif

namespace TBDebugDrawLibrary
{
	/// @brief Resolve the world from a Blueprint world context without dereferencing a null/destroyed context object.
	static const UWorld* GetContextWorld(const UObject* InWorldContextObject)
	{
		if (!IsValid(InWorldContextObject) || !GEngine)
		{
			return nullptr;
		}

		return GetValid(GEngine->GetWorldFromContextObject(InWorldContextObject, EGetWorldErrorMode::LogAndReturnNull));
	}

#if WITH_TB_DEBUG_DRAW
	/// @brief A line to draw between two points.
	struct FDebugLine
	{
		FVector Start = FVector::ZeroVector;
		FVector End = FVector::ZeroVector;
	};

	/// @brief Returns true if debug drawing is on and the world can be drawn in.
	static bool CanDraw(const UWorld* InWorld)
	{
		// This is the engine's option for debug drawing. It doesn't exist in Test builds.
		static const IConsoleVariable* const EnableVariable = IConsoleManager::Get().FindConsoleVariable(TEXT("r.EnableDrawDebugHelpers"));
		return IsValid(InWorld) && (!EnableVariable || EnableVariable->GetBool());
	}

#if WITH_EDITOR
	/// @brief Get the PIE clients that show what a dedicated server draws, as the server has no view of its own.
	static TArray<const UWorld*> GetPIEClientWorlds()
	{
		TArray<const UWorld*> ClientWorlds;
		for (const FWorldContext& WorldContext : GEngine->GetWorldContexts())
		{
			const UWorld* const World = WorldContext.World();
			if (WorldContext.WorldType == EWorldType::PIE && IsValid(World) && World->GetNetMode() == NM_Client
				&& IsValid(WorldContext.GameViewport) && WorldContext.GameViewport->EngineShowFlags.ServerDrawDebug)
			{
				ClientWorlds.Add(World);
			}
		}

		return ClientWorlds;
	}

	/// @brief Tint a color to tell what a dedicated server draws apart from what the client does.
	static FColor GetServerColor(const FColor& InColor)
	{
		return FMath::Lerp(FLinearColor::FromSRGBColor(InColor), GServerDrawDebugColorTint, GServerDrawDebugColorTintStrength).ToFColor(true);
	}
#endif

	/// @brief Draw with the engine's line batcher directly, this avoids it being compiled out of TEST builds.
	/// @param InFunction Gets the batcher, color, life time and depth priority to draw with.
	static void DrawToBatcher(const UWorld* InWorld, const FTBDebugDrawParams& InParams, const TFunctionRef<void(ULineBatchComponent&, const FColor&, float, uint8)>& InFunction)
	{
		if (!CanDraw(InWorld))
		{
			return;
		}

		if (InWorld->GetNetMode() == NM_DedicatedServer)
		{
#if WITH_EDITOR
			FTBDebugDrawParams ServerParams = InParams;
			ServerParams.Color = GetServerColor(InParams.Color.ToFColor(true));
			for (const UWorld* const ClientWorld : GetPIEClientWorlds())
			{
				DrawToBatcher(ClientWorld, ServerParams, InFunction);
			}
#endif
			return;
		}

		// Lines are only kept for more than one frame by the persistent batchers.
		UWorld::ELineBatcherType BatcherType = InParams.bForeground ? UWorld::ELineBatcherType::Foreground : UWorld::ELineBatcherType::World;
		if (InParams.bPersistent || InParams.LifeTime > 0.0f)
		{
			BatcherType = InParams.bForeground ? UWorld::ELineBatcherType::ForegroundPersistent : UWorld::ELineBatcherType::WorldPersistent;
		}

		ULineBatchComponent* const LineBatcher = InWorld->GetLineBatcher(BatcherType);
		if (!IsValid(LineBatcher))
		{
			return;
		}

		// Lines with a negative life time are never removed.
		float LifeTime = InParams.LifeTime > 0.0f ? InParams.LifeTime : LineBatcher->DefaultLifeTime;
		if (InParams.bPersistent)
		{
			LifeTime = -1.0f;
		}

		const uint8 DepthPriority = static_cast<uint8>(InParams.bForeground ? SDPG_Foreground : SDPG_World);
		const int32 FirstLineIdx = LineBatcher->BatchedLines.Num();
		InFunction(*LineBatcher, InParams.Color.ToFColor(true), LifeTime, DepthPriority);

		// Lines are always at least one pixel wide, so that they can be seen from far away.
		const int32 NumLines = LineBatcher->BatchedLines.Num();
		for (int32 LineIdx = FirstLineIdx; LineIdx < NumLines; ++LineIdx)
		{
			FBatchedLine PixelLine = LineBatcher->BatchedLines[LineIdx];
			if (PixelLine.Thickness > 0.0f)
			{
				PixelLine.Thickness = 0.0f;
				LineBatcher->BatchedLines.Add(PixelLine);
			}
		}
	}

	/// @brief Draw any number of lines at once.
	static void DrawLines(const UWorld* InWorld, const TArray<FDebugLine>& InLines, const FTBDebugDrawParams& InParams)
	{
		if (InLines.IsEmpty())
		{
			return;
		}

		DrawToBatcher(InWorld, InParams, [&] (ULineBatchComponent& LineBatcher, const FColor& Color, float LifeTime, uint8 DepthPriority)
		{
			TArray<FBatchedLine> BatchedLines;
			BatchedLines.Reserve(InLines.Num());
			for (const FDebugLine& Line : InLines)
			{
				BatchedLines.Emplace(Line.Start, Line.End, Color, LifeTime, InParams.Thickness, DepthPriority);
			}

			LineBatcher.DrawLines(BatchedLines);
		});
	}

	/// @brief Add the edges of a triangle to the lines to draw.
	static void AddTriangle(TArray<FDebugLine>& OutLines, const FVector& InCornerA, const FVector& InCornerB, const FVector& InCornerC)
	{
		OutLines.Add({ InCornerA, InCornerB });
		OutLines.Add({ InCornerB, InCornerC });
		OutLines.Add({ InCornerC, InCornerA });
	}

	/// @brief Add a circle that faces a direction to the lines to draw.
	static void AddCircle(TArray<FDebugLine>& OutLines, const FVector& InLocation, const FVector& InForwardVector, float InRadius, int32 InSegments)
	{
		FVector AxisX;
		FVector AxisY;
		InForwardVector.GetSafeNormal().FindBestAxisVectors(AxisX, AxisY);

		const int32 NumSegments = FMath::Max(InSegments, 3);
		FVector LastPoint = InLocation + AxisX * InRadius;
		for (int32 SegmentIdx = 1; SegmentIdx <= NumSegments; ++SegmentIdx)
		{
			const double Angle = UE_DOUBLE_TWO_PI * SegmentIdx / NumSegments;
			const FVector Point = InLocation + (AxisX * FMath::Cos(Angle) + AxisY * FMath::Sin(Angle)) * InRadius;
			OutLines.Add({ LastPoint, Point });
			LastPoint = Point;
		}
	}

	/// @brief Draw the context string of the draw parameters, if they have one.
	static void DrawLabel(const UWorld* InWorld, const FVector& InLocation, const FTBDebugDrawParams& InParams)
	{
		if (InParams.ContextString.IsSet())
		{
			FTBDebugDrawLibrary::DrawText(InWorld, InLocation, InParams.ContextString.GetValue(), InParams.ContextStringColor.ToFColor(true),
				InParams.LifeTime, InParams.ContextStringSize);
		}
	}
#endif
}

FTBDebugDrawParams FTBDebugDrawParams::DefaultParams;
FTBDebugDrawTraceParams	FTBDebugDrawTraceParams::DefaultTraceParams;
FTBDebugDrawTraceParams FTBDebugDrawTraceParams::TraceOnly({ .bDrawImpactPoint = false, .bDrawImpactNormal = false });
FTBVisualLogTraceParams FTBVisualLogTraceParams::DefaultTraceParams;
FTBVisualLogTraceParams FTBVisualLogTraceParams::TraceOnly({ .bDrawImpactPoint = false, .bDrawImpactNormal = false });

bool FTBDebugDrawSkeletalMeshParams::IsValid() const
{
	return bDrawBones || bDrawShapes || bDrawSockets;
}

void FTBDebugDrawLibrary::DrawLine(const UWorld* World, const FVector& Start, const FVector& End, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	TBDebugDrawLibrary::DrawLabel(World, Start + FVector(0.0, 0.0, 10.0), DebugDrawParams);

	TBDebugDrawLibrary::DrawToBatcher(World, DebugDrawParams, [&] (ULineBatchComponent& LineBatcher, const FColor& Color, float LifeTime, uint8 DepthPriority)
	{
		LineBatcher.DrawLine(Start, End, Color, DepthPriority, DebugDrawParams.Thickness, LifeTime);
	});
#endif
}

void FTBDebugDrawLibrary::DrawDistance(const UWorld* World, const FVector& Start, const FVector& End, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	FString DistanceString = FString::Printf(TEXT("Distance: %f"), FVector::Dist(Start, End));
	if (DebugDrawParams.ContextString.IsSet())
	{
		DistanceString = DistanceString + " - " + DebugDrawParams.ContextString.GetValue();
	}

	DrawText(World, Start + FVector(0.0, 0.0, 10.0), DistanceString, DebugDrawParams.ContextStringColor.ToFColor(true),
		DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);

	FTBDebugDrawParams Params = DebugDrawParams;
	Params.ContextString.Reset();
	DrawLine(World, Start, End, Params);
#endif
}

void FTBDebugDrawLibrary::DrawCircle(const UWorld* World, const FVector& Location, const FVector& ForwardVector, float Radius, int32 Segments, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	TBDebugDrawLibrary::DrawLabel(World, Location, DebugDrawParams);

	TArray<TBDebugDrawLibrary::FDebugLine> Lines;
	TBDebugDrawLibrary::AddCircle(Lines, Location, ForwardVector, Radius, Segments);
	TBDebugDrawLibrary::DrawLines(World, Lines, DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawLineTrace(const UWorld* World, const FHitResult& HitResult, const FTBDebugDrawTraceParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	FTBDebugDrawParams Params = DebugDrawParams;

	const FVector TextLocation = HitResult.TraceStart + (HitResult.Location - HitResult.TraceStart) / 2.0f;
	TBDebugDrawLibrary::DrawLabel(World, TextLocation, DebugDrawParams);
	
	if (DebugDrawParams.bDrawTrace)
	{
		Params.ContextString = "Start";
		DrawLocation(World, HitResult.TraceStart, 6.0f, Params);
		
		if (!HitResult.bStartPenetrating)
		{
			if (HitResult.bBlockingHit)
			{
				Params.ContextString.Reset();
				Params.Color = DebugDrawParams.HitColor;
				DrawArrowBetween(World, HitResult.TraceStart, HitResult.Location, 3.0f, Params);

				Params.Color = DebugDrawParams.Color;
				DrawArrowBetween(World, HitResult.Location, HitResult.TraceEnd, 3.0f, Params);
			}
			else
			{
				Params.ContextString.Reset();
				Params.Color = DebugDrawParams.Color;
				DrawArrowBetween(World, HitResult.TraceStart, HitResult.TraceEnd, 3.0f, Params);
			}
		}
	}
	
	if (HitResult.bBlockingHit)
	{
		Params.ContextString = "Hit";
		Params.Color = DebugDrawParams.HitColor;
		DrawLocation(World, HitResult.Location, 6.0f, Params);

		if (DebugDrawParams.bDrawImpactPoint)
		{
			Params.ContextString = "Impact Point";
			Params.Color = DebugDrawParams.ImpactPointColor;
			DrawLocation(World, HitResult.ImpactPoint, 3.0f, Params);
		}
		
		if (DebugDrawParams.bDrawImpactNormal)
		{
			Params.ContextString.Reset();
			Params.Color = DebugDrawParams.Color;
			DrawArrow(World, HitResult.ImpactPoint, HitResult.ImpactNormal.ToOrientationQuat(), 5.0f, 1.5f, Params);
		}
	}
	else
	{
		DrawText(World, HitResult.TraceEnd, "No Hit", DebugDrawParams.ContextStringColor.ToFColor(true), DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}
#endif
}

void FTBDebugDrawLibrary::DrawLineTraceMulti(const UWorld* World, const TArray<FHitResult>& HitResults, const FTBDebugDrawTraceParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (HitResults.IsEmpty() || !HitResults.IsValidIndex(0))
	{
		return;
	}
	
	// Multi traces return overlaps first and the blocking hit (if any) last, draw the full trace from the last result.
	DrawLineTrace(World, HitResults.Last(), DebugDrawParams);
	
	const int32 NumTouches = HitResults.Last().bBlockingHit ? HitResults.Num() - 1 : HitResults.Num();
	for (int32 i = 0; i < NumTouches; i++)
	{
		// Every earlier result is a touch (overlap) along the way.
		{
			if (DebugDrawParams.bDrawImpactPoint)
			{
				FTBDebugDrawParams ImpactPointParams = DebugDrawParams;
				ImpactPointParams.ContextString = FString::Printf(TEXT("Touch [%i]"), i);
				ImpactPointParams.Color = DebugDrawParams.ImpactPointColor;
				DrawLocation(World, HitResults[i].ImpactPoint, 6.0f, ImpactPointParams);
			}

			if (DebugDrawParams.bDrawImpactNormal)
			{
				FTBDebugDrawParams ImpactNormalParams = DebugDrawParams;
				ImpactNormalParams.ContextString.Reset();
				ImpactNormalParams.Color = DebugDrawParams.ImpactPointColor;
				DrawArrow(World, HitResults[i].ImpactPoint, HitResults[i].ImpactNormal.ToOrientationQuat(), 5.0f, 1.5f, ImpactNormalParams);
			}
		}
	}
#endif
}

void FTBDebugDrawLibrary::DrawSweepTrace(const UWorld* World, const FHitResult& HitResult, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation, const FTBDebugDrawTraceParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	FTBDebugDrawParams Params = DebugDrawParams;
	
	const FVector TextLocation = HitResult.TraceStart + (HitResult.Location - HitResult.TraceStart) / 2.0f;
	TBDebugDrawLibrary::DrawLabel(World, TextLocation, DebugDrawParams);

	if (DebugDrawParams.bDrawTrace)
	{
		Params.ContextString = "Start";
		DrawCollisionShape(World, HitResult.TraceStart, ShapeRotation, CollisionShape, Params);
		
		if (!HitResult.bStartPenetrating)
		{
			if (HitResult.bBlockingHit)
			{
				Params.ContextString.Reset();
				Params.Color = DebugDrawParams.HitColor;
				DrawArrowBetween(World, HitResult.TraceStart, HitResult.Location, 3.0f, Params);

				Params.Color = DebugDrawParams.Color;
				DrawArrowBetween(World, HitResult.Location, HitResult.TraceEnd, 3.0f, Params);
			}
			else
			{
				Params.ContextString.Reset();
				Params.Color = DebugDrawParams.Color;
				DrawArrowBetween(World, HitResult.TraceStart, HitResult.TraceEnd, 3.0f, Params);
			}
		}
	}

	if (HitResult.bBlockingHit)
	{
		Params.ContextString = "Hit";
		Params.Color = DebugDrawParams.HitColor;
		DrawCollisionShape(World, HitResult.Location, ShapeRotation, CollisionShape, Params);

		if (DebugDrawParams.bDrawImpactPoint)
		{
			Params.ContextString = "Impact Point";
			Params.Color = DebugDrawParams.ImpactPointColor;
			DrawLocation(World, HitResult.ImpactPoint, 6.0f, Params);
		}

		if (DebugDrawParams.bDrawImpactNormal)
		{
			Params.ContextString.Reset();
			Params.Color = DebugDrawParams.ImpactPointColor;
			DrawArrow(World, HitResult.ImpactPoint, HitResult.ImpactNormal.ToOrientationQuat(), 5.0f, 1.5f, Params);
		}
	}
	else
	{
		Params.ContextString = "No Hit";
		DrawCollisionShape(World, HitResult.TraceEnd, ShapeRotation, CollisionShape, Params);
	}
#endif
}

void FTBDebugDrawLibrary::DrawSweepTraceMulti(const UWorld* World, const TArray<FHitResult>& HitResults, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation, const FTBDebugDrawTraceParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (HitResults.IsEmpty() || !HitResults.IsValidIndex(0))
	{
		return;
	}
	
	// Multi sweeps return overlaps first and the blocking hit (if any) last, draw the full sweep from the last result.
	DrawSweepTrace(World, HitResults.Last(), CollisionShape, ShapeRotation, DebugDrawParams);
	FTBDebugDrawParams Params = DebugDrawParams;
	
	const int32 NumTouches = HitResults.Last().bBlockingHit ? HitResults.Num() - 1 : HitResults.Num();
	for (int32 i = 0; i < NumTouches; i++)
	{
		// Every earlier result is a touch (overlap) along the way.
		{
			Params.ContextString = FString::Printf(TEXT("Touch [%i]"), i);
			DrawCollisionShape(World, HitResults[i].Location, ShapeRotation, CollisionShape, Params);
			
			if (DebugDrawParams.bDrawImpactPoint)
			{
				FTBDebugDrawParams ImpactPointParams = DebugDrawParams;
				ImpactPointParams.ContextString = "Impact Point";
				ImpactPointParams.Color = DebugDrawParams.ImpactPointColor;
				DrawLocation(World, HitResults[i].ImpactPoint, 6.0f, ImpactPointParams);
			}

			if (DebugDrawParams.bDrawImpactNormal)
			{
				FTBDebugDrawParams ImpactNormalParams = DebugDrawParams;
				ImpactNormalParams.ContextString.Reset();
				ImpactNormalParams.Color = DebugDrawParams.ImpactPointColor;
				DrawArrow(World, HitResults[i].ImpactPoint, HitResults[i].ImpactNormal.ToOrientationQuat(), 5.0f, 1.5f, ImpactNormalParams);
			}
		}
	}
#endif
}

void FTBDebugDrawLibrary::DrawHitResult(const UWorld* World, const FHitResult& HitResult, bool bDrawHitComponent, bool bDrawOwnersName, const FTBDebugDrawTraceParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (DebugDrawParams.bDrawTrace)
	{
		DrawLineTrace(World, HitResult, DebugDrawParams);
	}

	if (bDrawHitComponent)
	{
		if (const UPrimitiveComponent* const PrimitiveComponent = GetValid(HitResult.GetComponent()))
		{
			FTBDebugDrawParams Params = DebugDrawParams;
			Params.ContextString.Reset();
			DrawPrimitiveComponent(World, PrimitiveComponent, Params);
		}
	}

	if (bDrawOwnersName)
	{
		if (const AActor* const Actor = GetValid(HitResult.GetActor()))
		{
			DrawText(World, Actor->GetActorLocation(), GetNameSafe(Actor), DebugDrawParams.Color.ToFColor(true));
		}
	}
#endif
}

void FTBDebugDrawLibrary::DrawHitResults(const UWorld* World, const TArray<FHitResult>& HitResults, bool bDrawComponents, bool bDrawOwnerNames, const FTBDebugDrawTraceParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	for (const FHitResult& HitResult : HitResults)
	{
		DrawHitResult(World, HitResult, bDrawComponents, bDrawOwnerNames, DebugDrawParams);
	}
#endif
}

void FTBDebugDrawLibrary::DrawWireBox(const UWorld* World, const FVector& Location, const FVector& Extent, const FQuat& Rotation, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	TBDebugDrawLibrary::DrawLabel(World, Location, DebugDrawParams);

	TBDebugDrawLibrary::DrawToBatcher(World, DebugDrawParams, [&] (ULineBatchComponent& LineBatcher, const FColor& Color, float LifeTime, uint8 DepthPriority)
	{
		LineBatcher.DrawBox(Location, Extent, Rotation, Color, LifeTime, DepthPriority, DebugDrawParams.Thickness);
	});
#endif
}

void FTBDebugDrawLibrary::DrawSolidBox(const UWorld* World, const FVector& Location, const FVector& Extent, const FQuat& Rotation, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	TBDebugDrawLibrary::DrawLabel(World, Location, DebugDrawParams);

	TBDebugDrawLibrary::DrawToBatcher(World, DebugDrawParams, [&] (ULineBatchComponent& LineBatcher, const FColor& Color, float LifeTime, uint8 DepthPriority)
	{
		LineBatcher.DrawSolidBox(FBox(-Extent, Extent), FTransform(Rotation, Location), Color, DepthPriority, LifeTime);
	});
#endif
}

void FTBDebugDrawLibrary::DrawWireSphere(const UWorld* World, const FVector& Location, const FQuat& Rotation, float Radius, float Segments, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	TBDebugDrawLibrary::DrawLabel(World, Location, DebugDrawParams);

	const int32 NumSegments = FMath::RoundToInt32(Segments);
	TArray<TBDebugDrawLibrary::FDebugLine> Lines;
	TBDebugDrawLibrary::AddCircle(Lines, Location, Rotation.GetUpVector(), Radius, NumSegments);
	TBDebugDrawLibrary::AddCircle(Lines, Location, Rotation.GetRightVector(), Radius, NumSegments);
	TBDebugDrawLibrary::AddCircle(Lines, Location, Rotation.GetForwardVector(), Radius, NumSegments);
	TBDebugDrawLibrary::DrawLines(World, Lines, DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawSphere(const UWorld* World, const FVector& Location, const FQuat& Rotation, float Radius, float Segments, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	TBDebugDrawLibrary::DrawLabel(World, Location, DebugDrawParams);

	TBDebugDrawLibrary::DrawToBatcher(World, DebugDrawParams, [&] (ULineBatchComponent& LineBatcher, const FColor& Color, float LifeTime, uint8 DepthPriority)
	{
		LineBatcher.DrawSphere(Location, Radius, FMath::RoundToInt32(Segments), Color, LifeTime, DepthPriority, DebugDrawParams.Thickness);
	});
#endif
}

void FTBDebugDrawLibrary::DrawLocation(const UWorld* World, const FVector& Location, float Size, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	DrawWireSphere(World, Location, FQuat::Identity, Size / 2.0f, 24.0f, DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawCapsule(const UWorld* World, const FVector& Location, const FQuat& Rotation, float HalfHeight, float Radius, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	TBDebugDrawLibrary::DrawLabel(World, Location, DebugDrawParams);

	TBDebugDrawLibrary::DrawToBatcher(World, DebugDrawParams, [&] (ULineBatchComponent& LineBatcher, const FColor& Color, float LifeTime, uint8 DepthPriority)
	{
		LineBatcher.DrawCapsule(Location, HalfHeight, Radius, Rotation, Color, LifeTime, DepthPriority, DebugDrawParams.Thickness);
	});
#endif
}

void FTBDebugDrawLibrary::DrawOverlap(const UWorld* World, const FOverlapResult& OverlapResult, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	DrawPrimitiveComponent(World, OverlapResult.GetComponent(), DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawOverlaps(const UWorld* World, const TArray<FOverlapResult>& OverlapResults, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	for (const FOverlapResult& Result : OverlapResults)
	{
		DrawPrimitiveComponent(World, Result.GetComponent(), DebugDrawParams);
	}
#endif
}

void FTBDebugDrawLibrary::TryDrawObjectBounds(UObject* Object, const FColor& Color)
{
#if WITH_TB_DEBUG_DRAW
	if (!IsValid(Object))
	{
		return;
	}
	
	AActor* FoundActor = nullptr;
	if (AActor* const IsActor = Cast<AActor>(Object))
	{
		FoundActor = IsActor;
	}
	else if (const UActorComponent* const IsActorComponent = Cast<UActorComponent>(Object))
	{
		FoundActor = IsActorComponent->GetOwner();
	}

	if (IsValid(FoundActor))
	{
		DrawActor(FoundActor->GetWorld(), FoundActor, { .Color = Color, .Thickness = 3.0f });
	}
#endif
}

void FTBDebugDrawLibrary::DrawActor(const UWorld* World, const AActor* Actor, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (!IsValid(Actor))
	{
		return;
	}
	
	// Use the actor's local space bounds so the box can be oriented with the actor. (GetActorBounds is already a world
	// axis aligned box, rotating that again would draw the wrong shape)
	const FBox LocalBounds = Actor->CalculateComponentsBoundingBoxInLocalSpace(true, false);
	if (!LocalBounds.IsValid)
	{
		return;
	}
	
	const FTransform& ActorTransform = Actor->GetActorTransform();
	const FVector Origin = ActorTransform.TransformPosition(LocalBounds.GetCenter());
	const FVector BoxExtent = LocalBounds.GetExtent() * ActorTransform.GetScale3D().GetAbs();
	DrawWireBox(World, Origin, BoxExtent, ActorTransform.GetRotation(), DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawPrimitiveComponent(const UWorld* World, const UPrimitiveComponent* PrimitiveComponent, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (!IsValid(PrimitiveComponent))
	{
		return;
	}

	FVector Location;
	FCollisionShape OverlappedShape;
	GetPrimitiveCollisionShape(PrimitiveComponent, Location, OverlappedShape);
	DrawCollisionShape(World, Location, PrimitiveComponent->GetComponentQuat(), OverlappedShape, DebugDrawParams);
#endif
}

bool FTBDebugDrawLibrary::DrawPrimitiveComponentCollision(const UWorld* World, const UPrimitiveComponent* PrimitiveComponent, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (!IsValid(PrimitiveComponent))
	{
		return false;
	}

	const USkeletalMeshComponent* const SkeletalMeshComponent = Cast<USkeletalMeshComponent>(PrimitiveComponent);
	if (IsValid(SkeletalMeshComponent) && !SkeletalMeshComponent->Bodies.IsEmpty())
	{
		FTBDebugDrawSkeletalMeshParams SkeletalMeshParams;
		static_cast<FTBDebugDrawParams&>(SkeletalMeshParams) = DebugDrawParams;
		SkeletalMeshParams.ShapeColor = DebugDrawParams.Color;
		SkeletalMeshParams.bDrawBones = false;
		SkeletalMeshParams.bDrawSockets = false;
		DrawSkeletalMeshComponent(World, SkeletalMeshComponent, NAME_None, SkeletalMeshParams);
		return true;
	}

	// Get the component's own body, as a welded component would return the body it's welded to.
	const FBodyInstance* const BodyInstance = PrimitiveComponent->GetBodyInstance(NAME_None, false);
	const UBodySetup* const BodySetup = BodyInstance ? BodyInstance->GetBodySetup() : nullptr;

	// If complex collision is used as simple, then the simple shapes aren't what we collide with.
	if (IsValid(BodySetup) && BodySetup->GetCollisionTraceFlag() == CTF_UseComplexAsSimple)
	{
		return false;
	}

	const int32 NumShapes = IsValid(BodySetup) ? BodySetup->AggGeom.SphereElems.Num() + BodySetup->AggGeom.BoxElems.Num()
		+ BodySetup->AggGeom.SphylElems.Num() + BodySetup->AggGeom.ConvexElems.Num() : 0;
	if (NumShapes == 0)
	{
		return false;
	}

	DrawAggregateGeometry(World, BodySetup->AggGeom, PrimitiveComponent->GetComponentTransform(), DebugDrawParams);
	return true;
#else
	return false;
#endif
}

bool FTBDebugDrawLibrary::DrawPrimitiveComponentComplexCollision(const UWorld* World, const UPrimitiveComponent* PrimitiveComponent, const FVector& Location, float Radius, int32 MaxTriangles, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (!IsValid(PrimitiveComponent))
	{
		return false;
	}

	const FBodyInstance* const BodyInstance = PrimitiveComponent->GetBodyInstance(NAME_None, false);
	const UBodySetup* const BodySetup = BodyInstance ? BodyInstance->GetBodySetup() : nullptr;
	if (!IsValid(BodySetup) || BodySetup->TriMeshGeometries.IsEmpty())
	{
		return false;
	}

	TBDebugDrawLibrary::DrawLabel(World, Location, DebugDrawParams);

	// Test the triangles in the local space of the mesh, so that we only transform the ones we draw.
	const FTransform& ComponentTransform = PrimitiveComponent->GetComponentTransform();
	const FVector LocalLocation = ComponentTransform.InverseTransformPosition(Location);
	const double LocalRadius = Radius / FMath::Max(ComponentTransform.GetScale3D().GetAbsMin(), UE_DOUBLE_KINDA_SMALL_NUMBER);

	TArray<TBDebugDrawLibrary::FDebugLine> Lines;
	int32 NumTrianglesLeft = MaxTriangles;
	for (const Chaos::FTriangleMeshImplicitObjectPtr& TriangleMesh : BodySetup->TriMeshGeometries)
	{
		if (!TriangleMesh.IsValid())
		{
			continue;
		}

		const Chaos::FTriangleMeshImplicitObject::ParticlesType& Vertices = TriangleMesh->Particles();
		const Chaos::FTrimeshIndexBuffer& IndexBuffer = TriangleMesh->Elements();
		const bool bLargeIndices = IndexBuffer.RequiresLargeIndices();
		const int32 NumVertices = static_cast<int32>(Vertices.Size());
		const int32 NumTriangles = bLargeIndices ? IndexBuffer.GetLargeIndexBuffer().Num() : IndexBuffer.GetSmallIndexBuffer().Num();
		for (int32 i = 0; i < NumTriangles && NumTrianglesLeft > 0; ++i)
		{
			FVector Corners[3];
			bool bValidTriangle = true;
			for (int32 Corner = 0; Corner < 3; ++Corner)
			{
				const int32 VertexIndex = bLargeIndices ? IndexBuffer.GetLargeIndexBuffer()[i][Corner] : IndexBuffer.GetSmallIndexBuffer()[i][Corner];
				if (VertexIndex < 0 || VertexIndex >= NumVertices)
				{
					bValidTriangle = false;
					break;
				}

				Corners[Corner] = FVector(Vertices.GetX(VertexIndex));
			}

			// Test the bounds of the triangle, as it's cheap and never misses a triangle that's in range.
			if (!bValidTriangle || FBox(Corners, 3).ComputeSquaredDistanceToPoint(LocalLocation) > FMath::Square(LocalRadius))
			{
				continue;
			}

			TBDebugDrawLibrary::AddTriangle(Lines, ComponentTransform.TransformPosition(Corners[0]),
				ComponentTransform.TransformPosition(Corners[1]), ComponentTransform.TransformPosition(Corners[2]));
			--NumTrianglesLeft;
		}
	}

	TBDebugDrawLibrary::DrawLines(World, Lines, DebugDrawParams);
	return true;
#else
	return false;
#endif
}

void FTBDebugDrawLibrary::DrawSkeletalMeshComponent(const UWorld* World, const USkeletalMeshComponent* SkeletalMeshComponent, const FName OptionalRootBone, const FTBDebugDrawSkeletalMeshParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (!IsValid(SkeletalMeshComponent) || !DebugDrawParams.IsValid())
	{
		return;
	}

	const USkeletalMesh* const SkeletalMesh = SkeletalMeshComponent->GetSkeletalMeshAsset();
	if (!IsValid(SkeletalMesh))
	{
		return;
	}
	
	const FVector TextLocation = SkeletalMeshComponent->GetComponentLocation() + FVector(0.0f, 0.0f, SkeletalMeshComponent->Bounds.BoxExtent.GetMax());
	TBDebugDrawLibrary::DrawLabel(World, TextLocation, DebugDrawParams);
	
	FTBDebugDrawParams Params = DebugDrawParams;
	Params.ContextString.Reset();
	
	TArray<TBDebugDrawLibrary::FDebugLine> BoneLines;
	const FReferenceSkeleton& ReferenceSkeleton = SkeletalMesh->GetRefSkeleton();
	for (int32 BoneIdx = 0; BoneIdx < ReferenceSkeleton.GetNum(); ++BoneIdx)
	{
		const FName BoneName = SkeletalMeshComponent->GetBoneName(BoneIdx);
		if (BoneName.IsNone())
		{
			continue;
		}

		if (!OptionalRootBone.IsNone() && !SkeletalMeshComponent->BoneIsChildOf(BoneName, OptionalRootBone))
		{
			continue;
		}
		
		const FTransform BoneTransform = SkeletalMeshComponent->GetBoneTransform(BoneName, RTS_World);

		// The root bone has no parent so there is no line to draw, but it can still have a body.
		const FName ParentBoneName = SkeletalMeshComponent->GetParentBone(BoneName);
		if (DebugDrawParams.bDrawBones && !ParentBoneName.IsNone())
		{
			BoneLines.Add({ BoneTransform.GetLocation(), SkeletalMeshComponent->GetBoneLocation(ParentBoneName, EBoneSpaces::WorldSpace) });
		}

		if (DebugDrawParams.bDrawShapes)
		{
			FBodyInstance* const BodyInstance = SkeletalMeshComponent->GetBodyInstance(BoneName);
			if (!BodyInstance)
			{
				continue;
			}

			if (const USkeletalBodySetup* const BodySetup = GetValid(Cast<USkeletalBodySetup>(BodyInstance->BodySetup.Get())))
			{
				Params.Color = DebugDrawParams.ShapeColor;
				DrawAggregateGeometry(World, BodySetup->AggGeom, BoneTransform, Params);
			}
		}
	}

	TBDebugDrawLibrary::DrawLines(World, BoneLines, DebugDrawParams);

	if (DebugDrawParams.bDrawSockets)
	{
		Params.Color = DebugDrawParams.SocketColor;
		for (const FName SocketName : SkeletalMeshComponent->GetAllSocketNames())
		{
			if (!OptionalRootBone.IsNone() && !SkeletalMeshComponent->BoneIsChildOf(SkeletalMeshComponent->GetSocketBoneName(SocketName), OptionalRootBone))
			{
				continue;
			}
			
			const FTransform SocketTransform = SkeletalMeshComponent->GetSocketTransform(SocketName, RTS_World);
			Params.ContextString = SocketName.ToString();
			DrawAxis(World, SocketTransform.GetLocation(), SocketTransform.GetRotation(), ETBDebugAxis::All, 5.0f, Params);
		}
	}
#endif
}

void FTBDebugDrawLibrary::DrawAggregateGeometry(const UWorld* World, const FKAggregateGeom& AggregateGeometry, const FTransform& Transform, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	TBDebugDrawLibrary::DrawLabel(World, Transform.GetLocation(), DebugDrawParams);

	FTBDebugDrawParams Params = DebugDrawParams;
	Params.ContextString.Reset();

	const FVector Scale = Transform.GetScale3D();

	for (const FKBoxElem& BoxElem : AggregateGeometry.BoxElems)
	{
		// The box element stores its full size in its local space, scale it and orient it with the transform.
		const FVector ShapeLocation = Transform.TransformPosition(BoxElem.Center);
		const FQuat ShapeQuat = Transform.GetRotation() * BoxElem.Rotation.Quaternion();
		const FVector BoxExtent = FVector(BoxElem.X, BoxElem.Y, BoxElem.Z) * 0.5f * Scale.GetAbs();

		DrawWireBox(World, ShapeLocation, BoxExtent, ShapeQuat, Params);
	}

	for (const FKSphereElem& SphereElem : AggregateGeometry.SphereElems)
	{
		const FVector ShapeLocation = Transform.TransformPosition(SphereElem.Center);

		DrawWireSphere(World, ShapeLocation, Transform.GetRotation(), SphereElem.Radius * Scale.GetAbsMin(), 24.0f, Params);
	}

	for (const FKSphylElem& CapsuleElem : AggregateGeometry.SphylElems)
	{
		const FVector ShapeLocation = Transform.TransformPosition(CapsuleElem.Center);
		const FQuat ShapeQuat = Transform.GetRotation() * CapsuleElem.Rotation.Quaternion();
		const float ScaledHalfHeight = CapsuleElem.GetScaledHalfLength(Scale);
		const float ScaledRadius = CapsuleElem.GetScaledRadius(Scale);

		DrawCapsule(World, ShapeLocation, ShapeQuat, ScaledHalfHeight, ScaledRadius, Params);
	}

	TArray<TBDebugDrawLibrary::FDebugLine> ConvexLines;
	for (const FKConvexElem& ConvexElem : AggregateGeometry.ConvexElems)
	{
		// Draw the hull using the edges of its triangles.
		const FTransform ConvexTransform = ConvexElem.GetTransform() * Transform;
		const TArray<FVector>& Vertices = ConvexElem.VertexData;
		const TArray<int32>& Indices = ConvexElem.IndexData;
		for (int32 i = 0; i + 2 < Indices.Num(); i += 3)
		{
			if (!Vertices.IsValidIndex(Indices[i]) || !Vertices.IsValidIndex(Indices[i + 1]) || !Vertices.IsValidIndex(Indices[i + 2]))
			{
				continue;
			}

			TBDebugDrawLibrary::AddTriangle(ConvexLines, ConvexTransform.TransformPosition(Vertices[Indices[i]]),
				ConvexTransform.TransformPosition(Vertices[Indices[i + 1]]), ConvexTransform.TransformPosition(Vertices[Indices[i + 2]]));
		}
	}

	TBDebugDrawLibrary::DrawLines(World, ConvexLines, DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawCollisionShape(const UWorld* World, const FVector& Location, const FQuat& Rotation, const FCollisionShape& CollisionShape, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	TBDebugDrawLibrary::DrawLabel(World, Location, DebugDrawParams);

	FTBDebugDrawParams Params = DebugDrawParams;
	Params.ContextString.Reset();
	
	switch (CollisionShape.ShapeType)
	{
		case ECollisionShape::Box:
		{
			const FVector BoxExtent = CollisionShape.GetExtent();
			DrawWireBox(World, Location, BoxExtent, Rotation, Params);
			break;
		}
		case ECollisionShape::Sphere:
		{
			const float Radius = CollisionShape.GetSphereRadius();
			DrawWireSphere(World, Location, Rotation, Radius, 24.0f, Params);
			break;
		}
		case ECollisionShape::Capsule:
		{
			const float Radius = CollisionShape.GetCapsuleRadius();
			const float HalfHeight = CollisionShape.GetCapsuleHalfHeight();
			DrawCapsule(World, Location, Rotation, HalfHeight, Radius, Params);
			break;
		}
		default: break;
	}
#endif
}

void FTBDebugDrawLibrary::DrawWirePlane(const UWorld* World, const FVector& Location, const FQuat& Rotation, const FVector2D& Size, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	TBDebugDrawLibrary::DrawLabel(World, Location, DebugDrawParams);
	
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
	
	TBDebugDrawLibrary::DrawLines(World, {
		{ Verts[0], Verts[1] },
		{ Verts[1], Verts[2] },
		{ Verts[2], Verts[3] },
		{ Verts[3], Verts[0] },
		{ Verts[0], Verts[2] },
		{ Verts[1], Verts[3] } }, DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawWirePlane(const UWorld* World, const FVector& Location, const FQuat& Rotation, float Size, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	DrawWirePlane(World, Location, Rotation, FVector2D(Size), DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawSolidPlane(const UWorld* World, const FVector& Location, const FQuat& Rotation, const FVector2D& Size, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	TBDebugDrawLibrary::DrawLabel(World, Location, DebugDrawParams);
	
	const FVector Normal = Rotation.GetUpVector();
	FVector U;
	FVector V;
	Normal.FindBestAxisVectors(U, V);
	U *= Size.Y;
	V *= Size.X;

	const TArray<FVector> Verts = { Location + U + V, Location - U + V, Location + U - V, Location - U - V };
	const TArray<int32> Indices = { 0, 2, 1, 1, 2, 3 };
	TBDebugDrawLibrary::DrawToBatcher(World, DebugDrawParams, [&] (ULineBatchComponent& LineBatcher, const FColor& Color, float LifeTime, uint8 DepthPriority)
	{
		LineBatcher.DrawMesh(Verts, Indices, Color, DepthPriority, LifeTime);

		// Draw an arrow to show which way the plane is facing.
		LineBatcher.DrawDirectionalArrow(Location, Location + Normal * 16.0, 8.0f, FColor::White, LifeTime, DepthPriority, 0.0f);
	});
#endif
}

void FTBDebugDrawLibrary::DrawSolidPlane(const UWorld* World, const FVector& Location, const FQuat& Rotation, float Size, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	DrawSolidPlane(World, Location, Rotation, FVector2D(Size), DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawPerspectiveFrustum(const UWorld* World, const FVector& Location, const FQuat& Rotation, float NearPlane, float FarPlane, float FOV, float AspectRatio, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	const FVector TextLocation = Location + (Rotation.GetForwardVector() * (FarPlane / 2.0f));
	TBDebugDrawLibrary::DrawLabel(World, TextLocation, DebugDrawParams);
	
	// Modified from Epics FDrawFrustumSceneProxy::GetDynamicMeshElements

	FVector Direction(1,0,0);
	FVector LeftVector(0,1,0);
	FVector UpVector(0,0,1);

	FVector Verts[8];

	// FOVAngle controls the horizontal angle.
	const float HozHalfAngleInRadians = FMath::DegreesToRadians(FOV * 0.5f);

	float HozLength;
	float VertLength;
	
	if (FOV > 0.0f)
	{
		HozLength = NearPlane * FMath::Tan(HozHalfAngleInRadians);
		VertLength = HozLength / AspectRatio;
	}
	else
	{
		const float OrthoWidth = (FOV == 0.0f) ? 1000.0f : -FOV;
		HozLength = OrthoWidth * 0.5f;
		VertLength = HozLength / AspectRatio;
	}

	// Near plane verts
	Verts[0] = (Direction * NearPlane) + (UpVector * VertLength) + (LeftVector * HozLength);
	Verts[1] = (Direction * NearPlane) + (UpVector * VertLength) - (LeftVector * HozLength);
	Verts[2] = (Direction * NearPlane) - (UpVector * VertLength) - (LeftVector * HozLength);
	Verts[3] = (Direction * NearPlane) - (UpVector * VertLength) + (LeftVector * HozLength);

	if (FOV > 0.0f)
	{
		HozLength = FarPlane * FMath::Tan(HozHalfAngleInRadians);
		VertLength = HozLength / AspectRatio;
	}

	// Far plane verts
	Verts[4] = (Direction * FarPlane) + (UpVector * VertLength) + (LeftVector * HozLength);
	Verts[5] = (Direction * FarPlane) + (UpVector * VertLength) - (LeftVector * HozLength);
	Verts[6] = (Direction * FarPlane) - (UpVector * VertLength) - (LeftVector * HozLength);
	Verts[7] = (Direction * FarPlane) - (UpVector * VertLength) + (LeftVector * HozLength);

	const FTransform FrustemTransform = FTransform(Rotation, Location, FVector(1.0));
	for (int32 X = 0; X < 8; ++X)
	{
		Verts[X] = FrustemTransform.TransformPosition(Verts[X]);
	}
	
	// Draw the edges of the near plane, the far plane, and the ones that connect them.
	TArray<TBDebugDrawLibrary::FDebugLine> Lines;
	for (int32 CornerIdx = 0; CornerIdx < 4; ++CornerIdx)
	{
		const int32 NextCornerIdx = (CornerIdx + 1) % 4;
		Lines.Add({ Verts[CornerIdx], Verts[NextCornerIdx] });
		Lines.Add({ Verts[CornerIdx + 4], Verts[NextCornerIdx + 4] });
		Lines.Add({ Verts[CornerIdx], Verts[CornerIdx + 4] });
	}

	TBDebugDrawLibrary::DrawLines(World, Lines, DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawOrthographicFrustum(const UWorld* World, const FVector& Location, const FQuat& Rotation, float NearPlane, float FarPlane, float OrthoWidth, float AspectRatio, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	const float OrthoHeight = OrthoWidth / AspectRatio;
			
	const float ClosePlane = FMath::Min(NearPlane, FarPlane);
	const float DistantPlane = FMath::Max(NearPlane, FarPlane);
	
	// The box is centered between the two planes, so we need half of the distance between them.
	FVector OrthographicBounds;
	OrthographicBounds.X = (DistantPlane - ClosePlane) / 2.0f;
	OrthographicBounds.Y = OrthoWidth / 2.0f;
	OrthographicBounds.Z = OrthoHeight / 2.0f;

	const FVector CentreLocation = Location + (Rotation.GetForwardVector() * ((DistantPlane + ClosePlane) / 2.0f));
	FCollisionShape OrthographicBox = FCollisionShape::MakeBox(OrthographicBounds);
			
	DrawCollisionShape(World, CentreLocation, Rotation, OrthographicBox, DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawAxis(const UWorld* World, const FVector& Location, const FQuat& Rotation, const ETBDebugAxis Axis, float Size, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	TBDebugDrawLibrary::DrawLabel(World, Location, DebugDrawParams);
	
	FTBDebugDrawParams Params = DebugDrawParams;
	Params.ContextString.Reset();

	FVector EndLocation;
	switch (Axis)
	{
		case ETBDebugAxis::Forward:
		{
			EndLocation = Location + (Rotation.GetForwardVector() * Size);
			break;
		}
		case ETBDebugAxis::Right:
		{
			EndLocation = Location + (Rotation.GetRightVector() * Size);
			break;
		}
		case ETBDebugAxis::Up:
		{
			EndLocation = Location + (Rotation.GetUpVector() * Size);
			break;
		}
		case ETBDebugAxis::All:
		{
			Params.Color = FColor::Red;
			DrawLine(World, Location, Location + Rotation.GetForwardVector() * Size, Params);

			Params.Color = FColor::Green;
			DrawLine(World, Location, Location + Rotation.GetRightVector() * Size, Params);

			Params.Color = FColor::Blue;
			DrawLine(World, Location, Location + Rotation.GetUpVector() * Size, Params);
			return;
		}
	}

	DrawLine(World, Location, EndLocation, Params);
#endif
}

void FTBDebugDrawLibrary::DrawAxisAsArrow(const UWorld* World, const FVector& Location, const FQuat& Rotation, const ETBDebugAxis Axis, float Size, float ArrowHeadSize, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	TBDebugDrawLibrary::DrawLabel(World, Location, DebugDrawParams);
	
	FTBDebugDrawParams Params = DebugDrawParams;
	Params.ContextString.Reset();
	
	FQuat AxisRotation;
	switch (Axis)
	{
		case ETBDebugAxis::Forward:
		{
			AxisRotation = Rotation;
			break;
		}
		case ETBDebugAxis::Right:
		{
			FMatrix RotationMatrix = FMatrix::Identity;
			RotationMatrix.SetAxis(0, Rotation.GetRightVector()); 
			RotationMatrix.SetAxis(1, -Rotation.GetForwardVector()); 
			RotationMatrix.SetAxis(2, Rotation.GetUpVector()); 
			AxisRotation = RotationMatrix.ToQuat();
			break;
		}
		case ETBDebugAxis::Up:
		{
			FMatrix RotationMatrix = FMatrix::Identity;
			RotationMatrix.SetAxis(0, Rotation.GetUpVector()); 
			RotationMatrix.SetAxis(1, Rotation.GetRightVector()); 
			RotationMatrix.SetAxis(2, -Rotation.GetForwardVector()); 
			AxisRotation = RotationMatrix.ToQuat();
			break;
		}
		case ETBDebugAxis::All:
		{
			Params.Color = FColor::Red;
			DrawAxisAsArrow(World, Location, Rotation, ETBDebugAxis::Forward, Size, ArrowHeadSize, Params);
				
			Params.Color = FColor::Green;
			DrawAxisAsArrow(World, Location, Rotation, ETBDebugAxis::Right, Size, ArrowHeadSize, Params);

			Params.Color = FColor::Blue;
			DrawAxisAsArrow(World, Location, Rotation, ETBDebugAxis::Up, Size, ArrowHeadSize, Params);
			return;
		}
	}

	DrawArrow(World, Location, AxisRotation, Size, ArrowHeadSize, Params);
#endif
}

void FTBDebugDrawLibrary::DrawArrow(const UWorld* World, const FVector& Location, const FQuat& Rotation, float Length, float ArrowHeadSize, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	TBDebugDrawLibrary::DrawLabel(World, Location + FVector(0.0, 0.0, 10.0), DebugDrawParams);
	
	const FVector ArrowEndLocation = Location + (Rotation.GetForwardVector() * Length);
	const FVector ArrowBackLocation = ArrowEndLocation - (Rotation.GetForwardVector() * ArrowHeadSize);
	const FVector ArrowUpOffset = Rotation.GetUpVector() * ArrowHeadSize;
	const FVector ArrowRightOffset = Rotation.GetRightVector() * ArrowHeadSize;

	TBDebugDrawLibrary::DrawLines(World, {
		{ Location, ArrowEndLocation },
		{ ArrowBackLocation + ArrowUpOffset, ArrowEndLocation },
		{ ArrowBackLocation - ArrowUpOffset, ArrowEndLocation },
		{ ArrowBackLocation + ArrowRightOffset, ArrowEndLocation },
		{ ArrowBackLocation - ArrowRightOffset, ArrowEndLocation } }, DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawArrowBetween(const UWorld* World, const FVector& Start, const FVector& End, float ArrowHeadSize, const FTBDebugDrawParams& DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	const FVector ArrowForward = (End - Start).GetSafeNormal();
	const FQuat ArrowRotation = ArrowForward.ToOrientationQuat();
	const float ArrowSize = FVector::Dist(Start, End);
	DrawArrow(World, Start, ArrowRotation, ArrowSize, ArrowHeadSize, DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawText(const UWorld* World, const FVector& Location, const FString& Text, const FColor& Color, float LifeTime, float Size, bool bShadow)
{
#if WITH_TB_DEBUG_DRAW
	if (!TBDebugDrawLibrary::CanDraw(World))
	{
		return;
	}

	if (World->GetNetMode() == NM_DedicatedServer)
	{
#if WITH_EDITOR
		for (const UWorld* const ClientWorld : TBDebugDrawLibrary::GetPIEClientWorlds())
		{
			DrawText(ClientWorld, Location, Text, TBDebugDrawLibrary::GetServerColor(Color), LifeTime, Size, bShadow);
		}
#endif
		return;
	}

	// Use the HUD to draw the text, as DrawDebugString is compiled out of Test builds.
	for (FConstPlayerControllerIterator PlayerIt = World->GetPlayerControllerIterator(); PlayerIt; ++PlayerIt)
	{
		const APlayerController* const PlayerController = PlayerIt->Get();
		if (IsValid(PlayerController) && IsValid(PlayerController->MyHUD) && IsValid(PlayerController->Player))
		{
			PlayerController->MyHUD->AddDebugText(Text, World->GetWorldSettings(), FMath::Max(LifeTime, 0.0f), Location, Location, Color,
				true, true, false, nullptr, Size, bShadow);
		}
	}
#endif
}

void FTBDebugDrawLibrary::GetPrimitiveCollisionShape(const UPrimitiveComponent* PrimitiveComponent, FVector& OutLocation, FCollisionShape& OutCollisionShape)
{
	if (!IsValid(PrimitiveComponent))
	{
		OutLocation = FVector::ZeroVector;
		OutCollisionShape = FCollisionShape();
		return;
	}
	
	OutLocation = PrimitiveComponent->GetComponentLocation();
	OutCollisionShape = PrimitiveComponent->GetCollisionShape();
	
	if (OutCollisionShape.IsBox() && !PrimitiveComponent->IsA(UBoxComponent::StaticClass()))
	{
		const FBoxSphereBounds LocalBounds = PrimitiveComponent->GetLocalBounds();
		const FTransform& ComponentTransform = PrimitiveComponent->GetComponentTransform();

		// NOTE: This only really applies for the default primitive components GetCollisionShape implementation.
		
		// If we are a box we want the actual shape of the box collision with rotation applied.
		// Epic by default just does it without taking the components rotation into account.
		// Negative scale mirrors the box, the extent itself must stay positive.
		OutCollisionShape = FCollisionShape::MakeBox(LocalBounds.BoxExtent * ComponentTransform.GetScale3D().GetAbs());

		// The local bounds are in component space, so transform the origin instead of adding it as an offset.
		OutLocation = ComponentTransform.TransformPosition(LocalBounds.Origin);
	}
}

void UTBDebugDrawBlueprintLibrary::DrawLine(const UObject* WorldContextObject, const FVector Start, const FVector End, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawLine(World, Start, End, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawDistance(const UObject* WorldContextObject, const FVector Start, const FVector End, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawDistance(World, Start, End, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawCircle(const UObject* WorldContextObject, const FVector Location, const FVector ForwardVector, float Radius, int32 Segments, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawCircle(World, Location, ForwardVector, Radius, Segments, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawLineTrace(const UObject* WorldContextObject, const FHitResult HitResult, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawLineTrace(World, HitResult, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawLineTraceMulti(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawLineTraceMulti(World, HitResults, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawBoxSweepTrace(const UObject* WorldContextObject, const FHitResult HitResult, const FVector HalfExtent, const FRotator BoxRotation, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawSweepTrace(World, HitResult, FCollisionShape::MakeBox(HalfExtent), BoxRotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawSphereSweepTrace(const UObject* WorldContextObject, const FHitResult HitResult, float Radius, const FRotator SphereRotation, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawSweepTrace(World, HitResult, FCollisionShape::MakeSphere(Radius), SphereRotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawCapsuleSweepTrace(const UObject* WorldContextObject, const FHitResult HitResult, float HalfHeight, float Radius, const FRotator CapsuleRotation, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawSweepTrace(World, HitResult, FCollisionShape::MakeCapsule(Radius, HalfHeight), CapsuleRotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawBoxSweepTraceMulti(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, const FVector HalfExtent, const FRotator BoxRotation, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawSweepTraceMulti(World, HitResults, FCollisionShape::MakeBox(HalfExtent), BoxRotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawSphereSweepTraceMulti(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, float Radius, const FRotator SphereRotation, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawSweepTraceMulti(World, HitResults, FCollisionShape::MakeSphere(Radius), SphereRotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawCapsuleSweepTraceMulti(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, float HalfHeight, float Radius, const FRotator CapsuleRotation, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawSweepTraceMulti(World, HitResults, FCollisionShape::MakeCapsule(Radius, HalfHeight), CapsuleRotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawHitResult(const UObject* WorldContextObject, const FHitResult HitResult, bool bDrawComponent, bool bDrawOwnersName, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawHitResult(World, HitResult, bDrawComponent, bDrawOwnersName, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawHitResults(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, bool bDrawComponents, bool bDrawOwnerNames, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawHitResults(World, HitResults, bDrawComponents, bDrawOwnerNames, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawWireBox(const UObject* WorldContextObject, const FVector Location, const FVector Extent, const FRotator Rotation, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawWireBox(World, Location, Extent, Rotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawSolidBox(const UObject* WorldContextObject, const FVector Location, const FVector Extent, const FRotator Rotation, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawSolidBox(World, Location, Extent, Rotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawWireSphere(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float Radius, float Segments, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawWireSphere(World, Location, Rotation.Quaternion(), Radius, Segments, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawSphere(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float Radius, float Segments, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawSphere(World, Location, Rotation.Quaternion(), Radius, Segments, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawLocation(const UObject* WorldContextObject, const FVector Location, float Size, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawLocation(World, Location, Size, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawCapsule(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float HalfHeight, float Radius, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawCapsule(World, Location, Rotation.Quaternion(), HalfHeight, Radius, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawPrimitiveComponent(const UObject* WorldContextObject, const UPrimitiveComponent* PrimitiveComponent, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawPrimitiveComponent(World, PrimitiveComponent, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawActor(const UObject* WorldContextObject, const AActor* Actor, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawActor(World, Actor, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawSkeletalMeshComponent(const UObject* WorldContextObject, const USkeletalMeshComponent* SkeletalMeshComponent, const FName OptionalRootBone, const FTBDebugDrawSkeletalMeshParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawSkeletalMeshComponent(World, SkeletalMeshComponent, OptionalRootBone, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawWirePlane(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, const FVector2D Size, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawWirePlane(World, Location, Rotation.Quaternion(), Size, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawSolidPlane(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, const FVector2D Size, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawSolidPlane(World, Location, Rotation.Quaternion(), Size, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawPerspectiveFrustum(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float NearPlane, float FarPlane, float FOV, float AspectRatio, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawPerspectiveFrustum(World, Location, Rotation.Quaternion(), NearPlane, FarPlane, FOV, AspectRatio, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawOrthographicFrustum(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float NearPlane, float FarPlane, float OrthoWidth, float AspectRatio, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawOrthographicFrustum(World, Location, Rotation.Quaternion(), NearPlane, FarPlane, OrthoWidth, AspectRatio, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawAxis(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, const ETBDebugAxis Axis, float Size, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawAxis(World, Location, Rotation.Quaternion(), Axis, Size, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawAxisAsArrow(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, const ETBDebugAxis Axis, float Size, float ArrowHeadSize, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawAxisAsArrow(World, Location, Rotation.Quaternion(), Axis, Size, ArrowHeadSize, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawArrow(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float Length, float ArrowHeadSize, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawArrow(World, Location, Rotation.Quaternion(), Length, ArrowHeadSize, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawArrowBetween(const UObject* WorldContextObject, const FVector Start, const FVector End, float ArrowHeadSize, const FTBDebugDrawParams DebugDrawParams)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawArrowBetween(World, Start, End, ArrowHeadSize, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawText(const UObject* WorldContextObject, const FVector Location, const FString Text, const FLinearColor Color, float LifeTime, float Size, bool bShadow)
{
#if WITH_TB_DEBUG_DRAW
	if (const UWorld* const World = TBDebugDrawLibrary::GetContextWorld(WorldContextObject))
	{
		FTBDebugDrawLibrary::DrawText(World, Location, Text, Color.ToFColor(true), LifeTime, Size, bShadow);
	}
#endif
}
