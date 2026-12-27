// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <TBImGuiTypes.h>
#include <UObject/Object.h>

#include "Managers/TBDebugWatchManager.h"

#include "TBDebugGraphManager.generated.h"

/// @brief The description of one line of a registered or custom graph.
USTRUCT()
struct FTBDebugGraphEntryDefinition
{
	GENERATED_BODY()

	/// Name of the registered source the line reads, none when it reads a property.
	UPROPERTY(Config)
	FName SourceName = NAME_None;

	/// Path the property's owner is found by, relative to its world when it is part of one.
	UPROPERTY(Config)
	FString OwnerPath = "";

	/// Property names from the owner down to the plotted property, separated by dots.
	UPROPERTY(Config)
	FString PropertyPath = "";
};

/// @brief The description of a graph, either registered in code or saved by the user as a custom graph.
USTRUCT()
struct FTBDebugGraphDefinition
{
	GENERATED_BODY()

	bool operator==(const FString& InName) const
	{
		return Name == InName;
	}

	/// Name the graph is listed and loaded by.
	UPROPERTY(Config)
	FString Name = "";

	/// Submenu a registered graph is listed under in the Graph window, not used by a custom graph.
	FString Category = "";

	UPROPERTY(Config)
	TArray<FTBDebugGraphEntryDefinition> Entries;

	/// Seconds of history the plot shows.
	UPROPERTY(Config)
	float HistorySeconds = 10.0f;

	/// Seconds between samples, zero to sample every frame.
	UPROPERTY(Config)
	float SampleInterval = 0.0f;

	/// Number of samples each line keeps, which limits how far back the plot can show.
	UPROPERTY(Config)
	int32 MaxSamples = 2048;

	/// If true, the graph keeps sampling while no window shows it.
	UPROPERTY(Config)
	bool bAlwaysSample = false;

	/// If true, the table of each line's current and average value is shown above the plot.
	UPROPERTY(Config)
	bool bShowAverageTable = false;
};

/// @brief A named value that a graph can plot.
struct FTBDebugGraphSource
{
	/// Name the source is listed and found by.
	FName Name = NAME_None;

	/// Unit shown beside the value, such as ms.
	FString Unit = "";

	/// Color of the source's line, picked by the plot when it is not set.
	TOptional<FColor> Color = TOptional<FColor>();

	/// Reads the current value of the source.
	TFunction<double()> GetValue;

	/// If true, the value is the time something last happened, in seconds since the engine started.
	/// @note Each of those times is drawn as a vertical line instead of the value being plotted XY.
	bool bEvent = false;
};

/// @brief One line on a graph, which reads either a registered source or a property on an object.
struct FTBDebugGraphEntry
{
	/// Name of the registered source the entry reads, none when it reads a property.
	FName SourceName = NAME_None;

	/// Property the entry reads when it has no source.
	FTBDebugWatchProperty Property;

	/// Name shown in the graph's table and legend.
	FString DisplayName = "";

	/// Unit shown beside the value.
	FString Unit = "";

	/// Samples of the value, each a time and the value at that time.
	TTBImGuiRingBuffer<FVector2D> Points = TTBImGuiRingBuffer<FVector2D>(2048);

	/// Number of samples Points was made to keep.
	int32 MaxSamples = 2048;

	/// Value shown as current in the graph's table, cached so we're not showing a live value that might be too erratic to read.
	double CurrentValue = 0.0;

	/// If true, the value could be read the last time CurrentValue was updated.
	bool bCurrentValueValid = false;

	/// Time CurrentValue was last read, in seconds since the engine started.
	double CurrentValueTime = 0.0;
};

/// @brief A set of lines that are sampled and plotted together.
struct FTBDebugGraph
{
	/// Name the graph is listed and loaded by, empty until it is saved as a custom graph.
	FString Name = "";

	/// Lines drawn on the graph.
	TArray<FTBDebugGraphEntry> Entries;

	/// Seconds of history the plot shows.
	float HistorySeconds = 10.0f;

