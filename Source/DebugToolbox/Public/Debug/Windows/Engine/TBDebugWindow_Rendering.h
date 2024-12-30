// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Rendering.generated.h"

/// @brief Debug window that allows adjustment of the Scalability settings via ImGui.
UCLASS()
class DEBUGTOOLBOX_API UTBDebugWindow_Rendering : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Rendering();

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:

	/// @brief Draw Unreals default scalability settings.
	void DrawScalabilityTab();

	/// @brief Draw Unreals view mode settings.
	void DrawViewModeTab();

	/// @brief Populate visualization buffers.
	void PopulateVisualizationBuffers();
	
	/// @brief Handle setting the view mode internally via ViewMode index enum.
	/// Other areas of the engine rely on a cheat manager being enabled due to networking restrictions.
	/// We want this functionality via ImGui and disregard the need for a cheat manager.
	/// @returns True if the view mode was set successfully, false otherwise.
	bool SetViewMode(const EViewModeIndex ViewMode);

	/// @brief Set the buffer visualization mode by name.
	bool SetBufferVisualizationMode(const FString& BufferModeName);

	/// Buffer Material names mapped to their UI friendly display names for the Buffer visualization materials modes.
	UPROPERTY(Transient)
	TMap<FString, FString> BufferVisualizationModes;
	
	FString SelectedBufferVisualizationModeName = "";
};