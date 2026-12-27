// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Map.h"

#include <Components/PrimitiveComponent.h>
#include <Components/SceneCaptureComponent2D.h>
#include <Engine/Engine.h>
#include <Engine/TextureRenderTarget2D.h>
#include <Engine/World.h>
#include <EngineUtils.h>
#include <GameFramework/Pawn.h>
#include <GameFramework/PlayerController.h>
#include <HAL/IConsoleManager.h>

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Map::UTBDebugWindow_Map()
{
	WindowSettings.WindowTitle = "Map";
	WindowSettings.MenuTitle = "Map";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Top-down map of the level with every pawn on it";
	WindowSettings.WindowSize = FVector2D(550.0, 620.0);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_Map::OnWindowCreated()
{
	Super::OnWindowCreated();
	LoadConfig();
}

void UTBDebugWindow_Map::OnWindowRemoved()
{
	// Save the config here, as zooming in Free Pan changes the capture width without saving it.
	SaveConfig();
	ReleaseMap();
	Super::OnWindowRemoved();
}

void UTBDebugWindow_Map::OnWorldDestroy(UWorld* InWorld)
{
	ReleaseMap();
}

void UTBDebugWindow_Map::DrawWindowContents()
{
	UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		ImGui::TextDisabled("No world to draw a map of.");
		return;
	}

	if (CapturedWorldWeak != CurrentWorld || !IsValid(CaptureComponent))
	{
		CaptureMap(CurrentWorld);
	}

	if (!IsValid(CaptureComponent) || !IsValid(RenderTarget))
	{
		ImGui::TextDisabled("The map needs a local player controller.");
		return;
	}

	DrawMenuBar(CurrentWorld);

	if (bMapMoved)
	{
		bMapMoved = false;
		UpdateCaptureHeight();
	}
	else if (bRenderLive)
	{
		if (CaptureArea == ETBDebugMapArea::Player)
		{
			CenterOnPlayer();
		}

		CaptureLevel();
	}

	DrawMap(CurrentWorld);
}

