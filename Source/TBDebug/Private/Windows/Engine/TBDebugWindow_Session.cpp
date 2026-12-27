// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Session.h"

#if WITH_ONLINE_SUBSYSTEM
#include <Engine/GameInstance.h>
#include <Engine/World.h>
#include <GameFramework/GameModeBase.h>
#include <GameFramework/GameStateBase.h>
#include <GameFramework/PlayerController.h>
#include <GameFramework/PlayerState.h>
#include <Interfaces/OnlineIdentityInterface.h>
#include <Interfaces/OnlineSessionInterface.h>
#include <Interfaces/VoiceInterface.h>
#include <Kismet/GameplayStatics.h>
#include <Online/OnlineSessionNames.h>
#include <OnlineSessionSettings.h>
#include <OnlineSubsystem.h>
#include <OnlineSubsystemUtils.h>
#endif

#include "Library/TBDebugLibrary.h"
#include "Utils/TBDebugUtils.h"

UTBDebugWindow_Session::UTBDebugWindow_Session()
{
	WindowSettings.WindowTitle = "Session";
	WindowSettings.MenuTitle = "Session";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Online sessions this machine is in, with finding, joining and creating them";
	WindowSettings.WindowSize = FVector2D(650.0, 350.0);
	WindowSettings.bAllowMultipleInstances = false;
#if !WITH_ONLINE_SUBSYSTEM
	WindowSettings.bRegisterInMenuBar = false;
#endif
}

