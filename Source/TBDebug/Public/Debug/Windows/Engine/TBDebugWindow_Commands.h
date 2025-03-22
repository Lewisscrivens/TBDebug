// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugWindow_Commands.generated.h"

struct IConsoleCommand;
class IConsoleVariable;

USTRUCT()
struct FTBDebugConsoleCommandData
{
	GENERATED_BODY()
	FString Tooltip = "";
	char Args[256] = "";
};

/// @brief Shows all registered commands of any type into a list.
/// These can be executed, added to favourites etc.
UCLASS(Config = DebugToolbox)
class TBDEBUG_API UTBDebugWindow_Commands : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Commands();

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Exec's command on client or server depending on the value of bServerExec.
	void ExecCommand(const FString& Command);
	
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

	FTBDebugWidget_SearchBar SearchFilter;
	bool bServerExec = false;
};