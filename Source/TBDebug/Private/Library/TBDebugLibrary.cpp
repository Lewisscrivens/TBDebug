// Copyright Lewis Scrivens. All Rights Reserved.

#include "Library/TBDebugLibrary.h"

#if WITH_EDITOR
#include <UnrealEd.h>
#endif

#if WITH_DESKTOP_FILE_DIALOGS
#include <DesktopPlatformModule.h>
#endif

#include <Engine/Engine.h>
#include <Engine/World.h>
#include <Engine/GameViewportClient.h>
#include <GameFramework/Pawn.h>
#include <GameFramework/PlayerInput.h>
#include <GameFramework/WorldSettings.h>
#include <GameplayTagsManager.h>
#include <HAL/PlatformStackWalk.h>
#include <LevelUtils.h>
#include <Misc/Paths.h>
#include <Tasks/Task.h>

#include <TBImGuiUtils.h>

#include "Subsystems/TBDebugSubsystem.h"
#include "Managers/TBDebugWindowManager.h"
#include "Net/TBDebugServerLiaisonComponent.h"
#include "Subsystems/TBDebugFilterSubsystem.h"
#include "Subsystems/TBDebugReplicationSubsystem.h"
#include "Windows/Core/TBDebugWindow_Delegate.h"
#include "Windows/Core/TBDebugWindow_Function.h"
#include "Windows/Core/TBDebugWindow_Object.h"
#include "Windows/Engine/TBDebugWindow_Asset.h"

float FTBDebugLibrary::GetWorldTimeSeconds()
{
	const UWorld* const CurrentWorld = FTBImGuiUtils::GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return 0.0f;
	}

	return CurrentWorld->GetTimeSeconds();
}

ULocalPlayer* FTBDebugLibrary::GetLocalPlayer()
{
	const UWorld* const CurrentWorld = FTBImGuiUtils::GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return nullptr;
	}

	return CurrentWorld->GetFirstLocalPlayerFromController();
}

void FTBDebugLibrary::SetTimeDilation(const UWorld* InWorld, float InTimeDilation)
{
	if (!IsValid(InWorld))
	{
		return;
	}

	if (InWorld->GetNetMode() != NM_Client)
	{
		AWorldSettings* const WorldSettings = InWorld->GetWorldSettings();
		if (IsValid(WorldSettings))
		{
			WorldSettings->SetTimeDilation(InTimeDilation);
		}

		return;
	}

	// If we are on a client, we will need to send an RPC to the server to modify the time dilation.
	UTBDebugServerLiaisonComponent* const ServerLiaison = GetLocalServerLiaison();
	if (IsValid(ServerLiaison))
	{
		ServerLiaison->SetTimeDilation_Server(InTimeDilation);
	}
}

void FTBDebugLibrary::SetGravity(const UWorld* InWorld, float InGravityZ)
{
	if (!IsValid(InWorld))
	{
		return;
	}

	if (InWorld->GetNetMode() != NM_Client)
	{
		AWorldSettings* const WorldSettings = InWorld->GetWorldSettings();
		if (IsValid(WorldSettings))
		{
			WorldSettings->WorldGravityZ = InGravityZ;
			WorldSettings->bWorldGravitySet = true;
		}

		return;
	}

	// Gravity is replicated, so if we are on a client we need to send an RPC to the server to change it.
	UTBDebugServerLiaisonComponent* const ServerLiaison = GetLocalServerLiaison();
	if (IsValid(ServerLiaison))
	{
		ServerLiaison->SetGravity_Server(InGravityZ);
	}
}

FString FTBDebugLibrary::GetFunctionName(uint64 InProgramCounter)
{
	check(IsInGameThread());

	static TMap<uint64, UE::Tasks::TTask<FString>> FunctionNames;
	static UE::Tasks::FTask LastTask;

	UE::Tasks::TTask<FString>& NameTask = FunctionNames.FindOrAdd(InProgramCounter);
	if (!NameTask.IsValid())
	{
		// Symbols can only be looked up one at a time, so wait for the previous task instead of blocking a thread.
		NameTask = UE::Tasks::Launch(UE_SOURCE_LOCATION, [InProgramCounter]
		{
			FProgramCounterSymbolInfo Symbol;
			FPlatformStackWalk::ProgramCounterToSymbolInfo(InProgramCounter, Symbol);

			FString FunctionName = ANSI_TO_TCHAR(Symbol.FunctionName);
			if (Symbol.LineNumber > 0)
			{
				FunctionName += FString::Printf(TEXT(" [%s:%i]"), *FPaths::GetCleanFilename(ANSI_TO_TCHAR(Symbol.Filename)), Symbol.LineNumber);
			}

			return FunctionName.IsEmpty() ? FString::Printf(TEXT("0x%llx"), InProgramCounter) : FunctionName;
		}, LastTask, UE::Tasks::ETaskPriority::BackgroundNormal);

		LastTask = NameTask;
	}

	return NameTask.IsCompleted() ? NameTask.GetResult() : FString("Resolving...");
}

