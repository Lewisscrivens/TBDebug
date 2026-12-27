// Copyright Lewis Scrivens. All Rights Reserved.

#include "Managers/TBDebugGraphManager.h"

#include <DynamicRHI.h>
#include <Engine/NetConnection.h>
#include <GameFramework/Pawn.h>
#include <HAL/PlatformMemory.h>
#include <Misc/App.h>
#include <Misc/FileHelper.h>
#include <Misc/Paths.h>
#include <RenderTimer.h>
#include <RHIStats.h>
#include <UObject/GarbageCollection.h>
#include <UObject/UnrealType.h>

#include "Library/TBDebugLibrary.h"
#include "Managers/TBDebugPerformanceManager.h"
#include "Subsystems/TBDebugSubsystem.h"
#include "TBDebugStats.h"

DEFINE_LOG_CATEGORY_STATIC(LogTBDebugGraph, Log, All);

static const FString DefaultGraphName = "Default";

namespace TBDebugGraphs
{
	const FName Graph_Performance = TEXT("Performance");
	const FName Graph_Memory = TEXT("Memory");
	const FName Graph_Network = TEXT("Network");
	const FName Graph_PlayerVelocity = TEXT("Player Velocity");

	const FString Graph_Category_Engine = "Engine";
}

void UTBDebugGraphManager::Initialize()
{
	LoadConfig();

	RegisterEngineStats();
	RegisterDefaultGraphs();
	SetDefaultColors();

	// Load any graphs that should always sample, as this is what starts sampling them.
	for (const FTBDebugGraphDefinition& GraphDefinition : CustomGraphs)
	{
		if (GraphDefinition.bAlwaysSample)
		{
			LoadGraph(GraphDefinition.Name, GetWorld());
		}
	}

	UTBDebugSubsystem* const DebugSubsystem = Cast<UTBDebugSubsystem>(GetOuter());
	if (IsValid(DebugSubsystem))
	{
		DebugSubsystem->OnTick().AddUObject(this, &ThisClass::Tick);
	}
}

