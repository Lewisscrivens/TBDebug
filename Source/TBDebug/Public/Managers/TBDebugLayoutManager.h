// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Object.h>

#include <Templates/SubclassOf.h>

#include "TBDebugLayoutManager.generated.h"

class UTBDebugWindow_Base;

USTRUCT()
struct FTBDebugLayoutConfig
{
	GENERATED_BODY()

	FTBDebugLayoutConfig() = default;
	FTBDebugLayoutConfig(const FString& LayoutName)
		: Name(LayoutName)
	{}
	
	FORCEINLINE bool operator==(FTBDebugLayoutConfig const& Other) const
	{
		return Name == Other.Name;
	}

	FORCEINLINE bool operator!=(FTBDebugLayoutConfig const& Other) const
	{
		return Name != Other.Name;
	}
	
	/// ImGui layout name.
	UPROPERTY(config)
	FString Name;

	/// ImGui layout config ini path.
	UPROPERTY(config)
	FString ConfigPath;
	
	/// List of open windows mapped to the number that are open.
	UPROPERTY(config)
	TArray<TSubclassOf<UTBDebugWindow_Base>> OpenWindows;
};

UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugLayoutManager : public UObject
{
	GENERATED_BODY()

	friend class UTBDebugSubsystem;
	
protected:

	/// @brief Load config data and populate the menu-bar with layout entries.
	void Initialize();
	
	/// @brief Remove any registrations made with the debug subsystem.
	void Deinitialize();
	
	/// @brief Draw the custom layouts dropdown in the menu-bar.
	void DrawCustomLayouts();
	
	/// @brief Load, validate, and initialize config data.
	void LoadValidateConfig();

	/// @brief Check if the viewport dock space is enabled in the user settings.
	bool IsDockspaceEnabled() const;
	
public:

	/// @brief Draw the ImGui elements for creating a new layout and prompts.
	void DrawLayout(bool bDebugEnabled);

	/// @brief Save the given layout configuration by name.
	/// @note Saving with the name of an existing layout overwrites it.
	void SaveLayout(const FString& InLayoutName);

	/// @brief Load the given layout configuration by name.
	void LoadLayout(const FString& InLayoutName);

	/// @brief Delete the given layout configuration by name.
	void DeleteLayout(const FString& InLayoutName);

	/// @brief Returns true if the layout name valid, false otherwise.
	bool IsValidLayoutName(const FString& InLayoutName) const;

	/// @brief Get the config ini file path for the given layout by name.
	/// @param InLayoutName The name of the lay-out to find.
	/// @returns Returns a file system path to the layout config file.
	FString GetLayoutConfigPath(const FString& InLayoutName) const;

protected:
	
	/// @brief Show an error message popup.
	void ShowError(const FString& InError);
	
	/// Saved layout data configurations so they can be persisted between play sessions.
	UPROPERTY(Config)
	TArray<FTBDebugLayoutConfig> LayoutData;

private:

	bool bNewLayoutOpen = false;
	
	FString LayoutToLoad = "";
	FString ErrorMsg = "";

	char NewLayoutName[256] = "";
};
