// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <any>
#include <UObject/Object.h>
#include <Templates/SubclassOf.h>
#include <AssetRegistry/ARFilter.h>
#include <StructUtils/InstancedStruct.h>
#include <UObject/StructOnScope.h>

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
THIRD_PARTY_INCLUDES_END

#include "Utils/TBDebugTemplateUtils.h"

#include "TBDebugTypes.generated.h"

DECLARE_DELEGATE(FTBDebugWindowEvent);

DECLARE_DELEGATE_OneParam(FTBDebugSelectionEvent, AActor* /* Window */);

DEFINE_LOG_CATEGORY_STATIC(LogTBDebug, Log, All);

USTRUCT()
struct TBDEBUG_API FTBDebugWindowSettings
{
	GENERATED_BODY()
	
	/// Initial screen-space size of the window.
	/// If the window size is (0, 0) it is automatically sized off its content.
	/// @note Set this up for a 4K display, it is scaled to the viewport when the window is drawn.
	FVector2D WindowSize = FVector2D(0.0, 0.0);

	/// The name that will show up along the top of the ImGui window.
	FString WindowTitle = "Placeholder Title";

	/// The name that will show up in the ImGui menu.
	FString MenuTitle = "Placeholder Title";

	/// Category placement within the debug menu.
	/// @note Submenus are done via '.' like so SomeCategory.SomeSubCategory.AnotherSubCategory
	FString MenuCategory = "Uncategorized";

	/// The window's menu item's priority for ordering where higher priority means higher to the top of the list in its category.
	/// @note By default, its 100.
	int32 MenuPriority = 100;

	/// Menu bar tooltip shown when you hover over this option.
	TOptional<FString> MenuTooltip = TOptional<FString>();
	
	/// Initial screen-space location of the window.
	TOptional<FVector2D> WindowLocation = TOptional<FVector2D>();

	/// Opacity of the window.
	TOptional<float> WindowBackgroundAlpha = TOptional<float>();

	/// Should the window be automatically added to the menu bar on startup?
	bool bRegisterInMenuBar = true;

	/// Should allow multiple instances of the owning window to be open at any given time.
	bool bAllowMultipleInstances = true;

	/// Should the window be closed on world cleanup?
	bool bCloseOnWorldCleanup = false;
	
	/// Additional window flags to push before drawing this window.
	int32 WindowFlags = ImGuiWindowFlags_NoFocusOnAppearing;
};

/// @brief How much is shown around the name of an object.
UENUM()
enum class ETBNameContextLevel : uint8
{
	Minimal, 	/// Show object name
	Partial, 	/// Show object name with owner in brackets.
	Full 		/// Show object name at the end of its relative object path.
};

/// @brief The game worlds that objects are listed from.
UENUM()
enum class ETBObjectFilterType : uint8
{
	Local UMETA(ToolTip = "Show objects only in the current contexts game world."),
	Server UMETA(ToolTip = "Show objects in the server world. A client only has access to it in PIE when using run under a single process."),
	All UMETA(ToolTip = "Show objects in all accessible game worlds, such as both the server and client in PIE when using run under a single process.")
};

/// @brief Position of the text in whatever context is being used (Viewport/Window).
UENUM()
enum class EImGuiPositionOffset : uint8
{
	TopLeft,
	TopRight,
	TopMiddle,
	MiddleLeft,
	MiddleRight,
	Middle,
	BottomLeft,
	BottomRight,
	BottomMiddle
};

USTRUCT()
struct TBDEBUG_API FTBDebugObjectFilter
{
	GENERATED_BODY()

	FTBDebugObjectFilter() {}
	FTBDebugObjectFilter(const TSubclassOf<UObject>& InClassType, const ETBObjectFilterType InFilterType = ETBObjectFilterType::All, const FString& InFilterString = "", bool bSortList = true)
		: ClassType(InClassType)
		, FilterType(InFilterType)
		, FilterString(InFilterString)
		, bSorted(bSortList)
	{}

	bool operator==(const FTBDebugObjectFilter& Other) const
	{
		return ClassType == Other.ClassType && FilterType == Other.FilterType && FilterString == Other.FilterString && bSorted == Other.bSorted;
	}