UPlayerInput* FTBDebugLibrary::GetPlayerInput()
{
	APlayerController* const PlayerController = GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return nullptr;
	}
	
	return PlayerController->PlayerInput;
}

APlayerController* FTBDebugLibrary::GetLocalPlayerController()
{
	const UWorld* const CurrentWorld = FTBImGuiUtils::GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return nullptr;
	}

	return CurrentWorld->GetFirstPlayerController();
}

APlayerController* FTBDebugLibrary::GetViewingPlayerController()
{
	const ULocalPlayer* const LocalPlayer = GetLocalPlayer();
	return IsValid(LocalPlayer) ? LocalPlayer->GetPlayerController(FTBImGuiUtils::GetWorld()) : nullptr;
}

UNetConnection* FTBDebugLibrary::GetLocalNetConnection()
{
	const APlayerController* const PlayerController = GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return nullptr;
	}

	return PlayerController->GetNetConnection();
}

APawn* FTBDebugLibrary::GetLocalPawn()
{
	APlayerController* const PlayerController = GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return nullptr;
	}
	
	return PlayerController->GetPawn();
}

bool FTBDebugLibrary::TeleportLocalPlayerToGround(const UWorld* InWorld, const FVector2D& InLocation, double InTraceHeight)
{
	APawn* const LocalPawn = GetLocalPawn();
	if (!IsValid(InWorld) || !IsValid(LocalPawn))
	{
		return false;
	}

	const FVector TraceStart(InLocation.X, InLocation.Y, InTraceHeight);
	const FVector TraceEnd(InLocation.X, InLocation.Y, -UE_OLD_WORLD_MAX * 0.25);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(TBDebugTeleport), true);
	QueryParams.AddIgnoredActor(LocalPawn);

	FHitResult GroundHit;
	if (!InWorld->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
	{
		return false;
	}

	const FVector TeleportLocation = GroundHit.ImpactPoint + FVector(0.0, 0.0, LocalPawn->GetSimpleCollisionHalfHeight() + 5.0);
	if (InWorld->GetNetMode() != NM_Client)
	{
		return LocalPawn->TeleportTo(TeleportLocation, LocalPawn->GetActorRotation());
	}

	// If we are on a client, we will need to send an RPC to the server to move the pawn.
	UTBDebugServerLiaisonComponent* const ServerLiaison = GetLocalServerLiaison();
	if (!IsValid(ServerLiaison))
	{
		return false;
	}

	ServerLiaison->TeleportPlayerTo_Server(TeleportLocation);
	return true;
}

ATBDebugServerProxy* FTBDebugLibrary::GetServerProxy()
{
	UTBDebugReplicationSubsystem* const DebugReplicationSubsystem = UTBDebugReplicationSubsystem::Get(FTBImGuiUtils::GetWorld());
	if (!IsValid(DebugReplicationSubsystem))
	{
		return nullptr;
	}
	
	return DebugReplicationSubsystem->GetServerProxy();
}

UTBDebugServerLiaisonComponent* FTBDebugLibrary::GetLocalServerLiaison()
{
	APlayerController* const PlayerController = GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return nullptr;
	}

	return PlayerController->FindComponentByClass<UTBDebugServerLiaisonComponent>();
}

UTBDebugThemeManager* FTBDebugLibrary::GetThemeManager()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}
	
	return DebugSubsystem->GetThemeManager();
}

UTBDebugPerformanceManager* FTBDebugLibrary::GetPerformanceManager()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}
	
	return DebugSubsystem->GetPerformanceManager();
}

UTBDebugWatchManager* FTBDebugLibrary::GetWatchManager()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}

	return DebugSubsystem->GetWatchManager();
}

UTBDebugGraphManager* FTBDebugLibrary::GetGraphManager()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}

	return DebugSubsystem->GetGraphManager();
}

UTBDebugNetManager* FTBDebugLibrary::GetNetManager()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}

	return DebugSubsystem->GetNetManager();
}