void UTBDebugGraphManager::RegisterEngineStats()
{
	// Use the same values as stat unit and the memory window.
	RegisterGraphSource(TBDebugStats::Performance_FrameTime, "ms", []
	{
		return (FApp::GetCurrentTime() - FApp::GetLastTime()) * 1000.0;
	});

	RegisterGraphSource(TBDebugStats::Performance_GameThreadTime, "ms", []
	{
		return FPlatformTime::ToMilliseconds(GGameThreadTime);
	});

	RegisterGraphSource(TBDebugStats::Performance_RenderThreadTime, "ms", []
	{
		return FPlatformTime::ToMilliseconds(GRenderThreadTime);
	});

	RegisterGraphSource(TBDebugStats::Performance_RHIThreadTime, "ms", []
	{
		return FPlatformTime::ToMilliseconds(GRHIThreadTime);
	});

	RegisterGraphSource(TBDebugStats::Performance_GPUTime, "ms", []
	{
		return FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
	});

	// Target frame time that is set in the performance window.
	RegisterGraphSource(TBDebugStats::Performance_FrameBudget, "ms", []
	{
		const UTBDebugPerformanceManager* const PerformanceManager = FTBDebugLibrary::GetPerformanceManager();
		return IsValid(PerformanceManager) ? PerformanceManager->FrameBudget : 0.0;
	});

	SetGraphSourceColor(TBDebugStats::Performance_FrameBudget, FColor(150, 150, 150));

	// Time of the last hitch. We only know this while the performance window is recording.
	RegisterGraphSource(TBDebugStats::Performance_Hitch, "s", []
	{
		const UTBDebugPerformanceManager* const PerformanceManager = FTBDebugLibrary::GetPerformanceManager();
		return IsValid(PerformanceManager) && !PerformanceManager->GetHitches().IsEmpty() ? PerformanceManager->GetHitches().Last().Time : 0.0;
	}, true);

	SetGraphSourceColor(TBDebugStats::Performance_Hitch, FColor(255, 90, 90));
	
	RegisterGraphSource(TBDebugStats::Memory_Physical, "MB", []
	{
		return FPlatformMemory::GetStats().UsedPhysical / (1024.0 * 1024.0);
	});

	RegisterGraphSource(TBDebugStats::Memory_Texture, "MB", []
	{
		FTextureMemoryStats TextureStats;
		RHIGetTextureMemoryStats(TextureStats);
		return (TextureStats.StreamingMemorySize + TextureStats.NonStreamingMemorySize) / (1024.0 * 1024.0);
	});

	// This is zero when the texture pool has no size limit.
	RegisterGraphSource(TBDebugStats::Memory_TexturePool, "MB", []
	{
		FTextureMemoryStats TextureStats;
		RHIGetTextureMemoryStats(TextureStats);
		return TextureStats.TexturePoolSize / (1024.0 * 1024.0);
	});

	RegisterGraphSource(TBDebugStats::Memory_Virtual, "MB", []
	{
		return FPlatformMemory::GetStats().UsedVirtual / (1024.0 * 1024.0);
	});

	RegisterGraphSource(TBDebugStats::Memory_GarbageCollection, "s", []
	{
		return GetLastGCTime() - GStartTime;
	}, true);
	
	// Use the same values as the graph in the net window. These are zero when there is no connection.
	RegisterGraphSource(TBDebugStats::Net_Ping, "ms", []
	{
		const UNetConnection* const NetConnection = FTBDebugLibrary::GetLocalNetConnection();
		return IsValid(NetConnection) ? NetConnection->AvgLag * 1000.0 : 0.0;
	});

	RegisterGraphSource(TBDebugStats::Net_PacketsIn, "/s", []
	{
		const UNetConnection* const NetConnection = FTBDebugLibrary::GetLocalNetConnection();
		return IsValid(NetConnection) ? NetConnection->InPacketsPerSecond : 0.0;
	});

	RegisterGraphSource(TBDebugStats::Net_PacketsOut, "/s", []
	{
		const UNetConnection* const NetConnection = FTBDebugLibrary::GetLocalNetConnection();
		return IsValid(NetConnection) ? NetConnection->OutPacketsPerSecond : 0.0;
	});

	RegisterGraphSource(TBDebugStats::Net_PacketLossIn, "%", []
	{
		const UNetConnection* const NetConnection = FTBDebugLibrary::GetLocalNetConnection();
		return IsValid(NetConnection) ? NetConnection->GetInLossPercentage().GetLossPercentage() * 100.0 : 0.0;
	});

	RegisterGraphSource(TBDebugStats::Net_PacketLossOut, "%", []
	{
		const UNetConnection* const NetConnection = FTBDebugLibrary::GetLocalNetConnection();
		return IsValid(NetConnection) ? NetConnection->GetOutLossPercentage().GetLossPercentage() * 100.0 : 0.0;
	});

	RegisterGraphSource(TBDebugStats::Net_BandwidthIn, "KB/s", []
	{
		const UNetConnection* const NetConnection = FTBDebugLibrary::GetLocalNetConnection();
		return IsValid(NetConnection) ? NetConnection->InBytesPerSecond / 1024.0 : 0.0;
	});

	RegisterGraphSource(TBDebugStats::Net_BandwidthOut, "KB/s", []
	{
		const UNetConnection* const NetConnection = FTBDebugLibrary::GetLocalNetConnection();
		return IsValid(NetConnection) ? NetConnection->OutBytesPerSecond / 1024.0 : 0.0;
	});

	// Get the velocity of the local pawn, or zero if there isn't one.
	auto GetPawnVelocity = []
	{
		const APawn* const Pawn = FTBDebugLibrary::GetLocalPawn();
		return IsValid(Pawn) ? Pawn->GetVelocity() : FVector::ZeroVector;
	};

	RegisterGraphSource(TBDebugStats::Player_Speed, "cm/s", [GetPawnVelocity]
	{
		return GetPawnVelocity().Size();
	});

	RegisterGraphSource(TBDebugStats::Player_SpeedXY, "cm/s", [GetPawnVelocity]
	{
		return GetPawnVelocity().Size2D();
	});

	RegisterGraphSource(TBDebugStats::Player_VelocityZ, "cm/s", [GetPawnVelocity]
	{
		return GetPawnVelocity().Z;
	});
}