void UTBDebugWindow_Session::DrawWindowContents()
{
#if WITH_ONLINE_SUBSYSTEM
	const UWorld* const CurrentWorld = GetWorld();
	IOnlineSubsystem* const OnlineSubsystem = IsValid(CurrentWorld) ? Online::GetSubsystem(CurrentWorld) : nullptr;
	if (!OnlineSubsystem)
	{
		ImGui::TextDisabled("No online subsystem. Set DefaultPlatformService under [OnlineSubsystem] in DefaultEngine.ini, to Null for LAN.");
		return;
	}

	const IOnlineSessionPtr Sessions = OnlineSubsystem->GetSessionInterface();
	if (!Sessions.IsValid())
	{
		ImGui::TextDisabled("The %s online subsystem has no sessions.", TCHAR_TO_UTF8(*OnlineSubsystem->GetSubsystemName().ToString()));
		return;
	}

	BindSessionEvents(Sessions);

	if (!ImGui::BeginTabBar("##SessionTabBar"))
	{
		return;
	}

	if (ImGui::BeginTabItem("Info"))
	{
		if (ImGui::BeginChild("##InfoChild"))
		{
			DrawInfoTab(OnlineSubsystem, *Sessions);
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Sessions"))
	{
		if (ImGui::BeginChild("##SessionsChild", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar))
		{
			DrawSessionsTab(*Sessions);
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Create"))
	{
		if (ImGui::BeginChild("##CreateChild"))
		{
			DrawCreateTab(*Sessions);
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	ImGui::EndTabBar();
#else
	ImGui::TextDisabled("Needs the OnlineSubsystem and OnlineSubsystemUtils plugins.");
#endif
}

void UTBDebugWindow_Session::OnWindowRemoved()
{
#if WITH_ONLINE_SUBSYSTEM
	UnbindSessionEvents();
#endif

	Super::OnWindowRemoved();
}

void UTBDebugWindow_Session::TickWindow(float DeltaSeconds)
{
	Super::TickWindow(DeltaSeconds);

#if WITH_ONLINE_SUBSYSTEM
	if (!bCreateAfterLeaving)
	{
		return;
	}

	// Wait for the level to load, and for the session we left to be gone.
	const UWorld* const CurrentWorld = GetWorld();
	const TSharedPtr<IOnlineSession, ESPMode::ThreadSafe> Sessions = BoundSessionsWeak.Pin();
	const bool bLeft = IsValid(CurrentWorld) && CurrentWorld->HasBegunPlay() && FTBDebugLibrary::GetNetMode() != NM_Client;
	if (bLeft && Sessions.IsValid() && !Sessions->GetNamedSession(FName(UTF8_TO_TCHAR(NewSessionName))))
	{
		bCreateAfterLeaving = false;
		CreateSession(*Sessions);
	}
#endif
}

#if WITH_ONLINE_SUBSYSTEM
/// The local user that finds, joins and creates sessions.
static constexpr int32 LocalUserNum = 0;

static void DrawSessionRow(const char* InLabel, const FString& InValue)
{
	ImGui::TableNextRowFirstColumn();
	ImGui::TextAligned("%s", InLabel);
	ImGui::TableNextColumn();
	ImGui::TextAligned("%s", TCHAR_TO_UTF8(*InValue));
}

static void DrawSessionFlagRow(const char* InLabel, bool bInValue)
{
	DrawSessionRow(InLabel, bInValue ? FString("Yes") : FString("No"));
}

static bool BeginSessionTable(const char* InID)
{
	if (!ImGui::BeginTable(InID, 2, FTBDebugUtils::DebugTableFlags))
	{
		return false;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);
	return true;
}

static FString GetPlayerCountText(const FOnlineSession& InSession)
{
	const int32 NumSlots = InSession.SessionSettings.NumPublicConnections + InSession.SessionSettings.NumPrivateConnections;
	const int32 NumOpenSlots = InSession.NumOpenPublicConnections + InSession.NumOpenPrivateConnections;
	return FString::Printf(TEXT("%d / %d"), NumSlots - NumOpenSlots, NumSlots);
}

static FString GetSessionSetting(const FOnlineSession& InSession, FName InSettingName)
{
	const FOnlineSessionSetting* const Setting = InSession.SessionSettings.Settings.Find(InSettingName);
	return Setting ? Setting->Data.ToString() : "";
}

/// @brief Draw the rows of everything that is set on a session.
static void DrawSessionDetailRows(const FOnlineSession& InSession)
{
	const FOnlineSessionSettings& Settings = InSession.SessionSettings;
	DrawSessionRow("Session ID", InSession.GetSessionIdStr());
	DrawSessionRow("Owner", InSession.OwningUserName);
	DrawSessionRow("Players", GetPlayerCountText(InSession));
	if (Settings.NumPrivateConnections > 0)
	{
		DrawSessionRow("Private Slots", FString::Printf(TEXT("%d open of %d"), InSession.NumOpenPrivateConnections, Settings.NumPrivateConnections));
	}

	DrawSessionFlagRow("Dedicated Server", Settings.bIsDedicated);
	DrawSessionFlagRow("LAN", Settings.bIsLANMatch);
	DrawSessionFlagRow("Advertised", Settings.bShouldAdvertise);
	DrawSessionFlagRow("Join In Progress", Settings.bAllowJoinInProgress);
	DrawSessionFlagRow("Presence", Settings.bUsesPresence);
	DrawSessionFlagRow("Invites", Settings.bAllowInvites);
	DrawSessionFlagRow("Anti Cheat", Settings.bAntiCheatProtected);
	DrawSessionRow("Build ID", FString::FromInt(Settings.BuildUniqueId));

	for (const TPair<FName, FOnlineSessionSetting>& Setting : Settings.Settings)
	{
		DrawSessionRow(TCHAR_TO_UTF8(*Setting.Key.ToString()), Setting.Value.Data.ToString());
	}
}

void UTBDebugWindow_Session::DrawInfoTab(IOnlineSubsystem* InOnlineSubsystem, IOnlineSession& InSessions)
{
	DrawStatus(InfoStatus);

	const TArray<FName> SessionNames = GetSessionNames();
	if (BeginSessionTable("##SubsystemTable"))
	{
		DrawSessionRow("Subsystem", InOnlineSubsystem->GetSubsystemName().ToString());
		DrawSessionRow("Instance", InOnlineSubsystem->GetInstanceName().ToString());
		if (!InOnlineSubsystem->GetAppId().IsEmpty())
		{
			DrawSessionRow("App ID", InOnlineSubsystem->GetAppId());
		}

		// Dedicated servers don't have a user.
		const IOnlineIdentityPtr Identity = InOnlineSubsystem->GetIdentityInterface();
		if (Identity.IsValid() && !IsDedicatedServer())
		{
			const FUniqueNetIdPtr UserID = Identity->GetUniquePlayerId(LocalUserNum);
			DrawSessionRow("Login Status", ELoginStatus::ToString(Identity->GetLoginStatus(LocalUserNum)));
			DrawSessionRow("Nickname", Identity->GetPlayerNickname(LocalUserNum));
			DrawSessionRow("User ID", UserID.IsValid() ? UserID->ToString() : FString("None"));
		}

		const IOnlineVoicePtr Voice = InOnlineSubsystem->GetVoiceInterface();
		DrawSessionRow("Voice", Voice.IsValid() ? FString::Printf(TEXT("%d local talkers"), Voice->GetNumLocalTalkers()) : FString("None"));
		if (Voice.IsValid())
		{
			ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*Voice->GetVoiceDebugState()));
		}

		DrawSessionRow("Connection Type", ToString(FTBDebugLibrary::GetNetMode()));

		FString ActiveSessionID = "None";
		for (const FName& SessionName : SessionNames)
		{
			const FNamedOnlineSession* const Session = InSessions.GetNamedSession(SessionName);
			if (Session)
			{
				ActiveSessionID = Session->GetSessionIdStr();
				break;
			}
		}

		DrawSessionRow("Active Session ID", ActiveSessionID);

		ImGui::EndTable();
	}

	for (const FName& SessionName : SessionNames)
	{
		const FNamedOnlineSession* const Session = InSessions.GetNamedSession(SessionName);
		if (Session)
		{
			DrawNamedSession(InOnlineSubsystem, InSessions, *Session);
		}
	}
}

void UTBDebugWindow_Session::DrawNamedSession(IOnlineSubsystem* InOnlineSubsystem, IOnlineSession& InSessions, const FNamedOnlineSession& InSession)
{
	// Copy the name, as destroying the session frees it.
	const FName SessionName = InSession.SessionName;
	IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*SessionName.ToString()));

	ImGui::SeparatorText(TCHAR_TO_UTF8(*SessionName.ToString()));

	if (BeginSessionTable("##SessionTable"))
	{
		DrawSessionRow("State", EOnlineSessionState::ToString(InSession.SessionState));
		DrawSessionFlagRow("Hosting", InSession.bHosting);

		// Only get this when it's used, as subsystems without it log a warning every time.
		if (InSession.SessionSettings.bUseLobbiesVoiceChatIfAvailable)
		{
			DrawSessionRow("Voice Chat Room", InSessions.GetVoiceChatRoomName(LocalUserNum, SessionName));
		}

		DrawSessionDetailRows(InSession);

		ImGui::EndTable();
	}

	const IOnlineIdentityPtr Identity = InOnlineSubsystem->GetIdentityInterface();
	const IOnlineVoicePtr Voice = InOnlineSubsystem->GetVoiceInterface();
	if (!InSession.RegisteredPlayers.IsEmpty() && ImGui::BeginTable("##PlayersTable", 3, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame |
		ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg))
	{
		ImGui::TableSetupColumn("Registered Player", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthStretch, 0.5f);
		ImGui::TableSetupColumn("Voice", ImGuiTableColumnFlags_WidthStretch, 0.2f);
		ImGui::TableHeadersRow();

		for (const FUniqueNetIdRef& PlayerID : InSession.RegisteredPlayers)
		{
			const FString Nickname = Identity.IsValid() ? Identity->GetPlayerNickname(*PlayerID) : "";
			ImGui::TableNextRowFirstColumn();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(Nickname.IsEmpty() ? TEXT("Unknown") : *Nickname));

			ImGui::TableNextColumn();
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*PlayerID->ToString()));

			ImGui::TableNextColumn();
			if (!Voice.IsValid())
			{
				ImGui::TextDisabled("None");
			}
			else if (Voice->IsMuted(LocalUserNum, *PlayerID))
			{
				ImGui::TextUnformatted("Muted");
			}
			else
			{
				ImGui::TextUnformatted(Voice->IsRemotePlayerTalking(*PlayerID) ? "Talking" : "Quiet");
			}
		}

		ImGui::EndTable();
	}

	const EOnlineSessionState::Type SessionState = InSession.SessionState;
	const bool bHosting = InSession.bHosting;
	const bool bCanStart = SessionState == EOnlineSessionState::Pending || SessionState == EOnlineSessionState::Ended;
	if (bHosting && bCanStart)
	{
		if (ImGui::Button("Start"))
		{
			InSessions.StartSession(SessionName);
		}

		ImGui::HoveredTooltip("Mark the match as started. Sessions that do not allow join in progress can no longer be joined.");
		ImGui::SameLine();
	}
	else if (bHosting && SessionState == EOnlineSessionState::InProgress)
	{
		if (ImGui::Button("End"))
		{
			InSessions.EndSession(SessionName);
		}

		ImGui::HoveredTooltip("Mark the match as ended.");
		ImGui::SameLine();
	}

	if (ImGui::Button(bHosting ? "Destroy###Destroy" : "Leave###Destroy"))
	{
		InSessions.DestroySession(SessionName);
	}

	ImGui::HoveredTooltip("%s", bHosting ? "Remove the session. Players that are connected stay connected." : "Leave the session. This does not disconnect from the server.");
}