UTBDebugAudioManager* FTBDebugLibrary::GetAudioManager()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}

	return DebugSubsystem->GetAudioManager();
}

UTBDebugLoadManager* FTBDebugLibrary::GetLoadManager()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}

	return DebugSubsystem->GetLoadManager();
}

UTBDebugInputManager* FTBDebugLibrary::GetInputManager()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}

	return DebugSubsystem->GetInputManager();
}

UTBDebugWindowManager* FTBDebugLibrary::GetWindowManager()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}
	
	return DebugSubsystem->GetWindowManager();
}

UTBDebugLayoutManager* FTBDebugLibrary::GetLayoutManager()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}
	
	return DebugSubsystem->GetLayoutManager();
}

UTBDebugMenuBarManager* FTBDebugLibrary::GetMenuBarManager()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}
	
	return DebugSubsystem->GetMenuBarManager();
}

FTBDebugDataRegistry& FTBDebugLibrary::GetDataRegistry()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	checkf(IsValid(DebugSubsystem), TEXT("Should not be calling GetStaticDataRegistry outside of an existing UTBDebugSubsystem scope!"));
	return DebugSubsystem->GetDataRegistry();
}

bool FTBDebugLibrary::TryEnterSelectionMode(const FTBDebugObjectFilter& InSelectionFilter, const FTBDebugSelectionEvent& InSelectionCallback)
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return false;
	}
	
	return DebugSubsystem->TryEnterSelectionMode(InSelectionFilter, InSelectionCallback);
}

void FTBDebugLibrary::ExitSelectionMode()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return;
	}
	
	return DebugSubsystem->ExitSelectionMode();
}

ENetMode FTBDebugLibrary::GetNetMode()
{
	if (UWorld* const World = GetValid(FTBImGuiUtils::GetWorld()))
	{
		return World->GetNetMode();
	}

	return NM_Standalone;
}

FString FTBDebugLibrary::GetObjectNameWithContext(const UObject* InObject, ETBNameContextLevel InContextLevel)
{
	if (!IsValid(InObject))
	{
		return "None";
	}
	
	FString PrefixName;
	const UWorld* const ObjectWorld = InObject->GetWorld();
	if (GEngine && GEngine->GetNetMode(ObjectWorld) != NM_Standalone)
	{
#if WITH_EDITOR
		if (IsValid(ObjectWorld))
		{
			switch (ObjectWorld->GetNetMode())
			{
				case NM_DedicatedServer:
				case NM_ListenServer:
				{
					PrefixName += "[S]";
					break;
				}
				case NM_Client:
				{
					PrefixName += "[C]";
					break;
				}
				default: break;
			}
		}
#endif

		if (InObject->IsAsset())
		{
			PrefixName += "[Asset]";
		}
	
		auto GetRoleString = [] (const AActor* const Actor)
		{
			if (IsValid(Actor) && Actor->GetIsReplicated())
			{
				switch (Actor->GetLocalRole())
				{
				case ROLE_SimulatedProxy:
					{
						return "[Sim] ";
					}
				case ROLE_AutonomousProxy:
					{
						return "[Auto] ";
					}
				case ROLE_Authority:
					{
						return "[Auth] ";
					}
				default: break;
				}
			}
			
			return " ";
		};
	
		if (const AActor* const IsActor = Cast<AActor>(InObject))
		{
			PrefixName += GetRoleString(IsActor);
		}
		else if (const UActorComponent* const IsActorComponent = Cast<UActorComponent>(InObject))
		{
			PrefixName += GetRoleString(IsActorComponent->GetOwner());
		}
	}
	
	const FString ObjectName = GetNameSafe(InObject);
	switch (InContextLevel)
	{
		case ETBNameContextLevel::Partial:
		{
			const FString OwnerName = GetNameSafe(InObject->GetOuter());
			if (OwnerName != ObjectName && OwnerName != "None")
			{
				return PrefixName + ObjectName + " (" + OwnerName + ")"; 
			}
			break;
		}
		case ETBNameContextLevel::Full:
		{
			return PrefixName + InObject->GetPathName(InObject->GetWorld());
		}
		default: break;
	}
	
	return PrefixName + ObjectName;
}

