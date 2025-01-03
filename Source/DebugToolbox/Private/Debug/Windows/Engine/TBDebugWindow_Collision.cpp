// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_Collision.h"

#include <Engine/OverlapResult.h>

#include <imgui.h>

#include "Debug/Library/TBDebugImGuiLibrary.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Collision::UTBDebugWindow_Collision()
{
	WindowSettings.WindowTitle = "Collision";
	WindowSettings.MenuTitle = "Collision";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.MenuTooltip = "Collision query tool for debugging collision in-game";
}

void UTBDebugWindow_Collision::DrawWindowContents()
{
	if (ImGui::BeginTabBar("##CollisionTabs"))
	{
		const bool bTraceTabOpen = ImGui::BeginTabItem("Trace");
		if (ImGui::IsItemHovered(ImGuiHoveredFlags_Stationary))
		{
			ImGui::SetTooltip("Traces from active pawns look direction and show's a hit result.");
		}
		
		if (bTraceTabOpen)
		{
			DrawInfoTab();
			ImGui::EndTabItem();
		}

		const bool bOverlapTabOpen = ImGui::BeginTabItem("Overlap");
		if (ImGui::IsItemHovered(ImGuiHoveredFlags_Stationary))
		{
			ImGui::SetTooltip("Performs an Overlap query from active pawns location and show's a hit result.");
		}
		
		if (bOverlapTabOpen)
		{
			DrawQueryTab();
			ImGui::EndTabItem();
		}
		
		ImGui::EndTabBar();
	}
}

void UTBDebugWindow_Collision::DrawInfoTab()
{
	APawn* const LocalPawn = UTBDebugImGuiLibrary::GetLocalPawn();
	if (!IsValid(LocalPawn))
	{
		return;
	}

	UWorld* const CurrentWorld = LocalPawn->GetWorld();
    if (!IsValid(CurrentWorld))
    {
    	return;
    }

	const FVector ViewLocation = LocalPawn->GetActorLocation();
	const FRotator ViewRotation = LocalPawn->GetBaseAimRotation();

	ImGui::PushID(GetUniqueID() + "DrawInfoTab");

	if (ImGui::TreeNodeEx("Settings"))
	{
		if (ImGui::BeginTable("", 2, ImGuiTableFlags_SizingFixedSame))
		{
			ImGui::TableSetupColumn("");
			ImGui::TableSetupColumn("");

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			
			ImGui::Text("Channel");
			ImGui::Spacing();
			ImGui::TableNextColumn();
			UTBDebugWidgetLibrary::DrawEnumComboBox(TraceChannel);
			
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			
			ImGui::Text("Distance");
			ImGui::Spacing();
			ImGui::TableNextColumn();
			ImGui::DragFloat("##TraceDistance", &TraceDistance, 1.0f, 1.0f, TNumericLimits<float>::Max());

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			ImGui::Text("Draw Hit Normal");
			ImGui::Spacing();
			ImGui::TableNextColumn();
			ImGui::Checkbox("##bDrawHitNormal", &bDrawHitNormal);

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			ImGui::Text("Trace Complex");
			ImGui::Spacing();
			ImGui::TableNextColumn();
			ImGui::Checkbox("##bTraceComplex", &bTraceComplex);

			ImGui::EndTable();
		}

		ImGui::TreePop();
	}

	ImGui::Separator();
	
	if (ImGui::TreeNodeEx("Camera", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (ImGui::BeginTable("", 2, ImGuiTableFlags_Resizable))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			
			ImGui::Text("View Location");
			ImGui::Spacing();
			ImGui::TableNextColumn();
			ImGui::Text(TCHAR_TO_ANSI(*ViewLocation.ToString()));
			
			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			ImGui::Text("View Rotation");
			ImGui::Spacing();
			ImGui::TableNextColumn();
			ImGui::Text(TCHAR_TO_ANSI(*ViewRotation.ToString()));

			ImGui::EndTable();
		}

		ImGui::TreePop();
	}
	
	const FVector TargetDirection = FRotationMatrix(ViewRotation).GetScaledAxis(EAxis::X).GetSafeNormal();
	const FVector TraceEnd = ViewLocation + (TargetDirection * TraceDistance);

	FCollisionQueryParams Params;
	Params.bTraceComplex = bTraceComplex;
	Params.AddIgnoredActor(LocalPawn);
	
	FHitResult HitResult;
	CurrentWorld->LineTraceSingleByChannel(HitResult, ViewLocation, TraceEnd, TraceChannel, Params);
	
	if (bDrawHitNormal && HitResult.bBlockingHit)
	{
		DrawDebugDirectionalArrow(CurrentWorld, HitResult.ImpactPoint,
			HitResult.ImpactPoint + (HitResult.ImpactNormal * 30.0f), 2.0f, FColor::Red, false, -1.0f);
	}

	ImGui::Separator();

	DrawHitResult(HitResult);
	
	ImGui::PopID();
}

