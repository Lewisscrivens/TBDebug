// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Collision.h"

#include <Engine/World.h>
#include <Engine/CollisionProfile.h>
#include <Components/PrimitiveComponent.h>
#include <GameFramework/Pawn.h>
#include <CollisionQueryParams.h>

#if ENABLE_VISUAL_LOG
#include <VisualLogger/VisualLogger.h>
#endif

#include "Library/TBDebugDrawLibrary.h"
#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"

FTBDebugCollisionColorSettings::FTBDebugCollisionColorSettings()
{
	constexpr int32 ChannelNum = ECC_GameTraceChannel18 + 1;
	ChannelColors.Init(FColor::Red, ChannelNum);
	
	ChannelColors[ECC_WorldStatic] = FColor::Red;
	ChannelColors[ECC_WorldDynamic] = FColor::Blue;
	ChannelColors[ECC_Pawn] = FColor::Green;
	ChannelColors[ECC_Visibility] = FColor::Magenta;
	ChannelColors[ECC_Camera] = FColor::Cyan;
	ChannelColors[ECC_PhysicsBody] = FColor::Orange;
	ChannelColors[ECC_Vehicle] = FColor::Purple;
	ChannelColors[ECC_Destructible] = FColor::Emerald;
}

FColor FTBDebugCollisionColorSettings::FindColor(const ECollisionChannel Channel) const
{
	if (!ChannelColors.IsValidIndex(Channel))
	{
		return FColor::Red;
	}
	
	return ChannelColors[Channel];
}

