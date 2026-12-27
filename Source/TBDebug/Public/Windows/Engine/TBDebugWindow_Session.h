// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Widgets/TBDebugWidget_SearchBar.h"
#include "Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Session.generated.h"

class FNamedOnlineSession;
class FOnlineSession;
class FOnlineSessionSearch;
class IOnlineSession;
class IOnlineSubsystem;

/// @brief Shows the online sessions this machine is in, and finds, joins and creates them.
/// @note Needs the OnlineSubsystem and OnlineSubsystemUtils plugins.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Session : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Session();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowRemoved() override;
	virtual void TickWindow(float DeltaSeconds) override;
	/// End UTBDebugWindow Override

#if WITH_ONLINE_SUBSYSTEM
	/// @brief The result of the last request that was made in a tab, such as why a session could not be joined.
	struct FStatus
	{
		FString Text = "";
		bool bFailed = false;
	};

	/// @brief Draw the online subsystem, the local user and every session this machine is in.
	void DrawInfoTab(IOnlineSubsystem* InOnlineSubsystem, IOnlineSession& InSessions);

	/// @brief Draw a session this machine is in, with the players registered to it.
	void DrawNamedSession(IOnlineSubsystem* InOnlineSubsystem, IOnlineSession& InSessions, const FNamedOnlineSession& InSession);

	/// @brief Draw the sessions that were found, and the details of the selected one.
	void DrawSessionsTab(IOnlineSession& InSessions);

	/// @brief Draw the sessions tab's find button, options and search bar.
	void DrawSessionsMenuBar(IOnlineSession& InSessions);

	/// @brief Draw the table of sessions that were found.
	void DrawSessionsTable(IOnlineSession& InSessions, float InHeight);

	/// @brief Draw the settings of a new session and the button to create it.
	void DrawCreateTab(IOnlineSession& InSessions);

	/// @brief Draw the result of the last request that was made to the online subsystem.
	static void DrawStatus(const FStatus& InStatus);

	/// @brief Start looking for sessions with the options that are set.
	void FindSessions(IOnlineSession& InSessions);

	/// @brief Join a session that was found, then travel to its host.
	void JoinSession(IOnlineSession& InSessions, int32 InResultIndex);

	/// @brief Create a session from the settings in the create tab.
	void CreateSession(IOnlineSession& InSessions);

	/// @brief Leave the server by opening its level again on this machine, then create the session once it has loaded.
	void LeaveServerToCreate(IOnlineSession& InSessions);

	/// @brief Listen for the results of finding, joining, creating and destroying sessions.
	void BindSessionEvents(const TSharedPtr<IOnlineSession, ESPMode::ThreadSafe>& InSessions);

	/// @brief Stop listening to the session interface.
	void UnbindSessionEvents();

	/// @brief Get the names of the sessions this machine can be in.
	TArray<FName> GetSessionNames() const;

	/// @brief Returns true if this window was opened on a dedicated server, false otherwise.
	bool IsDedicatedServer() const;
#endif

private:

#if WITH_ONLINE_SUBSYSTEM
	/// Session interface the events are bound to.
	TWeakPtr<IOnlineSession, ESPMode::ThreadSafe> BoundSessionsWeak = nullptr;

	FDelegateHandle CreateHandle = FDelegateHandle();
	FDelegateHandle DestroyHandle = FDelegateHandle();
	FDelegateHandle FindHandle = FDelegateHandle();
	FDelegateHandle JoinHandle = FDelegateHandle();

	FStatus InfoStatus;
	FStatus SearchStatus;
	FStatus CreateStatus;

#pragma region Sessions

	/// The search that is running, or the results of the last one.
	TSharedPtr<FOnlineSessionSearch> SessionSearch = nullptr;

	FTBDebugWidget_SearchBar SessionSearchFilter;

	/// Index of the result shown under the table, INDEX_NONE for none.
	int32 SelectedResultIndex = INDEX_NONE;

	/// Share of the height given to the details of the selected session.
	float DetailsHeightRatio = 0.5f;

	int32 MaxSearchResults = 50;
	bool bSearchLAN = true;
	bool bSearchLobbies = false;
	bool bSearchDedicatedOnly = false;

#pragma endregion

#pragma region Create

	static constexpr int32 SessionNameLength = 64;

	/// Name the game knows the new session by, which is GameSession unless the game uses its own.
	ANSICHAR NewSessionName[SessionNameLength] = "GameSession";

	/// Name of the session this window asked for, until it has been created.
	FName CreatingSessionName = NAME_None;

	int32 MaxPlayers = 4;
	bool bCreateLAN = true;
	bool bAdvertise = true;
	bool bUsePresence = true;
	bool bAllowJoinInProgress = true;
	bool bAllowInvites = true;
	bool bListenServer = true;

	/// True while we are leaving a server to create the session.
	bool bCreateAfterLeaving = false;

#pragma endregion
#endif
};
