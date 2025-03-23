// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Library/TBDebugLibrary.h"

#if WITH_EDITOR
#include <UnrealEd.h>
#endif

#include <Engine/Engine.h>
#include <Engine/World.h>
#include <Engine/GameInstance.h>
#include <Engine/GameViewportClient.h>
#include <GameFramework/PlayerInput.h>
#include <DesktopPlatformModule.h>

#include <GameplayTagsManager.h>

#include <ImGuiModule.h>
#include <ImGuiContext.h>

#include "Debug/TBDebugSubsystems.h"
#include "Debug/TBDebugWindowManager.h"
#include "Debug/Windows/Core/TBDebugWindow_Delegate.h"
#include "Debug/Windows/Core/TBDebugWindow_Function.h"
#include "Debug/Windows/Core/TBDebugWindow_Object.h"
#include "Debug/Windows/Core/TBDebugWindow_Struct.h"
#include "Debug/Windows/Engine/TBDebugWindow_Actor.h"
#include "Debug/Windows/Engine/TBDebugWindow_AssetRegistry.h"

UGameInstance* FTBDebugLibrary::GetGameInstance()
{
	if (GEngine && IsValid(GEngine->GameViewport))
	{
		return GEngine->GameViewport->GetGameInstance();
	}

	return nullptr;
}

UWorld* FTBDebugLibrary::GetWorld()
{
	if (GEngine)
	{
		return GEngine->GetCurrentPlayWorld();
	}

	return nullptr;
}

float FTBDebugLibrary::GetWorldTimeSeconds()
{
	const UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return 0.0f;
	}

	return CurrentWorld->GetTimeSeconds();
}

ULocalPlayer* FTBDebugLibrary::GetLocalPlayer()
{
	const UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return nullptr;
	}

	return CurrentWorld->GetFirstLocalPlayerFromController();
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
	const UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return nullptr;
	}

	return CurrentWorld->GetFirstPlayerController();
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

ATBDebugServerLiaison* FTBDebugLibrary::GetLocalDebugLiaison()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}
	
	APlayerController* const PlayerController = GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return nullptr;
	}

	return DebugSubsystem->GetDebugServerLiaison(PlayerController);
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

UTBDebugMenuBar* FTBDebugLibrary::GetMenuBar()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}

	return DebugSubsystem->GetMenuBar();
}

TSharedPtr<SWidget> FTBDebugLibrary::GetMainViewportWidget()
{
	if (FImGuiModule* const ImGuiModule = FModuleManager::GetModulePtr<FImGuiModule>("ImGui"))
	{
		TSharedPtr<FImGuiContext> ImGuiSessionContext = ImGuiModule->FindSessionContext();
		if (ImGuiSessionContext.IsValid())
		{
			return ImGuiSessionContext->GetMainViewportWidget();
		}
	}

	return nullptr;
}

void FTBDebugLibrary::TryFocusImGuiViewport()
{
	if (!FSlateApplication::IsInitialized())
	{
		return;
	}

	TSharedPtr<SWidget> ImGuiMainViewportWidget = GetMainViewportWidget();
	if (ImGuiMainViewportWidget.IsValid())
	{
		FSlateApplication& SlateApp = FSlateApplication::Get();
		SlateApp.SetUserFocus(0, ImGuiMainViewportWidget.ToSharedRef());
	}
}

void FTBDebugLibrary::TryFocusGameViewport()
{
	if (!FSlateApplication::IsInitialized())
	{
		return;
	}

	FSlateApplication& SlateApp = FSlateApplication::Get();
	SlateApp.SetUserFocusToGameViewport(0);
}

bool FTBDebugLibrary::IsStandalone()
{
	APlayerController* const PlayerController = GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return true;
	}

	return PlayerController->GetNetMode() == NM_Standalone;
}

void FTBDebugLibrary::FlushPlayerInput()
{
	UPlayerInput* const PlayerInput = GetPlayerInput();
	if (IsValid(PlayerInput))
	{
		PlayerInput->FlushPressedKeys();
	}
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
			if (IsValid(Actor) && !Actor->GetIsReplicated())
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
		}
		break;
		case ETBNameContextLevel::Full:
		{
			return PrefixName + InObject->GetPathName(InObject->GetWorld());
		}
		default: break;
	}
	
	return PrefixName + ObjectName;
}