void UTBDebugWindow_Collision::DrawQueryTab()
{
	APawn* const LocalPawn = UTBDebugImGuiLibrary::GetLocalPawn();
	if (!IsValid(LocalPawn))
	{
		return;
	}

	UWorld* const CurrentWorld = LocalPawn->GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return;
	}
	
	ImGui::PushID(GetUniqueID() + "DrawQueryTab");

	if (ImGui::TreeNodeEx("Settings"))
	{
		if (ImGui::BeginTable("", 2, ImGuiTableFlags_Resizable))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			
			ImGui::Text("Channel");
			ImGui::Spacing();
			ImGui::TableNextColumn();
			UTBDebugWidgetLibrary::DrawEnumComboBox(QueryChannel);
			
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			
			ImGui::Text("QueryRadius");
			ImGui::Spacing();
			ImGui::TableNextColumn();
			ImGui::DragFloat("##QueryRadius", &QueryRadius, 1.0f, 1.0f, TNumericLimits<float>::Max());

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			ImGui::Text("Draw Query");
			ImGui::Spacing();
			ImGui::TableNextColumn();
			ImGui::Checkbox("##bDrawQuery", &bDrawQuery);

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			ImGui::Text("Draw Overlapped Actor Bounds");
			ImGui::Spacing();
			ImGui::TableNextColumn();
			ImGui::Checkbox("##bDrawOverlappedActorBounds", &bDrawOverlappedActorBounds);

			ImGui::EndTable();
		}

		ImGui::TreePop();
	}

	const FVector QueryLocation = LocalPawn->GetActorLocation();

	FCollisionQueryParams Params;
	Params.bTraceComplex = bTraceComplex;
	Params.AddIgnoredActor(LocalPawn);
	
	TArray<FOverlapResult> OverlapResults;
	CurrentWorld->OverlapMultiByChannel(OverlapResults, QueryLocation, FQuat::Identity, QueryChannel, FCollisionShape::MakeSphere(QueryRadius), Params);
	
	if (bDrawQuery)
	{
		const float DebugSphereThickness = 0.5f + QueryRadius / 500.0f;
		DrawDebugSphere(CurrentWorld, QueryLocation, QueryRadius, 32.0f, FColor::Red, false, -1.0f, 0.0f, DebugSphereThickness);
	}

	ImGui::Separator();

	if (ImGui::TreeNodeEx("Overlap Results", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (OverlapResults.IsEmpty())
		{
			ImGui::Text("None");
		}
		else
		{
			for (const FOverlapResult& OverlapResult : OverlapResults)
			{
				DrawOverlapResult(OverlapResult);
				
				if (bDrawOverlappedActorBounds)
				{
					UTBDebugWidgetLibrary::DrawActorWorldSpaceBox(OverlapResult.GetActor(), FColor::Blue);
				}
			}
		}

		ImGui::TreePop();
	}
	
	ImGui::PopID();
}

