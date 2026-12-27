// Copyright Lewis Scrivens. All Rights Reserved.

#include "Managers/TBDebugNetManager.h"

#include <Engine/Engine.h>
#include <Engine/NetConnection.h>
#include <Engine/World.h>
#include <GameFramework/PlayerController.h>
#include <GameFramework/PlayerState.h>
#include <UObject/Stack.h>
#include <UObject/UnrealType.h>

#include "Library/TBDebugLibrary.h"
#include "Net/TBDebugServerProxy.h"
#include "Subsystems/TBDebugSubsystem.h"

/// @brief Returns true if a property of a function is a parameter that gets sent with the RPC, false otherwise.
static bool IsSentParameter(const FProperty* InProperty)
{
	return InProperty->HasAnyPropertyFlags(CPF_Parm) && !InProperty->HasAnyPropertyFlags(CPF_ReturnParm);
}

/// @brief Estimate how many bits a value takes when it is sent.
static int64 EstimateBits(const FProperty* InProperty, const void* InValue)
{
	if (InProperty->IsA<FBoolProperty>())
	{
		return 1;
	}

	if (const FStrProperty* const StringProperty = CastField<FStrProperty>(InProperty))
	{
		// Strings send their length, then one byte per character or two if any of them aren't ANSI.
		const FString& String = StringProperty->GetPropertyValue(InValue);
		return 32 + static_cast<int64>(String.Len()) * (FCString::IsPureAnsi(*String) ? 8 : 16);
	}

	if (InProperty->IsA<FNameProperty>() || InProperty->IsA<FObjectPropertyBase>() || InProperty->IsA<FInterfaceProperty>())
	{
		// Names and objects that are already known are sent as an ID.
		return 32;
	}

	if (const FArrayProperty* const ArrayProperty = CastField<FArrayProperty>(InProperty))
	{
		int64 Bits = 16;
		FScriptArrayHelper ArrayHelper(ArrayProperty, InValue);
		for (int32 i = 0; i < ArrayHelper.Num(); ++i)
		{
			Bits += EstimateBits(ArrayProperty->Inner, ArrayHelper.GetRawPtr(i));
		}

		return Bits;
	}

	const FStructProperty* const StructProperty = CastField<FStructProperty>(InProperty);
	if (StructProperty && !(StructProperty->Struct->StructFlags & STRUCT_NetSerializeNative))
	{
		int64 Bits = 0;
		for (TFieldIterator<FProperty> PropertyIt(StructProperty->Struct); PropertyIt; ++PropertyIt)
		{
			if (!PropertyIt->HasAnyPropertyFlags(CPF_RepSkip))
			{
				Bits += EstimateBits(*PropertyIt, PropertyIt->ContainerPtrToValuePtr<void>(InValue));
			}
		}

		return Bits;
	}

	// We can't look inside structs that serialize themselves, so use their size in memory instead.
	return static_cast<int64>(InProperty->GetElementSize()) * 8;
}

/// @brief Get the name of the player at the other end of a server's connection.
static FString GetConnectionName(const UNetConnection* InConnection)
{
	if (!IsValid(InConnection))
	{
		return "Unknown";
	}

	const APlayerController* const PlayerController = InConnection->PlayerController;
	const APlayerState* const PlayerState = IsValid(PlayerController) ? PlayerController->PlayerState.Get() : nullptr;
	return IsValid(PlayerState) ? PlayerState->GetPlayerName() : const_cast<UNetConnection*>(InConnection)->LowLevelGetRemoteAddress(true);
}

/// @brief Copy the parameters that an RPC sends into a function's own memory.
static void CopyParameters(const UFunction* InFunction, FStructOnScope& OutParams, const void* InParameters, const FOutParmRec* InOutParms)
{
	for (TFieldIterator<FProperty> PropertyIt(InFunction); PropertyIt; ++PropertyIt)
	{
		if (!IsSentParameter(*PropertyIt))
		{
			continue;
		}

		// Blueprints pass references by address, so read those from the out parameters.
		const void* Value = PropertyIt->ContainerPtrToValuePtr<void>(InParameters);
		for (const FOutParmRec* OutParm = InOutParms; OutParm; OutParm = OutParm->NextOutParm)
		{
			if (OutParm->Property == *PropertyIt)
			{
				Value = OutParm->PropAddr;
				break;
			}
		}

		PropertyIt->CopyCompleteValue(PropertyIt->ContainerPtrToValuePtr<void>(OutParams.GetStructMemory()), Value);
	}
}

