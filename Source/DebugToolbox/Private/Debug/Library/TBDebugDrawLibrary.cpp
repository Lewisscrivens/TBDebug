// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Library/TBDebugDrawLibrary.h"

#include <Engine/World.h>
#include <Components/PrimitiveComponent.h>

#if ENABLE_DRAW_DEBUG
#include <DrawDebugHelpers.h>
#endif

#if ENABLE_DRAW_DEBUG
void UTBDebugDrawLibrary::DrawLine(UWorld* World, const FVector& Start, const FVector& End, const FTBDebugDrawParams& DebugDrawParams)
{
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Start + FVector(0.0, 0.0, 10.0), DebugDrawParams.ContextString.GetValue(),
			DebugDrawParams.ContextStringColor, DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}

	DrawDebugLine(World, Start, End, DebugDrawParams.Color, DebugDrawParams.bPersistent, DebugDrawParams.LifeTime,
		DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
}

void UTBDebugDrawLibrary::DrawCircle(UWorld* World, const FVector& Location, const FVector& UpAxis, float Radius, int32 Segments, const FTBDebugDrawParams& DebugDrawParams)
{
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor, DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}
	
	const FQuat Rotation = FQuat::FindBetweenNormals(FVector::UpVector, UpAxis);
	const FVector XAxis = Rotation.RotateVector(FVector::XAxisVector);
	const FVector YAxis = Rotation.RotateVector(FVector::YAxisVector);
	::DrawCircle(World, Location, XAxis, YAxis, DebugDrawParams.Color, Radius, Segments, false, -1, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
}

