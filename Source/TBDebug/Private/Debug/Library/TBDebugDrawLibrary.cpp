// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Library/TBDebugDrawLibrary.h"

#include <Engine/World.h>
#include <Engine/SkeletalMesh.h>
#include <Engine/OverlapResult.h>
#include <Components/PrimitiveComponent.h>
#include <Components/SkeletalMeshComponent.h>
#include <Components/BoxComponent.h>

#include <BodySetupCore.h>
#include <PhysicsEngine/SkeletalBodySetup.h>

#if ENABLE_DRAW_DEBUG
#include <DrawDebugHelpers.h>
#endif

FTBDebugDrawParams		FTBDebugDrawParams::DefaultParams;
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
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Start + FVector(0.0, 0.0, 10.0), DebugDrawParams.ContextString.GetValue(),
			DebugDrawParams.ContextStringColor.ToFColor(true), DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}

	DrawDebugLine(World, Start, End, DebugDrawParams.Color.ToFColor(true), DebugDrawParams.bPersistent, DebugDrawParams.LifeTime,
		DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
#endif
}

void FTBDebugDrawLibrary::DrawDistance(const UWorld* World, const FVector& Start, const FVector& End, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	FString DistanceString = FString::Printf(TEXT("Distance: %f"), FVector::Dist(Start, End));
	if (DebugDrawParams.ContextString.IsSet())
	{
		DistanceString = DistanceString + " - " + DebugDrawParams.ContextString.GetValue();
	}

	DrawText(World, Start + FVector(0.0, 0.0, 10.0), DistanceString, DebugDrawParams.ContextStringColor.ToFColor(true),
		DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);

	DrawDebugLine(World, Start, End, DebugDrawParams.Color.ToFColor(true), DebugDrawParams.bPersistent, DebugDrawParams.LifeTime,
		DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
#endif
}

void FTBDebugDrawLibrary::DrawCircle(const UWorld* World, const FVector& Location, const FVector& ForwardVector, float Radius, int32 Segments, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true), DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}
	
	const FVector RightVector = ForwardVector.Cross(FVector::UpVector);
	::DrawCircle(World, Location, ForwardVector, RightVector, DebugDrawParams.Color.ToFColor(true), Radius,
		Segments, false, -1, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
#endif
}