void UTBDebugNetManager::AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector)
{
	Super::AddReferencedObjects(InThis, Collector);

	// The copied parameters aren't visible to reflection, so report any objects in them here.
	UTBDebugNetManager* const NetManager = CastChecked<UTBDebugNetManager>(InThis);
	auto AddParameterReferences = [NetManager, &Collector] (const TSharedPtr<FStructOnScope>& InParams)
	{
		if (InParams.IsValid() && InParams->IsValid())
		{
			Collector.AddPropertyReferences(InParams->GetStruct(), InParams->GetStructMemory(), NetManager);
		}
	};

	AddParameterReferences(NetManager->RPCTest.Params);
	for (const FTBDebugRPCEntry& RPC : NetManager->RPCs)
	{
		AddParameterReferences(RPC.Data);
	}
}

void UTBDebugNetManager::Initialize()
{
	LoadConfig();

	UTBDebugSubsystem* const DebugSubsystem = Cast<UTBDebugSubsystem>(GetOuter());
	if (IsValid(DebugSubsystem))
	{
		DebugSubsystem->OnTick().AddUObject(this, &ThisClass::Tick);
		DebugSubsystem->OnShutdown().AddUObject(this, &ThisClass::HandleShutdown);
	}
}

void UTBDebugNetManager::HandleShutdown()
{
	bRecordRPCs = false;
	bDropUnreliableRPCs = false;
	bTestingRPC = false;
	UpdateHooks();
	RPCs.Empty();
}

void UTBDebugNetManager::Tick(float DeltaSeconds)
{
	UpdateHooks();

	// Traveling creates a new net driver, so we need to apply the emulation settings again.
	const UWorld* const World = GetWorld();
	UNetDriver* const NetDriver = IsValid(World) ? World->GetNetDriver() : nullptr;
	if (EmulatedDriverWeak != NetDriver)
	{
		EmulatedDriverWeak = NetDriver;
		if (EmulationSettings.IsSet())
		{
			SetEmulationSettings(EmulationSettings.GetValue());
		}
	}

	if (bTestingRPC)
	{
		UpdateRPCTest(DeltaSeconds);
	}
}

void UTBDebugNetManager::UpdateHooks()
{
#if !UE_BUILD_SHIPPING
	if (!bRecordRPCs && !bDropUnreliableRPCs)
	{
		for (const FHookedDriver& HookedDriver : HookedDrivers)
		{
			// Only put the previous delegate back if nothing else has been bound since.
			UNetDriver* const NetDriver = HookedDriver.NetDriverWeak.Get();
			if (IsValid(NetDriver) && NetDriver->SendRPCDel.IsBoundToObject(this))
			{
				NetDriver->SendRPCDel = HookedDriver.PreviousDelegate;
			}
		}

		HookedDrivers.Empty();
		return;
	}

	HookedDrivers.RemoveAll([] (const FHookedDriver& InHookedDriver)
	{
		return !InHookedDriver.NetDriverWeak.IsValid();
	});

	for (const FWorldContext& WorldContext : GEngine->GetWorldContexts())
	{
		const UWorld* const World = WorldContext.World();
		UNetDriver* const NetDriver = IsValid(World) ? World->GetNetDriver() : nullptr;
		const bool bHooked = HookedDrivers.ContainsByPredicate([NetDriver] (const FHookedDriver& InHookedDriver)
		{
			return InHookedDriver.NetDriverWeak == NetDriver;
		});

		if (!IsValid(NetDriver) || bHooked)
		{
			continue;
		}

		// Only one function can be bound at a time, so keep the previous one and call it first.
		HookedDrivers.Add({ .NetDriverWeak = NetDriver, .PreviousDelegate = NetDriver->SendRPCDel });
		NetDriver->SendRPCDel.BindUObject(this, &ThisClass::HandleSendRPC, TWeakObjectPtr<UNetDriver>(NetDriver));
	}
#endif
}

