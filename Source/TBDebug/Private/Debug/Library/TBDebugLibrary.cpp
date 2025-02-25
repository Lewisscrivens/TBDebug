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

#include <GameplayTagsManager.h>

#include <ImGuiModule.h>
#include <ImGuiContext.h>

#include "Debug/TBDebugSubsystems.h"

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

FString FTBDebugLibrary::GetObjectNameWithContext(const UObject* Object, bool bWithOwnerContext)
{
	if (!IsValid(Object) || IsStandalone())
	{
		return GetNameSafe(Object);
	}
	
	FString PrefixName;
	const UWorld* const ObjectWorld = Object->GetWorld();
	if (GEngine->GetNetMode(ObjectWorld) != NM_Standalone)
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
	
		auto GetRoleString = [] (const AActor* const Actor)
		{
			if (!Actor->GetIsReplicated())
			{
				return " ";
			}
		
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
				default:
				{
					return " ";
				}
			}
		};
	
		if (const AActor* const IsActor = Cast<AActor>(Object))
		{
			PrefixName += GetRoleString(IsActor);
		}
		else if (const UActorComponent* const IsActorComponent = Cast<UActorComponent>(Object))
		{
			PrefixName += GetRoleString(IsActorComponent->GetOwner());
		}
	}
	
	const FString ObjectName = GetNameSafe(Object);
	if (bWithOwnerContext)
	{
		const FString OwnerName = GetNameSafe(Object->GetOuter());
		if (OwnerName != ObjectName && OwnerName != "None")
		{
			return PrefixName + ObjectName + " (" + OwnerName + ")"; 
		}
	}
	
	return PrefixName + ObjectName;
}

void FTBDebugLibrary::SortObjectList(TArray<UObject*>& ObjectList)
{
	if (ObjectList.IsEmpty())
	{
		return;
	}

	// Try to sort by name, if they are the same compare outer names until we can find something to compare. Otherwise, don't swap.
	ObjectList.Sort([](const UObject& First, const UObject& Second)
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

FGameplayTagContainer FTBDebugLibrary::GetAllGameplayChildTags(const FGameplayTag ParentTag, bool bRecursive)
{
	FGameplayTagContainer ChildTags;
	const UGameplayTagsManager& GameplayTagsManager = UGameplayTagsManager::Get();
	
	const TSharedPtr<FGameplayTagNode> TagNode = GameplayTagsManager.FindTagNode(ParentTag);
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