// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Actor.h"

#include <GameFramework/Actor.h>

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Actor::UTBDebugWindow_Actor()
{
	WindowSettings.WindowTitle = "Actor";
	WindowSettings.MenuTitle = "Actor";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Actor details panel";
	WindowSettings.WindowSize = FVector2D(600.0, 750.0);
	WindowSettings.bRegisterInMenuBar = true;
}

void UTBDebugWindow_Actor::OnWindowCreated()
{
	Super::OnWindowCreated();
	
	ActorSelector.SetObjectClassType(AActor::StaticClass());
	ActorSelector.OnObjectSelectedEvent.AddLambda([this] (UObject* LastObject, UObject* SelectedObject)
	{
		SetObject(SelectedObject, bReadObjectOnly);
	});
}

void UTBDebugWindow_Actor::DrawWindowContents()
{
	ActorSelector.Draw();

	AActor* const Actor = ActorSelector.GetSelectedActor();
	if (!IsValid(Actor))
	{
		ImGui::Text("Select an actor...");
		return;
	}
	
	DrawActorHierarchyPanel(Actor);
	DrawSearchBar();
	
	if (ImGui::BeginTabBar("##ActorTabBar"))
	{
		DrawWindowTabs();
		ImGui::EndTabBar();
	}
}

void UTBDebugWindow_Actor::DrawWindowTabs()
{
	Super::DrawWindowTabs();
	
	AActor* const CurrentActor = GetTypedObject<AActor>();
	if (!IsValid(CurrentActor))
	{
		return;
	}
	
	const UWorld* const ActorWorld = CurrentActor->GetWorld();
	if (IsValid(ActorWorld) && ActorWorld->GetNetMode() != NM_Standalone)
	{
		if (ImGui::BeginTabItem("Replication"))
		{
			if (ImGui::BeginChild("##ReplicationChildPanel", ImVec2()))
			{
				DrawReplicationTab(CurrentActor);
			}

			ImGui::EndChild();
			ImGui::EndTabItem();
		}
	}
}

UClass* UTBDebugWindow_Actor::GetObjectClassType() const
{
	return AActor::StaticClass();
}

void UTBDebugWindow_Actor::SetObject(UObject* InObject, bool bReadOnly)
{
	Super::SetObject(InObject, bReadOnly);
	ActorSelector.SetSelectedObject(InObject);
	SelectedObject = Object;
}

UObject* UTBDebugWindow_Actor::GetObject()
{
	return SelectedObject;
}

void UTBDebugWindow_Actor::DrawInfoTab()
{
	DrawInfoTab_Internal(SelectedObject);
}

void UTBDebugWindow_Actor::SetSelectedObject(UObject* InObject)
{
	SelectedObject = InObject;
	PropertyTable.SetObject(SelectedObject);
	ResetInfo();
}

void UTBDebugWindow_Actor::DrawActorHierarchyPanel(AActor* InActor)
{
	IMGUI_ID_SCOPE(InActor->GetUniqueID());

	const ImVec2 HierarchyDefaultSize = ImVec2(ImGui::GetContentRegionAvail().x, 150.0f);
	if (ImGui::BeginChild("##ActorHierarchy", HierarchyDefaultSize, ImGuiChildFlags_Borders | ImGuiChildFlags_ResizeY,
			ImGuiWindowFlags_AlwaysHorizontalScrollbar | ImGuiChildFlags_Borders))
	{
		ImGuiTreeNodeFlags NodeFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick
			| ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;

		ImGuiTreeNodeFlags ActorNodeFlags = NodeFlags;
		if (SelectedObject == InActor)
		{
			ActorNodeFlags |= ImGuiTreeNodeFlags_Selected;
		}
		
		if (ImGui::TreeNodeEx(TCHAR_TO_UTF8(*InActor->GetName()), ActorNodeFlags))
		{
			if (ImGui::IsItemClicked())
			{
				SetSelectedObject(InActor);
			}
			
			USceneComponent* const RootComponent = InActor->GetRootComponent();
			if (IsValid(RootComponent))
			{
				DrawActorHierarchyPanel_SceneComponent_Recursive(RootComponent);
			}

			ImGui::Separator();

			InActor->ForEachComponent(false,[this, NodeFlags] (UActorComponent* Component)
			{
				if (!IsValid(Component) || Component->IsA(USceneComponent::StaticClass()))
				{
					return;
				}
				
				ImGuiTreeNodeFlags ActorComponentNodeFlags = NodeFlags;
				ActorComponentNodeFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
				if (SelectedObject == Component)
				{
					ActorComponentNodeFlags |= ImGuiTreeNodeFlags_Selected;
				}
				
				ImGui::TreeNodeEx(TCHAR_TO_UTF8(*Component->GetName()), ActorComponentNodeFlags);
				if (ImGui::IsItemClicked())
				{
					SetSelectedObject(Component);
				}
			});

			ImGui::TreePop();
		}
	}

	ImGui::EndChild();
}