void UTBDebugWindow_Map::DrawMenuBar(UWorld* InWorld)
{
	if (!ImGui::BeginMenuBar())
	{
		return;
	}

	if (ImGui::BeginMenu("Options"))
	{
		if (ImGui::BeginTable("##MapOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);

			constexpr float ValueWidth = 120.0f;
			bool bResolutionChanged = false;

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Capture Area");
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ValueWidth);
			if (FTBDebugWidgetLibrary::DrawEnumComboBox(CaptureArea))
			{
				ViewCenter = FVector2f(0.5f, 0.5f);
				Zoom = 1.0f;
				CenterOnPlayer();
				CaptureMap(InWorld);
				SaveConfig();
			}

			if (CaptureArea != ETBDebugMapArea::WorldBounds)
			{
				ImGui::TableNextRowFirstColumn();
				ImGui::TextAligned("Capture Width");
				ImGui::TableNextColumn();
				ImGui::SetNextItemWidth(ValueWidth);
				if (ImGui::DragFloat("##CaptureWidth", &CaptureWidth, 50.0f, MinCaptureWidth, MaxCaptureWidth, "%.0f", ImGuiSliderFlags_AlwaysClamp))
				{
					CaptureMap(InWorld);
				}
				ImGui::HoveredTooltip("World size of the area along X and Y.");
				if (ImGui::IsItemDeactivatedAfterEdit())
				{
					SaveConfig();
				}
			}

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Resolution");
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ValueWidth);
			ImGui::DragFloat("##ResolutionScale", &ResolutionScale, 0.01f, 0.1f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::HoveredTooltip("Scale of the X and Y resolution.");
			bResolutionChanged |= ImGui::IsItemDeactivatedAfterEdit();

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("X Resolution");
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ValueWidth);
			ImGui::DragInt("##ResolutionX", &ResolutionX, 16.0f, 64, 8192, "%d", ImGuiSliderFlags_AlwaysClamp);
			bResolutionChanged |= ImGui::IsItemDeactivatedAfterEdit();

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Y Resolution");
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ValueWidth);
			ImGui::DragInt("##ResolutionY", &ResolutionY, 16.0f, 64, 8192, "%d", ImGuiSliderFlags_AlwaysClamp);
			bResolutionChanged |= ImGui::IsItemDeactivatedAfterEdit();

			if (bResolutionChanged)
			{
				CaptureMap(InWorld);
			}

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Capture Height");
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(ValueWidth);
			if (ImGui::DragFloat("##CaptureHeight", &CaptureHeight, 10.0f, MinCaptureHeight, MaxCaptureHeight, "%.0f", ImGuiSliderFlags_AlwaysClamp))
			{
				UpdateCaptureHeight();
			}
			ImGui::HoveredTooltip("World Z that everything above is cut away from. Lower it to see inside a building.");
			if (ImGui::IsItemDeactivatedAfterEdit())
			{
				SaveConfig();
			}

			ImGui::EndTable();
		}

		ImGui::AlignTextToFramePadding();
		ImGui::MenuItem("Render Live", nullptr, &bRenderLive);
		ImGui::HoveredTooltip("Capture the level every frame while this window is open.");

		ImGui::AlignTextToFramePadding();
		ImGui::MenuItem("Local Player Only", nullptr, &bLocalPlayerOnly);

		ImGui::AlignTextToFramePadding();
		ImGui::MenuItem("Draw Player Names", nullptr, &bDrawPlayerNames);

		ImGui::AlignTextToFramePadding();
		if (ImGui::MenuItem("Draw Shadows", nullptr, &bDrawShadows))
		{
			CaptureComponent->ShowFlags.SetDynamicShadows(bDrawShadows);
			UpdateCaptureHeight();
		}
		ImGui::HoveredTooltip("Enable/Disable shadow rendering for the map vie.");

		ImGui::AlignTextToFramePadding();
		if (ImGui::MenuItem("Recapture"))
		{
			CaptureMap(InWorld);
		}

		if (CaptureArea == ETBDebugMapArea::FreePan)
		{
			ImGui::AlignTextToFramePadding();
			if (ImGui::MenuItem("Go To My Player"))
			{
				CenterOnPlayer();
				bMapMoved = true;
			}
		}

		ImGui::AlignTextToFramePadding();
		if (ImGui::MenuItem("Reset View"))
		{
			ViewCenter = FVector2f(0.5f, 0.5f);
			Zoom = 1.0f;
			CaptureHeight = DefaultCaptureHeight;
			if (CaptureArea == ETBDebugMapArea::FreePan)
			{
				CaptureWidth = DefaultCaptureWidth;
			}

			CaptureMap(InWorld);
			SaveConfig();
		}
		ImGui::HoveredTooltip("Zoom back out and go back to the default capture height.");

		ImGui::EndMenu();
	}

	ImGui::TextDisabled("Scroll to zoom, right drag to pan, right click for the menu.");

	ImGui::EndMenuBar();
}