	/// Seconds between samples, zero to sample every frame.
	float SampleInterval = 0.0f;

	/// Number of samples each line keeps, which limits how far back the plot can show.
	int32 MaxSamples = 2048;

	/// If true, the graph keeps sampling while no window shows it, once it is saved as a custom graph.
	bool bAlwaysSample = false;

	/// If true, the table of each line's current and average value is shown above the plot.
	bool bShowAverageTable = false;

	/// Frame the graph was last sampled on, so it is sampled once a frame.
	uint64 LastSampleFrame = 0;

	/// Time the graph was last sampled, in seconds since the engine started.
	double LastSampleTime = 0.0;

	/// If true, the graph is not sampled and its plot stays at the last sample.
	bool bPaused = false;

	/// If true, whatever draws the graph fills in its samples, so it is never sampled and its menu has no options for it.
	/// @note The plot ends at LastSampleTime.
	bool bExternalSamples = false;

	/// Most seconds of history the plot can be zoomed out to.
	float MaxHistorySeconds = 300.0f;
};

namespace TBDebugGraphs
{
	TBDEBUG_API extern const FName Graph_Performance;
	TBDEBUG_API extern const FName Graph_Memory;
	TBDEBUG_API extern const FName Graph_Network;
	TBDEBUG_API extern const FName Graph_PlayerVelocity;

	TBDEBUG_API extern const FString Graph_Category_Engine;
}