void UTBDebugWindow_Actor::DrawActorHierarchyPanel_SceneComponent_Recursive(USceneComponent* InRootComponent)
{
	if (!IsValid(InRootComponent))
	{
		return;
	}

	ImGuiTreeNodeFlags NodeFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick
		| ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;
	if (SelectedObject == InRootComponent)
	{
		NodeFlags |= ImGuiTreeNodeFlags_Selected;
	}

	const TArray<USceneComponent*>& AttachChildren = InRootComponent->GetAttachChildren();
	const bool bHasChildren = !AttachChildren.IsEmpty();
	if (!bHasChildren)
	{
		NodeFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
	}
	
	const bool bNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_UTF8(*InRootComponent->GetName()), NodeFlags);
	if (ImGui::IsItemClicked())
	{
		SetSelectedObject(InRootComponent);
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::Selectable("Open"))
		{
			FTBDebugLibrary::OpenObjectWindow(InRootComponent);
		}
		ImGui::HoveredTooltip("Open this object in a new window.");
		
		ImGui::EndPopup();
	}
	
	if (bNodeOpen && bHasChildren)
	{
		for (USceneComponent* const AttachChild : AttachChildren)
		{
			if (!IsValid(AttachChild))
			{
				continue;
			}
						
			DrawActorHierarchyPanel_SceneComponent_Recursive(AttachChild);
		}
		
		ImGui::TreePop();
	}
}

/// @brief Draw a labeled functions table for one kind of RPC, if there are any.
static void DrawRPCFunctions(const char* InLabel, AActor* InActor, const TArray<UFunction*>& InFunctions, bool bReadOnly)
{
	if (InFunctions.IsEmpty())
	{
		return;
	}

	IMGUI_ID_SCOPE(InLabel);
	ImGui::TextDisabled("%s", InLabel);
	FTBDebugWidgetLibrary::DrawFunctionsTable(InActor, InFunctions, true, bReadOnly);
}

