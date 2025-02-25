// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_Collision.h"

#include <Engine/OverlapResult.h>

#include <imgui.h>
#include <Fonts/FontAwesomeHelpers.h>

#include "Debug/Library/TBDebugDrawLibrary.h"
#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"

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
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.MenuTooltip = "Collision query tool for debugging collision in-game";
	WindowSettings.bEnableMenuBar = true;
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
}

void UTBDebugWindow_Collision::DrawMenuBar()
{
	ImGui::PushID(GetUniqueID());
	ON_SCOPE_EXIT
	{
		ImGui::PopID();
	};
	
	// Query options.
	if (ImGui::BeginMenu("Query"))
	{
		if (ImGui::BeginTable("##QueryOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
			
			ImGui::TableNextRowFirstColumn();

			ImGui::TextAligned("Query Type:");
			ImGui::TableNextColumn();

			ImGui::PushID("##QueryType");
			ImGui::SetNextItemSpan();
			FTBDebugWidgetLibrary::DrawEnumComboBox(QueryType);
			ImGui::PopID();

			ImGui::TableNextRowFirstColumn();
			
			ImGui::TextAligned("Query Mode:");
			ImGui::TableNextColumn();

			ImGui::PushID("##QueryMode");
			ImGui::SetNextItemSpan();
			if (FTBDebugWidgetLibrary::DrawEnumComboBox(QueryMode))
			{
				UpdateQueryTypes();
			}
			ImGui::PopID();

			ImGui::TableNextRowFirstColumn();
			
			ImGui::TextAligned("Query Distance:");
			ImGui::TableNextColumn();
	
			ImGui::SetNextItemWidth(100.0f);
			ImGui::DragFloat("##QueryDistance", &QueryDistance, 2, 10.0f, 1000000.0f);

			ImGui::TableNextRowFirstColumn();
			
			if (QueryType == ETBDebugCollisionQueryType::Sweep)
			{
				ImGui::TextAligned("Query Radius:");
				ImGui::TableNextColumn();
	
				ImGui::SetNextItemWidth(100.0f);
				ImGui::DragFloat("##QueryRadius", &QueryRadius, 0.5f, 0.05f, 100.0f);

				ImGui::TableNextRowFirstColumn();
			}

			ImGui::TextAligned("Query Complex:");
			ImGui::TableNextColumn();
			
			ImGui::Checkbox("##QueryComplex", &bQueryComplex);

			ImGui::EndTable();
		}
		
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

			ImGui::TextAligned("Draw Thickness:");
			ImGui::TableNextColumn();

			ImGui::SetNextItemWidth(100.0f);
			ImGui::DragFloat("##DrawThickness", &DrawThickness, 1.0f, 0.05f, 20.0f);

			ImGui::TableNextRowFirstColumn();

			ImGui::TextAligned("Draw Actor Names:");
			ImGui::TableNextColumn();
			
			ImGui::Checkbox("##DrawActorNames", &bDrawActorNames);

			ImGui::TableNextRowFirstColumn();

			ImGui::TextAligned("Draw Query:");
			ImGui::TableNextColumn();
			
			ImGui::Checkbox("##DrawQuery", &bDrawQuery);

			ImGui::EndTable();
		}
		
		ImGui::EndMenu();
	}
}