UTBDebugWindow_Collision::UTBDebugWindow_Collision()
{
	WindowSettings.WindowTitle = "Collision";
	WindowSettings.MenuTitle = "Collision";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Collision query tool for debugging collision in-game";
	WindowSettings.WindowSize = FVector2D(600.0, 500.0);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_Collision::OnWindowCreated()
{
	CachedProfileNames.Add(NAME_None);
	TArray<TSharedPtr<FName>> ProfileNames;
	UCollisionProfile::GetProfileNames(ProfileNames);
	for (const TSharedPtr<FName>& ProfileName : ProfileNames)
	{
		if (ProfileName.IsValid())
		{
			CachedProfileNames.Add(*ProfileName.Get());;
		}
	}

	LoadConfig();
	
	// Default to block all.
	SelectedProfile = TEXT("BlockAll");
	UpdateQueryTypes();
}

void UTBDebugWindow_Collision::DrawMenuBar()
{
	if (ImGui::BeginMenuBar())
	{
		// Query options.
		if (ImGui::BeginMenu("Query"))
		{
			if (ImGui::BeginTable("##QueryOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
				
				ImGui::TableNextRowFirstColumn();

				ImGui::TextAligned("Query Type");
				ImGui::TableNextColumn();

				{
					IMGUI_ID_SCOPE("##QueryType");
					ImGui::SetNextItemSpan();
					FTBDebugWidgetLibrary::DrawEnumComboBox(QueryType);
				}

				ImGui::TableNextRowFirstColumn();
				
				ImGui::TextAligned("Query Mode");
				ImGui::TableNextColumn();

				{
					IMGUI_ID_SCOPE("##QueryMode");
					ImGui::SetNextItemSpan();
					
					// Only update the channels when a profile is selected, so that we never change channels that were ticked by hand.
					if (FTBDebugWidgetLibrary::DrawEnumComboBox(QueryMode) && SelectedProfile != NAME_None)
					{
						UpdateQueryTypes();
					}
				}

				ImGui::TableNextRowFirstColumn();

				if (QueryType != ETBDebugCollisionQueryType::Trace)
				{
					ImGui::TextAligned("Query Shape");
					ImGui::TableNextColumn();

					{
						IMGUI_ID_SCOPE("##QueryShape");
						ImGui::SetNextItemSpan();
						FTBDebugWidgetLibrary::DrawEnumComboBox(QueryShape);
					}

					ImGui::TableNextRowFirstColumn();
				}
				
				ImGui::TextAligned("Query Distance");
				ImGui::TableNextColumn();
				
				ImGui::SetNextItemWidth(150.0f);
				ImGui::DragFloat("##QueryDistance", &QueryDistance, 2, 10.0f, 1000000.0f);

				if (QueryType == ETBDebugCollisionQueryType::Sweep)
				{
					ImGui::TableNextRowFirstColumn();

					ImGui::TextAligned("Query Radius");
					ImGui::TableNextColumn();
		
					ImGui::SetNextItemWidth(150.0f);
					ImGui::DragFloat("##QueryRadius", &QueryRadius, 0.5f, 0.05f, 100.0f);
				}

				ImGui::EndTable();
			}

			ImGui::AlignTextToFramePadding();
			ImGui::MenuItem("Query Complex", nullptr, &bQueryComplex);
			
			ImGui::EndMenu();
		}

		// Query options.
		if (ImGui::BeginMenu("Draw"))
		{
			if (ImGui::BeginTable("##DrawOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
				
				ImGui::TableNextRowFirstColumn();

				ImGui::TextAligned("Draw Thickness");
				ImGui::TableNextColumn();

				ImGui::SetNextItemWidth(100.0f);
				ImGui::DragFloat("##DrawThickness", &DrawThickness, 1.0f, 0.05f, 20.0f);

				ImGui::EndTable();
			}

			ImGui::AlignTextToFramePadding();
			ImGui::MenuItem("Draw Bounds", nullptr, &bDrawBounds);
			ImGui::HoveredTooltip("Draw the bounds of each hit component. Untick to draw its collision shapes instead.");
			
			ImGui::AlignTextToFramePadding();
			ImGui::MenuItem("Draw Actor Names", nullptr, &bDrawActorNames);
			
			ImGui::AlignTextToFramePadding();
			ImGui::MenuItem("Draw Query", nullptr, &bDrawQuery);

			if (!bDrawBounds && ImGui::BeginMenu("Draw Complex"))
			{
				ImGui::MenuItem("Enabled", nullptr, &bDrawComplexCollision);
				ImGui::HoveredTooltip("Draw the complex collision triangles for components that use complex collision as simple or have no simple shapes, instead of their bounds.");

				if (ImGui::BeginTable("##DrawComplexOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
				{
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
					ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);

					ImGui::TableNextRowFirstColumn();

					ImGui::TextAligned("Radius");
					ImGui::HoveredTooltip("Triangles within this distance of the hit are drawn.");
					ImGui::TableNextColumn();

					ImGui::SetNextItemWidth(100.0f);
					ImGui::DragFloat("##DrawComplexRadius", &DrawComplexRadius, 10.0f, 10.0f, 100000.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp);

					ImGui::TableNextRowFirstColumn();

					ImGui::TextAligned("Triangle Cap");
					ImGui::HoveredTooltip("The most triangles drawn for each hit component, each one is three debug lines.");
					ImGui::TableNextColumn();

					ImGui::SetNextItemWidth(100.0f);
					ImGui::DragInt("##DrawComplexTriangleCap", &DrawComplexTriangleCap, 50.0f, 100, 200000, "%d", ImGuiSliderFlags_AlwaysClamp);

					ImGui::EndTable();
				}

				ImGui::EndMenu();
			}
			
			ImGui::EndMenu();
		}

		ImGui::EndMenuBar();
	}
}

void UTBDebugWindow_Collision::DrawWindowContents()
{
	DrawMenuBar();
	
	if (ImGui::BeginTabBar("##CollisionTabs"))
	{
		if (ImGui::BeginTabItem("Channels"))
		{
			DrawChannelsTab();
			ImGui::EndTabItem();
		}

		UpdateQueryResult();

		if (ImGui::BeginTabItem("Hit Results"))
		{
			DrawResultTab();
			ImGui::EndTabItem();
		}
		
		ImGui::EndTabBar();
	}
}

void UTBDebugWindow_Collision::DrawChannelsTab()
{
	if (CachedProfileNames.IsEmpty())
	{
		ImGui::Text("No profiles found!");
		return;
	}
	
	if (ImGui::BeginChild("##ChannelsTab"))
	{
		ImGui::SeparatorText("Profiles");
		ImGui::Spacing();
	
		{
			IMGUI_ID_SCOPE("##SelectedProfile");
			if (FTBDebugWidgetLibrary::DrawNameComboBox(SelectedProfile, CachedProfileNames))
			{
				UpdateQueryTypes();
			}
		}
	
		ImGui::SeparatorText("Object Types");
		ImGui::Spacing();
	
		auto DrawCollisionChannelRow = [this] (const FName ChannelName, const int32 ChannelIndex)
		{
			ImGui::TableNextRowFirstColumn();
	
			IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*ChannelName.ToString()));
	
			bool bIsChannelActive = (QueryTypesBitMask & (1 << ChannelIndex)) != 0;
			
			ImGui::AlignTextToFramePadding();
			if (ImGui::Selectable("", false, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap))
			{
				SelectedProfile = NAME_None;
	
				if (bIsChannelActive)
				{
					QueryTypesBitMask &= ~ECC_TO_BITFIELD(ChannelIndex);
				}
				else
				{
					QueryTypesBitMask |= ECC_TO_BITFIELD(ChannelIndex);
				}
	
				bIsChannelActive = !bIsChannelActive;
			}
			
			ImGui::SameLine();
	
			if (bIsChannelActive)
			{
				ImGui::Text(ICON_FA_EYE);
			}
			else
			{
				ImGui::TextColored(ImGui::ToImVec4(FColor(120,120,120)), ICON_FA_EYE);
			}
			
			ImGui::TableNextColumn();
			ImGui::Text(TCHAR_TO_UTF8(*ChannelName.ToString()));
			
			ImGui::TableNextColumn();
	
			if (ColorSettings.ChannelColors.IsValidIndex(ChannelIndex))
			{
				FColor& Color = ColorSettings.ChannelColors[ChannelIndex];
				if (ImGui::FColorEdit("", Color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar))
				{
					SaveConfig();
				}
			}
			else
			{
				FColor Color = FColor::Red;
				ImGui::FColorEdit("", Color, ImGuiColorEditFlags_NoInputs);
			}
		};
		
		if (ImGui::BeginTable("##GeneralViewModeTable", 3, ImGuiTableFlags_SizingStretchProp))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 25.0f);
			ImGui::TableSetupColumn("");
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 25.0f);
	
			const UCollisionProfile* const CollisionProfile = UCollisionProfile::Get();
			check(CollisionProfile);
			
			// Draw collision channels as rows.
			for (int32 i = 0; i <= static_cast<int32>(ECC_GameTraceChannel18); ++i)
			{
				if (!FTBDebugLibrary::IsCollisionChannelValid(static_cast<ECollisionChannel>(i)))
				{
					continue;
				}
	
				const FName ChannelName = CollisionProfile->ReturnChannelNameFromContainerIndex(i);
				DrawCollisionChannelRow(ChannelName, i);
			}
	
			ImGui::EndTable();
		}
	}

	ImGui::EndChild();
}

