// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Widgets/TBDebugSearchBar.h"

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

/// @brief Debug Window that renders all registered commands of any type into a list.
/// These can be executed, favourited etc.
UCLASS(Config = DebugToolbox)
class DEBUGTOOLBOX_API UTBDebugWindow_Commands : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Commands();

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void DrawMenuBar() override;
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:

	/// Saved favourite command's config.
	UPROPERTY(Config)
	TArray<FString> FavouriteCommands;

	/// Saved favourite variables config.
	UPROPERTY(Config)
	TArray<FString> FavouriteVariables;

private:
	
	/// @brief Draw the given console command keys from ConsoleCommands.
	void DrawCommandList(const FString& SearchString, const TArray<FString>& CommandKeys);

	/// @brief Draw the given console variable keys from ConsoleCommands.
	void DrawVariableList(const FString& SearchString, const TArray<FString>& VariableKeys);

	/// @brief Exec's command on client or server depending on the value of bServerExec.
	void ExecCommand(const FString& Command);
	
	TMap<FString, FTBDebugConsoleCommandData> ConsoleCommands;
	TMap<FString, IConsoleVariable*> ConsoleVariables;

	FTBDebugSearchBar SearchFilter;
	bool bServerExec = false;
};