void UTBDebugWindow_Session::DrawSessionsTab(IOnlineSession& InSessions)
{
	DrawSessionsMenuBar(InSessions);
	DrawStatus(SearchStatus);

	const bool bDrawDetails = SessionSearch.IsValid() && SessionSearch->SearchResults.IsValidIndex(SelectedResultIndex);
	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	const float DetailsHeight = bDrawDetails ? AvailableHeight * DetailsHeightRatio : 0.0f;
	DrawSessionsTable(InSessions, AvailableHeight - DetailsHeight);
	if (!bDrawDetails)
	{
		return;
	}

	ImGui::VerticalSplitter("##SessionDetailsSplitter", AvailableHeight, DetailsHeightRatio);

	// Check this again, as joining from the table's menu can clear the selection.
	const bool bSelected = SessionSearch->SearchResults.IsValidIndex(SelectedResultIndex);
	if (ImGui::BeginChild("##SessionDetails") && bSelected && BeginSessionTable("##SessionDetailsTable"))
	{
		DrawSessionDetailRows(SessionSearch->SearchResults[SelectedResultIndex].Session);
		ImGui::EndTable();
	}

	ImGui::EndChild();
}

void UTBDebugWindow_Session::DrawSessionsMenuBar(IOnlineSession& InSessions)
{
	if (!ImGui::BeginMenuBar())
	{
		return;
	}

	const bool bSearching = SessionSearch.IsValid() && SessionSearch->SearchState == EOnlineAsyncTaskState::InProgress;
	if (ImGui::MenuItem(bSearching ? ICON_FA_SQUARE "###FindSessions" : ICON_FA_ARROWS_ROTATE "###FindSessions"))
	{
		if (bSearching)
		{
			InSessions.CancelFindSessions();
			SessionSearch->SearchState = EOnlineAsyncTaskState::Failed;
			SearchStatus = { "Stopped looking for sessions.", false };
		}
		else
		{
			FindSessions(InSessions);
		}
	}

	ImGui::HoveredTooltip("%s", bSearching ? "Stop" : "Find sessions");

	if (ImGui::BeginMenu("Options"))
	{
		if (ImGui::BeginTable("##FindOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);

			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Max Results");
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(100.0f);
			ImGui::DragInt("##MaxSearchResults", &MaxSearchResults, 0.5f, 1, 10000, "%d", ImGuiSliderFlags_AlwaysClamp);

			ImGui::EndTable();
		}

		ImGui::AlignTextToFramePadding();
		ImGui::MenuItem("LAN", nullptr, &bSearchLAN);
		ImGui::HoveredTooltip("Look for sessions on the local network instead of online.");

		if (!bSearchLAN)
		{
			ImGui::AlignTextToFramePadding();
			ImGui::MenuItem("Lobbies", nullptr, &bSearchLobbies);
			ImGui::HoveredTooltip("Look for lobbies. Steam keeps sessions that were made with presence there.");

			ImGui::AlignTextToFramePadding();
			ImGui::MenuItem("Dedicated Only", nullptr, &bSearchDedicatedOnly);
			ImGui::HoveredTooltip("Only look for dedicated servers.");
		}

		ImGui::EndMenu();
	}

	ImGui::SetNextItemSpan();
	SessionSearchFilter.Draw();

	ImGui::EndMenuBar();
}

void UTBDebugWindow_Session::DrawSessionsTable(IOnlineSession& InSessions, float InHeight)
{
	if (!ImGui::BeginTable("##SessionsTable", 9, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable | ImGuiTableFlags_ScrollY, ImVec2(0.0f, InHeight)))
	{
		return;
	}

	ImGui::TableSetupColumn("Host", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide, 0.3f);
	ImGui::TableSetupColumn("Map", ImGuiTableColumnFlags_WidthStretch, 0.2f);
	ImGui::TableSetupColumn("Game Mode", ImGuiTableColumnFlags_WidthStretch, 0.2f);
	ImGui::TableSetupColumn("Players", ImGuiTableColumnFlags_WidthStretch, 0.1f);
	ImGui::TableSetupColumn("Ping", ImGuiTableColumnFlags_WidthStretch, 0.1f);
	ImGui::TableSetupColumn("Dedicated", ImGuiTableColumnFlags_WidthStretch, 0.1f);
	ImGui::TableSetupColumn("LAN", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultHide, 0.08f);
	ImGui::TableSetupColumn("Build ID", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultHide, 0.12f);
	ImGui::TableSetupColumn("Session ID", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultHide, 0.3f);

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableHeadersRow();

	const FString SearchString = SessionSearchFilter.ToString();
	const int32 NumResults = SessionSearch.IsValid() ? SessionSearch->SearchResults.Num() : 0;
	int32 JoinIndex = INDEX_NONE;
	for (int32 ResultIdx = 0; ResultIdx < NumResults; ++ResultIdx)
	{
		const FOnlineSessionSearchResult& Result = SessionSearch->SearchResults[ResultIdx];
		const FOnlineSession& Session = Result.Session;
		const FString MapName = GetSessionSetting(Session, SETTING_MAPNAME);
		const FString GameMode = GetSessionSetting(Session, SETTING_GAMEMODE);
		if (!SearchString.IsEmpty() && !Session.OwningUserName.Contains(SearchString) && !MapName.Contains(SearchString) && !GameMode.Contains(SearchString))
		{
			continue;
		}

		IMGUI_ID_SCOPE(ResultIdx);

		ImGui::TableNextRowFirstColumn();

		const bool bSelected = SelectedResultIndex == ResultIdx;
		if (ImGui::Selectable("##SessionSelectable", bSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap))
		{
			SelectedResultIndex = bSelected ? INDEX_NONE : ResultIdx;
		}

		if (ImGui::BeginPopupContextItem("##SessionMenu"))
		{
			// Dedicated servers can't join another server.
			if (!IsDedicatedServer() && ImGui::MenuItem("Join"))
			{
				JoinIndex = ResultIdx;
			}

			if (ImGui::MenuItem("Copy Session ID"))
			{
				ImGui::SetClipboardText(TCHAR_TO_UTF8(*Session.GetSessionIdStr()));
			}

			FString Address = "";
			if (InSessions.GetResolvedConnectString(Result, NAME_GamePort, Address) && ImGui::MenuItem("Copy Address"))
			{
				ImGui::SetClipboardText(TCHAR_TO_UTF8(*Address));
			}

			ImGui::EndPopup();
		}

		ImGui::SameLine();
		ImGui::TextUnformatted(TCHAR_TO_UTF8(*Session.OwningUserName));

		if (ImGui::TableNextColumn())
		{
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*MapName));
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*GameMode));
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*GetPlayerCountText(Session)));
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%d ms", Result.PingInMs);
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::TextUnformatted(Session.SessionSettings.bIsDedicated ? "Yes" : "No");
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::TextUnformatted(Session.SessionSettings.bIsLANMatch ? "Yes" : "No");
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::Text("%d", Session.SessionSettings.BuildUniqueId);
		}

		if (ImGui::TableNextColumn())
		{
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*Session.GetSessionIdStr()));
		}
	}

	ImGui::EndTable();

	if (JoinIndex != INDEX_NONE)
	{
		JoinSession(InSessions, JoinIndex);
	}
}

