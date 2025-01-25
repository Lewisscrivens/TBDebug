// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Library/TBDebugLibrary.h"

#if WITH_EDITOR
#include <UnrealEd.h>
#endif

#include <Engine/Engine.h>
#include <Engine/World.h>
#include <Engine/GameInstance.h>
#include <Engine/GameViewportClient.h>
#include <GameplayTagsManager.h>

#include <ImGuiModule.h>
#include <ImGuiContext.h>

#include "Debug/TBDebugSubsystems.h"

UGameInstance* UTBDebugLibrary::GetGameInstance()
{
	if (GEngine && IsValid(GEngine->GameViewport))
	{
		return GEngine->GameViewport->GetGameInstance();
	}

	return nullptr;
}

UWorld* UTBDebugLibrary::GetWorld()
{
	if (GEngine)
	{
		return GEngine->GetCurrentPlayWorld();
	}

	return nullptr;
}

float UTBDebugLibrary::GetWorldTimeSeconds()
{
	const UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return 0.0f;
	}

	return CurrentWorld->GetTimeSeconds();
}

ULocalPlayer* UTBDebugLibrary::GetLocalPlayer()
{
	const UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return nullptr;
	}

	return CurrentWorld->GetFirstLocalPlayerFromController();
}

UPlayerInput* UTBDebugLibrary::GetPlayerInput()
{
	APlayerController* const PlayerController = GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return nullptr;
	}
	
	return PlayerController->PlayerInput;
}

APlayerController* UTBDebugLibrary::GetLocalPlayerController()
{
	const UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return nullptr;
	}

	return CurrentWorld->GetFirstPlayerController();
}

APawn* UTBDebugLibrary::GetLocalPawn()
{
	APlayerController* const PlayerController = GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return nullptr;
	}
	
	return PlayerController->GetPawn();
}

ATBDebugServerLiaison* UTBDebugLibrary::GetDebugServerLiaison()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}

	return DebugSubsystem->GetDebugServerLiaison();
}

UTBDebugThemeManager* UTBDebugLibrary::GetThemeManager()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}

	return DebugSubsystem->GetThemeManager();
}

UTBDebugWindowManager* UTBDebugLibrary::GetWindowManager()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}

	return DebugSubsystem->GetWindowManager();
}

UTBDebugLayoutManager* UTBDebugLibrary::GetLayoutManager()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}

	return DebugSubsystem->GetLayoutManager();
}

UTBDebugMenuBar* UTBDebugLibrary::GetMenuBar()
{
	UTBDebugSubsystem* const DebugSubsystem = UTBDebugSubsystem::GetMutable();
	if (!IsValid(DebugSubsystem))
	{
		return nullptr;
	}

	return DebugSubsystem->GetMenuBar();
}

TSharedPtr<SWidget> UTBDebugLibrary::GetMainViewportWidget()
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

void UTBDebugLibrary::TryFocusImGuiViewport()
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

void UTBDebugLibrary::TryFocusGameViewport()
{
	if (!FSlateApplication::IsInitialized())
	{
		return;
	}

	FSlateApplication& SlateApp = FSlateApplication::Get();
	SlateApp.SetUserFocusToGameViewport(0);
}

bool UTBDebugLibrary::IsStandalone()
{
	APlayerController* const PlayerController = GetLocalPlayerController();
	if (!IsValid(PlayerController))
	{
		return true;
	}

	return PlayerController->GetNetMode() == NM_Standalone;
}

void UTBDebugLibrary::FlushPlayerInput()
{
	UPlayerInput* const PlayerInput = GetPlayerInput();
	if (IsValid(PlayerInput))
	{
		PlayerInput->FlushPressedKeys();
	}
}

FString UTBDebugLibrary::GetObjectNameWithContext(const UObject* Object, bool bWithOwnerContext)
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

void UTBDebugLibrary::SortObjectList(TArray<UObject*>& ObjectList)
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

bool UTBDebugLibrary::IsGameViewportForegroundWindow()
{
	if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
	{
		return GEngine->GameViewport->Viewport->IsForegroundWindow();
	}

	return false;
}

TArray<FString> UTBDebugLibrary::GetAllGameplayTagStrings()
{
	const UGameplayTagsManager& Manager = UGameplayTagsManager::Get();
	TArray<TSharedPtr<FGameplayTagNode>> AllTagNodes;
	Manager.GetFilteredGameplayRootTags("", AllTagNodes);

	TArray<FString> AllTagStrings;
	GetTagStringRecursive_Internal(AllTagNodes,AllTagStrings);
	return AllTagStrings;
}

float UTBDebugLibrary::GetCurrentFrameRate()
{
	return 1.0f / FApp::GetDeltaTime();
}

bool UTBDebugLibrary::IsCollisionChannelValid(const ECollisionChannel Channel)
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

void UTBDebugLibrary::GetTagStringRecursive_Internal(const TArray<TSharedPtr<FGameplayTagNode>>& TagNodes, TArray<FString>& OutTagStrings)
{
	if (TagNodes.IsEmpty())
	{
		return;
	}
	
	for (const TSharedPtr<FGameplayTagNode>& TagNode : TagNodes)
	{
		if (!TagNode.IsValid())
		{
			continue;
		}

		OutTagStrings.Add(TagNode->GetCompleteTagString());
		GetTagStringRecursive_Internal(TagNode->GetChildTagNodes(), OutTagStrings);
	}
}