void UTBDebugWindow_Collision::DrawResultTab()
{
	APawn* const LocalPawn = FTBDebugLibrary::GetLocalPawn();
	if (!IsValid(LocalPawn))
	{
		return;
	}

	UWorld* const CurrentWorld = LocalPawn->GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return;
	}
	
	if (ImGui::BeginChild("##ResultTab"))
	{
		const FVector ViewLocation = LocalPawn->GetActorLocation();
		const FRotator ViewRotation = LocalPawn->GetBaseAimRotation();
		
		ImGui::SeparatorText("View");
		ImGui::Spacing();

		if (ImGui::BeginTable("##ViewInfoTable", 2, ImGuiTableFlags_Resizable))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

			ImGui::TableNextRowFirstColumn();
			
			ImGui::Text("Location");
			ImGui::Spacing();
			ImGui::TableNextColumn();
			ImGui::Text(TCHAR_TO_UTF8(*ViewLocation.ToString()));
			
			ImGui::TableNextRowFirstColumn();

			ImGui::Text("Rotation");
			ImGui::Spacing();
			ImGui::TableNextColumn();
			ImGui::Text(TCHAR_TO_UTF8(*ViewRotation.ToString()));

			ImGui::EndTable();
		}
		
		ImGui::SeparatorText("Results");
		ImGui::Spacing();
		
		if (HitResults.IsEmpty())
		{
			ImGui::Text("No Results...");
		}
		else
		{
			for (int32 i = 0; i < HitResults.Num(); i++)
			{
				IMGUI_ID_SCOPE(i);
				
				if (ImGui::TreeNode(TCHAR_TO_UTF8(*FString::Printf(TEXT("Hit [%i] - %s"), i, *GetNameSafe(HitResults[i].GetActor())))))
				{
					FTBDebugWidgetLibrary::DrawStructByType(&HitResults[i], true);
			
					ImGui::TreePop();
				}
				
				ImGui::Spacing();
			}
		}
	}
	
	ImGui::EndChild();
}

FCollisionShape UTBDebugWindow_Collision::GetQueryOverlapShape() const
{
	switch (QueryShape)
	{
		case ETBDebugCollisionQueryShape::Box:
		{
			return FCollisionShape::MakeBox(FVector(QueryDistance / 2.0f));
		}
		case ETBDebugCollisionQueryShape::Sphere:
		{
			return FCollisionShape::MakeSphere(QueryDistance);
		}
	}

	return FCollisionShape();
}