void UTBDebugNetManager::HandleSendRPC(AActor* InActor, UFunction* InFunction, void* InParameters, FOutParmRec* InOutParms, FFrame* InStack, UObject* InSubObject, bool& bOutBlockSendRPC, TWeakObjectPtr<UNetDriver> InNetDriverWeak)
{
	const FHookedDriver* const HookedDriver = HookedDrivers.FindByPredicate([&InNetDriverWeak] (const FHookedDriver& InHookedDriver)
	{
		return InHookedDriver.NetDriverWeak == InNetDriverWeak;
	});

	if (HookedDriver)
	{
		HookedDriver->PreviousDelegate.ExecuteIfBound(InActor, InFunction, InParameters, InOutParms, InStack, InSubObject, bOutBlockSendRPC);
	}

	const UNetDriver* const NetDriver = InNetDriverWeak.Get();
	if (!IsValid(NetDriver) || !IsValid(InActor) || !IsValid(InFunction))
	{
		return;
	}

	const bool bReliable = InFunction->HasAnyFunctionFlags(FUNC_NetReliable);
	if (bDropUnreliableRPCs && !bReliable && FMath::FRand() < DropShare)
	{
		bOutBlockSendRPC = true;
	}

	if (!bRecordRPCs)
	{
		return;
	}

	// Remove the oldest RPCs in blocks, as removing them one at a time is slow.
	const int32 MaxRPCs = FMath::Max(RPCBufferLength, 1);
	if (RPCs.Num() >= MaxRPCs + MaxRPCs / 4)
	{
		RPCs.RemoveAt(0, RPCs.Num() - MaxRPCs + 1, EAllowShrinking::No);
	}

	UObject* const Object = IsValid(InSubObject) ? InSubObject : InActor;
	const UWorld* const World = NetDriver->GetWorld();

	FTBDebugRPCEntry& RPC = RPCs.AddDefaulted_GetRef();
	RPC.ID = NextRPCID++;
	RPC.Time = FPlatformTime::Seconds() - GStartTime;
	RPC.ObjectWeak = Object;
	RPC.ActorWeak = InActor;
	RPC.FunctionWeak = InFunction;
	RPC.ObjectName = Object == InActor ? InActor->GetName() : FString::Printf(TEXT("%s.%s"), *InActor->GetName(), *Object->GetName());
	RPC.FunctionName = InFunction->GetName();
	RPC.bReliable = bReliable;
	RPC.bDropped = bOutBlockSendRPC;
	RPC.bSentLocally = World == GetWorld();

	if (!NetDriver->IsServer())
	{
		// Use the PIE instance number to tell the clients apart.
		const int32 InstanceID = IsValid(World) ? World->GetOutermost()->GetPIEInstanceID() : INDEX_NONE;
		RPC.Direction = ETBDebugRPCDirection::ClientToServer;
		RPC.From = InstanceID != INDEX_NONE ? FString::Printf(TEXT("Client %d"), InstanceID) : FString("Client");
		RPC.To = "Server";
	}
	else if (InFunction->HasAnyFunctionFlags(FUNC_NetMulticast))
	{
		RPC.Direction = ETBDebugRPCDirection::Multicast;
		RPC.From = "Server";
		RPC.To = FString::Printf(TEXT("All (%d)"), NetDriver->ClientConnections.Num());
	}
	else
	{
		RPC.Direction = ETBDebugRPCDirection::ServerToClient;
		RPC.From = "Server";
		RPC.To = GetConnectionName(InActor->GetNetConnection());
	}

	const TSharedRef<FStructOnScope> Params = MakeShared<FStructOnScope>(InFunction);
	if (InParameters)
	{
		CopyParameters(InFunction, *Params, InParameters, InOutParms);
	}

	int64 Bits = 0;
	for (TFieldIterator<FProperty> PropertyIt(InFunction); PropertyIt; ++PropertyIt)
	{
		if (IsSentParameter(*PropertyIt))
		{
			Bits += EstimateBits(*PropertyIt, PropertyIt->ContainerPtrToValuePtr<void>(Params->GetStructMemory()));
		}
	}

	RPC.Size = static_cast<int32>(FMath::DivideAndRoundUp<int64>(Bits, 8));
	if (bCaptureRPCData)
	{
		RPC.Data = Params;
	}
}

void UTBDebugNetManager::SetRecordRPCs(bool bRecord)
{
	bRecordRPCs = bRecord;
	UpdateHooks();
}

const FTBDebugRPCEntry* UTBDebugNetManager::FindRPC(uint32 InID) const
{
	return RPCs.FindByPredicate([InID] (const FTBDebugRPCEntry& InRPC)
	{
		return InRPC.ID == InID;
	});
}

