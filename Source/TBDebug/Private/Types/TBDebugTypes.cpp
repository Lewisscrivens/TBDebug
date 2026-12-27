// Copyright Lewis Scrivens. All Rights Reserved.

#include "Types/TBDebugTypes.h"

#include <Engine/World.h>
#include <Misc/Base64.h>

FTBDebugObjectFilter FTBDebugObjectFilter::EmptyFilter = FTBDebugObjectFilter(nullptr, ETBObjectFilterType::Local);
FTBDebugObjectFilter FTBDebugObjectFilter::DefaultObjectFilter = FTBDebugObjectFilter(UObject::StaticClass(), ETBObjectFilterType::Local);
FTBDebugObjectFilter FTBDebugObjectFilter::DefaultActorFilter = FTBDebugObjectFilter(AActor::StaticClass(), ETBObjectFilterType::Local);

FTBDebugAssetFilter FTBDebugAssetFilter::EmptyFilter = FTBDebugAssetFilter();

bool FTBImGuiStyleData::ExportTextItem(FString& Out, const FTBImGuiStyleData& Default, UObject* Parent, int32 PortFlags, UObject* ExportRootScope) const
{
	const uint8* Data = reinterpret_cast<const uint8*>(&Style);
	constexpr uint32 Size = sizeof(ImGuiStyle);
	const FString EncodedData = FBase64::Encode(Data, Size);
	
	Out += FString::Printf(TEXT("(Version=%u,Size=%u,Data=\"%s\")"),
		static_cast<uint32>(IMGUI_VERSION_NUM), Size, *EncodedData);
	
	return true;
}

bool FTBImGuiStyleData::ImportTextItem(const TCHAR*& Buffer, int32 PortFlags, UObject* Parent, FOutputDevice* ErrorText)
{
	// Check Empty, if so, don't read/write anything
	if (*Buffer != TEXT('('))
	{
		return true;
	}
	
	constexpr uint32 Size = sizeof(ImGuiStyle);
	const FString Prefix = FString::Printf(TEXT("(Version=%u,Size=%u,Data=\""),
		static_cast<uint32>(IMGUI_VERSION_NUM), Size);
	
	const TCHAR* Start = Buffer;
	if (FCString::Strncmp(Start, *Prefix, Prefix.Len()) != 0)
	{
		if (ErrorText)
		{
			ErrorText->Logf(TEXT("[FTBImGuiStyleConfig] Invalid version, size, or format."));
		}

		return false;
	}
	
	Start += Prefix.Len();
	
	const TCHAR* End = FCString::Strstr(Start, TEXT("\")"));
	if (!End)
	{
		if (ErrorText)
		{
			ErrorText->Logf(TEXT("[FTBImGuiStyleConfig] Unterminated data."));
		}

		return false;
	}
	
	TArray<uint8> DecodedData;
	const FString EncodedData(static_cast<int32>(End - Start), Start);
	if (!FBase64::Decode(EncodedData, DecodedData) || DecodedData.Num() != Size)
	{
		if (ErrorText)
		{
			ErrorText->Logf(TEXT("[FTBImGuiStyleConfig] Failed to decode ImGuiStyle!"));
		}
		
		return false;
	}
	
	FMemory::Memcpy(&Style, DecodedData.GetData(), Size);
	Buffer = End + 2;
	return true;
}

uint8* FTBDebugFunctionParams::FindOrAddMemory(UFunction* InFunction)
{
	if (!Params.IsValid() || Function != InFunction)
	{
		Function = InFunction;
		Params = MakeShared<FStructOnScope>(InFunction);
	}

	return Params->GetStructMemory();
}

void FTBDebugFunctionParams::AddStructReferencedObjects(FReferenceCollector& Collector)
{
	if (Function && Params.IsValid())
	{
		Collector.AddPropertyReferences(Function, Params->GetStructMemory());
	}
}

void FTBDebugDataRegistry::RemoveData(uint32 InID)
{
	DataMap.Remove(InID);
}

void FTBDebugDataRegistry::RemoveRawData(uint32 InID)
{
	RawDataMap.Remove(InID);
}

void FTBDebugDataRegistry::Empty()
{
	DataMap.Empty();
	RawDataMap.Empty();
}

void FTBDebugDataRegistry::AddReferencedObjects(FReferenceCollector& Collector)
{
	for (TPair<uint32, FInstancedStruct>& DataPair : DataMap)
	{
		DataPair.Value.AddStructReferencedObjects(Collector);
	}
}