void UTBDebugWindow_Map::DrawMap(UWorld* InWorld)
{
	// Use the largest size that fits in the window, with the same aspect ratio as the captured area.
	const ImVec2 Available = ImGui::GetContentRegionAvail();
	const float AspectRatio = static_cast<float>(MapSize.Y / MapSize.X);
	const float CanvasWidth = FMath::Max(64.0f, FMath::Min(Available.x, Available.y * AspectRatio));
	const FVector2f CanvasSize(CanvasWidth, CanvasWidth / AspectRatio);

	const float HalfView = 0.5f / Zoom;
	ViewCenter.X = FMath::Clamp(ViewCenter.X, HalfView, 1.0f - HalfView);
	ViewCenter.Y = FMath::Clamp(ViewCenter.Y, HalfView, 1.0f - HalfView);

	const FVector2f ViewMin = ViewCenter - FVector2f(HalfView, HalfView);
	const FVector2f ViewMax = ViewCenter + FVector2f(HalfView, HalfView);

	ImGui::Image(ImTextureRef(RenderTarget), ImVec2(CanvasSize.X, CanvasSize.Y), ImVec2(ViewMin.X, ViewMin.Y), ImVec2(ViewMax.X, ViewMax.Y));

	const bool bCanvasHovered = ImGui::IsItemHovered();
	const ImVec2 CanvasMin = ImGui::GetItemRectMin();
	const ImVec2 CanvasMax = ImGui::GetItemRectMax();

	ImDrawList* const DrawList = ImGui::GetWindowDrawList();
	DrawList->PushClipRect(CanvasMin, CanvasMax, true);

	const APawn* const LocalPawn = FTBDebugLibrary::GetLocalPawn();
	for (TActorIterator<APawn> PawnIt(InWorld); PawnIt; ++PawnIt)
	{
		if (!bLocalPlayerOnly || *PawnIt == LocalPawn)
		{
			FTBDebugWidgetLibrary::DrawPawnMarker(*PawnIt, GetCanvasPosition(PawnIt->GetActorLocation(), CanvasMin, FVector2D(CanvasSize)), bDrawPlayerNames);
		}
	}

	DrawList->PopClipRect();
	DrawList->AddRect(CanvasMin, CanvasMax, ImGui::GetColorU32(ImGuiCol_Border));

	if (ImGui::BeginPopup("##MapContextMenu"))
	{
		ImGui::TextDisabled("X %.0f  Y %.0f", MenuLocation.X, MenuLocation.Y);
		if (ImGui::Selectable("Teleport Here"))
		{
			// Start the trace from the capture height, so that we land on what the map shows at this location.
			FTBDebugLibrary::TeleportLocalPlayerToGround(InWorld, MenuLocation, GetCutHeight());
		}

		ImGui::EndPopup();
	}

	if (!bCanvasHovered)
	{
		return;
	}

	const ImGuiIO& IO = ImGui::GetIO();
	const FVector2f MouseOnCanvas = FVector2f(IO.MousePos.x - CanvasMin.x, IO.MousePos.y - CanvasMin.y) / CanvasSize;
	const FVector2f MouseOnMap = ViewMin + MouseOnCanvas / Zoom;

	const double WorldX = MapCenter.X - (MouseOnMap.Y - 0.5f) * MapSize.X;
	const double WorldY = MapCenter.Y + (MouseOnMap.X - 0.5f) * MapSize.Y;
	ImGui::SetTooltip("X %.0f  Y %.0f", WorldX, WorldY);

	// Only open the menu if the mouse wasn't dragged, as a right drag pans the map.
	if (ImGui::IsMouseReleased(ImGuiMouseButton_Right) && !ImGui::IsMouseDragPastThreshold(ImGuiMouseButton_Right))
	{
		MenuLocation = FVector2D(WorldX, WorldY);
		ImGui::OpenPopup("##MapContextMenu");
	}

	if (IO.MouseWheel != 0.0f)
	{
		// Zoom around the cursor, so that the point under it stays where it is.
		const float ZoomScale = IO.MouseWheel > 0.0f ? 1.25f : 0.8f;
		if (CaptureArea != ETBDebugMapArea::FreePan)
		{
			Zoom = FMath::Clamp(Zoom * ZoomScale, 1.0f, 64.0f);
			ViewCenter = MouseOnMap - (MouseOnCanvas - FVector2f(0.5f, 0.5f)) / Zoom;
		}
		else
		{
			const float PreviousWidth = CaptureWidth;
			CaptureWidth = FMath::Clamp(CaptureWidth / ZoomScale, MinCaptureWidth, MaxCaptureWidth);

			const double AreaScale = CaptureWidth / PreviousWidth;
			const FVector2D MouseLocation(WorldX, WorldY);
			MapCenter = MouseLocation + (MapCenter - MouseLocation) * AreaScale;
			MapSize *= AreaScale;
			bMapMoved = true;
		}
	}

	if (ImGui::IsMouseDragging(ImGuiMouseButton_Right))
	{
		const FVector2f DragDelta = FVector2f(IO.MouseDelta.x, IO.MouseDelta.y) / (CanvasSize * Zoom);
		if (CaptureArea != ETBDebugMapArea::FreePan)
		{
			ViewCenter -= DragDelta;
		}
		else if (!DragDelta.IsZero())
		{
			// Move the captured area. Down on the map is world -X and right is world +Y.
			MapCenter += FVector2D(DragDelta.Y * MapSize.X, -DragDelta.X * MapSize.Y);
			bMapMoved = true;
		}
	}
}