FCollisionShape UTBDebugWindow_Collision::GetQuerySweepShape() const
{
	switch (QueryShape)
	{
		case ETBDebugCollisionQueryShape::Box:
		{
			return FCollisionShape::MakeBox(FVector(QueryRadius / 2.0f));
		}
		case ETBDebugCollisionQueryShape::Sphere:
		{
			return FCollisionShape::MakeSphere(QueryRadius);
		}
	}

	return FCollisionShape();
}

void UTBDebugWindow_Collision::UpdateQueryTypes()
{
	QueryTypesBitMask = 0;
	
	if (SelectedProfile != NAME_None)
	{
		const UCollisionProfile* const CollisionProfile = UCollisionProfile::Get();
		check(CollisionProfile);
			
		FCollisionResponseTemplate ProfileTemplate;
		if (CollisionProfile->GetProfileTemplate(SelectedProfile, ProfileTemplate) && ProfileTemplate.CollisionEnabled != ECollisionEnabled::NoCollision)
		{
			for (int32 i = 0; i <= static_cast<int32>(ECC_GameTraceChannel18); ++i)
			{
				const ECollisionResponse ChannelResponse = ProfileTemplate.ResponseToChannels.GetResponse(static_cast<ECollisionChannel>(i));

				bool bAddObjectChannel = false;
				if (QueryMode == ETBDebugCollisionQueryMode::All)
				{
					bAddObjectChannel = true;
				}
				else
				{
					switch (ChannelResponse)
					{
					case ECR_Overlap:
						bAddObjectChannel |= QueryMode == ETBDebugCollisionQueryMode::Overlaps;
						break;
					case ECR_Block:
						bAddObjectChannel |= QueryMode == ETBDebugCollisionQueryMode::Blocking;
						break;
					default: break;
					}
				}

				if (bAddObjectChannel)
				{
					QueryTypesBitMask |= ECC_TO_BITFIELD(i);
				}
			}
		}
	}
}