void UTBDebugGraphManager::RegisterDefaultGraphs()
{
	RegisterGraph(TBDebugGraphs::Graph_Performance, TBDebugGraphs::Graph_Category_Engine,
	{ 
		TBDebugStats::Performance_FrameTime, 
		TBDebugStats::Performance_GameThreadTime, 
		TBDebugStats::Performance_RenderThreadTime,
		TBDebugStats::Performance_RHIThreadTime, 
		TBDebugStats::Performance_GPUTime,
		TBDebugStats::Performance_FrameBudget
	});
	
	RegisterGraph(TBDebugGraphs::Graph_Memory, TBDebugGraphs::Graph_Category_Engine, 
	{ 
		TBDebugStats::Memory_Physical, 
		TBDebugStats::Memory_Texture,
		TBDebugStats::Memory_TexturePool,
		TBDebugStats::Memory_Virtual,
		TBDebugStats::Memory_GarbageCollection
	}, 120.0f, 0.5f);
	
	RegisterGraph(TBDebugGraphs::Graph_Network, TBDebugGraphs::Graph_Category_Engine,
	{ 
		TBDebugStats::Net_PacketsIn, 
		TBDebugStats::Net_PacketsOut, 
		TBDebugStats::Net_PacketLossIn,
		TBDebugStats::Net_PacketLossOut, 
		TBDebugStats::Net_BandwidthIn, 
		TBDebugStats::Net_BandwidthOut,
		TBDebugStats::Net_Ping
	});

	RegisterGraph(TBDebugGraphs::Graph_PlayerVelocity, TBDebugGraphs::Graph_Category_Engine,
	{
		TBDebugStats::Player_Speed,
		TBDebugStats::Player_SpeedXY,
		TBDebugStats::Player_VelocityZ
	});
}

void UTBDebugGraphManager::Tick(float DeltaSeconds)
{
	for (const TSharedPtr<FTBDebugGraph>& Graph : AlwaysSampledGraphs)
	{
		SampleGraph(*Graph);
	}
}

void UTBDebugGraphManager::RegisterGraphSource(FName InName, const FString& InUnit, TFunction<double()> InGetValue, bool bEvent)
{
	UnregisterGraphSource(InName);
	
	FTBDebugGraphSource& NewSource = GraphSources.AddDefaulted_GetRef();
	NewSource.Name = InName;
	NewSource.Unit = InUnit;
	NewSource.GetValue = MoveTemp(InGetValue);
	NewSource.bEvent = bEvent;
}

void UTBDebugGraphManager::UnregisterGraphSource(FName InName)
{
	GraphSources.RemoveAll([InName] (const FTBDebugGraphSource& Source)
	{
		return Source.Name == InName;
	});
}

void UTBDebugGraphManager::SetGraphSourceColor(FName InName, const FColor& InColor)
{
	FTBDebugGraphSource* const Source = GraphSources.FindByPredicate([InName] (const FTBDebugGraphSource& InSource)
	{
		return InSource.Name == InName;
	});

	if (Source)
	{
		Source->Color = InColor;
	}
}