void UTBDebugWindow_Actor::DrawReplicationTab(AActor* InActor)
{
	if (ImGui::BeginTable("##ReplicationSettingsTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable
			| ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_BordersInnerV))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.5f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.5f);

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Replicates");
		ImGui::TableNextColumn();
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadObjectOnly);
			bool bReplicates = InActor->GetIsReplicated();
			if (ImGui::Checkbox("##Replicates", &bReplicates))
			{
				InActor->SetReplicates(bReplicates);
			}
		}

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Replicate Movement");
		ImGui::TableNextColumn();
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadObjectOnly);
			bool bReplicateMovement = InActor->IsReplicatingMovement();
			if (ImGui::Checkbox("##ReplicateMovement", &bReplicateMovement))
			{
				InActor->SetReplicateMovement(bReplicateMovement);
			}
		}

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Local Role");
		ImGui::TableNextColumn();
		{
			IMGUI_ID_SCOPE("LocalRole");
			IMGUI_DISABLE_CONDITION_SCOPE(bReadObjectOnly);
			ENetRole LocalRole = InActor->GetLocalRole();
			ImGui::SetNextItemSpan();
			if (FTBDebugWidgetLibrary::DrawEnumComboBox(LocalRole))
			{
				InActor->SetRole(LocalRole);
			}
		}

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Remote Role");
		ImGui::TableNextColumn();
		{
			IMGUI_ID_SCOPE("RemoteRole");
			IMGUI_DISABLE_CONDITION_SCOPE(bReadObjectOnly);
			ENetRole RemoteRole = InActor->GetRemoteRole();
			ImGui::SetNextItemSpan();
			if (FTBDebugWidgetLibrary::DrawEnumComboBox(RemoteRole))
			{
				const bool bProxyRole = RemoteRole == ROLE_SimulatedProxy || RemoteRole == ROLE_AutonomousProxy;
				if (bProxyRole && InActor->GetIsReplicated())
				{
					InActor->SetAutonomousProxy(RemoteRole == ROLE_AutonomousProxy);
				}
			}
		}
		
		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Owner");
		ImGui::TableNextColumn();
		ImGui::TextAligned("%s", TCHAR_TO_UTF8(*GetNameSafe(InActor->GetOwner())));

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Net Owner");
		ImGui::TableNextColumn();
		ImGui::TextAligned("%s", TCHAR_TO_UTF8(*GetNameSafe(InActor->GetNetOwner())));

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Dormancy");
		ImGui::TableNextColumn();
		{
			IMGUI_ID_SCOPE("Dormancy");
			IMGUI_DISABLE_CONDITION_SCOPE(bReadObjectOnly);
			ENetDormancy Dormancy = InActor->NetDormancy.GetValue();
			ImGui::SetNextItemSpan();
			if (FTBDebugWidgetLibrary::DrawEnumComboBox(Dormancy))
			{
				InActor->SetNetDormancy(Dormancy);
			}
		}

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Update Frequency");
		ImGui::TableNextColumn();
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadObjectOnly);
			float UpdateFrequency = InActor->GetNetUpdateFrequency();
			ImGui::SetNextItemSpan();
			if (ImGui::DragFloat("##UpdateFrequency", &UpdateFrequency, 1.0f, 0.0f, 1000.0f, "%.1f (hz)"))
			{
				InActor->SetNetUpdateFrequency(UpdateFrequency);
			}
		}

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Net Priority");
		ImGui::TableNextColumn();
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadObjectOnly);
			ImGui::SetNextItemSpan();
			ImGui::DragFloat("##NetPriority", &InActor->NetPriority, 0.01f, 0.0f, 100.0f, "%.2f");
			ImGui::HoveredTooltip("Actors with a higher priority are sent first when a connection has no space for all of them.");
		}

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Cull Distance");
		ImGui::TableNextColumn();
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadObjectOnly);
			float CullDistance = FMath::Sqrt(InActor->GetNetCullDistanceSquared());
			ImGui::SetNextItemSpan();
			if (ImGui::DragFloat("##CullDistance", &CullDistance, 10.0f, 0.0f, FLT_MAX, "%.0f"))
			{
				InActor->SetNetCullDistanceSquared(FMath::Square(CullDistance));
			}
		}

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Always Relevant");
		ImGui::TableNextColumn();
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadObjectOnly);
			bool bAlwaysRelevant = InActor->bAlwaysRelevant;
			if (ImGui::Checkbox("##AlwaysRelevant", &bAlwaysRelevant))
			{
				InActor->bAlwaysRelevant = bAlwaysRelevant;
			}
		}

		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("Only Relevant To Owner");
		ImGui::TableNextColumn();
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadObjectOnly);
			bool bOnlyRelevantToOwner = InActor->bOnlyRelevantToOwner;
			if (ImGui::Checkbox("##OnlyRelevantToOwner", &bOnlyRelevantToOwner))
			{
				InActor->bOnlyRelevantToOwner = bOnlyRelevantToOwner;
			}
		}

		ImGui::EndTable();
	}

	TArray<const FProperty*> ReplicatedProperties;
	for (TFieldIterator<FProperty> PropertyIt(InActor->GetClass()); PropertyIt; ++PropertyIt)
	{
		if (PropertyIt->HasAnyPropertyFlags(CPF_Net))
		{
			ReplicatedProperties.Add(*PropertyIt);
		}
	}
	
	TArray<UFunction*> ServerRPCs;
	TArray<UFunction*> ClientRPCs;
	TArray<UFunction*> MulticastRPCs;
	for (TFieldIterator<UFunction> FunctionIt(InActor->GetClass()); FunctionIt; ++FunctionIt)
	{
		UFunction* const Function = *FunctionIt;
		if (Function->HasAnyFunctionFlags(FUNC_NetServer))
		{
			ServerRPCs.Add(Function);
		}
		else if (Function->HasAnyFunctionFlags(FUNC_NetClient))
		{
			ClientRPCs.Add(Function);
		}
		else if (Function->HasAnyFunctionFlags(FUNC_NetMulticast))
		{
			MulticastRPCs.Add(Function);
		}
	}
	
	if (!ReplicatedProperties.IsEmpty() || !ServerRPCs.IsEmpty() || !ClientRPCs.IsEmpty() || !MulticastRPCs.IsEmpty())
	{
		ImGui::Separator();
	}

	if (!ReplicatedProperties.IsEmpty() && ImGui::TreeNodeEx("Replicated Properties", ImGuiTreeNodeFlags_Framed))
	{
		IMGUI_UNINDENT_SCOPE();
		
		if (ImGui::BeginTable("##ReplicatedPropertiesTable", 3, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.33f);
			ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 0.33f);
			ImGui::TableSetupColumn("RepNotify", ImGuiTableColumnFlags_WidthStretch, 0.33f);
			ImGui::TableHeadersRow();

			for (const FProperty* const Property : ReplicatedProperties)
			{
				ImGui::TableNextRowFirstColumn();
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*Property->GetName()));

				ImGui::TableNextColumn();
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*Property->GetCPPType()));

				ImGui::TableNextColumn();
				if (Property->HasAnyPropertyFlags(CPF_RepNotify))
				{
					ImGui::TextUnformatted(TCHAR_TO_UTF8(*Property->RepNotifyFunc.ToString()));
				}
			}

			ImGui::EndTable();
		}

		ImGui::TreePop();
	}

	if (ServerRPCs.IsEmpty() && ClientRPCs.IsEmpty() && MulticastRPCs.IsEmpty())
	{
		return;
	}

	if (ImGui::TreeNodeEx("RPCs", ImGuiTreeNodeFlags_Framed))
	{
		IMGUI_UNINDENT_SCOPE();
		
		DrawRPCFunctions("Server", InActor, ServerRPCs, bReadObjectOnly);
		DrawRPCFunctions("Client", InActor, ClientRPCs, bReadObjectOnly);
		DrawRPCFunctions("Multicast", InActor, MulticastRPCs, bReadObjectOnly);

		ImGui::TreePop();
	}
}
