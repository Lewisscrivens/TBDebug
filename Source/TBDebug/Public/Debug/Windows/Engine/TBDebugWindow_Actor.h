// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugWindow_Actor.generated.h"

class UTBDebugComponent_ActorSelector;

/// @brief Mirrors the functionality of unreal editors details panel in ImGui.
/// This offers a detailed view of any actor and it's components.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Actor : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Actor();

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Sets the selected actor and updates the viewport to render that actor.
	/// @param SelectedActor The actor to be selected/viewed in the window.
	/// @param bReadOnly Should only allow components/properties to be read only.
	void SetActorSelection(AActor* SelectedActor, bool bReadOnly = false);

	/// @brief Clears the actor selection view.
	void ClearActorSelection();

protected:
	
	FTBDebugWidget_SearchBar SearchFilter;

	UPROPERTY(Transient)
	UActorComponent* SelectedComponent = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTBDebugComponent_ActorSelector> ActorSelector = nullptr;

	bool bReadActorOnly = false;
};