void UTBDebugGraphManager::SetDefaultColors()
{
	SetGraphSourceColor(TBDebugStats::Performance_FrameTime, FColor(255, 255, 255));
	SetGraphSourceColor(TBDebugStats::Performance_GameThreadTime, FColor(80, 220, 80));
	SetGraphSourceColor(TBDebugStats::Performance_RenderThreadTime, FColor(80, 160, 255));
	SetGraphSourceColor(TBDebugStats::Performance_RHIThreadTime, FColor(190, 110, 255));
	SetGraphSourceColor(TBDebugStats::Performance_GPUTime, FColor(255, 170, 60));

	SetGraphSourceColor(TBDebugStats::Net_PacketsIn, FColor(0, 255, 0));
	SetGraphSourceColor(TBDebugStats::Net_PacketsOut, FColor(255, 0, 0));
	SetGraphSourceColor(TBDebugStats::Net_PacketLossIn, FColor(0, 255, 255));
	SetGraphSourceColor(TBDebugStats::Net_PacketLossOut, FColor(170, 0, 255));
	SetGraphSourceColor(TBDebugStats::Net_BandwidthIn, FColor(255, 255, 0));
	SetGraphSourceColor(TBDebugStats::Net_BandwidthOut, FColor(0, 80, 255));
	SetGraphSourceColor(TBDebugStats::Net_Ping, FColor(255, 160, 40));
}

const TArray<FTBDebugGraphSource>& UTBDebugGraphManager::GetGraphSources() const
{
	return GraphSources;
}

const FTBDebugGraphSource* UTBDebugGraphManager::FindGraphSource(FName InName) const
{
	return GraphSources.FindByPredicate([InName] (const FTBDebugGraphSource& Source)
	{
		return Source.Name == InName;
	});
}

bool UTBDebugGraphManager::GetGraphEntryValue(const FTBDebugGraphEntry& InEntry, double& OutValue) const
{
	if (InEntry.SourceName.IsNone())
	{
		return GetPropertyValue(InEntry.Property, OutValue);
	}

	const FTBDebugGraphSource* const Source = FindGraphSource(InEntry.SourceName);
	if (!Source || !Source->GetValue)
	{
		return false;
	}

	OutValue = Source->GetValue();
	return true;
}

bool UTBDebugGraphManager::GetPropertyValue(const FTBDebugWatchProperty& InProperty, double& OutValue)
{
	const FProperty* Property = nullptr;
	void* Container = nullptr;
	if (!UTBDebugWatchManager::ResolveWatchProperty(InProperty, Property, Container))
	{
		return false;
	}

	const void* const Value = Property->ContainerPtrToValuePtr<void>(Container);

	// Enum classes store their value in an underlying numeric property.
	const FEnumProperty* const EnumProperty = CastField<FEnumProperty>(Property);
	const FNumericProperty* const NumericProperty = EnumProperty
		? EnumProperty->GetUnderlyingProperty() : CastField<FNumericProperty>(Property);
	if (NumericProperty)
	{
		OutValue = NumericProperty->IsFloatingPoint() ? NumericProperty->GetFloatingPointPropertyValue(Value)
			: static_cast<double>(NumericProperty->GetSignedIntPropertyValue(Value));
		return true;
	}

	const FBoolProperty* const BoolProperty = CastField<FBoolProperty>(Property);
	if (BoolProperty)
	{
		OutValue = BoolProperty->GetPropertyValue(Value) ? 1.0 : 0.0;
		return true;
	}

	return false;
}

TArray<FTBDebugWatchProperty> UTBDebugGraphManager::GetPlottableProperties(const FTBDebugWatchProperty& InProperty)
{
	double Value = 0.0;
	if (GetPropertyValue(InProperty, Value))
	{
		return { InProperty };
	}

	const FProperty* Property = nullptr;
	void* Container = nullptr;
	if (!UTBDebugWatchManager::ResolveWatchProperty(InProperty, Property, Container))
	{
		return {};
	}

	const FStructProperty* const StructProperty = CastField<FStructProperty>(Property);
	if (!StructProperty)
	{
		return {};
	}

	TArray<FString> ComponentNames;
	if (StructProperty->Struct == TBaseStructure<FVector>::Get())
	{
		ComponentNames = { "X", "Y", "Z" };
	}
	else if (StructProperty->Struct == TBaseStructure<FRotator>::Get())
	{
		ComponentNames = { "Pitch", "Yaw", "Roll" };
	}

	TArray<FTBDebugWatchProperty> Properties;
	for (const FString& ComponentName : ComponentNames)
	{
		FTBDebugWatchProperty& Component = Properties.Add_GetRef(InProperty);
		Component.PropertyPath = FString::Printf(TEXT("%s.%s"), *InProperty.PropertyPath, *ComponentName);
	}

	return Properties;
}

