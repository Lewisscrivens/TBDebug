// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugWindow_Outliner.generated.h"

class AActor;

UENUM()
enum class ETBDebugWorldOutlinerType : uint8
{
	Client,
	Server
};

USTRUCT()
struct FTBDebugOutlinerEntry
{
	GENERATED_BODY()

	bool operator==(const TWeakObjectPtr<AActor>& Other) const
	{
		return ActorWeak == Other;
	}
	bool operator!=(const TWeakObjectPtr<AActor>& Other) const
	{
		return ActorWeak != Other;
	}
	
	FString ItemName = "";
	TWeakObjectPtr<AActor> ActorWeak = nullptr;
};

/// @breif Implementation of GetTypeHash for FTBDebugOutlinerEntry
inline uint32 GetTypeHash(const FTBDebugOutlinerEntry& InToolboxFile)
{
	uint32 Hash = GetTypeHash(InToolboxFile.ActorWeak);
	return Hash;
}

/// @brief Mirrors the functionality of unreal editors outliner panel in ImGui.
/// This offers a detailed view of in world actors and objects.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Outliner : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Outliner();

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:

	/// @brief Renders outliner settings for world type etc.
	void DrawMenuBar();
	
	/// @brief Will clear then populate the outliner entries with the current worlds actors.
	void RefreshOutlinerList();

#if WITH_EDITOR
	/// @brief Will clear then populate the outliner entries with the actors that exist
	/// in the servers world when running under single process.
	void RefreshOutlinerList_Server();
#endif
	
	UPROPERTY(Transient)
	TArray<FTBDebugOutlinerEntry> OutlinerEntries;
	
	FTBDebugWidget_SearchBar SearchFilter;
	bool bDrawHovered = true;

#if WITH_EDITOR
	ETBDebugWorldOutlinerType WorldType = ETBDebugWorldOutlinerType::Client;
#endif
};