void FTBDebugLibrary::SortObjectList(TArray<TObjectPtr<UObject>>& InObjects)
{
	if (InObjects.IsEmpty())
	{
		return;
	}

	// Try to sort by name, if they are the same compare outer names until we can find something to compare. Otherwise, don't swap.
	InObjects.Sort([] (const UObject& First, const UObject& Second)
	{
		const FString FirstName = First.GetName();
		const FString SecondName = Second.GetName();
		if (FirstName == SecondName)
		{
			UObject* FirstOuter = First.GetOuter();
			UObject* SecondOuter = Second.GetOuter();
			while (IsValid(FirstOuter) && IsValid(SecondOuter))
			{
				const FString FirstOuterName = FirstOuter->GetName();
				const FString SecondOuterName = SecondOuter->GetName();
				if (FirstOuterName != SecondOuterName)
				{
					return FirstOuterName < SecondOuterName;
				}

				FirstOuter = FirstOuter->GetOuter();
				SecondOuter = SecondOuter->GetOuter();
			}
			
			return false;
		}
		
		return FirstName < SecondName;
	});
}

void FTBDebugLibrary::SortClassList(TArray<TObjectPtr<UClass>>& InClasses)
{
	if (InClasses.IsEmpty())
	{
		return;
	}

	// Sort by class name including the prefix in the case the class is native. By asset name otherwise.
	InClasses.Sort([] (const UClass& First, const UClass& Second)
	{
		const FString FirstClassName = First.IsNative() ? First.GetPrefixCPP() + First.GetName() :
			First.GetClassPathName().GetAssetName().ToString();

		const FString SecondClassName = Second.IsNative() ? Second.GetPrefixCPP() + Second.GetName() :
			Second.GetClassPathName().GetAssetName().ToString();
		
		return FirstClassName < SecondClassName;
	});
}

void FTBDebugLibrary::SortAssetList(TArray<FAssetData>& InAssets)
{
	if (InAssets.IsEmpty())
	{
		return;
	}

	// Sort by asset name including the prefix in the case the class is native. By asset name otherwise.
	InAssets.Sort([] (const FAssetData& First, const FAssetData& Second)
	{
		return First.AssetName.ToString() < Second.AssetName.ToString();
	});
}

FGameplayTagContainer FTBDebugLibrary::GetAllGameplayRootTags()
{
	const UGameplayTagsManager& Manager = UGameplayTagsManager::Get();
	
	FGameplayTagContainer AllTagsContainer;
	Manager.RequestAllGameplayTags(AllTagsContainer, false);

	FGameplayTagContainer RootTagsContainer = FGameplayTagContainer::EmptyContainer;
	for (const FGameplayTag Tag : AllTagsContainer)
	{
		if (!Tag.RequestDirectParent().IsValid())
		{
			RootTagsContainer.AddTagFast(Tag);
		}
	}

	return RootTagsContainer;
}

FGameplayTagContainer FTBDebugLibrary::GetAllGameplayChildTags(const FGameplayTag InTag, bool bRecursive)
{
	FGameplayTagContainer ChildTags;
	const UGameplayTagsManager& GameplayTagsManager = UGameplayTagsManager::Get();
	
	const TSharedPtr<FGameplayTagNode> TagNode = GameplayTagsManager.FindTagNode(InTag);
	if (!TagNode.IsValid())
	{
		return ChildTags;
	}
			
	const TArray<TSharedPtr<FGameplayTagNode>>& ChildTagNodes = TagNode->GetChildTagNodes();
	for (const TSharedPtr<FGameplayTagNode>& ChildTagNode : ChildTagNodes)
	{
		if (ChildTagNode.IsValid())
		{
			const FGameplayTag& ChildTag = ChildTagNode->GetCompleteTag();
			ChildTags.AddTagFast(ChildTag);

			if (bRecursive)
			{
				ChildTags.AppendTags(GetAllGameplayChildTags(ChildTag, true));
			}
		}
	}

	return ChildTags;
}

int32 FTBDebugLibrary::GetClassInheritanceDistance(const UClass* Child, const UClass* Parent)
{
	if (!IsValid(Child) || !IsValid(Parent))
	{
		return -1;
	}
	
	if (!Child->IsChildOf(Parent))
	{
		return -1;
	}
	
	int32 Distance = 0;
	while (IsValid(Child))
	{
		if (Child == Parent)
		{
			return Distance;
		}
		
		Child = Child->GetSuperClass();
		++Distance;
	}
	
	return -1;
}

int32 FTBDebugLibrary::GetStructInheritanceDistance(const UScriptStruct* Child, const UScriptStruct* Parent)
{
	if (!IsValid(Child) || !IsValid(Parent))
	{
		return -1;
	}
	
	if (!Child->IsChildOf(Parent))
	{
		return -1;
	}
	
	int32 Distance = 0;
	while (IsValid(Child))
	{
		if (Child == Parent)
		{
			return Distance;
		}
		
		Child = static_cast<const UScriptStruct*>(Child->GetSuperStruct());
		++Distance;
	}
	
	return -1;
}