void UTBDebugWindow_Session::DrawCreateTab(IOnlineSession& InSessions)
{
	DrawStatus(CreateStatus);

	const ENetMode NetMode = FTBDebugLibrary::GetNetMode();
	const bool bClient = NetMode == NM_Client;
	const bool bDedicatedServer = IsDedicatedServer();
	if (BeginSessionTable("##CreateTable"))
	{
		auto BeginRow = [] (const char* InLabel)
		{
			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("%s", InLabel);
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
		};

		auto DrawCheckboxRow = [&BeginRow] (const char* InLabel, const char* InID, bool& bOutValue, const char* InTooltip)
		{
			BeginRow(InLabel);
			ImGui::Checkbox(InID, &bOutValue);
			ImGui::HoveredTooltip("%s", InTooltip);
		};

		BeginRow("Name");
		ImGui::InputText("##SessionName", NewSessionName, SessionNameLength);
		ImGui::HoveredTooltip("The name the game knows the session by. Unreal uses GameSession unless the game picks its own.");

		BeginRow("Max Players");
		ImGui::DragInt("##MaxPlayers", &MaxPlayers, 0.1f, 1, 1000, "%d", ImGuiSliderFlags_AlwaysClamp);

		DrawCheckboxRow("LAN", "##LAN", bCreateLAN, "Only players on the local network can find it.");
		DrawCheckboxRow("Advertise", "##Advertise", bAdvertise, "Other players can find it.");
		DrawCheckboxRow("Join In Progress", "##JoinInProgress", bAllowJoinInProgress, "Players can join after the match has started.");

		// Dedicated servers always listen, and they have no user for presence or invites.
		if (!bDedicatedServer)
		{
			DrawCheckboxRow("Presence", "##Presence", bUsePresence, "Friends can see it and join through you. Steam makes it a lobby.");
			DrawCheckboxRow("Invites", "##Invites", bAllowInvites, "Players can invite their friends.");
		}

		if (NetMode == NM_Standalone || bClient)
		{
			DrawCheckboxRow("Listen Server", "##ListenServer", bListenServer, "Start listening in the current level, so players that join have a server to connect to.");
		}

		ImGui::EndTable();
	}

	// If we are on a client, we leave the current session along with the server.
	const bool bExists = !bClient && InSessions.GetNamedSession(FName(UTF8_TO_TCHAR(NewSessionName))) != nullptr;
	if (bExists)
	{
		ImGui::TextDisabled("%s already exists. Destroy it in the Info tab to create it again.", NewSessionName);
	}

	IMGUI_DISABLE_CONDITION_SCOPE(bExists || bCreateAfterLeaving || FCStringAnsi::Strlen(NewSessionName) == 0);
	if (ImGui::Button(bClient ? "Leave Server And Create Session###CreateSession" : "Create Session###CreateSession", ImVec2(ImGui::GetContentRegionAvail().x, 0.0f)))
	{
		if (bClient)
		{
			LeaveServerToCreate(InSessions);
		}
		else
		{
			CreateSession(InSessions);
		}
	}
}