FString UTBDebugGraphManager::GetPropertyDisplayName(const FTBDebugWatchProperty& InProperty)
{
	// Get the owner's name from the end of its path, so that we still have a name when the owner is gone.
	const int32 SeparatorIndex = InProperty.OwnerPath.FindLastCharByPredicate([] (TCHAR Character)
	{
		return Character == TEXT('.') || Character == TEXT(':');
	});

	return FString::Printf(TEXT("%s.%s"), *InProperty.OwnerPath.RightChop(SeparatorIndex + 1), *InProperty.PropertyPath);
}

void UTBDebugGraphManager::RegisterGraph(const FName InName, const FString& InCategory, const TArray<FName>& InSourceNames, float InHistorySeconds, float InSampleInterval)
{
	RegisterGraph(InName.ToString(), InCategory, InSourceNames, InHistorySeconds, InSampleInterval);
}

void UTBDebugGraphManager::RegisterGraph(const FString& InName, const FString& InCategory, const TArray<FName>& InSourceNames, float InHistorySeconds, float InSampleInterval)
{
	RegisteredGraphs.RemoveAll([&InName] (const FTBDebugGraphDefinition& Graph)
	{
		return Graph.Name == InName;
	});

	FTBDebugGraphDefinition& NewGraph = RegisteredGraphs.AddDefaulted_GetRef();
	NewGraph.Name = InName;
	NewGraph.Category = InCategory;
	NewGraph.HistorySeconds = InHistorySeconds;
	NewGraph.SampleInterval = InSampleInterval;
	for (const FName SourceName : InSourceNames)
	{
		NewGraph.Entries.AddDefaulted_GetRef().SourceName = SourceName;
	}
}

void UTBDebugGraphManager::SampleGraph(FTBDebugGraph& InGraph) const
{
	if (InGraph.bPaused || InGraph.bExternalSamples)
	{
		return;
	}

	// Both the tick and a window can sample the graph, so make sure it only happens once per frame.
	if (InGraph.LastSampleFrame == GFrameCounter)
	{
		return;
	}

	const double CurrentTime = FPlatformTime::Seconds() - GStartTime;
	if (CurrentTime - InGraph.LastSampleTime < InGraph.SampleInterval)
	{
		return;
	}

	InGraph.LastSampleFrame = GFrameCounter;
	InGraph.LastSampleTime = CurrentTime;

	for (FTBDebugGraphEntry& Entry : InGraph.Entries)
	{
		// If the number of samples to keep has changed, move the existing samples into a new buffer.
		if (Entry.MaxSamples != InGraph.MaxSamples)
		{
			TTBImGuiRingBuffer<FVector2D> NewPoints(InGraph.MaxSamples);
			for (int32 i = 0; i < Entry.Points.Num(); ++i)
			{
				NewPoints.AddElement(Entry.Points.GetElement((Entry.Points.GetOldestIndex() + i) % Entry.Points.Num()));
			}

			Entry.Points = MoveTemp(NewPoints);
			Entry.MaxSamples = InGraph.MaxSamples;
		}

		double Value = 0.0;
		if (GetGraphEntryValue(Entry, Value))
		{
			Entry.Points.AddElement(FVector2D(CurrentTime, Value));
		}
	}
}

void UTBDebugGraphManager::RefreshGraph(FTBDebugGraph& InGraph, UWorld* InWorld)
{
	for (FTBDebugGraphEntry& Entry : InGraph.Entries)
	{
		if (Entry.SourceName.IsNone() && !Entry.Property.OwnerWeak.IsValid())
		{
			Entry.Property.OwnerWeak = UTBDebugWatchManager::FindWatchOwner(InWorld, Entry.Property.OwnerPath);
		}
	}
}