TArray<FString> FTBDebugLibrary::GetAllGameplayTagStrings()
{
	const UGameplayTagsManager& Manager = UGameplayTagsManager::Get();
	
	FGameplayTagContainer AllTagsContainer;
	Manager.RequestAllGameplayTags(AllTagsContainer, false);

	TArray<FString> AllTagStrings;
	for (const FGameplayTag Tag : AllTagsContainer)
	{
		AllTagStrings.Add(Tag.ToString());
	}

	return AllTagStrings;
}

float FTBDebugLibrary::GetCurrentFrameRate()
{
	const double DeltaTime = FApp::GetDeltaTime();
	return DeltaTime > UE_SMALL_NUMBER ? static_cast<float>(1.0 / DeltaTime) : 0.0f;
}

USceneComponent* FTBDebugLibrary::GetTransformComponent(UObject* InObject)
{
	USceneComponent* TransformComponent = nullptr;
	if (AActor* const IsActor = GetValid(Cast<AActor>(InObject)))
	{
		TransformComponent = IsActor->GetRootComponent();
	}
	else if (USceneComponent* const IsScene = GetValid(Cast<USceneComponent>(InObject)))
	{
		TransformComponent = IsScene;
	}

	return TransformComponent;
}

bool FTBDebugLibrary::IsCollisionChannelValid(const ECollisionChannel Channel)
{
	const UCollisionProfile* const CollisionProfile = UCollisionProfile::Get();
	if (!IsValid(CollisionProfile))
	{
		return false;
	}
	
	bool bIsValidChannel = false;
			
	const EObjectTypeQuery ObjectTypeQuery = CollisionProfile->ConvertToObjectType(Channel);
	if (ObjectTypeQuery != ObjectTypeQuery_MAX)
	{
		bIsValidChannel |= CollisionProfile->ConvertToCollisionChannel(false, ObjectTypeQuery) != ECC_MAX;
	}

	if (!bIsValidChannel)
	{
		const ETraceTypeQuery TraceTypeQuery = CollisionProfile->ConvertToTraceType(Channel);
		if (TraceTypeQuery != TraceTypeQuery_MAX)
		{
			bIsValidChannel |= CollisionProfile->ConvertToCollisionChannel(true, TraceTypeQuery) != ECC_MAX;
		}
	}

	return bIsValidChannel;
}

FString FTBDebugLibrary::GetFunctionString(const UFunction* InFunction)
{
	const FString FunctionName = InFunction->GetName();
	
	TStringBuilder<512> ParametersString;
	FString ReturnString = "void";
	
	for (TFieldIterator<FProperty> PropIt(InFunction); PropIt && (PropIt->PropertyFlags & CPF_Parm); ++PropIt)
	{
		FProperty* FunctionProperty = *PropIt;
		if (!FunctionProperty)
		{
			continue;
		}

		if ((FunctionProperty->PropertyFlags & CPF_ReturnParm) != 0)
		{
			ReturnString = FunctionProperty->GetCPPType();
			continue;
		}

		if (ParametersString.Len() > 0)
		{
			ParametersString.Append(TEXT(", "));
		}

		if ((FunctionProperty->PropertyFlags & CPF_ConstParm) != 0)
		{
			ParametersString.Append(TEXT("const "));
		}
		
		ParametersString.Append(FunctionProperty->GetCPPType());

		if ((FunctionProperty->PropertyFlags & (CPF_OutParm | CPF_ReferenceParm)) != 0)
		{
			ParametersString.Append(TEXT("&"));
		}
		
		ParametersString.Append(TEXT(" "));
		ParametersString.Append(FunctionProperty->GetName());
	}

	return FString::Printf(TEXT("%s %s(%s)"), *ReturnString, *FunctionName, *FString(ParametersString.ToString()));	
}

TArray<UFunction*> FTBDebugLibrary::GetFunctions(const UObject* InObject, const FString& InSearchFilter)
{
	if (!IsValid(InObject))
	{
		return {};
	}

	const bool bSearchActive = !FText::FromString(InSearchFilter).IsEmptyOrWhitespace();
	
	TArray<UFunction*> Functions;
	for (TFieldIterator<UFunction> It(InObject->GetClass()); It; ++It)
	{
		UFunction* const Function = *It;
		if (!Function)
		{
			continue;
		}

		const FString FunctionString = GetFunctionString(Function);
		if (bSearchActive && !FunctionString.Contains(InSearchFilter))
		{
			continue;
		}

		Functions.Add(Function);
	}

	return Functions;
}