void FTBDebugDrawLibrary::DrawLineTrace(const UWorld* World, const FHitResult& HitResult, const FTBDebugDrawTraceParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	FTBDebugDrawParams Params = DebugDrawParams;

	if (DebugDrawParams.ContextString.IsSet())
	{
		const FVector TextLocation = HitResult.TraceStart + (HitResult.Location - HitResult.TraceStart) / 2.0f;
		DrawText(World, TextLocation, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true), DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}
	
	if (DebugDrawParams.bDrawTrace)
	{
		Params.ContextString = "Start";
		DrawLocation(World, HitResult.ImpactPoint, 6.0f, Params);
		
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
#if ENABLE_DRAW_DEBUG
	if (HitResults.IsEmpty() || !HitResults.IsValidIndex(0))
	{
		return;
	}
	
	DrawLineTrace(World, HitResults[0], DebugDrawParams);
	
	for (int32 i = 1; i < HitResults.Num(); i++)
	{
		if (HitResults[i].bBlockingHit)
		{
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

void FTBDebugDrawLibrary::DrawSweepTrace(const UWorld* World, const FHitResult& HitResult, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation, const FTBDebugDrawTraceParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	FTBDebugDrawParams Params = DebugDrawParams;
	
	if (DebugDrawParams.ContextString.IsSet())
	{
		const FVector TextLocation = HitResult.TraceStart + (HitResult.Location - HitResult.TraceStart) / 2.0f;
		DrawText(World, TextLocation, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true), DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}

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
#if ENABLE_DRAW_DEBUG
	if (HitResults.IsEmpty() || !HitResults.IsValidIndex(0))
	{
		return;
	}
	
	DrawSweepTrace(World, HitResults[0], CollisionShape, ShapeRotation, DebugDrawParams);
	FTBDebugDrawParams Params = DebugDrawParams;
	
	for (int32 i = 1; i < HitResults.Num(); i++)
	{
		if (HitResults[i].bBlockingHit)
		{
			Params.ContextString = FString::Printf(TEXT("Hit [%i]"), i);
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
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.bDrawTrace)
	{
		DrawLineTrace(World, HitResult, DebugDrawParams);
	}

	if (bDrawHitComponent)
	{
		const UPrimitiveComponent* const PrimitiveComponent = HitResult.GetComponent();
		if (IsValid(PrimitiveComponent))
		{
			FTBDebugDrawParams Params = DebugDrawParams;
			Params.ContextString.Reset();
			DrawPrimitiveComponent(World, PrimitiveComponent, Params);
		}
	}

	if (bDrawOwnersName)
	{
		const AActor* const Actor = HitResult.GetActor();
		if (IsValid(Actor))
		{
			DrawText(World, Actor->GetActorLocation(), GetNameSafe(Actor), DebugDrawParams.Color.ToFColor(true));
		}
	}
#endif
}

void FTBDebugDrawLibrary::DrawHitResults(const UWorld* World, const TArray<FHitResult>& HitResults, bool bDrawComponents, bool bDrawOwnerNames, const FTBDebugDrawTraceParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	for (const FHitResult& HitResult : HitResults)
	{
		DrawHitResult(World, HitResult, bDrawComponents, bDrawOwnerNames, DebugDrawParams);
	}
#endif
}

void FTBDebugDrawLibrary::DrawWireBox(const UWorld* World, const FVector& Location, const FVector& Extent, const FQuat& Rotation, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true),
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}

	DrawDebugBox(World, Location, Extent, Rotation, DebugDrawParams.Color.ToFColor(true), DebugDrawParams.bPersistent,
			DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
#endif
}

void FTBDebugDrawLibrary::DrawSolidBox(const UWorld* World, const FVector& Location, const FVector& Extent, const FQuat& Rotation, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true),
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}

	DrawDebugSolidBox(World, Location, Extent, Rotation, DebugDrawParams.Color.ToFColor(true), DebugDrawParams.bPersistent,
			DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority);
#endif
}

void FTBDebugDrawLibrary::DrawWireSphere(const UWorld* World, const FVector& Location, const FQuat& Rotation, float Radius, float Segments, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true),
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}

	FTBDebugDrawParams Params = DebugDrawParams;
	Params.ContextString.Reset();

	DrawCircle(World, Location, Rotation.GetUpVector(), Radius, Segments, Params);
	DrawCircle(World, Location, Rotation.GetRightVector(), Radius, Segments, Params);
	DrawCircle(World, Location, Rotation.GetForwardVector(), Radius, Segments, Params);
#endif
}

void FTBDebugDrawLibrary::DrawSphere(const UWorld* World, const FVector& Location, const FQuat& Rotation, float Radius, float Segments, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true),
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}

	DrawDebugSphere(World, Location, Radius, Segments, DebugDrawParams.Color.ToFColor(true), DebugDrawParams.bPersistent,
			DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
#endif
}