void UTBDebugNetManager::ClearRPCs()
{
	RPCs.Empty();
}

bool UTBDebugNetManager::CanResendRPC(const FTBDebugRPCEntry& InEntry) const
{
	return InEntry.bSentLocally && InEntry.ObjectWeak.IsValid() && InEntry.FunctionWeak.IsValid() && InEntry.Data.IsValid() && InEntry.Data->IsValid();
}

void UTBDebugNetManager::ResendRPC(const FTBDebugRPCEntry& InEntry) const
{
	if (!CanResendRPC(InEntry))
	{
		return;
	}

	// Send a copy, as calling the function can change its parameters.
	UFunction* const Function = InEntry.FunctionWeak.Get();
	FStructOnScope Params(Function);
	CopyParameters(Function, Params, InEntry.Data->GetStructMemory(), nullptr);
	InEntry.ObjectWeak->ProcessEvent(Function, Params.GetStructMemory());
}

FString UTBDebugNetManager::GetDataText(const FTBDebugRPCEntry& InEntry)
{
	if (!InEntry.Data.IsValid() || !InEntry.Data->IsValid())
	{
		return "";
	}

	TArray<FString> Values;
	for (TFieldIterator<FProperty> PropertyIt(InEntry.Data->GetStruct()); PropertyIt; ++PropertyIt)
	{
		if (IsSentParameter(*PropertyIt))
		{
			FString Value;
			PropertyIt->ExportText_InContainer(0, Value, InEntry.Data->GetStructMemory(), nullptr, nullptr, PPF_None);
			Values.Add(FString::Printf(TEXT("%s=%s"), *PropertyIt->GetName(), *Value));
		}
	}

	return FString::Join(Values, TEXT(", "));
}

void UTBDebugNetManager::StartRPCTest(const FTBDebugRPCTest& InTest)
{
	const ATBDebugServerProxy* const ServerProxy = FTBDebugLibrary::GetServerProxy();
	const UNetConnection* const NetConnection = FTBDebugLibrary::GetLocalNetConnection();

	RPCTest = InTest;
	RPCTestResult = FTBDebugRPCTestResult();
	RPCTestResult.StartServerFrameRate = IsValid(ServerProxy) ? ServerProxy->GetServerFrameRate() : 0.0f;
	RPCTestResult.LowestServerFrameRate = RPCTestResult.StartServerFrameRate;
	RPCTestResult.StartPing = IsValid(NetConnection) ? NetConnection->AvgLag * 1000.0f : 0.0f;
	RPCTestResult.HighestPing = RPCTestResult.StartPing;
	PendingSends = 0.0f;
	ServerFrameTime = 0.0f;
	bTestingRPC = true;
}

void UTBDebugNetManager::StopRPCTest(const FString& InReason)
{
	if (bTestingRPC)
	{
		bTestingRPC = false;
		RPCTestResult.EndReason = InReason;
	}
}