	bool operator!=(const FTBDebugObjectFilter& Other) const
	{
		return ClassType != Other.ClassType || FilterType != Other.FilterType || FilterString != Other.FilterString || bSorted != Other.bSorted;
	}

	bool IsValid() const
	{
		return ::IsValid(ClassType);
	}

	static FTBDebugObjectFilter EmptyFilter;
	static FTBDebugObjectFilter DefaultObjectFilter;
	static FTBDebugObjectFilter DefaultActorFilter;

	UPROPERTY()
	TSubclassOf<UObject> ClassType = nullptr;
	
	ETBObjectFilterType FilterType = ETBObjectFilterType::Local;
	FString FilterString = "";
	bool bSorted = false;
};

template<>
struct TStructOpsTypeTraits<FTBDebugObjectFilter> : public TStructOpsTypeTraitsBase2<FTBDebugObjectFilter>
{
	enum
	{
		WithIdenticalViaEquality = true
	};
};

USTRUCT()
struct TBDEBUG_API FTBDebugAssetFilter
{
	GENERATED_BODY()

	FTBDebugAssetFilter() {}
	FTBDebugAssetFilter(const FARFilter& InAssetFilter, const FString& InFilterString = "", bool bSortList = true)
		: AssetFilter(InAssetFilter)
		, FilterString(InFilterString)
		, bSorted(bSortList)
	{}

	bool operator==(const FTBDebugAssetFilter& Other) const
	{
		return AssetFilter == Other.AssetFilter && FilterString == Other.FilterString && bSorted == Other.bSorted;
	}

	bool operator!=(const FTBDebugAssetFilter& Other) const
	{
		return AssetFilter != Other.AssetFilter || FilterString != Other.FilterString || bSorted != Other.bSorted;
	}

	/// This will return all assets...
	static FTBDebugAssetFilter EmptyFilter;

	FARFilter AssetFilter;
	FString FilterString = "";
	bool bSorted = false;
};

template<>
struct TStructOpsTypeTraits<FTBDebugAssetFilter> : public TStructOpsTypeTraitsBase2<FTBDebugAssetFilter>
{
	enum
	{
		WithIdenticalViaEquality = true
	};
};

struct TBDEBUG_API FTBStructInfo
{
	bool IsValid() const
	{
		return ::IsValid(StructType) && StructMemory;
	}
	
	const UScriptStruct* StructType = nullptr;
	void* StructMemory = nullptr;
	TArray<const FProperty*> Properties;
};

/// @brief Unreal platform compat layer for saving/loading ImGui styles.
USTRUCT()
struct TBDEBUG_API FTBImGuiStyleData
{
	GENERATED_BODY()
	
	bool ExportTextItem(FString& Out, const FTBImGuiStyleData& Default, UObject* Parent, int32 PortFlags, UObject* ExportRootScope) const;
	bool ImportTextItem(const TCHAR*& Buffer, int32 PortFlags, UObject* Parent, FOutputDevice* ErrorText);
	
	// Internal ImGui style.
	ImGuiStyle Style;
};

template<>
struct TStructOpsTypeTraits<FTBImGuiStyleData> : TStructOpsTypeTraitsBase2<FTBImGuiStyleData>
{
	enum
	{
		WithExportTextItem = true,
		WithImportTextItem = true
	};
};

/// @brief Argument values of a function drawn in place, kept in the data registry while its row is open.
USTRUCT()
struct TBDEBUG_API FTBDebugFunctionParams
{
	GENERATED_BODY()

	/// @brief Returns the argument memory for a function, created on first use or when the function changes.
	uint8* FindOrAddMemory(UFunction* InFunction);

	/// @brief Reports the objects picked as arguments to the garbage collector.
	void AddStructReferencedObjects(FReferenceCollector& Collector);

	/// Function the arguments belong to.
	UPROPERTY(Transient)
	TObjectPtr<UFunction> Function = nullptr;

	/// The argument values for Function.
	TSharedPtr<FStructOnScope> Params;
};

template<>
struct TStructOpsTypeTraits<FTBDebugFunctionParams> : TStructOpsTypeTraitsBase2<FTBDebugFunctionParams>
{
	enum
	{
		WithAddStructReferencedObjects = true
	};
};