void UTBDebugWindow_Session::DrawStatus(const FStatus& InStatus)
{
	if (!InStatus.Text.IsEmpty())
	{
		const FColor StatusColor = InStatus.bFailed ? FColor(255, 90, 90) : FColor(90, 210, 110);
		ImGui::TextColored(ImGui::ToImVec4(StatusColor), "%s", TCHAR_TO_UTF8(*InStatus.Text));
	}
}

void UTBDebugWindow_Session::FindSessions(IOnlineSession& InSessions)
{
	SelectedResultIndex = INDEX_NONE;
	SessionSearch = MakeShared<FOnlineSessionSearch>();
	SessionSearch->MaxSearchResults = MaxSearchResults;
	SessionSearch->bIsLanQuery = bSearchLAN;
	if (!bSearchLAN)
	{
		SessionSearch->QuerySettings.Set(SEARCH_LOBBIES, bSearchLobbies, EOnlineComparisonOp::Equals);
		if (bSearchDedicatedOnly)
		{
			SessionSearch->QuerySettings.Set(SEARCH_DEDICATED_ONLY, true, EOnlineComparisonOp::Equals);
		}
	}

	SearchStatus = { "Looking for sessions...", false };
	if (!InSessions.FindSessions(LocalUserNum, SessionSearch.ToSharedRef()))
	{
		SearchStatus = { "The search could not start. The log has the reason.", true };
	}
}

