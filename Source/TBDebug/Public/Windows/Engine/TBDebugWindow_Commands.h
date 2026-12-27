// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/TBDebugWindow_Base.h"

#include "Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugWindow_Commands.generated.h"

class IConsoleVariable;

struct IConsoleCommand;

USTRUCT()
struct FTBDebugConsoleCommandData
{
	GENERATED_BODY()
	FString Tooltip = "";
	char Args[256] = "";
};

/// @brief Shows all registered commands of any type into a list.
/// These can be executed, added to favourites, etc.
UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugWindow_Commands : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Commands();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Exec's command on client or server depending on the value of bServerExec.
	void ExecCommand(const FString& Command);

protected:
	
	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void OnWindowRemoved() override;
	/// End UTBDebugWindow Override

	/// @brief Executed by the search bar when modified.
	void FilterLists();
	
private:

	/// @brief Draw command options and search bar in menu bar.
	void DrawMenuBar();
	
	/// @brief Draw the given console command keys from ConsoleCommands.
	/// @param InCommandKeys List of ConsoleCommands keys to draw.
	void DrawCommandList(const TArray<FString>& InCommandKeys);
	
	/// @brief Draw the given console variable keys from ConsoleCommands.
	/// @param InVariableKeys List of ConsoleVariables keys to draw.
	void DrawVariableList(const TArray<FString>& InVariableKeys);

protected:

	/// Saved favourite command's config.
	UPROPERTY(Config)
	TArray<FString> FavouriteCommands;

	/// Saved favourite variables config.
	UPROPERTY(Config)
	TArray<FString> FavouriteVariables;
	
	TMap<FString, FTBDebugConsoleCommandData> ConsoleCommands;
	TMap<FString, IConsoleVariable*> ConsoleVariables;
	TArray<FString> FilteredConsoleCommandKeys;
	TArray<FString> FilteredConsoleVariableKeys;

	FTBDebugWidget_SearchBar SearchFilter;
	FString SearchString;
	bool bServerExec = false;
};