const TArray<UObject*>& FTBDebugLibrary::GetObjects(const FTBDebugObjectFilter& InFilter, bool bForceRefresh)
{
	UTBDebugFilterSubsystem& ObjectSubsystem = UTBDebugFilterSubsystem::GetMutableChecked();
	return ObjectSubsystem.GetObjects(InFilter, bForceRefresh);
}

const TArray<UClass*>& FTBDebugLibrary::GetClasses(const FTBDebugObjectFilter& InFilter, bool bForceRefresh)
{
	UTBDebugFilterSubsystem& ObjectSubsystem = UTBDebugFilterSubsystem::GetMutableChecked();
	return ObjectSubsystem.GetClasses(InFilter, bForceRefresh);
}

const TArray<FAssetData>& FTBDebugLibrary::GetAssets(const FTBDebugAssetFilter& InFilter, bool bForceRefresh)
{
	UTBDebugFilterSubsystem& ObjectSubsystem = UTBDebugFilterSubsystem::GetMutableChecked();
	return ObjectSubsystem.GetAssets(InFilter, bForceRefresh);
}

FString FTBDebugLibrary::GetClassName(const UClass* InClass)
{
	if (!IsValid(InClass))
	{
		return "None";
	}

	if (InClass->IsNative())
	{
		return InClass->GetPrefixCPP() + InClass->GetName();
	}
	
	return InClass->GetClassPathName().GetAssetName().ToString();
}

FString FTBDebugLibrary::GetOwningLevelName(const UObject* InObject)
{
	if (!IsValid(InObject))
	{
		return "Null level";
	}

	const AActor* const OwningActor = InObject->IsA(AActor::StaticClass()) ? Cast<AActor>(InObject) : InObject->GetTypedOuter<AActor>();
	if (IsValid(OwningActor))
	{
		if (const ULevel* const ActorLevel = GetValid(OwningActor->GetLevel()))
		{
			if (const ULevelStreaming* const StreamedLevel = GetValid(FLevelUtils::FindStreamingLevel(ActorLevel)))
			{
				return StreamedLevel->GetWorldAsset().GetAssetName();
			}
		
			return ActorLevel->GetName();
		}
	}

	return "Null level";
}

AActor* FTBDebugLibrary::GetOwningActor(const UObject* InObject)
{
	const UObject* CurrentObject = InObject;
	while (IsValid(CurrentObject))
	{
		UObject* OwningObject = CurrentObject->GetOuter();
		if (OwningObject->IsA(AActor::StaticClass()))
		{
			return Cast<AActor>(OwningObject);
		}

		CurrentObject = OwningObject;
	}
	
	return nullptr;
}

TArray<FString> FTBDebugLibrary::GetMulticastDelegateFunctionNames(FMulticastScriptDelegate* InDelegate)
{
	if (!InDelegate)
	{
		return {};
	}
	
	const TArray<UObject*> BoundObjects = InDelegate->GetAllObjectsEvenIfUnreachable();

	// Since the invocation list is inaccessible, we have to reconstruct the function names from the string :(
	// We're basically going to have to undo what ToString does to rebuild them.
	FString InvocationListAsString = InDelegate->ToString<UObject>();
	InvocationListAsString.RemoveFromStart("[");
	InvocationListAsString.RemoveFromEnd("]");

	TArray<FString> BoundFunctionNames;
	InvocationListAsString.ParseIntoArray(BoundFunctionNames, TEXT(", "));
	if (BoundObjects.Num() != BoundFunctionNames.Num())
	{
		return {};
	}
	
	for (int32 i = 0; i < BoundFunctionNames.Num(); i++)
	{
		// Remove object prefix.
		const FString ObjectPrefix = BoundObjects[i]->GetPathName() + TEXT(".");
		BoundFunctionNames[i].RemoveFromStart(ObjectPrefix);

		// Remove any left over white-space.
		BoundFunctionNames[i].TrimStartAndEndInline();
	}

	return BoundFunctionNames;
}