void FTBDebugLibrary::SortObjectList(TArray<UObject*>& InObjects)
{
	if (InObjects.IsEmpty())
	{
		return;
	}

	// Try to sort by name, if they are the same compare outer names until we can find something to compare. Otherwise, don't swap.
	InObjects.Sort([](const UObject& First, const UObject& Second)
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

bool FTBDebugLibrary::IsGameViewportForegroundWindow()
{
	if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
	{
		return GEngine->GameViewport->Viewport->IsForegroundWindow();
	}

	return false;
}

FGameplayTagContainer FTBDebugLibrary::GetAllGameplayRootTags()
{
	const UGameplayTagsManager& Manager = UGameplayTagsManager::Get();
	
	FGameplayTagContainer AllTagsContainer;
	Manager.RequestAllGameplayTags(AllTagsContainer, false);

	FGameplayTagContainer RootTagsContainer = FGameplayTagContainer::EmptyContainer;
	for (const FGameplayTag Tag : AllTagsContainer)
	{
		if (Tag.RequestDirectParent().IsValid() == false)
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
				GetAllGameplayChildTags(ChildTag, true);
			}
		}
	}

	return ChildTags;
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
	return 1.0f / FApp::GetDeltaTime();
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

	FStringBuilderBase ParametersString;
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

TArray<UObject*> FTBDebugLibrary::GetObjectList(const TSubclassOf<UObject>& InClassType, const ETBObjectFilter InFilter, bool bSort)
{
	const UWorld* const WorldContext = GetWorld();
	if (!IsValid(WorldContext))
	{
		return {};
	}
	
	TArray<UObject*> ObjectList = {};
	for (TObjectIterator<UObject> It; It; ++It)
	{
		UObject* const Object = *It;
		if (!PassesObjectFilter(Object, InClassType, InFilter, WorldContext))
		{
			continue;
		}
		
		if (ObjectList.Contains(Object))
		{
			continue;
		}
		
		ObjectList.Add(Object);
	}

	ObjectList.Sort([](const UObject& First, const UObject& Second)
	{
		return GetNameSafe(&First) < GetNameSafe(&Second);
	});

	return ObjectList;
}

TArray<UClass*> FTBDebugLibrary::GetClassList(const UClass* BaseClass)
{
	TArray<UClass*> ClassList = {};
	for (TObjectIterator<UClass> It; It; ++It)
	{
		UClass* const Class = *It;
		if (IsValid(BaseClass) && !Class->IsChildOf(BaseClass))
		{
			continue;
		}

		ClassList.Add(Class);
	}

	return ClassList;	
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

void FTBDebugLibrary::OpenActorWindow(AActor* InActor, bool bReadOnly)
{
	if (!IsValid(InActor))
	{
		return;
	}

	UTBDebugWindowManager* const WindowManager = GetWindowManager();
	if (ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot open actor window!")))
	{
		WindowManager->RequestCreateWindow(UTBDebugWindow_Actor::StaticClass(), {},
		FTBDebugWindowRequestEvent::CreateLambda([InActor, bReadOnly](UTBDebugWindow_Base* NewWindow)
		{
			UTBDebugWindow_Actor* const ActorWindow = Cast<UTBDebugWindow_Actor>(NewWindow);
			if (IsValid(ActorWindow))
			{
				ActorWindow->SetActorSelection(InActor, bReadOnly);
			}
		}));
	}
}

void FTBDebugLibrary::OpenObjectWindow(UObject* InObject, bool bReadOnly)
{
	if (!IsValid(InObject))
	{
		return;
	}

	if (InObject->IsA(AActor::StaticClass()))
	{
		OpenActorWindow(Cast<AActor>(InObject), bReadOnly);
		return;
	}
	
	UTBDebugWindowManager* const WindowManager = GetWindowManager();
	if (ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot open object window!")))
	{
		WindowManager->RequestCreateWindow(UTBDebugWindow_Object::StaticClass(), {},
		FTBDebugWindowRequestEvent::CreateLambda([InObject, bReadOnly](UTBDebugWindow_Base* NewWindow)
		{
			UTBDebugWindow_Object* const ObjectWindow = Cast<UTBDebugWindow_Object>(NewWindow);
			if (IsValid(ObjectWindow))
			{
				ObjectWindow->SetObject(InObject, bReadOnly);
			}
		}));
	}
}

void FTBDebugLibrary::OpenStructWindow(const UScriptStruct* InScriptStruct, void* InStructMemory, bool bReadOnly)
{
	if (!IsValid(InScriptStruct) || !InStructMemory)
	{
		return;
	}

	UTBDebugWindowManager* const WindowManager = GetWindowManager();
	if (ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot open struct window!")))
	{
		WindowManager->RequestCreateWindow(UTBDebugWindow_Struct::StaticClass(), {},
		FTBDebugWindowRequestEvent::CreateLambda([InScriptStruct, InStructMemory, bReadOnly](UTBDebugWindow_Base* NewWindow)
		{
			UTBDebugWindow_Struct* const StructWindow = Cast<UTBDebugWindow_Struct>(NewWindow);
			if (IsValid(StructWindow))
			{
				StructWindow->SetStruct(InScriptStruct, InStructMemory, bReadOnly);
			}
		}));
	}
}

void FTBDebugLibrary::OpenFunctionWindow(UObject* InOwner, UFunction* InFunction)
{
	if (!IsValid(InOwner) || !IsValid(InFunction))
	{
		return;
	}

	UTBDebugWindowManager* const WindowManager = GetWindowManager();
	if (ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot open function window!")))
	{
		WindowManager->RequestCreateWindow(UTBDebugWindow_Function::StaticClass(), {},
		FTBDebugWindowRequestEvent::CreateLambda([InOwner, InFunction](UTBDebugWindow_Base* NewWindow)
		{
			UTBDebugWindow_Function* const FunctionWindow = Cast<UTBDebugWindow_Function>(NewWindow);
			if (IsValid(FunctionWindow))
			{
				FunctionWindow->SetFunction(InOwner, InFunction);
			}
		}));
	}
}

void FTBDebugLibrary::OpenDelegateWindow(FMulticastScriptDelegate* InDelegate, UFunction* InFunction)
{
	if (!InDelegate || !IsValid(InFunction))
	{
		return;
	}

	UTBDebugWindowManager* const WindowManager = GetWindowManager();
	if (ensureAlwaysMsgf(IsValid(WindowManager), TEXT("Invalid window manager?! Cannot open delegate window!")))
	{
		WindowManager->RequestCreateWindow(UTBDebugWindow_Delegate::StaticClass(), {},
		FTBDebugWindowRequestEvent::CreateLambda([InDelegate, InFunction](UTBDebugWindow_Base* NewWindow)
		{
			UTBDebugWindow_Delegate* const DelegateWindow = Cast<UTBDebugWindow_Delegate>(NewWindow);
			if (IsValid(DelegateWindow))
			{
				DelegateWindow->SetMulticastDelegate(InDelegate, InFunction);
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
		WindowManager->RequestCreateWindow(UTBDebugWindow_AssetRegistry::StaticClass(), {},
		FTBDebugWindowRequestEvent::CreateLambda([InAssetData](UTBDebugWindow_Base* NewWindow)
		{
			UTBDebugWindow_AssetRegistry* const AssetDataWindow = Cast<UTBDebugWindow_AssetRegistry>(NewWindow);
			if (IsValid(AssetDataWindow))
			{
				AssetDataWindow->SetAssetDataSelection(InAssetData);
			}
		}));
	}
}

bool FTBDebugLibrary::OpenFileBrowserWindow(const FString& InWindowTitle, const FString& InStartPath, const FString& InFileTypes, TArray<FString>& OutFilePaths)
{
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
}

bool FTBDebugLibrary::PassesObjectFilter(const UObject* InObject, const TSubclassOf<UObject>& InClassType, const ETBObjectFilter InFilter, const UWorld* InWorldContext)
{
	if (!IsValid(InObject) || (IsValid(InClassType) && !InObject->IsA(InClassType)) || InObject->GetClass()->HasAnyClassFlags(CLASS_Abstract))
	{
		return false;
	}

	const UWorld* const CurrentWorld = InObject->GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return false;
	}

	switch (InFilter)
	{
	case ETBObjectFilter::All:
		{
			if (!CurrentWorld->IsGameWorld())
			{
				return false;;
			}
		}
		break;
	case ETBObjectFilter::Current:
		{
			if (CurrentWorld != InWorldContext)
			{
				return false;
			}
		}
		break;
	}
		
	return true;
}