/// @brief Holds the values graphs can plot, the graphs registered in code and the custom graphs users save.
UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugGraphManager : public UObject
{
	GENERATED_BODY()

	friend class UTBDebugSubsystem;

public:

	/// @brief Register a value that graphs can plot, replacing a source registered with the same name.
	/// @param InName Name the source is listed and found by, which is also what a custom graph saves.
	/// @param InUnit Unit shown beside the value, such as ms.
	/// @param InGetValue Reads the current value, called each time a graph samples the source.
	/// @param bEvent If true, the value is the time something last happened and is drawn as vertical lines.
	void RegisterGraphSource(FName InName, const FString& InUnit, TFunction<double()> InGetValue, bool bEvent = false);

	/// @brief Remove a registered source.
	void UnregisterGraphSource(FName InName);

	/// @brief Set the color a registered source is drawn in on every graph.
	void SetGraphSourceColor(FName InName, const FColor& InColor);

	/// @brief Get every registered source.
	const TArray<FTBDebugGraphSource>& GetGraphSources() const;

	/// @brief Find a registered source by its name.
	/// @returns Null if no source is registered with the name.
	const FTBDebugGraphSource* FindGraphSource(FName InName) const;

	/// @brief Read the current value of a graph entry.
	/// @returns False if its source or property is gone, or the property is not a number.
	bool GetGraphEntryValue(const FTBDebugGraphEntry& InEntry, double& OutValue) const;

	/// @brief Read a property as a number.
	/// @returns False if the property is gone or is not a number, a bool or an enum.
	static bool GetPropertyValue(const FTBDebugWatchProperty& InProperty, double& OutValue);

	/// @brief Get the properties a watched property is plotted as.
	/// @returns The property if it is a number, its components if it is a vector or rotator, else nothing.
	static TArray<FTBDebugWatchProperty> GetPlottableProperties(const FTBDebugWatchProperty& InProperty);

	/// @brief Get the name a property line is shown by, which is its owner's name and the property path.
	static FString GetPropertyDisplayName(const FTBDebugWatchProperty& InProperty);

	/// @brief Register a graph in code, so it is always in the list of graphs to load.
	/// @param InCategory Submenu the graph is listed under in the Graph window.
	/// @param InSourceNames Names of the registered sources the graph plots.
	/// @param InHistorySeconds Seconds of history the plot shows.
	/// @param InSampleInterval Seconds between samples, zero to sample every frame.
	/// @note A custom graph saved with the same name is loaded in its place.
	void RegisterGraph(const FName InName, const FString& InCategory, const TArray<FName>& InSourceNames, float InHistorySeconds = 10.0f, float InSampleInterval = 0.0f);
	void RegisterGraph(const FString& InName, const FString& InCategory, const TArray<FName>& InSourceNames, float InHistorySeconds = 10.0f, float InSampleInterval = 0.0f);

	/// @brief Sample every line of a graph, at most once a frame and no sooner than its sample interval.
	void SampleGraph(FTBDebugGraph& InGraph) const;

	/// @brief Find the property owners of a graph that are gone again by their saved path.
	/// @param InWorld World that the owners saved relative to a world are looked for in.
	static void RefreshGraph(FTBDebugGraph& InGraph, UWorld* InWorld);

	/// @brief Clear all sampled history for this graph.
	static void ClearGraph(FTBDebugGraph& InGraph);

	/// @brief Write every sample a graph's lines have kept to a CSV file in Saved/TBDebug/Graphs.
	/// @param OutFilePath Full path of the file that was written.
	/// @returns False if the graph has no samples or the file could not be written.
	static bool ExportGraph(const FTBDebugGraph& InGraph, FString& OutFilePath);

	/// @brief Save a graph to the config as a custom graph, replacing the custom graph of the same name.
	/// @note A graph with no name is saved under the name Default.
	void SaveCustomGraph(const TSharedRef<FTBDebugGraph>& InGraph);

	/// @brief Get a custom or registered graph by its name, the custom graph when both have the name.
	/// @param InWorld World that the owners saved relative to a world are looked for in.
	/// @returns Null if there is no graph of the name.
	TSharedPtr<FTBDebugGraph> LoadGraph(const FString& InName, UWorld* InWorld);

	/// @brief Get the graph that is drawn by its name, loading it the first time it is asked for.
	/// @returns Null if there is no graph of the name.
	/// @note Every caller gets the same graph, so its history carries on while any of them draws it.
	TSharedPtr<FTBDebugGraph> FindOrLoadGraph(FName InName);

	/// @brief Delete a custom graph from the config.
	/// @note A registered graph of the same name is loaded again in its place.
	void DeleteCustomGraph(const FString& InName);

	/// @brief Delete every custom graph from the config.
	void ClearCustomGraphs();

	/// @brief Get the names of the registered and custom graphs.
	TArray<FString> GetGraphNames() const;

	/// @brief Get the categories of the registered graphs, in the order they were first registered.
	TArray<FString> GetRegisteredGraphCategories() const;

	/// @brief Get the names of the registered graphs in a category.
	TArray<FString> GetRegisteredGraphNames(const FString& InCategory) const;

	/// @brief Get the names of the custom graphs.
	TArray<FString> GetCustomGraphNames() const;

	/// @brief Is a custom graph saved under the name?
	bool IsCustomGraph(const FString& InName) const;

private:

	/// @brief Register the built in sources and graphs and read the custom graphs from the config.
	void Initialize();

	/// @brief Register the engine stats that graphs can plot.
	void RegisterEngineStats();

	/// @brief Give the engine stats the colors they are drawn in.
	void SetDefaultColors();

	/// @brief Register the graphs the plugin provides, such as Performance.
	void RegisterDefaultGraphs();

	/// @brief Sample the graphs that keep sampling while no window shows them.
	void Tick(float DeltaSeconds);

	TArray<FTBDebugGraphSource> GraphSources;

	/// Graphs registered in code, which are always in the list of graphs to load.
	TArray<FTBDebugGraphDefinition> RegisteredGraphs;

	/// Graphs saved by the user, so they can be loaded again in a later play session.
	UPROPERTY(Config)
	TArray<FTBDebugGraphDefinition> CustomGraphs;

	/// Loaded graphs that keep sampling while no window shows them.
	TArray<TSharedPtr<FTBDebugGraph>> AlwaysSampledGraphs;

	/// Graphs that are drawn by name, kept so they are not loaded again every frame.
	TArray<TSharedPtr<FTBDebugGraph>> NamedGraphs;
};