FVector2D UTBDebugWindow_Map::GetCanvasPosition(const FVector& InLocation, const FVector2D& InCanvasMin, const FVector2D& InCanvasSize) const
{
	// The top of the map is world +X and the right is world +Y.
	const FVector2D MapPosition(0.5 + (InLocation.Y - MapCenter.Y) / MapSize.Y, 0.5 - (InLocation.X - MapCenter.X) / MapSize.X);
	const FVector2D ViewPosition = (MapPosition - FVector2D(ViewCenter)) * static_cast<double>(Zoom) + FVector2D(0.5, 0.5);
	return InCanvasMin + ViewPosition * InCanvasSize;
}

void UTBDebugWindow_Map::CaptureMap(UWorld* InWorld)
{
	APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return;
	}

	const bool bNewWorld = CapturedWorldWeak != InWorld;
	CapturedWorldWeak = InWorld;

	FBox MapBounds(ForceInit);
	for (TActorIterator<AActor> ActorIt(InWorld); ActorIt; ++ActorIt)
	{
		const AActor* const Actor = *ActorIt;
		if (!Actor->IsLevelBoundsRelevant() || Actor->IsA<APawn>())
		{
			continue;
		}

		// Ignore editor only components, so that the map is the same size in builds.
		FBox ActorBounds(ForceInit);
		Actor->ForEachComponent<UPrimitiveComponent>(false, [&ActorBounds] (const UPrimitiveComponent* InComponent)
		{
			if (InComponent->IsRegistered() && !InComponent->IsEditorOnly())
			{
				ActorBounds += InComponent->Bounds.GetBox();
			}
		});

		constexpr double MaxActorExtent = 500000.0;

		if (ActorBounds.IsValid && ActorBounds.GetExtent().GetMax() < MaxActorExtent)
		{
			MapBounds += ActorBounds;
		}
	}

	if (!MapBounds.IsValid)
	{
		MapBounds = FBox::BuildAABB(FVector::ZeroVector, FVector(5000.0));
	}

	MinCaptureHeight = static_cast<float>(MapBounds.Min.Z);
	MaxCaptureHeight = static_cast<float>(MapBounds.Max.Z + 2000.0);

	const FIntPoint CaptureResolution(FMath::Max(16, FMath::RoundToInt32(ResolutionX * ResolutionScale)), FMath::Max(16, FMath::RoundToInt32(ResolutionY * ResolutionScale)));
	const double AspectRatio = static_cast<double>(CaptureResolution.X) / CaptureResolution.Y;
	
	FVector2D AreaSize = FVector2D(CaptureWidth, CaptureWidth);
	if (CaptureArea == ETBDebugMapArea::WorldBounds)
	{
		AreaSize = FVector2D(MapBounds.GetSize()) * 1.05;
		MapCenter = FVector2D(MapBounds.GetCenter());
	}
	else if (CaptureArea == ETBDebugMapArea::Player || bNewWorld)
	{
		CenterOnPlayer();
	}

	MapSize.Y = FMath::Max3(1000.0, AreaSize.Y, AreaSize.X * AspectRatio);
	MapSize.X = MapSize.Y / AspectRatio;

	if (!IsValid(RenderTarget))
	{
		RenderTarget = NewObject<UTextureRenderTarget2D>(this);
		RenderTarget->TargetGamma = GEngine->GetDisplayGamma();
		RenderTarget->InitCustomFormat(CaptureResolution.X, CaptureResolution.Y, PF_FloatR11G11B10, true);
		RenderTarget->UpdateResourceImmediate(true);
	}
	else if (RenderTarget->SizeX != CaptureResolution.X || RenderTarget->SizeY != CaptureResolution.Y)
	{
		RenderTarget->ResizeTarget(CaptureResolution.X, CaptureResolution.Y);
	}

	if (!IsValid(CaptureComponent))
	{
		CaptureComponent = NewObject<USceneCaptureComponent2D>(PlayerController, USceneCaptureComponent2D::StaticClass());
		CaptureComponent->bCaptureEveryFrame = false;
		CaptureComponent->bCaptureOnMovement = false;
		CaptureComponent->bAlwaysPersistRenderingState = true;

		// Objects that are small for their distance don't cast shadows, which would be most of the level from this high up.
		CaptureComponent->LODDistanceFactor = 0.01f;
		CaptureComponent->CaptureSource = SCS_FinalColorLDR;
		CaptureComponent->ProjectionType = ECameraProjectionMode::Orthographic;
		CaptureComponent->TextureTarget = RenderTarget;
		CaptureComponent->RegisterComponent();

		// Registering the component resets its show flags, so set them afterward.
		CaptureComponent->ShowFlags.SetDynamicShadows(bDrawShadows);
		CaptureComponent->ShowFlags.SetFog(false);
		CaptureComponent->ShowFlags.SetVolumetricFog(false);
	}

	UpdateCaptureHeight();
}