void UTBDebugWindow_Session::JoinSession(IOnlineSession& InSessions, int32 InResultIndex)
{
	if (InSessions.GetNamedSession(NAME_GameSession))
	{
		SearchStatus = { "Already in a session. Leave it in the Info tab first.", true };
		return;
	}

	SearchStatus = { "Joining...", false };

	// Copy the result, as the search can be replaced while joining.
	const FOnlineSessionSearchResult Result = SessionSearch->SearchResults[InResultIndex];
	if (!InSessions.JoinSession(LocalUserNum, NAME_GameSession, Result))
	{
		SearchStatus = { "The session could not be joined. The log has the reason.", true };
	}
}

void UTBDebugWindow_Session::CreateSession(IOnlineSession& InSessions)
{
	UWorld* const CurrentWorld = GetWorld();
	const FName SessionName = FName(UTF8_TO_TCHAR(NewSessionName));
	const bool bDedicatedServer = IsDedicatedServer();

	// Start listening before creating the session, as it stores the port that players connect to.
	UGameInstance* const GameInstance = CurrentWorld->GetGameInstance();
	const bool bShouldListen = bListenServer && FTBDebugLibrary::GetNetMode() == NM_Standalone;
	if (bShouldListen && (!IsValid(GameInstance) || !GameInstance->EnableListenServer(true)))
	{
		CreateStatus = { "The listen server could not start. The log has the reason.", true };
		return;
	}

	FOnlineSessionSettings Settings;
	Settings.NumPublicConnections = MaxPlayers;
	Settings.bIsLANMatch = bCreateLAN;
	Settings.bShouldAdvertise = bAdvertise;
	Settings.bAllowJoinInProgress = bAllowJoinInProgress;
	Settings.bIsDedicated = bDedicatedServer;
	Settings.bUsesPresence = bUsePresence && !bDedicatedServer;
	Settings.bAllowJoinViaPresence = Settings.bUsesPresence;
	Settings.bUseLobbiesIfAvailable = Settings.bUsesPresence;
	Settings.bAllowInvites = bAllowInvites && !bDedicatedServer;
	Settings.Set(SETTING_MAPNAME, UWorld::RemovePIEPrefix(CurrentWorld->GetMapName()), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);

	const AGameModeBase* const GameMode = CurrentWorld->GetAuthGameMode();
	if (IsValid(GameMode))
	{
		Settings.Set(SETTING_GAMEMODE, GameMode->GetClass()->GetName(), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	}

	CreatingSessionName = SessionName;
	CreateStatus = { FString::Printf(TEXT("Creating %s..."), *SessionName.ToString()), false };
	if (!InSessions.CreateSession(LocalUserNum, SessionName, Settings))
	{
		CreateStatus = { FString::Printf(TEXT("%s could not be created. The log has the reason."), *SessionName.ToString()), true };
	}
}

void UTBDebugWindow_Session::LeaveServerToCreate(IOnlineSession& InSessions)
{
	TArray<FName> JoinedSessionNames = { NAME_GameSession };
	JoinedSessionNames.AddUnique(FName(UTF8_TO_TCHAR(NewSessionName)));
	for (const FName& SessionName : JoinedSessionNames)
	{
		if (InSessions.GetNamedSession(SessionName))
		{
			InSessions.DestroySession(SessionName);
		}
	}

	CreateStatus = { "Leaving the server...", false };
	bCreateAfterLeaving = true;

	const UWorld* const CurrentWorld = GetWorld();
	const FString LevelPath = UWorld::RemovePIEPrefix(CurrentWorld->GetOutermost()->GetName());
	UGameplayStatics::OpenLevel(CurrentWorld, FName(*LevelPath), true, bListenServer ? FString("listen") : FString());
}

void UTBDebugWindow_Session::BindSessionEvents(const TSharedPtr<IOnlineSession, ESPMode::ThreadSafe>& InSessions)
{
	if (BoundSessionsWeak == InSessions)
	{
		return;
	}

	UnbindSessionEvents();
	BoundSessionsWeak = InSessions;

	CreateHandle = InSessions->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateWeakLambda(this, [this] (FName InSessionName, bool bSuccessful)
	{
		CreateStatus = { FString::Printf(TEXT("%s %s"), *InSessionName.ToString(), bSuccessful ? TEXT("was created.") : TEXT("could not be created.")), !bSuccessful };

		// Players are registered when they log in, so add the ones that are already playing here.
		const UWorld* const CurrentWorld = GetWorld();
		const AGameStateBase* const GameState = IsValid(CurrentWorld) ? CurrentWorld->GetGameState() : nullptr;
		if (bSuccessful && InSessionName == CreatingSessionName && IsValid(GameState))
		{
			for (APlayerState* const PlayerState : GameState->PlayerArray)
			{
				if (IsValid(PlayerState))
				{
					PlayerState->RegisterPlayerWithSession(false);
				}
			}
		}

		CreatingSessionName = NAME_None;
	}));

	DestroyHandle = InSessions->AddOnDestroySessionCompleteDelegate_Handle(FOnDestroySessionCompleteDelegate::CreateWeakLambda(this, [this] (FName InSessionName, bool bSuccessful)
	{
		InfoStatus = { FString::Printf(TEXT("%s %s"), *InSessionName.ToString(), bSuccessful ? TEXT("was removed.") : TEXT("could not be removed.")), !bSuccessful };
	}));

	FindHandle = InSessions->AddOnFindSessionsCompleteDelegate_Handle(FOnFindSessionsCompleteDelegate::CreateWeakLambda(this, [this] (bool bSuccessful)
	{
		if (SessionSearch.IsValid())
		{
			SearchStatus = { bSuccessful ? FString::Printf(TEXT("%d found."), SessionSearch->SearchResults.Num()) : FString("The search failed."), !bSuccessful };
		}
	}));

	JoinHandle = InSessions->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateWeakLambda(this, [this] (FName InSessionName, EOnJoinSessionCompleteResult::Type InResult)
	{
		const TSharedPtr<IOnlineSession, ESPMode::ThreadSafe> Sessions = BoundSessionsWeak.Pin();
		APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
		FString Address = "";
		if (InResult != EOnJoinSessionCompleteResult::Success)
		{
			SearchStatus = { FString::Printf(TEXT("%s could not be joined: %s."), *InSessionName.ToString(), LexToString(InResult)), true };
		}
		else if (!Sessions.IsValid() || !Sessions->GetResolvedConnectString(InSessionName, Address) || !IsValid(PlayerController))
		{
			SearchStatus = { FString::Printf(TEXT("%s was joined, but it has no address to connect to."), *InSessionName.ToString()), true };
		}
		else
		{
			SearchStatus = { FString::Printf(TEXT("%s was joined. Connecting to %s."), *InSessionName.ToString(), *Address), false };
			PlayerController->ClientTravel(Address, TRAVEL_Absolute);
		}
	}));
}

void UTBDebugWindow_Session::UnbindSessionEvents()
{
	const TSharedPtr<IOnlineSession, ESPMode::ThreadSafe> Sessions = BoundSessionsWeak.Pin();
	if (Sessions.IsValid())
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
		Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
		Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
	}

	BoundSessionsWeak = nullptr;
}

TArray<FName> UTBDebugWindow_Session::GetSessionNames() const
{
	TArray<FName> SessionNames = { NAME_GameSession, NAME_PartySession };
	if (FCStringAnsi::Strlen(NewSessionName) > 0)
	{
		SessionNames.AddUnique(FName(UTF8_TO_TCHAR(NewSessionName)));
	}

	return SessionNames;
}

bool UTBDebugWindow_Session::IsDedicatedServer() const
{
	return FTBDebugLibrary::GetNetMode() == NM_DedicatedServer;
}
#endif