void UTBDebugGraphManager::ClearGraph(FTBDebugGraph& InGraph)
{
	for (FTBDebugGraphEntry& Entry : InGraph.Entries)
	{
		Entry.Points = TTBImGuiRingBuffer<FVector2D>(InGraph.MaxSamples);
		Entry.MaxSamples = InGraph.MaxSamples;
	}
}

bool UTBDebugGraphManager::ExportGraph(const FTBDebugGraph& InGraph, FString& OutFilePath)
{
	// Put samples that share the same time on one row.
	TMap<double, TArray<FString>> Rows;
	for (int32 i = 0; i < InGraph.Entries.Num(); ++i)
	{
		const TTBImGuiRingBuffer<FVector2D>& Points = InGraph.Entries[i].Points;
		for (int32 PointIdx = 0; PointIdx < Points.Num(); ++PointIdx)
		{
			const FVector2D& Point = Points.GetElement(PointIdx);

			TArray<FString>& Row = Rows.FindOrAdd(Point.X);
			Row.SetNum(InGraph.Entries.Num());
			Row[i] = FString::SanitizeFloat(Point.Y);
		}
	}

	const FString GraphName = InGraph.Name.IsEmpty() ? DefaultGraphName : InGraph.Name;
	if (Rows.IsEmpty())
	{
		UE_LOG(LogTBDebugGraph, Warning, TEXT("Cannot export graph %s as it has no samples!"), *GraphName);
		return false;
	}

	Rows.KeySort(TLess<double>());

	// Wrap the names in quotes, as they could contain a comma.
	FString Csv = "\"Time (s)\"";
	for (const FTBDebugGraphEntry& Entry : InGraph.Entries)
	{
		const FString ColumnName = Entry.Unit.IsEmpty() ? Entry.DisplayName
			: FString::Printf(TEXT("%s (%s)"), *Entry.DisplayName, *Entry.Unit);

		Csv += FString::Printf(TEXT(",\"%s\""), *ColumnName.Replace(TEXT("\""), TEXT("\"\"")));
	}

	Csv += LINE_TERMINATOR;

	for (const TPair<double, TArray<FString>>& Row : Rows)
	{
		Csv += FString::SanitizeFloat(Row.Key) + TEXT(",") + FString::Join(Row.Value, TEXT(",")) + LINE_TERMINATOR;
	}

	const FString FileName = FString::Printf(TEXT("%s_%s.csv"), *FPaths::MakeValidFileName(GraphName, TEXT('_')),
		*FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	OutFilePath = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("TBDebug/Graphs") / FileName);

	// Save as UTF-8 with a BOM so that Excel reads it correctly.
	if (!FFileHelper::SaveStringToFile(Csv, *OutFilePath, FFileHelper::EEncodingOptions::ForceUTF8))
	{
		UE_LOG(LogTBDebugGraph, Warning, TEXT("Failed to export graph %s to %s!"), *GraphName, *OutFilePath);
		return false;
	}

	UE_LOG(LogTBDebugGraph, Display, TEXT("Exported graph %s to %s"), *GraphName, *OutFilePath);
	return true;
}

