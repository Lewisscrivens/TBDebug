// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/Core/TBDebugWindow_Object.h"

#include "Widgets/TBDebugWidget_ObjectSelector.h"

#include "TBDebugWindow_Actor.generated.h"

/// @brief Mirrors the functionality of the Unreal Editors details panel in ImGui.
/// This offers a detailed view of any actor and its components.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Actor : public UTBDebugWindow_Object
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Actor();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	virtual void DrawWindowTabs() override;
	/// End UTBDebugWindow Override

	/// Begin UTBDebugWindow_Object Override
	virtual UClass* GetObjectClassType() const override;
	virtual void SetObject(UObject* InObject, bool bReadOnly = false) override;
	virtual UObject* GetObject() override;
	/// End UTBDebugWindow_Object Override

protected:
	
	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	/// End UTBDebugWindow Override

	/// Begin UTBDebugWindow_Object Override
	virtual void DrawInfoTab() override;
	/// End UTBDebugWindow_Object Override

	/// @brief Show the actor or one of its components in the tabs.
	void SetSelectedObject(UObject* InObject);
	
	/// @brief Draws ImGui actor hierarchy panel for selecting subcomponents from a tree.
	void DrawActorHierarchyPanel(AActor* InActor);

	/// @brief Recursive function used by DrawActorHierarchyPanel to draw a tree view of a component and its attached children.
	/// @param InRootComponent Root scene component to draw tree view for.
	void DrawActorHierarchyPanel_SceneComponent_Recursive(USceneComponent* InRootComponent);

	/// @brief Draws the replication settings, replicated properties and RPCs of an actor.
	void DrawReplicationTab(AActor* InActor);
	
	/// @brief The active selected object from the actor hierarchy panel.
	UPROPERTY(Transient)
	TObjectPtr<UObject> SelectedObject = nullptr;
	
	UPROPERTY(Transient)
	FTBDebugWidget_ActorSelector ActorSelector;
};
