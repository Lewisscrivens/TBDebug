// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Collision.generated.h"

/// @brief The query that finds collision around the player.
UENUM()
enum class ETBDebugCollisionQueryType : uint8
{
	Overlap UMETA(ToolTip = "Perform a sphere overlap query from the players location with a radius of QueryDistance."),
	Trace UMETA(ToolTip = "Perform a line trace query from the players eye location and look direction up to the QueryDistance."),
	Sweep UMETA(ToolTip = "Perform a sphere sweep trace query from the players eye location and look direction up to the QueryDistance with the radius QueryRadius.")
};

/// @brief The responses that count as a hit in a collision query.
UENUM()
enum class ETBDebugCollisionQueryMode : uint8
{
	Blocking UMETA(ToolTip = "Only blocks will be considered."),
	Overlaps UMETA(ToolTip = "Only overlaps will be considered."),
	All UMETA(ToolTip = "Both blocking and overlaps will be considered.")
};

/// @brief The shape that is used in a collision query.
UENUM()
enum class ETBDebugCollisionQueryShape : uint8
{
	Box,
	Sphere
};

USTRUCT()
struct FTBDebugCollisionColorSettings
{
	GENERATED_BODY()

	FTBDebugCollisionColorSettings();

	/// @brief Returns the color for a given collision channel.
	FColor FindColor(const ECollisionChannel Channel) const;

	/// Saved channel colors mapped to the index of the given ECollisionChannel.
	UPROPERTY(Config)
	TArray<FColor> ChannelColors;
};

/// @brief Collision query debugging tool for world space queries for anything around the player
/// or what they are looking at.
UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugWindow_Collision : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Collision();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:
	
	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	/// End UTBDebugWindow Override

	/// @brief Update the query object channels bitmask from current selection in the DrawChannelsTab.
	void UpdateQueryTypes();

	/// @brief Perform query sweep/trace and output to HitResults.
	void UpdateQueryResult();
	
private:

	/// @brief Draw query and debug draw options in a menu bar.
	void DrawMenuBar();

	/// @brief Draw object channels for selecting what should be considered in the collision query.
	void DrawChannelsTab();

	/// @brief Draw any query hit results found.
	void DrawResultTab();
	
	FCollisionShape GetQueryOverlapShape() const;
	FCollisionShape GetQuerySweepShape() const;

protected:

	/// Saved color settings for each object channel collision type.
	UPROPERTY(Config)
	FTBDebugCollisionColorSettings ColorSettings;
    
	/// Cached list of all collision profiles.
	UPROPERTY(Transient)
	TArray<FName> CachedProfileNames;
    
	/// List of hit results from active collision query.
	/// @note Populated from UpdateQueryResult.
	UPROPERTY(Transient)
	TArray<FHitResult> HitResults;
	
#pragma region Trace Settings
	ETBDebugCollisionQueryType QueryType = ETBDebugCollisionQueryType::Overlap;
	ETBDebugCollisionQueryMode QueryMode = ETBDebugCollisionQueryMode::Blocking;
	ETBDebugCollisionQueryShape QueryShape = ETBDebugCollisionQueryShape::Sphere;

	FName SelectedProfile = FName("BlockAll");
	
	float QueryDistance = 5000.0f;
	float QueryRadius = 50.0f;
	
	bool bQueryComplex = false;
	
	int32 QueryTypesBitMask = 0;
#pragma endregion 

#pragma region Draw Settings
	float DrawThickness = 1.5f;
	
	bool bDrawBounds = true;
	bool bDrawActorNames = false;
	bool bDrawQuery = false;

	bool bDrawComplexCollision = false;
	float DrawComplexRadius = 1000.0f;
	int32 DrawComplexTriangleCap = 10000;
#pragma endregion
};