void UTBDebugGraphManager::SaveCustomGraph(const TSharedRef<FTBDebugGraph>& InGraph)
{
	if (InGraph->Name.IsEmpty())
	{
		InGraph->Name = DefaultGraphName;
	}

	FTBDebugGraphDefinition NewGraph;
	NewGraph.Name = InGraph->Name;
	NewGraph.HistorySeconds = InGraph->HistorySeconds;
	NewGraph.SampleInterval = InGraph->SampleInterval;
	NewGraph.MaxSamples = InGraph->MaxSamples;
	NewGraph.bAlwaysSample = InGraph->bAlwaysSample;
	NewGraph.bShowAverageTable = InGraph->bShowAverageTable;
	for (const FTBDebugGraphEntry& Entry : InGraph->Entries)
	{
		FTBDebugGraphEntryDefinition& EntryDefinition = NewGraph.Entries.AddDefaulted_GetRef();
		EntryDefinition.SourceName = Entry.SourceName;
		EntryDefinition.OwnerPath = Entry.Property.OwnerPath;
		EntryDefinition.PropertyPath = Entry.Property.PropertyPath;
	}

	// If the name already exists, replace that graph instead of adding another one.
	const int32 ExistingIndex = CustomGraphs.IndexOfByKey(NewGraph.Name);
	if (ExistingIndex != INDEX_NONE)
	{
		CustomGraphs[ExistingIndex] = NewGraph;
	}
	else
	{
		CustomGraphs.Add(NewGraph);
	}

	SaveConfig();

	// Replace any graph that was already sampling under this name.
	AlwaysSampledGraphs.Remove(InGraph);
	AlwaysSampledGraphs.RemoveAll([&InGraph] (const TSharedPtr<FTBDebugGraph>& Graph)
	{
		return Graph->Name == InGraph->Name;
	});

	if (InGraph->bAlwaysSample)
	{
		AlwaysSampledGraphs.Add(InGraph);
	}

	// Remove it from the named graphs so that the saved version is loaded the next time it's drawn.
	NamedGraphs.RemoveAll([&InGraph] (const TSharedPtr<FTBDebugGraph>& Graph)
	{
		return Graph->Name == InGraph->Name;
	});
}

TSharedPtr<FTBDebugGraph> UTBDebugGraphManager::LoadGraph(const FString& InName, UWorld* InWorld)
{
	// If the graph is already being sampled then share it, so that we keep its history.
	const TSharedPtr<FTBDebugGraph>* const SampledGraph = AlwaysSampledGraphs.FindByPredicate(
		[&InName] (const TSharedPtr<FTBDebugGraph>& Graph)
	{
		return Graph->Name == InName;
	});

	if (SampledGraph)
	{
		RefreshGraph(**SampledGraph, InWorld);
		return *SampledGraph;
	}

	const FTBDebugGraphDefinition* GraphDefinition = CustomGraphs.FindByKey(InName);
	if (!GraphDefinition)
	{
		GraphDefinition = RegisteredGraphs.FindByKey(InName);
	}

	if (!GraphDefinition)
	{
		UE_LOG(LogTBDebugGraph, Warning, TEXT("Cannot find graph %s to load!"), *InName);
		return nullptr;
	}

	const TSharedRef<FTBDebugGraph> NewGraph = MakeShared<FTBDebugGraph>();
	NewGraph->Name = GraphDefinition->Name;
	NewGraph->HistorySeconds = GraphDefinition->HistorySeconds;
	NewGraph->SampleInterval = GraphDefinition->SampleInterval;
	NewGraph->MaxSamples = FMath::Max(GraphDefinition->MaxSamples, 1);
	NewGraph->bAlwaysSample = GraphDefinition->bAlwaysSample;
	NewGraph->bShowAverageTable = GraphDefinition->bShowAverageTable;
	for (const FTBDebugGraphEntryDefinition& EntryDefinition : GraphDefinition->Entries)
	{
		// Add the entry in place, as copying one loses the memory reserved for its samples.
		FTBDebugGraphEntry& NewEntry = NewGraph->Entries.AddDefaulted_GetRef();
		NewEntry.SourceName = EntryDefinition.SourceName;

		if (!EntryDefinition.SourceName.IsNone())
		{
			const FTBDebugGraphSource* const Source = FindGraphSource(EntryDefinition.SourceName);
			NewEntry.DisplayName = EntryDefinition.SourceName.ToString();
			NewEntry.Unit = Source ? Source->Unit : FString();
			continue;
		}

		NewEntry.Property.OwnerPath = EntryDefinition.OwnerPath;
		NewEntry.Property.PropertyPath = EntryDefinition.PropertyPath;
		NewEntry.Property.OwnerWeak = UTBDebugWatchManager::FindWatchOwner(InWorld, EntryDefinition.OwnerPath);
		NewEntry.DisplayName = GetPropertyDisplayName(NewEntry.Property);
	}

	if (NewGraph->bAlwaysSample)
	{
		AlwaysSampledGraphs.Add(NewGraph);
	}

	return NewGraph;
}