void UTBDebugWindow_Collision::UpdateQueryResult()
{
	if (QueryTypesBitMask == 0)
	{
		return;
	}
	
	UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return;
	}

	const APawn* const Pawn = FTBDebugLibrary::GetLocalPawn();
	if (!IsValid(Pawn))
	{
		return;
	}
	
	const FVector StartLocation = Pawn->GetPawnViewLocation();
	const FVector Direction = Pawn->GetViewRotation().Vector().GetSafeNormal();
	const FVector EndLocation = StartLocation + (Direction * QueryDistance);

	HitResults.Empty();
	
	FCollisionObjectQueryParams CollisionObjectQueryParams;
	CollisionObjectQueryParams.SetObjectTypesToQuery(QueryTypesBitMask);

	const FName TraceTag = TEXT("UTBDebugWindow_Collision::UpdateQueryResult");
	FCollisionQueryParams QueryParams = FCollisionQueryParams(TraceTag, SCENE_QUERY_STAT_ONLY(TBDebug), bQueryComplex);
	QueryParams.AddIgnoredActor(Pawn);
	
	bool bHit = false;
	
	switch (QueryType)
	{
		case ETBDebugCollisionQueryType::Overlap:
		{
			const FCollisionShape OverlapShape = GetQueryOverlapShape();	
			bHit = CurrentWorld->SweepMultiByObjectType(HitResults, StartLocation, StartLocation + FVector(0.1f, 0.1f, 0.1f), FQuat::Identity,
				CollisionObjectQueryParams, OverlapShape, QueryParams);

			// Overlapping hits all have a time of zero, so also sort them by ID. Otherwise, their order changes between frames.
			HitResults.Sort([] (const FHitResult& First, const FHitResult& Second)
			{
				if (First.Time != Second.Time)
				{
					return First.Time < Second.Time;
				}

				const UPrimitiveComponent* const FirstComponent = First.GetComponent();
				const UPrimitiveComponent* const SecondComponent = Second.GetComponent();
				const uint32 FirstComponentID = IsValid(FirstComponent) ? FirstComponent->GetUniqueID() : 0;
				const uint32 SecondComponentID = IsValid(SecondComponent) ? SecondComponent->GetUniqueID() : 0;
				if (FirstComponentID != SecondComponentID)
				{
					return FirstComponentID < SecondComponentID;
				}

				return First.Item != Second.Item ? First.Item < Second.Item : First.ElementIndex < Second.ElementIndex;
			});

			if (bDrawQuery)
			{
				FTBDebugDrawLibrary::DrawCollisionShape(CurrentWorld, StartLocation, FQuat::Identity, OverlapShape,
					{ .Color = bHit ? FColor::Green : FColor::Red, .Thickness = DrawThickness });
			}
			break;
		}
		case ETBDebugCollisionQueryType::Trace:
		{
			FHitResult LineTraceHitResult = FHitResult(1.0f);
			bHit = CurrentWorld->LineTraceSingleByObjectType(LineTraceHitResult, StartLocation, EndLocation, CollisionObjectQueryParams, QueryParams);
			HitResults.Add(LineTraceHitResult);

			if (bDrawQuery)
			{
				FTBDebugDrawTraceParams TraceParams;
				TraceParams.bDrawTrace = false;
				TraceParams.Thickness = DrawThickness;
				
				FTBDebugDrawLibrary::DrawLineTrace(CurrentWorld, LineTraceHitResult, TraceParams);
			}
			break;
		}
		case ETBDebugCollisionQueryType::Sweep:
		{
			const FCollisionShape SweepShape = GetQuerySweepShape();
			FHitResult SweepHitResult = FHitResult(1.0f);
			bHit = CurrentWorld->SweepSingleByObjectType(SweepHitResult, StartLocation, EndLocation, FQuat::Identity,
				CollisionObjectQueryParams, SweepShape, QueryParams);
				
			HitResults.Add(SweepHitResult);
				
			if (bDrawQuery)
			{
				FTBDebugDrawTraceParams TraceParams;
				TraceParams.bDrawTrace = false;
				TraceParams.Thickness = DrawThickness;
				
				FTBDebugDrawLibrary::DrawSweepTrace(CurrentWorld, SweepHitResult, SweepShape, FQuat::Identity, TraceParams);
			}
			break;
		}
	}

	if (!bHit)
	{
		return;
	}

	// A skeletal mesh is hit once for each of its bodies, but we only need to draw it once.
	TSet<const UPrimitiveComponent*> DrawnComponents;

	for (const FHitResult& HitResult : HitResults)
	{
		const UPrimitiveComponent* const HitPrimitiveComponent = HitResult.GetComponent();
		if (!IsValid(HitPrimitiveComponent))
		{
			continue;
		}
		
		const ECollisionChannel CollisionObjectType = HitPrimitiveComponent->GetCollisionObjectType();
		const FColor DebugColor = ColorSettings.FindColor(CollisionObjectType);

		FTBDebugDrawParams DebugDrawParams;
		DebugDrawParams.Color = DebugColor;
		DebugDrawParams.Thickness = DrawThickness;

		bool bAlreadyDrawn = false;
		DrawnComponents.Add(HitPrimitiveComponent, &bAlreadyDrawn);
		if (!bAlreadyDrawn)
		{
			if (bDrawBounds)
			{
				FTBDebugDrawLibrary::DrawPrimitiveComponent(CurrentWorld, HitPrimitiveComponent, DebugDrawParams);
			}
			else
			{
				// Draw the simple collision if the component uses it. Otherwise, draw the complex collision.
				bool bDrawnCollision = FTBDebugDrawLibrary::DrawPrimitiveComponentCollision(CurrentWorld, HitPrimitiveComponent, DebugDrawParams);
				if (!bDrawnCollision && bDrawComplexCollision)
				{
					// Overlaps have no impact point, so draw the triangles closest to the query.
					const FVector ComplexLocation = HitResult.bBlockingHit && !HitResult.bStartPenetrating
						? FVector(HitResult.ImpactPoint) : HitPrimitiveComponent->Bounds.GetBox().GetClosestPointTo(HitResult.TraceStart);
					bDrawnCollision = FTBDebugDrawLibrary::DrawPrimitiveComponentComplexCollision(CurrentWorld, HitPrimitiveComponent,
						ComplexLocation, DrawComplexRadius, DrawComplexTriangleCap, DebugDrawParams);
				}

				if (!bDrawnCollision)
				{
					FTBDebugDrawLibrary::DrawPrimitiveComponent(CurrentWorld, HitPrimitiveComponent, DebugDrawParams);
				}
			}
		}

#if ENABLE_VISUAL_LOG
		UE_VLOG_SEGMENT_THICK(this, "TBDebugWindow_Collision_Hit", Log, HitResult.TraceStart, HitResult.TraceEnd, DebugColor, DrawThickness, TEXT("Woooo"));
#endif

		if (bDrawActorNames)
		{
			if (const AActor* const HitActor = GetValid(HitResult.GetActor()))
			{
				FTBDebugDrawLibrary::DrawText(CurrentWorld, HitActor->GetActorLocation(), GetNameSafe(HitActor), DebugColor);
			}
		}
	}
}