void UTBDebugWindow_Collision::DrawHitResult(const FHitResult& HitResult)
{
	if (ImGui::TreeNodeEx("Hit Result", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (ImGui::BeginTable("", 2, ImGuiTableFlags_Resizable))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

			auto DrawResultParam = [] (const char* Label, const FString& Value)
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				
				ImGui::Text(Label);
				ImGui::Spacing();
				ImGui::TableNextColumn();
				ImGui::Text(TCHAR_TO_ANSI(*Value));
			};

			DrawResultParam("bBlockingHit", BOOL_STRING(HitResult.bBlockingHit));
			DrawResultParam("bStartPenetrating", BOOL_STRING(HitResult.bStartPenetrating));
			DrawResultParam("Time", FString::SanitizeFloat(HitResult.Time));
			DrawResultParam("Location", HitResult.Location.ToString());
			DrawResultParam("ImpactPoint", HitResult.ImpactPoint.ToString());
			DrawResultParam("Normal", HitResult.Normal.ToString());
			DrawResultParam("ImpactNormal", HitResult.ImpactNormal.ToString());
			DrawResultParam("TraceStart", HitResult.TraceStart.ToString());
			DrawResultParam("TraceEnd", HitResult.TraceEnd.ToString());
			DrawResultParam("PenetrationDepth", FString::SanitizeFloat(HitResult.PenetrationDepth));
			DrawResultParam("Item", FString::FromInt(HitResult.Item));
			DrawResultParam("PhysMaterial", HitResult.PhysMaterial.IsValid() ? HitResult.PhysMaterial->GetName() : TEXT("None"));

			AActor* const HitActor = HitResult.HitObjectHandle.GetCachedActor();
			DrawResultParam("Actor", IsValid(HitActor) ? HitActor->GetName() : TEXT("None"));
			if (IsValid(HitActor))
			{
				ImGui::SameLine();
				UTBDebugWidgetLibrary::DrawViewActorButton(HitActor);
			}

			DrawResultParam("Component", HitResult.Component.IsValid() ? HitResult.Component->GetName() : TEXT("None"));
			DrawResultParam("BoneName", HitResult.BoneName.IsValid() ? HitResult.BoneName.ToString() : TEXT("None"));
			DrawResultParam("FaceIndex", FString::FromInt(HitResult.FaceIndex));

			ImGui::EndTable();
		}

		ImGui::TreePop();
	}
}

void UTBDebugWindow_Collision::DrawOverlapResult(const FOverlapResult& OverlapResult)
{
	AActor* const OverlappedActor = OverlapResult.GetActor();
	const FString OverlappedActorName = IsValid(OverlappedActor) ? OverlappedActor->GetName() : TEXT("None");
	const char* OverlapResultText = TCHAR_TO_ANSI(*("Overlap Result (" + OverlappedActorName + ")"));
	
	if (ImGui::TreeNodeEx(OverlapResultText, ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (ImGui::BeginTable("", 2, ImGuiTableFlags_Resizable))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

			auto DrawResultParam = [] (const char* Label, const FString& Value)
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				
				ImGui::Text(Label);
				ImGui::Spacing();
				ImGui::TableNextColumn();
				ImGui::Text(TCHAR_TO_ANSI(*Value));
			};
			
			DrawResultParam("bBlockingHit", BOOL_STRING(OverlapResult.bBlockingHit));
			
			DrawResultParam("Actor", OverlappedActorName);
			if (IsValid(OverlappedActor))
			{
				ImGui::SameLine();
				UTBDebugWidgetLibrary::DrawViewActorButton(OverlappedActor);
			}
			
			DrawResultParam("Component", OverlapResult.Component.IsValid() ? OverlapResult.Component->GetName() : TEXT("None"));
			DrawResultParam("ItemIndex", FString::FromInt(OverlapResult.ItemIndex));

			ImGui::EndTable();
		}

		ImGui::TreePop();
	}
}