void UTBDebugDrawLibrary::DrawSweepTrace(UWorld* World, const FHitResult& HitResult, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation, const FTBDebugDrawTraceParams& DebugDrawParams)
{
	FTBDebugDrawParams Params = DebugDrawParams;

	if (DebugDrawParams.bDrawTrace)
	{
		Params.ContextString = "Start";
		DrawCollisionShape(World, HitResult.TraceStart, ShapeRotation, CollisionShape, Params);

		if (HitResult.bBlockingHit)
		{
			Params.ContextString.Reset();
			Params.Color = DebugDrawParams.HitColor;
			DrawArrow(World, HitResult.TraceStart, HitResult.Location, 3.0f, Params);

			Params.Color = DebugDrawParams.Color;
			DrawArrow(World, HitResult.Location, HitResult.TraceEnd, 3.0f, Params);
		}
		else
		{
			Params.ContextString.Reset();
			Params.Color = DebugDrawParams.Color;
			DrawArrow(World, HitResult.TraceStart, HitResult.TraceEnd, 3.0f, Params);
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
			DrawWireSphere(World, HitResult.ImpactPoint, FQuat::Identity, 3.0f, Params);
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
}

void UTBDebugDrawLibrary::DrawSweepTraceMulti(UWorld* World, const TArray<FHitResult>& HitResults, const FCollisionShape& CollisionShape, const FQuat& ShapeRotation, const FTBDebugDrawTraceParams& DebugDrawParams)
{
	if (HitResults.IsEmpty() || !HitResults.IsValidIndex(0))
	{
		return;
	}
	
	DrawSweepTrace(World, HitResults[0], CollisionShape, ShapeRotation, DebugDrawParams);

	for (int32 i = 1; i < HitResults.Num(); i++)
	{
		if (HitResults[i].bBlockingHit)
		{
			if (DebugDrawParams.bDrawImpactPoint)
			{
				FTBDebugDrawParams ImpactPointParams = DebugDrawParams;
				ImpactPointParams.ContextString = "Impact Point";
				ImpactPointParams.Color = DebugDrawParams.ImpactPointColor;
				DrawWireSphere(World, HitResults[i].ImpactPoint, FQuat::Identity, 3.0f, ImpactPointParams);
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
}

void UTBDebugDrawLibrary::DrawWireBox(UWorld* World, const FVector& Location, const FVector& Extent, const FQuat& Rotation, const FTBDebugDrawParams& DebugDrawParams)
{
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor,
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}

	DrawDebugBox(World, Location, Extent, Rotation, DebugDrawParams.Color, DebugDrawParams.bPersistent,
			DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
}

void UTBDebugDrawLibrary::DrawSolidBox(UWorld* World, const FVector& Location, const FVector& Extent, const FQuat& Rotation, const FTBDebugDrawParams& DebugDrawParams)
{
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor,
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}

	DrawDebugSolidBox(World, Location, Extent, Rotation, DebugDrawParams.Color, DebugDrawParams.bPersistent,
			DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority);
}

void UTBDebugDrawLibrary::DrawWireSphere(UWorld* World, const FVector& Location, const FQuat& Rotation, float Radius, const FTBDebugDrawParams& DebugDrawParams)
{
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor,
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}

	FTBDebugDrawParams Params = DebugDrawParams;
	Params.ContextString.Reset();

	DrawCircle(World, Location, Rotation.GetUpVector(), Radius, 24.0f, Params);
	DrawCircle(World, Location, Rotation.GetRightVector(), Radius, 24.0f, Params);
	DrawCircle(World, Location, Rotation.GetForwardVector(), Radius, 24.0f, Params);
}

void UTBDebugDrawLibrary::DrawSphere(UWorld* World, const FVector& Location, const FQuat& Rotation, float Radius, float Segments, const FTBDebugDrawParams& DebugDrawParams)
{
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor,
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}

	DrawDebugSphere(World, Location, Radius, Segments, DebugDrawParams.Color, DebugDrawParams.bPersistent,
			DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
}

void UTBDebugDrawLibrary::DrawCapsule(UWorld* World, const FVector& Location, const FQuat& Rotation, float HalfHeight, float Radius, const FTBDebugDrawParams& DebugDrawParams)
{
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor,
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}

	DrawDebugCapsule(World, Location, HalfHeight, Radius, Rotation, DebugDrawParams.Color, DebugDrawParams.bPersistent,
		DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
}

void UTBDebugDrawLibrary::DrawLineTrace(UWorld* World, const FHitResult& HitResult, const FTBDebugDrawTraceParams& DebugDrawParams)
{
	FTBDebugDrawParams Params = DebugDrawParams;

	if (DebugDrawParams.bDrawTrace)
	{
		Params.ContextString = "Start";
		DrawWireSphere(World, HitResult.TraceStart, FQuat::Identity, 3.0f, Params);
		
		if (HitResult.bBlockingHit)
		{
			Params.ContextString.Reset();
			Params.Color = DebugDrawParams.HitColor;
			DrawArrow(World, HitResult.TraceStart, HitResult.Location, 3.0f, Params);

			Params.Color = DebugDrawParams.Color;
			DrawArrow(World, HitResult.Location, HitResult.TraceEnd, 3.0f, Params);
		}
		else
		{
			Params.ContextString.Reset();
			Params.Color = DebugDrawParams.Color;
			DrawArrow(World, HitResult.TraceStart, HitResult.TraceEnd, 3.0f, Params);
		}
	}
	
	if (HitResult.bBlockingHit)
	{
		Params.ContextString = "Hit";
		Params.Color = DebugDrawParams.HitColor;
		DrawWireSphere(World, HitResult.Location, FQuat::Identity, 3.0f, Params);

		if (DebugDrawParams.bDrawImpactNormal)
		{
			Params.ContextString.Reset();
			Params.Color = DebugDrawParams.Color;
			DrawArrow(World, HitResult.ImpactPoint, HitResult.ImpactNormal.ToOrientationQuat(), 5.0f, 1.5f, Params);
		}
	}
	else
	{
		DrawText(World, HitResult.TraceEnd, "No Hit", DebugDrawParams.ContextStringColor, DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}
}

void UTBDebugDrawLibrary::DrawLineTraceMulti(UWorld* World, const TArray<FHitResult>& HitResults, const FTBDebugDrawTraceParams& DebugDrawParams)
{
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
				DrawWireSphere(World, HitResults[i].ImpactPoint, FQuat::Identity, 3.0f, ImpactPointParams);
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
}

void UTBDebugDrawLibrary::DrawHitResult(UWorld* World, const FHitResult& HitResult, bool bDrawTrace, bool bDrawHitComponent, bool bDrawOwnersName, const FTBDebugDrawTraceParams& DebugDrawParams)
{
	if (bDrawTrace)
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
			DrawText(World, Actor->GetActorLocation(), GetNameSafe(Actor), DebugDrawParams.Color);
		}
	}
}

void UTBDebugDrawLibrary::DrawHitResults(UWorld* World, const TArray<FHitResult>& HitResults, bool bDrawTraces, bool bDrawComponents, bool bDrawOwnerNames, const FTBDebugDrawTraceParams& DebugDrawParams)
{
	for (const FHitResult& HitResult : HitResults)
	{
		DrawHitResult(World, HitResult, bDrawTraces, bDrawComponents, bDrawOwnerNames, DebugDrawParams);
	}
}

void UTBDebugDrawLibrary::DrawOverlap(UWorld* World, const FOverlapResult& OverlapResult, const FTBDebugDrawParams& DebugDrawParams)
{
	DrawPrimitiveComponent(World, OverlapResult.GetComponent(), DebugDrawParams);
}

void UTBDebugDrawLibrary::DrawOverlaps(UWorld* World, const TArray<FOverlapResult>& OverlapResults, const FTBDebugDrawParams& DebugDrawParams)
{
	for (const FOverlapResult& Result : OverlapResults)
	{
		DrawPrimitiveComponent(World, Result.GetComponent(), DebugDrawParams);
	}
}

void UTBDebugDrawLibrary::DrawPrimitiveComponent(UWorld* World, const UPrimitiveComponent* PrimitiveComponent, const FTBDebugDrawParams& DebugDrawParams)
{
	if (!IsValid(PrimitiveComponent))
	{
		return;
	}

	FVector Location = PrimitiveComponent->GetComponentLocation();

	FCollisionShape OverlappedShape = PrimitiveComponent->GetCollisionShape();
	if (OverlappedShape.IsBox())
	{
		FBoxSphereBounds LocalBounds = PrimitiveComponent->GetLocalBounds();

		// NOTE: This only really applies for boxes.
		
		// If we are a box we want the actual shape of the box collision with rotation applied.
		// Epic by default just does it without taking the components rotation into account.
		OverlappedShape = FCollisionShape::MakeBox(LocalBounds.BoxExtent * PrimitiveComponent->GetComponentScale());

		// We also want to offset it by its local origin as to encompass the object correctly.
		Location += LocalBounds.Origin;
	}

	DrawCollisionShape(World, Location, PrimitiveComponent->GetComponentQuat(), OverlappedShape, DebugDrawParams);
}

void UTBDebugDrawLibrary::DrawCollisionShape(UWorld* World, const FVector& Location, const FQuat& Rotation, const FCollisionShape& CollisionShape, const FTBDebugDrawParams& DebugDrawParams)
{
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor,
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
			DrawWireSphere(World, Location, Rotation, Radius, Params);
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
}

void UTBDebugDrawLibrary::DrawWirePlane(UWorld* World, const FVector& Location, const FQuat& Rotation, float Size, const FTBDebugDrawParams& DebugDrawParams)
{
	DrawWirePlane(World, Location, Rotation, FVector2D(Size), DebugDrawParams);
}

void UTBDebugDrawLibrary::DrawWirePlane(UWorld* World, const FVector& Location, const FQuat& Rotation, FVector2D Size, const FTBDebugDrawParams& DebugDrawParams)
{
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor,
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
}

void UTBDebugDrawLibrary::DrawSolidPlane(UWorld* World, const FVector& Location, const FQuat& Rotation, float Size, const FTBDebugDrawParams& DebugDrawParams)
{
	DrawSolidPlane(World, Location, Rotation, FVector2D(Size), DebugDrawParams);
}

void UTBDebugDrawLibrary::DrawSolidPlane(UWorld* World, const FVector& Location, const FQuat& Rotation, FVector2D Size, const FTBDebugDrawParams& DebugDrawParams)
{
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor,
			DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}
	
	DrawDebugSolidPlane(World, FPlane(Rotation.GetUpVector(), 0.0f), Location, Size,
			DebugDrawParams.Color, DebugDrawParams.bPersistent, DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority);
}

void UTBDebugDrawLibrary::DrawPerspectiveFrustem(UWorld* World, const FVector& Location, const FQuat& Rotation, float NearPlane, float FarPlane, float FOV, float AspectRatio, const FTBDebugDrawParams& DebugDrawParams)
{
	if (DebugDrawParams.ContextString.IsSet())
	{
		const FVector TextLocation = Location + (Rotation.GetForwardVector() * (FarPlane / 2.0f));
		DrawText(World, TextLocation, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor,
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
}

void UTBDebugDrawLibrary::DrawOrthographicFrustum(UWorld* World, const FVector& Location, const FQuat& Rotation, float NearPlane, float FarPlane, float OrthoWidth, float AspectRatio, const FTBDebugDrawParams& DebugDrawParams)
{
	const float OrthoHeight = OrthoWidth / AspectRatio;
			
	FVector OrthographicBounds;
	OrthographicBounds.X = (FMath::Abs(NearPlane) - FMath::Abs(FarPlane)) / 2.0f;
	OrthographicBounds.Y = OrthoWidth / 2.0f;
	OrthographicBounds.Z = OrthoHeight / 2.0f;

	const FVector CentreLocation = Location - (Rotation.GetForwardVector() * OrthographicBounds.X);
	FCollisionShape OrthographicBox = FCollisionShape::MakeBox(OrthographicBounds);
			
	DrawCollisionShape(World, CentreLocation, Rotation, OrthographicBox, DebugDrawParams);
}

void UTBDebugDrawLibrary::DrawAxis(UWorld* World, const FVector& Location, const FQuat& Rotation, const ETBDebugAxis Axis, float Size, const FTBDebugDrawParams& DebugDrawParams)
{
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor,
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
}

void UTBDebugDrawLibrary::DrawAxisAsArrow(UWorld* World, const FVector& Location, const FQuat& Rotation, const ETBDebugAxis Axis, float Size, float ArrowHeadSize, const FTBDebugDrawParams& DebugDrawParams)
{
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location, DebugDrawParams.ContextString.GetValue(), DebugDrawParams.ContextStringColor,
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
}

void UTBDebugDrawLibrary::DrawArrow(UWorld* World, const FVector& Location, const FQuat& Rotation, float Length, float ArrowHeadSize, const FTBDebugDrawParams& DebugDrawParams)
{
	if (DebugDrawParams.ContextString.IsSet())
	{
		DrawText(World, Location + FVector(0.0, 0.0, 10.0), DebugDrawParams.ContextString.GetValue(),
			DebugDrawParams.ContextStringColor, DebugDrawParams.LifeTime, DebugDrawParams.ContextStringSize);
	}
	
	const FVector ArrowEndLocation = Location + (Rotation.GetForwardVector() * Length);
	DrawDebugLine(World, Location, ArrowEndLocation, DebugDrawParams.Color, DebugDrawParams.bPersistent,
		DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
	
	const FVector ArrowBackLocation = ArrowEndLocation - (Rotation.GetForwardVector() * ArrowHeadSize);
	const FVector ArrowUpLocation = ArrowBackLocation + (Rotation.GetUpVector() * ArrowHeadSize);
	DrawDebugLine(World, ArrowUpLocation, ArrowEndLocation, DebugDrawParams.Color, DebugDrawParams.bPersistent,
		DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);

	const FVector ArrowDownLocation = ArrowBackLocation + (Rotation.GetUpVector() * -ArrowHeadSize);
	DrawDebugLine(World, ArrowDownLocation, ArrowEndLocation, DebugDrawParams.Color, DebugDrawParams.bPersistent,
		DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
	
	const FVector ArrowRightLocation = ArrowBackLocation + (Rotation.GetRightVector() * ArrowHeadSize);
	DrawDebugLine(World, ArrowRightLocation, ArrowEndLocation, DebugDrawParams.Color, DebugDrawParams.bPersistent,
		DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);

	const FVector ArrowLeftLocation = ArrowBackLocation + (Rotation.GetRightVector() * -ArrowHeadSize);
	DrawDebugLine(World, ArrowLeftLocation, ArrowEndLocation, DebugDrawParams.Color, DebugDrawParams.bPersistent,
		DebugDrawParams.LifeTime, DebugDrawParams.DepthPriority, DebugDrawParams.Thickness);
}

void UTBDebugDrawLibrary::DrawArrow(UWorld* World, const FVector& Start, const FVector& End, float ArrowHeadSize, const FTBDebugDrawParams& DebugDrawParams)
{
	const FVector ArrowForward = (End - Start).GetSafeNormal();
	const FQuat ArrowRotation = ArrowForward.ToOrientationQuat();
	const float ArrowSize = FVector::Dist(Start, End);
	DrawArrow(World, Start, ArrowRotation, ArrowSize, ArrowHeadSize, DebugDrawParams);
}

void UTBDebugDrawLibrary::DrawText(UWorld* World, const FVector& Location, const FString& Text, const FColor& Color, float LifeTime, float Size, bool bShadow)
{
	DrawDebugString(World, Location, Text, nullptr, Color, LifeTime <= 0.0f ? 0.0f : LifeTime, bShadow, Size);
}
#endif