/// @brief A physics object being moved by the transform gizmo, kept in the data registry until it is let go.
struct TBDEBUG_API FTBDebugGizmoDrag
{
	/// World transform the object is held at.
	FTransform HeldTransform = FTransform::Identity;

	/// Velocity of the drag, averaged over its last few frames.
	FVector LinearVelocity = FVector::ZeroVector;

	/// Angular velocity of the drag in radians per second, averaged over its last few frames.
	FVector AngularVelocity = FVector::ZeroVector;

	/// ImGui frame the drag was last updated on, to tell when it was cut short.
	int32 LastFrame = 0;
};

/// @brief Utility for creating temporary instanced data.
/// @note used in static draw functions to avoid having to pass along variables to store persistent data. 
USTRUCT()
struct TBDEBUG_API FTBDebugDataRegistry
{
	GENERATED_BODY()
	
	/// @brief FindOrAdd an instance of the given data type registered to the given ID.
	template<TBDebugTemplateUtils::HasStaticStruct T>
	T& FindOrAddData(uint32 InID);

	/// @brief Add/replace an instance of the given data type to the given ID.
	template<TBDebugTemplateUtils::HasStaticStruct T>
	void AddData(uint32 InID, T& InData);
	
	/// @brief Remove the data instance for the InID.
	/// @note It is down to the user to remove this instance when no longer needed, or it will persist until shutdown.
	void RemoveData(uint32 InID);

	/// @brief Get the given data for the ID.
	template<TBDebugTemplateUtils::HasStaticStruct T>
	T* GetData(uint32 InID);
	
	/// @brief FindOrAdd raw data of the given data type registered to the given ID.
	template<typename T>
	T& FindOrAddRawData(uint32 InID);
	
	/// @brief Add and track raw data.
	template<typename T>
	void AddRawData(uint32 InID, T& InData);
	
	/// @brief Remove the raw data instance for the given ID.
	void RemoveRawData(uint32 InID);
	
	/// @brief Get typed raw data for the given ID.
	template<typename T>
	T* GetRawData(uint32 InID);
	
	/// @brief Remove all reflected and raw data.
	void Empty();
	
	/// @brief Report UObject references held by the reflected data to the garbage collector.
	void AddReferencedObjects(FReferenceCollector& Collector);
	
private:
	
	/// Collection of instanced struct data.
	TMap<uint32, FInstancedStruct> DataMap;
	
	/// Collection of raw data.
	TMap<uint32, std::any> RawDataMap;
};

template<TBDebugTemplateUtils::HasStaticStruct T>
T& FTBDebugDataRegistry::FindOrAddData(uint32 InID)
{
	FInstancedStruct& Instance = DataMap.FindOrAdd(InID);
	if (!Instance.IsValid() || Instance.GetScriptStruct() != T::StaticStruct())
	{
		Instance.InitializeAs(T::StaticStruct());
	}
		
	return Instance.GetMutable<T>();
}

template<TBDebugTemplateUtils::HasStaticStruct T>
void FTBDebugDataRegistry::AddData(uint32 InID, T& InData)
{
	DataMap.Add(InID, FInstancedStruct::Make(InData));
}

template<TBDebugTemplateUtils::HasStaticStruct T>
T* FTBDebugDataRegistry::GetData(uint32 InID)
{
	if (FInstancedStruct* const InstancedData = DataMap.Find(InID))
	{
		return InstancedData->GetMutablePtr<T>();
	}
		
	return nullptr;
}

template<typename T>
T& FTBDebugDataRegistry::FindOrAddRawData(uint32 InID)
{
	std::any& Value = RawDataMap.FindOrAdd(InID);

	if (T* Existing = std::any_cast<T>(&Value))
	{
		return *Existing;
	}
	
	return Value.emplace<T>();
}

template<typename T>
void FTBDebugDataRegistry::AddRawData(uint32 InID, T& InData)
{
	RawDataMap.FindOrAdd(InID).emplace<T>(InData);
}

template<typename T>
T* FTBDebugDataRegistry::GetRawData(uint32 InID)
{
	if (std::any* Value = RawDataMap.Find(InID))
	{
		return std::any_cast<T>(Value);
	}
	
	return nullptr;
}