void FTBDebugLibrary::OpenObjectWindow(UObject* InObject, bool bReadOnly)
{
	if (!IsValid(InObject))
	{
		return;
	}
	
	const TSubclassOf<UTBDebugWindow_Base> DebugWindowClass = FindObjectWindowClass(InObject);
	if (!IsValid(DebugWindowClass))
	{
		return;
	}
	
	UTBDebugWindowManager* const WindowManager = GetWindowManager();
	if (ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot open object window!")))
	{
		const bool bFocused = WindowManager->TryFocusWindow(DebugWindowClass, [InObject] (const UTBDebugWindow_Base* InWindow)
		{
			const UTBDebugWindow_Object* const OpenWindow = Cast<UTBDebugWindow_Object>(InWindow);
			return IsValid(OpenWindow) && OpenWindow->IsShowing(InObject);
		});

		if (bFocused)
		{
			return;
		}

		WindowManager->RequestCreateWindow(DebugWindowClass, {},
		FTBDebugWindowRequestEvent::CreateLambda([InObject, bReadOnly] (UTBDebugWindow_Base* NewWindow)
		{
			UTBDebugWindow_Object* const ObjectWindow = Cast<UTBDebugWindow_Object>(NewWindow);
			if (IsValid(ObjectWindow))
			{
				ObjectWindow->SetObject(InObject, bReadOnly);
			}
		}));
	}
}

TSubclassOf<UTBDebugWindow_Base> FTBDebugLibrary::FindObjectWindowClass(UObject* InObject)
{
	UTBDebugWindowManager* const WindowManager = GetWindowManager();
	if (!IsValid(WindowManager) || !IsValid(InObject))
	{
		return nullptr;
	}

	const TArray<TSubclassOf<UTBDebugWindow_Base>>& PotentialWindows = WindowManager->GetRegisteredDebugWindowsOfType(UTBDebugWindow_Object::StaticClass(), false);
	if (PotentialWindows.IsEmpty())
	{
		return UTBDebugWindow_Object::StaticClass();
	}

	TSubclassOf<UTBDebugWindow_Base> FoundClass = UTBDebugWindow_Object::StaticClass();
	int32 BestDistance = TNumericLimits<int32>::Max();
	
	for (UClass* const WindowClass : PotentialWindows)
	{
		if (!IsValid(WindowClass))
		{
			continue;
		}
		
		const UTBDebugWindow_Object* const DebugWindowCDO = WindowClass->GetDefaultObject<UTBDebugWindow_Object>();
		if (!IsValid(DebugWindowCDO))
		{
			continue;
		}

		const int32 InheritanceDistance = GetClassInheritanceDistance(InObject->GetClass(), DebugWindowCDO->GetObjectClassType());
		switch (InheritanceDistance)
		{
			case -1:	continue;
			case 0:		return WindowClass;	// Return first match immediately.
			default:
			{
				if (InheritanceDistance < BestDistance)
				{
					BestDistance = InheritanceDistance;
					FoundClass = WindowClass;
				}
			}
		}
	}

	return FoundClass;
}

void FTBDebugLibrary::OpenFunctionWindow(UObject* InOwner, UFunction* InFunction, bool bReadOnly)
{
	if (!IsValid(InOwner) || !IsValid(InFunction))
	{
		return;
	}

	UTBDebugWindowManager* const WindowManager = GetWindowManager();
	if (ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot open function window!")))
	{
		const bool bFocused = WindowManager->TryFocusWindow(UTBDebugWindow_Function::StaticClass(), [InOwner, InFunction] (const UTBDebugWindow_Base* InWindow)
		{
			const UTBDebugWindow_Function* const OpenWindow = Cast<UTBDebugWindow_Function>(InWindow);
			return IsValid(OpenWindow) && OpenWindow->IsShowing(InOwner, InFunction);
		});

		if (bFocused)
		{
			return;
		}

		WindowManager->RequestCreateWindow(UTBDebugWindow_Function::StaticClass(), {},
		FTBDebugWindowRequestEvent::CreateLambda([InOwner, InFunction, bReadOnly] (UTBDebugWindow_Base* NewWindow)
		{
			UTBDebugWindow_Function* const FunctionWindow = Cast<UTBDebugWindow_Function>(NewWindow);
			if (IsValid(FunctionWindow))
			{
				FunctionWindow->SetFunction(InOwner, InFunction, bReadOnly);
			}
		}));
	}
}

void FTBDebugLibrary::OpenDelegateWindow(FMulticastScriptDelegate* InDelegate, UFunction* InFunction, UObject* InDelegateOwner, bool bReadOnly)
{
	if (!InDelegate || !IsValid(InFunction))
	{
		return;
	}

	UTBDebugWindowManager* const WindowManager = GetWindowManager();
	if (ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot open delegate window!")))
	{
		const bool bFocused = WindowManager->TryFocusWindow(UTBDebugWindow_Delegate::StaticClass(), [InDelegate] (const UTBDebugWindow_Base* InWindow)
		{
			const UTBDebugWindow_Delegate* const OpenWindow = Cast<UTBDebugWindow_Delegate>(InWindow);
			return IsValid(OpenWindow) && OpenWindow->IsShowing(InDelegate);
		});

		if (bFocused)
		{
			return;
		}

		WindowManager->RequestCreateWindow(UTBDebugWindow_Delegate::StaticClass(), {},
		FTBDebugWindowRequestEvent::CreateLambda([InDelegate, InFunction, bReadOnly, bHasOwner = IsValid(InDelegateOwner),
			DelegateOwner = TWeakObjectPtr<UObject>(InDelegateOwner)](UTBDebugWindow_Base* NewWindow)
		{
			// The owner was destroyed before the window was created. Leave the window empty and it will close itself.
			if (bHasOwner && !DelegateOwner.IsValid())
			{
				return;
			}

			UTBDebugWindow_Delegate* const DelegateWindow = Cast<UTBDebugWindow_Delegate>(NewWindow);
			if (IsValid(DelegateWindow))
			{
				DelegateWindow->SetMulticastDelegate(InDelegate, InFunction, DelegateOwner.Get(), bReadOnly);
			}
		}));
	}
}

void FTBDebugLibrary::OpenAssetWindow(const FAssetData& InAssetData)
{
	if (!InAssetData.IsValid())
	{
		return;
	}

	UTBDebugWindowManager* const WindowManager = GetWindowManager();
	if (ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot open actor window!")))
	{
		// Only one asset window is allowed, so this will be the existing window if it's already open.
		WindowManager->RequestCreateWindow(UTBDebugWindow_Asset::StaticClass(), {},
		FTBDebugWindowRequestEvent::CreateLambda([InAssetData] (UTBDebugWindow_Base* NewWindow)
		{
			UTBDebugWindow_Asset* const AssetDataWindow = Cast<UTBDebugWindow_Asset>(NewWindow);
			if (IsValid(AssetDataWindow))
			{
				AssetDataWindow->ShowAsset(InAssetData);
			}
		}));
	}
}

bool FTBDebugLibrary::OpenFileBrowserWindow(const FString& InWindowTitle, const FString& InStartPath, const FString& InFileTypes, TArray<FString>& OutFilePaths)
{
#if WITH_DESKTOP_FILE_DIALOGS
	IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
	if (!DesktopPlatform)
	{
		return false;
	}
	
	if (!GEngine || !IsValid(GEngine->GameViewport))
	{
		return false;
	}

	const TSharedPtr<SWindow> ViewportWindow = GEngine->GameViewport->GetWindow();
	if (!ViewportWindow.IsValid())
	{
		return false;
	}
	
	void* ParentWindowHandle = ViewportWindow->GetNativeWindow()->GetOSWindowHandle();
	return DesktopPlatform->OpenFileDialog(ParentWindowHandle, InWindowTitle, InStartPath, FString(""), InFileTypes, 1, OutFilePaths);
#else
	// Native file dialogs are only available on desktop platforms.
	return false;
#endif
}

bool FTBDebugLibrary::PassesObjectFilter(const UObject* InObject, const FTBDebugObjectFilter& InFilter)
{
	if (!IsValid(InObject) || !InFilter.IsValid() || !InObject->IsA(InFilter.ClassType) || InObject->GetClass()->HasAnyClassFlags(CLASS_Abstract))
	{
		return false;
	}
	
	const UWorld* const ObjectsWorld = InObject->GetWorld();
	const UWorld* const WorldContext = FTBImGuiUtils::GetWorld();
	if (!IsValid(ObjectsWorld) || !IsValid(WorldContext))
	{
		return false;
	}

	if (!ObjectsWorld->IsGameWorld())
	{
		return false;
	}

	switch (InFilter.FilterType)
	{
		case ETBObjectFilterType::Local:
		{
			if (ObjectsWorld != WorldContext)
			{
				return false;
			}
			break;
		}
		case ETBObjectFilterType::Server:
		{
			switch (ObjectsWorld->GetNetMode())
			{
				case NM_Standalone:
				case NM_DedicatedServer:
				case NM_ListenServer:
				{
					break;
				}
				default:
				{
					return false;
				}
			}
		}
		default:
		break;
	}
		
	return true;
}
