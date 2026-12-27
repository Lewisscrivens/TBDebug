// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Subsystems/WorldSubsystem.h>

#include "TBDebugReplicationSubsystem.generated.h"

class AActor;
class APlayerController;

class ATBDebugServerProxy;
class UTBDebugServerLiaisonComponent;

/// @brief World level debug transport between server and clients.
/// @note On authority worlds (listen/dedicated servers) this spawns the ATBDebugServerProxy and an UTBDebugServerLiaisonComponent for every player controller.
/// @note This lives separately from the ImGui driven UTBDebugSubsystem so a dedicated server without an ImGui context
/// can still serve debug information and commands to its clients.
UCLASS()
class TBDEBUG_API UTBDebugReplicationSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

	friend class ATBDebugServerProxy;
	friend class UTBDebugServerLiaisonComponent;

public:

	/// @brief Returns the net subsystem for the given world, nullptr if it doesn't exist.
	static UTBDebugReplicationSubsystem* Get(const UWorld* InWorld);

	/// Begin USubsystem Override
	virtual void Initialize(FSubsystemCollectionBase& InCollection) override;
	virtual void Deinitialize() override;
	/// End USubsystem Override

	/// Begin UWorldSubsystem Override
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	/// End UWorldSubsystem Override

	/// @brief Get the server proxy actor for this world.
	/// @note Will not exist if in standalone... obviously.
	ATBDebugServerProxy* GetServerProxy() const;

	/// @brief Get the server liaison actor owned by the given controller.
	/// @note On clients only the locally owned liaison exists.
	UTBDebugServerLiaisonComponent* GetServerLiaison(const APlayerController* InPlayerController) const;

	/// @brief Returns true if this world is an authority world that should spawn and own the debug transport actors.
	bool IsServerWorld() const;

protected:

	/// Begin UWorldSubsystem Override
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	/// End UWorldSubsystem Override

	/// @brief Spawn the server proxy on authority worlds.
	void SpawnServerProxy();

	/// @brief Ran whenever an actor is spawned in this subsystem's world.
	void HandleActorSpawned(AActor* InActor);

	/// @brief Creates a debug server liaison component on all player controllers.
	void CreateServerLiaison(APlayerController* InController);

	/// @brief Register a server proxy. Called from the actor itself so replicated client copies are found too.
	void RegisterServerProxy(ATBDebugServerProxy* InServerProxy);

	/// @brief Unregister a server proxy if it is the registered one.
	void UnregisterServerProxy(ATBDebugServerProxy* InServerProxy);
	
	UPROPERTY(Transient)
	TObjectPtr<ATBDebugServerProxy> ServerProxy = nullptr;

private:

	FDelegateHandle OnActorSpawnedHandle;
};