void FTBDebugDrawLibrary::DrawLocation(const UWorld* World, const FVector& Location, float Size, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	DrawWireSphere(World, Location, FQuat::Identity, Size / 2.0f, 24.0f, DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawCapsule(const UWorld* World, const FVector& Location, const FQuat& Rotation, float HalfHeight, float Radius, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true),
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}

	DrawDebugCapsule(World, Location, HalfHeight, Radius, Rotation, DebugDrawParams.Color.ToFColor(true), DebugDrawParams.bPersistent,
		DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
#endif
}

void FTBDebugDrawLibrary::DrawOverlap(const UWorld* World, const FOverlapResult& OverlapResult, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	DrawPrimitiveComponent(World, OverlapResult.GetComponent(), DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawOverlaps(const UWorld* World, const TArray<FOverlapResult>& OverlapResults, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	for (const FOverlapResult& Result : OverlapResults)
	{
		DrawPrimitiveComponent(World, Result.GetComponent(), DebugDrawParams);
	}
#endif
}

void FTBDebugDrawLibrary::DrawActor(const UWorld* World, const AActor* Actor, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (!IsValid(Actor))
	{
		return;
	}
	
	FVector Origin, BoxExtent;
	Actor->GetActorBounds(true, Origin, BoxExtent);
	DrawWireBox(World, Origin, BoxExtent, Actor->GetActorQuat(), DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawPrimitiveComponent(const UWorld* World, const UPrimitiveComponent* PrimitiveComponent, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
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

void FTBDebugDrawLibrary::DrawSkeletalMeshComponent(const UWorld* World, const USkeletalMeshComponent* SkeletalMeshComponent, const FName OptionalRootBone, const FTBDebugDrawSkeletalMeshParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	
	if (!IsValid(SkeletalMeshComponent) || !DebugDrawParams.IsValid())
	{
		return;
	}

	const USkeletalMesh* const SkeletalMesh = SkeletalMeshComponent->GetSkeletalMeshAsset();
	if (!IsValid(SkeletalMesh))
	{
		return;
	}
	
	if (DebugDrawParams.ContextString.IsSet())
	{
		const FVector TextLocation = SkeletalMeshComponent->GetComponentLocation() + FVector(0.0f, 0.0f, SkeletalMeshComponent->Bounds.BoxExtent.GetMax());
		DrawText(World, TextLocation, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true),
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}
	
	FTBDebugDrawParams Params = DebugDrawParams;
	Params.ContextString.Reset();
	
	const FReferenceSkeleton& ReferenceSkeleton = SkeletalMesh->GetRefSkeleton();
	for (int32 BoneIdx = 1; BoneIdx < ReferenceSkeleton.GetNum(); ++BoneIdx)
	{
		const FName BoneName = SkeletalMeshComponent->GetBoneName(BoneIdx);
		const FName ParentBoneName = SkeletalMeshComponent->GetParentBone(BoneName);
		if (!BoneName.IsValid() || !ParentBoneName.IsValid())
		{
			continue;
		}

		if (!OptionalRootBone.IsNone() && !SkeletalMeshComponent->BoneIsChildOf(BoneName, OptionalRootBone))
		{
			continue;
		}
		
		const FTransform BoneTransform = SkeletalMeshComponent->GetBoneTransform(BoneName, RTS_World);
		const FVector ParentBoneLocation = SkeletalMeshComponent->GetBoneLocation(ParentBoneName, EBoneSpaces::WorldSpace);

		//if (SkeletalMeshComponent->DoesSocketExist(BoneName))
		//{
		//	if (bDrawSockets)
		//	{
		//		Params.Color = DebugDrawParams.SocketColor;
		//		DrawWireSphere(CurrentWorld, BoneTransform.GetLocation(), FQuat::Identity, 3.0f, 12.0f, Params);
		//	}
		//}
		
		if (DebugDrawParams.bDrawBones)
		{
			Params.Color = DebugDrawParams.Color;
			DrawLine(World, BoneTransform.GetLocation(), ParentBoneLocation, Params);
		}

		if (DebugDrawParams.bDrawShapes)
		{
			FBodyInstance* const BodyInstance = SkeletalMeshComponent->GetBodyInstance(BoneName);
			if (!BodyInstance)
			{
				continue;
			}

			const FVector BoneScale = BoneTransform.GetScale3D();
			
			const USkeletalBodySetup* const BodySetup = Cast<USkeletalBodySetup>(BodyInstance->BodySetup.Get());
			if (IsValid(BodySetup))
			{
				Params.Color = DebugDrawParams.ShapeColor;
				
				for (int32 i = 0; i < BodySetup->AggGeom.BoxElems.Num(); i++)
				{
					const FKBoxElem& BoxElem = BodySetup->AggGeom.BoxElems[i];
					const FVector BoneShapeLocation = BoneTransform.TransformPosition(BoxElem.Center);
					const FQuat BoneShapeQuat = BoneTransform.GetRotation() * BoxElem.Rotation.Quaternion();
					const FBox BoneBoxShape = BoxElem.CalcAABB(BoneTransform, BoneScale.GetAbsMax());
					
					DrawWireBox(World, BoneShapeLocation, BoneBoxShape.GetExtent(), BoneShapeQuat, Params);
				}

				for (int32 i = 0; i < BodySetup->AggGeom.SphereElems.Num(); i++)
				{
					const FKSphereElem& SphereElem = BodySetup->AggGeom.SphereElems[i];
					const FVector BoneShapeLocation = BoneTransform.TransformPosition(SphereElem.Center);

					DrawWireSphere(World, BoneShapeLocation, BoneTransform.GetRotation(), SphereElem.Radius, 24.0f, Params);
				}

				for (int32 i = 0; i < BodySetup->AggGeom.SphylElems.Num(); i++)
				{
					const FKSphylElem& CylinderElem = BodySetup->AggGeom.SphylElems[i];
					const FVector BoneShapeLocation = BoneTransform.TransformPosition(CylinderElem.Center);
					const FQuat BoneShapeQuat = BoneTransform.GetRotation() * CylinderElem.Rotation.Quaternion();
					const float ScaledHalfHeight = CylinderElem.GetScaledHalfLength(BoneScale);
					const float ScaledRadius = CylinderElem.GetScaledRadius(BoneScale);
					
					DrawCapsule(World, BoneShapeLocation, BoneShapeQuat, ScaledHalfHeight, ScaledRadius, Params);
				}
			}
		}
	}
#endif
}

void FTBDebugDrawLibrary::DrawCollisionShape(const UWorld* World, const FVector& Location, const FQuat& Rotation, const FCollisionShape& CollisionShape, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true),
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}

	FTBDebugDrawParams Params = DebugDrawParams;
	Params.ContextString.Reset();
	
	switch (CollisionShape.ShapeType)
	{
		case ECollisionShape::Box:
		{
			const FVector BoxExtent = CollisionShape.GetExtent();
			DrawWireBox(World, Location, BoxExtent, Rotation, Params);
		}
		break;
		case ECollisionShape::Sphere:
		{
			const float Radius = CollisionShape.GetSphereRadius();
			DrawWireSphere(World, Location, Rotation, Radius, 24.0f, Params);
		}
		break;
		case ECollisionShape::Capsule:
		{
			const float Radius = CollisionShape.GetCapsuleRadius();
			const float HalfHeight = CollisionShape.GetCapsuleHalfHeight();
			DrawCapsule(World, Location, Rotation, HalfHeight, Radius, Params);
		}
		break;
		default: break;
	}
#endif
}

void FTBDebugDrawLibrary::DrawWirePlane(const UWorld* World, const FVector& Location, const FQuat& Rotation, const FVector2D& Size, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true),
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}
	
	FTBDebugDrawParams Params = DebugDrawParams;
	Params.ContextString.Reset();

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
	
	DrawLine(World, Verts[0], Verts[1], Params);
	DrawLine(World, Verts[1], Verts[2], Params);
	DrawLine(World, Verts[2], Verts[3], Params);
	DrawLine(World, Verts[3], Verts[0], Params);
	DrawLine(World, Verts[0], Verts[2], Params);
	DrawLine(World, Verts[1], Verts[3], Params);
#endif
}

void FTBDebugDrawLibrary::DrawWirePlane(const UWorld* World, const FVector& Location, const FQuat& Rotation, float Size, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	DrawWirePlane(World, Location, Rotation, FVector2D(Size), DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawSolidPlane(const UWorld* World, const FVector& Location, const FQuat& Rotation, const FVector2D& Size, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true),
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}
	
	DrawDebugSolidPlane(World, FPlane(Rotation.GetUpVector(), 0.0f), Location, Size, DebugDrawParams.Color.ToFColor(true),
		DebugDrawParams.bPersistent, DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority);
#endif
}

void FTBDebugDrawLibrary::DrawSolidPlane(const UWorld* World, const FVector& Location, const FQuat& Rotation, float Size, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	DrawSolidPlane(World, Location, Rotation, FVector2D(Size), DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawPerspectiveFrustum(const UWorld* World, const FVector& Location, const FQuat& Rotation, float NearPlane, float FarPlane, float FOV, float AspectRatio, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.ContextString.IsSet())
	{
		const FVector TextLocation = Location + (Rotation.GetForwardVector() * (FarPlane / 2.0f));
		DrawText(World, TextLocation, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true),
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}
	
	FTBDebugDrawParams Params = DebugDrawParams;
	Params.ContextString.Reset();
	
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
	
	DrawLine(World, Verts[0], Verts[1], Params);
	DrawLine(World, Verts[1], Verts[2], Params);
	DrawLine(World, Verts[2], Verts[3], Params);
	DrawLine(World, Verts[3], Verts[0], Params);

	DrawLine(World, Verts[4], Verts[5], Params);
	DrawLine(World, Verts[5], Verts[6], Params);
	DrawLine(World, Verts[6], Verts[7], Params);
	DrawLine(World, Verts[7], Verts[4], Params);

	DrawLine(World, Verts[0], Verts[4], Params);
	DrawLine(World, Verts[1], Verts[5], Params);
	DrawLine(World, Verts[2], Verts[6], Params);
	DrawLine(World, Verts[3], Verts[7], Params);
#endif
}

void FTBDebugDrawLibrary::DrawOrthographicFrustum(const UWorld* World, const FVector& Location, const FQuat& Rotation, float NearPlane, float FarPlane, float OrthoWidth, float AspectRatio, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	const float OrthoHeight = OrthoWidth / AspectRatio;
			
	FVector OrthographicBounds;
	OrthographicBounds.X = (FMath::Abs(NearPlane) - FMath::Abs(FarPlane)) / 2.0f;
	OrthographicBounds.Y = OrthoWidth / 2.0f;
	OrthographicBounds.Z = OrthoHeight / 2.0f;

	const FVector CentreLocation = Location - (Rotation.GetForwardVector() * OrthographicBounds.X);
	FCollisionShape OrthographicBox = FCollisionShape::MakeBox(OrthographicBounds);
			
	DrawCollisionShape(World, CentreLocation, Rotation, OrthographicBox, DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawAxis(const UWorld* World, const FVector& Location, const FQuat& Rotation, const ETBDebugAxis Axis, float Size, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true),
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}
	
	FTBDebugDrawParams Params = DebugDrawParams;
	Params.ContextString.Reset();

	FVector EndLocation;
	switch (Axis)
	{
		case ETBDebugAxis::Forward:
		{
			EndLocation = Location + (Rotation.GetForwardVector() * Size);
		}
		break;
		case ETBDebugAxis::Right:
		{
			EndLocation = Location + (Rotation.GetRightVector() * Size);
		}
		break;
		case ETBDebugAxis::Up:
		{
			EndLocation = Location + (Rotation.GetUpVector() * Size);
		}
		break;
		case ETBDebugAxis::All:
		{
			DrawDebugCoordinateSystem(World, Location, Rotation.Rotator(), Size, Params.bPersistent,
				Params.LifeTime, Params.DepthPriority, Params.Thickness);
		}
		return;
	}

	DrawLine(World, Location, EndLocation, Params);
#endif
}

void FTBDebugDrawLibrary::DrawAxisAsArrow(const UWorld* World, const FVector& Location, const FQuat& Rotation, const ETBDebugAxis Axis, float Size, float ArrowHeadSize, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true),
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}
	
	FTBDebugDrawParams Params = DebugDrawParams;
	Params.ContextString.Reset();
	
	FQuat AxisRotation;
	switch (Axis)
	{
		case ETBDebugAxis::Forward:
		{
			AxisRotation = Rotation;
		}
		break;
		case ETBDebugAxis::Right:
		{
			FMatrix RotationMatrix = FMatrix::Identity;
			RotationMatrix.SetAxis(0, Rotation.GetRightVector()); 
			RotationMatrix.SetAxis(1, -Rotation.GetForwardVector()); 
			RotationMatrix.SetAxis(2, Rotation.GetUpVector()); 
			AxisRotation = RotationMatrix.ToQuat();
		}
		break;
		case ETBDebugAxis::Up:
		{
			FMatrix RotationMatrix = FMatrix::Identity;
			RotationMatrix.SetAxis(0, Rotation.GetUpVector()); 
			RotationMatrix.SetAxis(1, Rotation.GetRightVector()); 
			RotationMatrix.SetAxis(2, -Rotation.GetForwardVector()); 
			AxisRotation = RotationMatrix.ToQuat();
		}
		break;
		case ETBDebugAxis::All:
		{
			Params.Color = FColor::Red;
			DrawAxisAsArrow(World, Location, Rotation, ETBDebugAxis::Forward, Size, ArrowHeadSize, Params);
				
			Params.Color = FColor::Green;
			DrawAxisAsArrow(World, Location, Rotation, ETBDebugAxis::Right, Size, ArrowHeadSize, Params);

			Params.Color = FColor::Blue;
			DrawAxisAsArrow(World, Location, Rotation, ETBDebugAxis::Up, Size, ArrowHeadSize, Params);
		}
		return;
	}

	DrawArrow(World, Location, AxisRotation, Size, ArrowHeadSize, Params);
#endif
}

void FTBDebugDrawLibrary::DrawArrow(const UWorld* World, const FVector& Location, const FQuat& Rotation, float Length, float ArrowHeadSize, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location + FVector(0.0, 0.0, 10.0), DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor.ToFColor(true),
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}
	
	const FVector ArrowEndLocation = Location + (Rotation.GetForwardVector() * Length);
	DrawDebugLine(World, Location, ArrowEndLocation, DebugDrawParams.Color.ToFColor(true), DebugDrawParams.bPersistent,
		DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
	
	const FVector ArrowBackLocation = ArrowEndLocation - (Rotation.GetForwardVector() * ArrowHeadSize);
	const FVector ArrowUpLocation = ArrowBackLocation + (Rotation.GetUpVector() * ArrowHeadSize);
	DrawDebugLine(World, ArrowUpLocation, ArrowEndLocation, DebugDrawParams.Color.ToFColor(true), DebugDrawParams.bPersistent,
		DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);

	const FVector ArrowDownLocation = ArrowBackLocation + (Rotation.GetUpVector() * -ArrowHeadSize);
	DrawDebugLine(World, ArrowDownLocation, ArrowEndLocation, DebugDrawParams.Color.ToFColor(true), DebugDrawParams.bPersistent,
		DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
	
	const FVector ArrowRightLocation = ArrowBackLocation + (Rotation.GetRightVector() * ArrowHeadSize);
	DrawDebugLine(World, ArrowRightLocation, ArrowEndLocation, DebugDrawParams.Color.ToFColor(true), DebugDrawParams.bPersistent,
		DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);

	const FVector ArrowLeftLocation = ArrowBackLocation + (Rotation.GetRightVector() * -ArrowHeadSize);
	DrawDebugLine(World, ArrowLeftLocation, ArrowEndLocation, DebugDrawParams.Color.ToFColor(true), DebugDrawParams.bPersistent,
		DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
#endif
}

void FTBDebugDrawLibrary::DrawArrowBetween(const UWorld* World, const FVector& Start, const FVector& End, float ArrowHeadSize, const FTBDebugDrawParams& DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	const FVector ArrowForward = (End - Start).GetSafeNormal();
	const FQuat ArrowRotation = ArrowForward.ToOrientationQuat();
	const float ArrowSize = FVector::Dist(Start, End);
	DrawArrow(World, Start, ArrowRotation, ArrowSize, ArrowHeadSize, DebugDrawParams);
#endif
}

void FTBDebugDrawLibrary::DrawText(const UWorld* World, const FVector& Location, const FString& Text, const FColor& Color, float LifeTime, float Size, bool bShadow)
{
#if ENABLE_DRAW_DEBUG
	DrawDebugString(World, Location, Text, nullptr, Color, LifeTime <= 0.0f ? 0.0f : LifeTime, bShadow, Size);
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
		FBoxSphereBounds LocalBounds = PrimitiveComponent->GetLocalBounds();

		// NOTE: This only really applies for the default primitive components GetCollisionShape implementation.
		
		// If we are a box we want the actual shape of the box collision with rotation applied.
		// Epic by default just does it without taking the components rotation into account.
		OutCollisionShape = FCollisionShape::MakeBox(LocalBounds.BoxExtent * PrimitiveComponent->GetComponentScale());

		// We also want to offset it by its local origin as to encompass the object correctly.
		OutLocation += LocalBounds.Origin;
	}
}

void UTBDebugDrawBlueprintLibrary::DrawLine(const UObject* WorldContextObject, const FVector Start, const FVector End, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawLine(World, Start, End, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawDistance(const UObject* WorldContextObject, const FVector Start, const FVector End, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawDistance(World, Start, End, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawCircle(const UObject* WorldContextObject, const FVector Location, const FVector ForwardVector, float Radius, int32 Segments, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawCircle(World, Location, ForwardVector, Radius, Segments, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawLineTrace(const UObject* WorldContextObject, const FHitResult HitResult, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawLineTrace(World, HitResult, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawLineTraceMulti(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawLineTraceMulti(World, HitResults, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawBoxSweepTrace(const UObject* WorldContextObject, const FHitResult HitResult, const FVector HalfExtent, const FRotator BoxRotation, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawSweepTrace(World, HitResult, FCollisionShape::MakeBox(HalfExtent), BoxRotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawSphereSweepTrace(const UObject* WorldContextObject, const FHitResult HitResult, float Radius, const FRotator SphereRotation, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawSweepTrace(World, HitResult, FCollisionShape::MakeSphere(Radius), SphereRotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawCapsuleSweepTrace(const UObject* WorldContextObject, const FHitResult HitResult, float HalfHeight, float Radius, const FRotator CapsuleRotation, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawSweepTrace(World, HitResult, FCollisionShape::MakeCapsule(Radius, HalfHeight), CapsuleRotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawBoxSweepTraceMulti(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, const FVector HalfExtent, const FRotator BoxRotation, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawSweepTraceMulti(World, HitResults, FCollisionShape::MakeBox(HalfExtent), BoxRotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawSphereSweepTraceMulti(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, float Radius, const FRotator SphereRotation, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawSweepTraceMulti(World, HitResults, FCollisionShape::MakeSphere(Radius), SphereRotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawCapsuleSweepTraceMulti(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, float HalfHeight, float Radius, const FRotator CapsuleRotation, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawSweepTraceMulti(World, HitResults, FCollisionShape::MakeCapsule(Radius, HalfHeight), CapsuleRotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawHitResult(const UObject* WorldContextObject, const FHitResult HitResult, bool bDrawComponent, bool bDrawOwnersName, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawHitResult(World, HitResult, bDrawComponent, bDrawOwnersName, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawHitResults(const UObject* WorldContextObject, const TArray<FHitResult> HitResults, bool bDrawComponents, bool bDrawOwnerNames, const FTBDebugDrawTraceParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawHitResults(World, HitResults, bDrawComponents, bDrawOwnerNames, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawWireBox(const UObject* WorldContextObject, const FVector Location, const FVector Extent, const FRotator Rotation, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawWireBox(World, Location, Extent, Rotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawSolidBox(const UObject* WorldContextObject, const FVector Location, const FVector Extent, const FRotator Rotation, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawSolidBox(World, Location, Extent, Rotation.Quaternion(), DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawWireSphere(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float Radius, float Segments, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawWireSphere(World, Location, Rotation.Quaternion(), Radius, Segments, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawSphere(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float Radius, float Segments, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawSphere(World, Location, Rotation.Quaternion(), Radius, Segments, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawLocation(const UObject* WorldContextObject, const FVector Location, float Size, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawLocation(World, Location, Size, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawCapsule(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float HalfHeight, float Radius, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawCapsule(World, Location, Rotation.Quaternion(), HalfHeight, Radius, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawPrimitiveComponent(const UObject* WorldContextObject, const UPrimitiveComponent* PrimitiveComponent, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawPrimitiveComponent(World, PrimitiveComponent, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawActor(const UObject* WorldContextObject, const AActor* Actor, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawActor(World, Actor, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawSkeletalMeshComponent(const UObject* WorldContextObject, const USkeletalMeshComponent* SkeletalMeshComponent, const FName OptionalRootBone, const FTBDebugDrawSkeletalMeshParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawSkeletalMeshComponent(World, SkeletalMeshComponent, OptionalRootBone, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawWirePlane(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, const FVector2D Size, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawWirePlane(World, Location, Rotation.Quaternion(), Size, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawSolidPlane(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, const FVector2D Size, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawWirePlane(World, Location, Rotation.Quaternion(), Size, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawPerspectiveFrustum(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float NearPlane, float FarPlane, float FOV, float AspectRatio, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawPerspectiveFrustum(World, Location, Rotation.Quaternion(), NearPlane, FarPlane, FOV, AspectRatio, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawOrthographicFrustum(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float NearPlane, float FarPlane, float OrthoWidth, float AspectRatio, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawOrthographicFrustum(World, Location, Rotation.Quaternion(), NearPlane, FarPlane, OrthoWidth, AspectRatio, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawAxis(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, const ETBDebugAxis Axis, float Size, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawAxis(World, Location, Rotation.Quaternion(), Axis, Size, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawAxisAsArrow(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, const ETBDebugAxis Axis, float Size, float ArrowHeadSize, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawAxisAsArrow(World, Location, Rotation.Quaternion(), Axis, Size, ArrowHeadSize, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawArrow(const UObject* WorldContextObject, const FVector Location, const FRotator Rotation, float Length, float ArrowHeadSize, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawArrow(World, Location, Rotation.Quaternion(), Length, ArrowHeadSize, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawArrowBetween(const UObject* WorldContextObject, const FVector Start, const FVector End, float ArrowHeadSize, const FTBDebugDrawParams DebugDrawParams)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawArrowBetween(World, Start, End, ArrowHeadSize, DebugDrawParams);
	}
#endif
}

void UTBDebugDrawBlueprintLibrary::DrawText(const UObject* WorldContextObject, const FVector Location, const FString Text, const FLinearColor Color, float LifeTime, float Size, bool bShadow)
{
#if ENABLE_DRAW_DEBUG
	if (const UWorld* const World = GetValid(WorldContextObject->GetWorld()))
	{
		FTBDebugDrawLibrary::DrawText(World, Location, Text, Color.ToFColor(true), LifeTime, Size, bShadow);
	}
#endif
}