// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Widgets/TBDebugSearchBar.h"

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

/// @brief Debug Window that shows a list of all actors in the world.
/// Basically the outliner panel from the editor.
UCLASS()
class DEBUGTOOLBOX_API UTBDebugWindow_Outliner : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Outliner();

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void DrawMenuBar() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:

	/// @brief Will clear then populate the outliner entries with the current worlds actors.
	void RefreshOutlinerList();

#if WITH_EDITOR
	/// @brief Will clear then populate the outliner entries with the actors that exist
	/// in the servers world when running under single process.
	void RefreshOutlinerList_Server();
#endif
	
	UPROPERTY(Transient)
	TArray<FTBDebugOutlinerEntry> OutlinerEntries;
	
	FTBDebugSearchBar SearchFilter;
	bool bDrawHovered = true;

#if WITH_EDITOR
	ETBDebugWorldOutlinerType WorldType = ETBDebugWorldOutlinerType::Client;
#endif
};