TSharedPtr<FTBDebugGraph> UTBDebugGraphManager::FindOrLoadGraph(FName InName)
{
	const FString GraphName = InName.ToString();

	const TSharedPtr<FTBDebugGraph>* const NamedGraph = NamedGraphs.FindByPredicate(
		[&GraphName] (const TSharedPtr<FTBDebugGraph>& Graph)
	{
		return Graph->Name == GraphName;
	});

	if (NamedGraph)
	{
		return *NamedGraph;
	}

	// Check that the graph exists first, as LoadGraph logs a warning when it doesn't.
	if (!GetGraphNames().Contains(GraphName))
	{
		return nullptr;
	}

	const TSharedPtr<FTBDebugGraph> NewGraph = LoadGraph(GraphName, GetWorld());
	if (NewGraph.IsValid())
	{
		NamedGraphs.Add(NewGraph);
	}

	return NewGraph;
}

void UTBDebugGraphManager::DeleteCustomGraph(const FString& InName)
{
	const int32 GraphIndex = CustomGraphs.IndexOfByKey(InName);
	if (GraphIndex == INDEX_NONE)
	{
		UE_LOG(LogTBDebugGraph, Warning, TEXT("Cannot find custom graph %s to delete!"), *InName);
		return;
	}

	CustomGraphs.RemoveAt(GraphIndex);
	SaveConfig();

	AlwaysSampledGraphs.RemoveAll([&InName] (const TSharedPtr<FTBDebugGraph>& Graph)
	{
		return Graph->Name == InName;
	});

	NamedGraphs.RemoveAll([&InName] (const TSharedPtr<FTBDebugGraph>& Graph)
	{
		return Graph->Name == InName;
	});
}

void UTBDebugGraphManager::ClearCustomGraphs()
{
	CustomGraphs.Reset();
	SaveConfig();

	AlwaysSampledGraphs.Reset();
	NamedGraphs.Reset();
}

TArray<FString> UTBDebugGraphManager::GetGraphNames() const
{
	TArray<FString> GraphNames;
	for (const FTBDebugGraphDefinition& Graph : RegisteredGraphs)
	{
		GraphNames.Add(Graph.Name);
	}

	for (const FTBDebugGraphDefinition& Graph : CustomGraphs)
	{
		GraphNames.AddUnique(Graph.Name);
	}

	return GraphNames;
}

TArray<FString> UTBDebugGraphManager::GetRegisteredGraphCategories() const
{
	TArray<FString> Categories;
	for (const FTBDebugGraphDefinition& Graph : RegisteredGraphs)
	{
		Categories.AddUnique(Graph.Category);
	}

	return Categories;
}

TArray<FString> UTBDebugGraphManager::GetRegisteredGraphNames(const FString& InCategory) const
{
	TArray<FString> GraphNames;
	for (const FTBDebugGraphDefinition& Graph : RegisteredGraphs)
	{
		if (Graph.Category == InCategory)
		{
			GraphNames.Add(Graph.Name);
		}
	}

	return GraphNames;
}

TArray<FString> UTBDebugGraphManager::GetCustomGraphNames() const
{
	TArray<FString> GraphNames;
	for (const FTBDebugGraphDefinition& Graph : CustomGraphs)
	{
		GraphNames.Add(Graph.Name);
	}

	return GraphNames;
}

bool UTBDebugGraphManager::IsCustomGraph(const FString& InName) const
{
	return CustomGraphs.ContainsByPredicate([&InName] (const FTBDebugGraphDefinition& Graph)
	{
		return Graph.Name == InName;
	});
}