void UTBDebugWindow_Collision::DrawWindowContents()
{
	ImGui::PushID(GetUniqueID());
	ON_SCOPE_EXIT
	{
		ImGui::PopID();
	};

	if (ImGui::BeginTabBar("##CollisionTabs"))
	{
		if (ImGui::BeginTabItem("Channels"))
		{
			DrawChannelsTab();
			ImGui::EndTabItem();
		}

		UpdateQueryResult();

		if (ImGui::BeginTabItem("Results"))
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
	
	ImGui::Spacing();
	ImGui::Text("Profiles:");
	ImGui::Separator();
	ImGui::Spacing();

	ImGui::PushID("##SelectedProfile");
	if (FTBDebugWidgetLibrary::DrawNameComboBox(SelectedProfile, CachedProfileNames))
	{
		UpdateQueryTypes();
	}
	ImGui::PopID();

	ImGui::Spacing();
	ImGui::Text("Object Types:");
	ImGui::Separator();
	ImGui::Spacing();

	auto DrawCollisionChannelRow = [this] (const FName ChannelName, const int32 ChannelIndex)
	{
		ImGui::TableNextRowFirstColumn();

		const char* ChannelText = TCHAR_TO_ANSI(*ChannelName.ToString());
		ImGui::PushID(ChannelText);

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
		ImGui::Text(ChannelText);
		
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
		ImGui::PopID();
	};
	
	if (ImGui::BeginTable("##GeneralViewModeTable", 3, ImGuiTableFlags_SizingStretchProp))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 25.0f);
		ImGui::TableSetupColumn("");
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 25.0f);

		const UCollisionProfile* const CollisionProfile = UCollisionProfile::Get();
		check(CollisionProfile);
		
		// Draw collision channels as rows.
		for (int32 i = 0; i <= (int32)ECC_GameTraceChannel18; ++i)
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

	const FVector ViewLocation = LocalPawn->GetActorLocation();
	const FRotator ViewRotation = LocalPawn->GetBaseAimRotation();
	
	ImGui::Spacing();
	ImGui::Text("View:");
	ImGui::Separator();
	ImGui::Spacing();

	if (ImGui::BeginTable("##ViewInfoTable", 2, ImGuiTableFlags_Resizable))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

		ImGui::TableNextRowFirstColumn();
			
		ImGui::Text("Location");
		ImGui::Spacing();
		ImGui::TableNextColumn();
		ImGui::Text(TCHAR_TO_ANSI(*ViewLocation.ToString()));
			
		ImGui::TableNextRowFirstColumn();

		ImGui::Text("Rotation");
		ImGui::Spacing();
		ImGui::TableNextColumn();
		ImGui::Text(TCHAR_TO_ANSI(*ViewRotation.ToString()));

		ImGui::EndTable();
	}

	ImGui::Spacing();
	ImGui::Text("Results:");
	ImGui::Separator();
	ImGui::Spacing();

	if (HitResults.IsEmpty())
	{
		ImGui::Text("No Results...");
		return;
	}

	for (int32 i = 0; i < HitResults.Num(); i++)
	{
		ImGui::PushID(i);
		if (ImGui::TreeNode(TCHAR_TO_ANSI(*FString::Printf(TEXT("Hit [%i] - %s"), i, *GetNameSafe(HitResults[i].GetActor())))))
		{
			FTBDebugWidgetLibrary::DrawHitResult(HitResults[i]);
			ImGui::TreePop();
		}
		ImGui::PopID();
	}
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
			for (int32 i = 0; i <= (int32)ECC_GameTraceChannel18; ++i)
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
	
	HitResults.Empty();
	
	const FVector StartLocation = Pawn->GetPawnViewLocation();
	const FVector Direction = Pawn->GetViewRotation().Vector().GetSafeNormal();
	const FVector EndLocation = StartLocation + (Direction * QueryDistance);

	FCollisionObjectQueryParams CollisionObjectQueryParams;
	CollisionObjectQueryParams.ObjectTypesToQuery = QueryTypesBitMask;

	const FName TraceTag = TEXT("UTBDebugWindow_Collision::UpdateQueryResult");
	FCollisionQueryParams QueryParams = FCollisionQueryParams(TraceTag, SCENE_QUERY_STAT_ONLY(TBDebug), bQueryComplex);
	QueryParams.AddIgnoredActor(Pawn);
	
	bool bHit = false;
	
	switch (QueryType)
	{
		case ETBDebugCollisionQueryType::Overlap:
		{
			bHit = CurrentWorld->SweepMultiByObjectType(HitResults, StartLocation, StartLocation + FVector(0.1f, 0.1f, 0.1f), FQuat::Identity,
				CollisionObjectQueryParams, FCollisionShape::MakeSphere(QueryDistance), QueryParams);

			if (bDrawQuery)
			{
				FTBDebugDrawLibrary::DrawWireSphere(CurrentWorld, StartLocation, FQuat::Identity, QueryDistance, 24.0f,
					{ .Color = bHit ? FColor::Green : FColor::Red });
			}
		}
		break;
		case ETBDebugCollisionQueryType::Trace:
		{
			FHitResult LineTraceHitResult = FHitResult(1.0f);
			bHit = CurrentWorld->LineTraceSingleByObjectType(LineTraceHitResult, StartLocation, EndLocation, CollisionObjectQueryParams, QueryParams);
			HitResults.Add(LineTraceHitResult);

			if (bDrawQuery)
			{
				FTBDebugDrawLibrary::DrawLineTrace(CurrentWorld, LineTraceHitResult, { .bDrawTrace = false });
			}
		}
		break;
		case ETBDebugCollisionQueryType::Sweep:
		{
			FCollisionShape SweepShape = FCollisionShape::MakeSphere(QueryRadius);
			FHitResult SweepHitResult = FHitResult(1.0f);
			bHit = CurrentWorld->SweepSingleByObjectType(SweepHitResult, StartLocation, EndLocation, FQuat::Identity,
				CollisionObjectQueryParams, SweepShape, QueryParams);
				
			if (bDrawQuery)
			{
				FTBDebugDrawLibrary::DrawSweepTrace(CurrentWorld, SweepHitResult, SweepShape, FQuat::Identity, { .bDrawTrace = false });
			}
		}
		break;
	}

	if (!bHit)
	{
		return;
	}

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
		FTBDebugDrawLibrary::DrawPrimitiveComponent(CurrentWorld, HitPrimitiveComponent, DebugDrawParams);

#if ENABLE_VISUAL_LOG
		UE_VLOG_SEGMENT_THICK(this, "TBDebugWindow_Collision_Hit", Log, HitResult.TraceStart, HitResult.TraceEnd, DebugColor, DrawThickness, TEXT("Woooo"));
#endif

		if (bDrawActorNames)
		{
			const AActor* const HitActor = HitResult.GetActor();
			if (IsValid(HitActor))
			{
				FTBDebugDrawLibrary::DrawText(CurrentWorld, HitActor->GetActorLocation(), GetNameSafe(HitActor), DebugColor);
			}
		}
	}
}