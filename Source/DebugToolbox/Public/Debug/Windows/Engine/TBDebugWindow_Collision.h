// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Collision.generated.h"

UENUM()
enum class ETBDebugCollisionQueryType
{
	Overlap,	// Perform a sphere overlap query from the players location with a radius of QueryDistance.
	Trace,		// Perform a line trace query from the players eye location and look direction up to the QueryDistance.
	Sweep		// Perform a sphere sweep trace query from the players eye location and look direction up to the QueryDistance with the radius QueryRadius.
};

UENUM()
enum class ETBDebugCollisionQueryMode
{
	Blocking,	// Only blocks will be considered.
	Overlaps,	// Only overlaps will be considered.
	All			// Both blocking and overlaps will be considered.
};

USTRUCT()
struct FTBDebugCollisionColorSettings
{
	GENERATED_BODY()

	FTBDebugCollisionColorSettings();

	/// @brief Returns the color for a given collision channel.
	FColor FindColor(const ECollisionChannel Channel) const;
	
	UPROPERTY(Config)
	TArray<FColor> ChannelColors;
};

/// @brief Debug Window that allows collision query debugging of anything around the player
/// or what they are looking at.
UCLASS(Config = DebugToolbox)
class DEBUGTOOLBOX_API UTBDebugWindow_Collision : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Collision();

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void DrawMenuBar() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

private:

	/// @brief Draw object channels for selecting what should be considered in the collision query.
	void DrawChannelsTab();

	/// @brief Draw any query hit results found.
	void DrawResultTab();

	/// @brief Update the query object channels bitmask from current selection in the DrawChannelsTab.
	void UpdateQueryTypes();

	/// @brief Perform query sweep/trace and output to HitResults.
	void UpdateQueryResult();

	/// Saved color settings for each object channel collision type.
	UPROPERTY(Config)
	FTBDebugCollisionColorSettings ColorSettings;
	
	UPROPERTY(Transient)
	TArray<FName> CachedProfileNames;

	UPROPERTY(Transient)
	TArray<FHitResult> HitResults;

	ETBDebugCollisionQueryType QueryType = ETBDebugCollisionQueryType::Overlap;
	ETBDebugCollisionQueryMode QueryMode = ETBDebugCollisionQueryMode::Blocking;

	FName SelectedProfile = NAME_None;
	
	float QueryDistance = 5000.0f;
	float QueryRadius = 50.0f;
	bool bQueryComplex = false;
	int32 QueryTypesBitMask = 0;

	float DrawThickness = 2.0f;
	bool bDrawActorNames = false;
	bool bDrawQuery = false;
};