void UTBDebugWindow_Map::CenterOnPlayer()
{
	const APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	if (IsValid(PlayerController))
	{
		MapCenter = FVector2D(PlayerController->GetFocalLocation());
	}
}

void UTBDebugWindow_Map::UpdateCaptureHeight()
{
	if (!IsValid(CaptureComponent))
	{
		return;
	}
	
	// Allow camera height adjustment so you can view slices from above.
	CaptureComponent->bOverride_CustomNearClippingPlane = true;
	CaptureComponent->CustomNearClippingPlane = MaxCaptureHeight - GetCutHeight();

	// Capture as a camera cut, so that the exposure doesn't need time to settle.
	CaptureComponent->bCameraCutThisFrame = true;
	CaptureLevel();
}

void UTBDebugWindow_Map::CaptureLevel()
{
	CaptureComponent->OrthoWidth = static_cast<float>(MapSize.Y);

	// Stay close to the top of the level, as shadows can be lost when the camera is too far away.
	CaptureComponent->SetWorldLocationAndRotation(FVector(MapCenter.X, MapCenter.Y, MaxCaptureHeight), FRotator(-90.0, 0.0, 0.0));

	// Capturing at full shadow detail can run out of shadow memory, which causes striped or missing shadows.
	// This is only used by orthographic views, so the shadows in the game don't change.
	constexpr int32 CaptureShadowBias = 2;
	IConsoleVariable* const ShadowBiasVariable = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Ortho.VSM.ClipmapLODBias"));
	const int32 PreviousShadowBias = ShadowBiasVariable ? ShadowBiasVariable->GetInt() : 0;
	if (ShadowBiasVariable)
	{
		ShadowBiasVariable->SetWithCurrentPriority(CaptureShadowBias);
	}

	CaptureComponent->CaptureScene();

	if (ShadowBiasVariable)
	{
		ShadowBiasVariable->SetWithCurrentPriority(PreviousShadowBias);
	}
}

float UTBDebugWindow_Map::GetCutHeight() const
{
	// If the whole level is above the capture height, show all of it instead of nothing.
	return CaptureHeight > MinCaptureHeight ? FMath::Min(CaptureHeight, MaxCaptureHeight) : MaxCaptureHeight;
}

void UTBDebugWindow_Map::ReleaseMap()
{
	if (IsValid(CaptureComponent))
	{
		CaptureComponent->DestroyComponent();
	}

	CaptureComponent = nullptr;
	RenderTarget = nullptr;
}