void UTBDebugNetManager::UpdateRPCTest(float DeltaSeconds)
{
	const UWorld* const World = GetWorld();
	const UNetDriver* const NetDriver = IsValid(World) ? World->GetNetDriver() : nullptr;
	UObject* const Object = RPCTest.ObjectWeak.Get();
	UFunction* const Function = RPCTest.FunctionWeak.Get();
	if (!IsValid(NetDriver))
	{
		StopRPCTest("The connection closed.");
		return;
	}

	if (!IsValid(Object) || !IsValid(Function) || !RPCTest.Params.IsValid() || !RPCTest.Params->IsValid())
	{
		StopRPCTest("The object was destroyed.");
		return;
	}

	RPCTestResult.Time += DeltaSeconds;
	RPCTestResult.Rate = RPCTest.Rate + RPCTest.RateIncrease * RPCTestResult.Time;

	// Limit how many we send per frame, otherwise a slow frame would make the next one send even more.
	constexpr float MaxSendsPerFrame = 2000.0f;
	PendingSends = FMath::Min(PendingSends + RPCTestResult.Rate * DeltaSeconds, MaxSendsPerFrame);
	for (; PendingSends >= 1.0f; PendingSends -= 1.0f)
	{
		FStructOnScope Params(Function);
		CopyParameters(Function, Params, RPCTest.Params->GetStructMemory(), nullptr);
		Object->ProcessEvent(Function, Params.GetStructMemory());
		++RPCTestResult.NumSent;

		// The RPC we just sent could have destroyed the object or ended the test.
		if (!bTestingRPC || !RPCTest.ObjectWeak.IsValid())
		{
			return;
		}
	}

	const UNetConnection* const NetConnection = FTBDebugLibrary::GetLocalNetConnection();
	if (IsValid(NetConnection))
	{
		RPCTestResult.HighestPing = FMath::Max(RPCTestResult.HighestPing, NetConnection->AvgLag * 1000.0f);
	}

	// The net driver only counts its own bytes when stats are compiled in, so add up its connections instead.
	int32 OutBytesPerSecond = IsValid(NetDriver->ServerConnection) ? NetDriver->ServerConnection->OutBytesPerSecond : 0;
	for (const UNetConnection* const ClientConnection : NetDriver->ClientConnections)
	{
		OutBytesPerSecond += IsValid(ClientConnection) ? ClientConnection->OutBytesPerSecond : 0;
	}

	RPCTestResult.HighestOutRate = FMath::Max(RPCTestResult.HighestOutRate, OutBytesPerSecond / 1024.0f);

	const ATBDebugServerProxy* const ServerProxy = FTBDebugLibrary::GetServerProxy();
	if (IsValid(ServerProxy) && ServerProxy->GetServerFrameRate() > 0.0f)
	{
		// Average the frame time so that a single slow frame doesn't end the test.
		constexpr float AverageSeconds = 0.5f;
		const float Blend = 1.0f - FMath::Exp(-DeltaSeconds / AverageSeconds);
		const float LastServerFrameTime = 1.0f / ServerProxy->GetServerFrameRate();
		ServerFrameTime = ServerFrameTime > 0.0f ? FMath::Lerp(ServerFrameTime, LastServerFrameTime, Blend) : LastServerFrameTime;

		const float ServerFrameRate = 1.0f / ServerFrameTime;
		RPCTestResult.LowestServerFrameRate = FMath::Min(RPCTestResult.LowestServerFrameRate, ServerFrameRate);
		if (ServerFrameRate < RPCTest.MinServerFrameRate)
		{
			StopRPCTest(FString::Printf(TEXT("The server dropped to %.1f FPS at %.0f a second."), ServerFrameRate, RPCTestResult.Rate));
			return;
		}
	}

	if (RPCTest.Duration > 0.0f && RPCTestResult.Time >= RPCTest.Duration)
	{
		StopRPCTest("Finished.");
	}
}

FPacketSimulationSettings UTBDebugNetManager::GetEmulationSettings() const
{
	if (EmulationSettings.IsSet())
	{
		return EmulationSettings.GetValue();
	}

#if DO_ENABLE_NET_TEST
	if (EmulatedDriverWeak.IsValid())
	{
		return EmulatedDriverWeak->PacketSimulationSettings;
	}
#endif

	return FPacketSimulationSettings();
}

void UTBDebugNetManager::SetEmulationSettings(const FPacketSimulationSettings& InSettings)
{
	FPacketSimulationSettings NewSettings = InSettings;
	NewSettings.ValidateSettings();
	EmulationSettings = NewSettings;

#if DO_ENABLE_NET_TEST
	if (EmulatedDriverWeak.IsValid())
	{
		EmulatedDriverWeak->SetPacketSimulationSettings(NewSettings);
	}
#endif
}

void UTBDebugNetManager::ResetEmulation()
{
	FPacketSimulationSettings Settings;
	Settings.ResetSettings();
	SetEmulationSettings(Settings);
	SetDropUnreliableRPCs(false);
}

void UTBDebugNetManager::SetDropUnreliableRPCs(bool bDrop)
{
	bDropUnreliableRPCs = bDrop;
	UpdateHooks();
}

bool UTBDebugNetManager::IsRecordingRPCs() const
{
	return bRecordRPCs;
}

const TArray<FTBDebugRPCEntry>& UTBDebugNetManager::GetRPCs() const
{
	return RPCs;
}

bool UTBDebugNetManager::IsTestingRPC() const
{
	return bTestingRPC;
}

const FTBDebugRPCTestResult& UTBDebugNetManager::GetRPCTestResult() const
{
	return RPCTestResult;
}

bool UTBDebugNetManager::IsDroppingUnreliableRPCs() const
{
	return bDropUnreliableRPCs;
}
