// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/TBDebugWindow_Base.h"
#include "Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugWindow_Rendering.generated.h"

/// @brief Allows adjustment of the Scalability settings via ImGui.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Rendering : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Rendering();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:
	
	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	/// End UTBDebugWindow Override

	/// @brief Draw application scalability settings.
	void DrawScalabilityTab();

	/// @brief Draw RHI view mode settings.
	void DrawViewModeTab();

	/// @brief Draw the game viewport's show flags.
	void DrawShowFlagsTab();

	/// @brief Populate visualization buffers.
	void PopulateVisualizationBuffers();

	/// @brief Populate the show flag names.
	void PopulateShowFlags();
	
	/// @brief Handle setting the view mode internally via ViewMode index enum.
	/// Other areas of the engine rely on a cheat manager being enabled due to networking restrictions.
	/// We want this functionality via ImGui and disregard the need for a cheat manager.
	/// @returns True if the view mode was set successfully, false otherwise.
	bool SetViewMode(const EViewModeIndex InViewMode);

	/// @brief Returns true if the engine can draw a view mode in this build, false otherwise.
	/// @note Packaged builds need r.ForceDebugViewModes=1 for most of them.
	static bool IsViewModeSupported(EViewModeIndex InViewMode);

	/// @brief Set the buffer visualization mode by name.
	bool SetBufferVisualizationMode(const FString& InBufferModeName);

	/// Buffer Material names mapped to their UI friendly display names for the Buffer visualization materials modes.
	UPROPERTY(Transient)
	TMap<FString, FString> BufferVisualizationModes;
	
	FString SelectedBufferVisualizationModeName = "";

	/// Show flag indices paired with their names, sorted by name.
	TArray<TPair<uint32, FString>> ShowFlagNames;

	/// Search bar for the show flags tab.
	FTBDebugWidget_SearchBar ShowFlagSearch;
};
