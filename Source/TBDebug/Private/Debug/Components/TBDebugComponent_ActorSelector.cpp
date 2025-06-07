// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Components/TBDebugComponent_ActorSelector.h"

#include <Kismet/GameplayStatics.h>

#include <imgui.h>
#include <ImGuiContext.h>

#include "Debug/TBDebugSubsystems.h"
#include "Debug/Library/TBDebugDrawLibrary.h"
#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"

static const FString ActorSelectionWhitelistName = "ActorSelection";
static const TArray<FKey> ActorSelectionKeys
{
	EKeys::RightMouseButton,
	EKeys::LeftMouseButton
};

UTBDebugComponent_ActorSelector::UTBDebugComponent_ActorSelector()
{
	bTickEnabled = false;
}

void UTBDebugComponent_ActorSelector::Draw()
{
	if (bDrawSelectionButton)
	{
		if (ImGui::Button("Select"))
		{
			ActivateSelectionMode();
		}
		
		ImGui::SameLine();
	}
	
	Super::Draw();
}

void UTBDebugComponent_ActorSelector::Tick()
{
	const UWorld* const CurrentWorld = FTBDebugLibrary::GetWorld();
	const APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	ImGuiViewport* const Viewport = ImGui::GetMainViewport();
	if (!IsValid(CurrentWorld) || ImGui::IsMouseClicked(ImGuiMouseButton_Right) || !Viewport)
	{
		DeactivateSelectionMode();
		return;
	}
	
	FTBDebugDrawLibrary::DrawActor(CurrentWorld, GetSelectedActor(), { .Color = FColor::Blue, .Thickness = 3.0f });
	FTBDebugWidgetLibrary::DrawScreenSpaceText("Selection Mode Active. [LMB] Select [RMB] Cancel", EImGuiPositionOffset::TopMiddle);
	
	FVector MouseWorldLocation;
	FVector MouseWorldDirection;
	const FVector2D MousePosition = ImGui::GetMousePos();
	const FVector2D ViewportPosition = Viewport->Pos;
	const FVector2D ScreenPosition = MousePosition - ViewportPosition;
	AActor* FoundActor = nullptr;
	
	if (UGameplayStatics::DeprojectScreenToWorld(PlayerController, ScreenPosition, MouseWorldLocation, MouseWorldDirection))
	{
		FHitResult Hit;
		const FVector EndLocation = MouseWorldLocation + MouseWorldDirection * 100000.0f;

		FCollisionQueryParams Params = FCollisionQueryParams();
		const TArray<AActor*> IgnoredActors = GetSelectionIgnoredActors();
		if (!IgnoredActors.IsEmpty())
		{
			Params.AddIgnoredActors(IgnoredActors);
		}
		
		if (CurrentWorld->LineTraceSingleByChannel(Hit, MouseWorldLocation, EndLocation, ECC_Visibility, Params))
		{
			AActor* const HitActor = Hit.GetActor();
			if (IsValid(HitActor) && HitActor != SelectedObject)
			{
				if (HitActor->IsA(ObjectClassType))
				{
					FoundActor = HitActor;
				}
			}
		}
	}

	if (IsValid(FoundActor))
	{
		FTBDebugDrawLibrary::DrawActor(FoundActor->GetWorld(), FoundActor, { .Thickness = 3.0f });

		if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
		{
			SetSelectedObject(FoundActor);
			DeactivateSelectionMode();
		}
	}
}

void UTBDebugComponent_ActorSelector::OnDebugStateChanged(bool bEnabled)
{
	DeactivateSelectionMode();
}

void UTBDebugComponent_ActorSelector::SetObjectClassType(const TSubclassOf<UObject>& InObjectClassType)
{
	if (!ensureMsgf(IsValid(InObjectClassType) && InObjectClassType->IsChildOf(AActor::StaticClass()), TEXT("Should be an Actor type?!")))
	{
		return;
	}
	
	Super::SetObjectClassType(InObjectClassType);
}

void UTBDebugComponent_ActorSelector::SetPresetObjectList(const TArray<UObject*>& InObjectList)
{
	for (const UObject* const Object : InObjectList)
	{
		if (!ensureMsgf(IsValid(Object) && Object->IsA(AActor::StaticClass()), TEXT("Object list contains non Actor type?!")))
		{
			return;
		}
	}
	
	Super::SetPresetObjectList(InObjectList);
}

void UTBDebugComponent_ActorSelector::SetSelectorEnabled(bool bEnable)
{
	bSelectorEnabled = bEnable;
}

void UTBDebugComponent_ActorSelector::SetDrawSelectionButton(bool bDraw)
{
	bDrawSelectionButton = bDraw;
}

AActor* UTBDebugComponent_ActorSelector::GetSelectedActor() const
{
	return GetSelectedObject<AActor>();
}

void UTBDebugComponent_ActorSelector::ToggleSelectionMode()
{
	if (bSelecting)
	{
		DeactivateSelectionMode();
	}
	else
	{
		ActivateSelectionMode();
	}
}

void UTBDebugComponent_ActorSelector::ActivateSelectionMode()
{
	if (!bSelectorEnabled || bSelecting)
	{
		return;
	}

	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return;
	}
	
	bSelecting = true;
	SetTickEnabled(true);
	
	// Edge-case fix here in-case we click select from a separate window while not in debug mode.
	DebugSubsystem->SetDebugEnabled(true);
	DebugSubsystem->SetHideDebugger(true);

	ImGui::FScopedContext ScopedContext;
	if (ScopedContext)
	{
		// Ignore all other input other than the actor selection keys.
		ScopedContext->AddInputWhitelist(ActorSelectionWhitelistName, ActorSelectionKeys);
		ScopedContext->FlushInput();
		FTBDebugLibrary::FlushPlayerInput();
	}
}

void UTBDebugComponent_ActorSelector::DeactivateSelectionMode()
{
	if (!bSelectorEnabled || !bSelecting)
	{
		return;
	}

	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return;
	}
	
	bSelecting = false;
	SetTickEnabled(false);
	DebugSubsystem->SetHideDebugger(false);

	ImGui::FScopedContext ScopedContext;
	if (ScopedContext)
	{
		// Remove whitelist to stop ignoring all other input when actor selection ends.
		ScopedContext->RemoveInputWhitelist(ActorSelectionWhitelistName);
		ScopedContext->FlushInput();
	}
}

TArray<AActor*> UTBDebugComponent_ActorSelector::GetSelectionIgnoredActors()
{
	const APlayerController* const LocalPlayerController = FTBDebugLibrary::GetLocalPlayerController();
	if (!IsValid(LocalPlayerController))
	{
		return {};
	}

	APawn* const LocalPawn = LocalPlayerController->GetPawn();
	if (!IsValid(LocalPawn))
	{
		return {};
	}
	
	return { LocalPawn };
}
