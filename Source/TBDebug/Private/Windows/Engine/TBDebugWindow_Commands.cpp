// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Commands.h"

#if STATS
#include <Stats/StatsData.h>
#endif

#include <Engine/World.h>
#include <Engine/LevelScriptActor.h>
#include <GameFramework/PlayerController.h>
#include <HAL/IConsoleManager.h>
#include <Misc/DefaultValueHelper.h>
#include <ConsoleSettings.h>
#include <ShowFlags.h>

#include "Library/TBDebugWidgetLibrary.h"
#include "UObject/UObjectIterator.h"

UTBDebugWindow_Commands::UTBDebugWindow_Commands()
{
	WindowSettings.WindowTitle = "Commands";
	WindowSettings.MenuTitle = "Commands";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Commands list and visual interface";
	WindowSettings.WindowSize = FVector2D(600.0, 500.0);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_Commands::OnWindowCreated()
{
	const UConsoleSettings* const ConsoleSettings = GetDefault<UConsoleSettings>();
	check(IsValid(ConsoleSettings));
	
	// Collect default commands from user settings.
	for (const FAutoCompleteCommand& Command : ConsoleSettings->ManualAutoCompleteList)
	{
		if (ConsoleCommands.Contains(Command.Command))
		{
			continue;
		}

		FTBDebugConsoleCommandData DebugConsoleCommandData = FTBDebugConsoleCommandData();
		DebugConsoleCommandData.Tooltip = Command.Desc;
		ConsoleCommands.Add(Command.Command, DebugConsoleCommandData);
	}
	
#if STATS
	// Collect all stat commands.
	{
		const TSet<FName>& StatGroupNames = FStatGroupGameThreadNotifier::Get().StatGroupNames;
		for (const FName& StatGroupName : StatGroupNames)
		{
			FString Command = FString(TEXT("Stat "));
			Command += StatGroupName.ToString().RightChop(sizeof("STATGROUP_") - 1);
			if (ConsoleCommands.Contains(Command))
			{
				continue;
			}

			ConsoleCommands.Add(Command);
		}
	}
#endif

	// Collect all registered console objects.
	IConsoleManager::Get().ForEachConsoleObjectThatStartsWith(FConsoleObjectVisitor::CreateLambda(
	[this] (const TCHAR* CommandString, IConsoleObject* ConsoleObject)
	{
		if (!ConsoleObject || ConsoleObject->TestFlags(ECVF_Unregistered))
		{
			return;
		}
		
		if (IConsoleCommand* const IsConsoleCommand = ConsoleObject->AsCommand())
		{
			FTBDebugConsoleCommandData DebugConsoleCommandData = FTBDebugConsoleCommandData();
			DebugConsoleCommandData.Tooltip = IsConsoleCommand->GetHelp();
			ConsoleCommands.Add(CommandString, DebugConsoleCommandData);
			return;
		}
		
		if (IConsoleVariable* const IsConsoleVariable = ConsoleObject->AsVariable())
		{
			ConsoleVariables.Add(CommandString, IsConsoleVariable);
		}
	}),
	TEXT(""));

	// Collect all show (flag) commands.
	{
		struct FIterSink
		{
			FIterSink(TMap<FString, FTBDebugConsoleCommandData>& InConsoleCommands)
				: ConsoleCommands(InConsoleCommands)
			{
			}

			bool HandleShowFlag(uint32 InIndex, const FString& InName)
			{
				// Get localized name.
				FText LocName;
				FEngineShowFlags::FindShowFlagDisplayName(InName, LocName);
				const FString Command = FString("show ") + InName;
				if (ConsoleCommands.Contains(Command))
				{
					return true;
				}
				
				FTBDebugConsoleCommandData DebugConsoleCommandData = FTBDebugConsoleCommandData();
				DebugConsoleCommandData.Tooltip = FString::Printf(TEXT("(toggles the %s showflag)"), *LocName.ToString());
				ConsoleCommands.Add(Command, DebugConsoleCommandData);
				return true;
			}
			
			bool OnEngineShowFlag(uint32 InIndex, const FString& InName)
			{
				return HandleShowFlag(InIndex, InName);
			}

			bool OnCustomShowFlag(uint32 InIndex, const FString& InName)
			{
				return HandleShowFlag(InIndex, InName);
			}

			TMap<FString, FTBDebugConsoleCommandData>& ConsoleCommands;
		};

		FIterSink Sink(ConsoleCommands);
		FEngineShowFlags::IterateAllFlags(Sink);
	}

	// Collect function exec commands
	for (TObjectIterator<UFunction> It; It; ++It)
	{
		UFunction* Function = *It;

		// Determine whether or not this is a level script event that we can call
		// (must be defined in the level script actor and not in parent, and has no return value)
		const UClass* FunctionOuterClass = Cast<UClass>(Function->GetOuter());
		const bool bIsLevelScriptFunction = FunctionOuterClass
			&& (FunctionOuterClass->IsChildOf(ALevelScriptActor::StaticClass()))
			&& (FunctionOuterClass != ALevelScriptActor::StaticClass())
			&& (Function->ReturnValueOffset == MAX_uint16)
			&& (Function->GetSuperFunction() == nullptr);

		// exec functions that either have no parent, level script events, or are in the global
		// state (filtering some unnecessary dupes)
		if ((Function->HasAnyFunctionFlags(FUNC_Exec) && (Function->GetSuperFunction() == nullptr
			|| FunctionOuterClass)) || bIsLevelScriptFunction)
		{
			FString FunctionName = Function->GetName();
			if (FDefaultValueHelper::HasWhitespaces(FunctionName))
			{
				FunctionName = FString::Printf(TEXT("\"%s\""), *FunctionName);
			}
			
			if (bIsLevelScriptFunction)
			{
				FunctionName = FString(TEXT("ce ")) + FunctionName;
			}

			if (ConsoleCommands.Contains(FunctionName))
			{
				continue;
			}

			// Build tooltip string
			// append each property (and its type) to the help string
			FString Tooltip = "";
			for (TFieldIterator<FProperty> PropIt(Function); PropIt && (PropIt->PropertyFlags & CPF_Parm); ++PropIt)
			{
				FProperty* Prop = *PropIt;
				Tooltip += FString::Printf(TEXT("%s[%s] "), *Prop->GetName(), *Prop->GetCPPType());
			}

			FTBDebugConsoleCommandData DebugConsoleCommandData = FTBDebugConsoleCommandData();
			DebugConsoleCommandData.Tooltip = Tooltip;
			ConsoleCommands.Add(FunctionName, DebugConsoleCommandData);
		}
	}

	SearchFilter.OnSearchUpdatedEvent.AddUObject(this, &ThisClass::FilterLists);
	FilterLists();
	LoadConfig();
}

void UTBDebugWindow_Commands::OnWindowRemoved()
{
	SearchFilter.OnSearchUpdatedEvent.RemoveAll(this);
	
	Super::OnWindowRemoved();
}

void UTBDebugWindow_Commands::DrawMenuBar()
{
	if (ImGui::BeginMenuBar())
	{
		if (ImGui::BeginMenu("Options"))
		{
			ImGui::MenuItem("Server Exec", nullptr, &bServerExec);
			ImGui::EndMenu();
		}

		ImGui::SameLine();
		ImGui::Dummy(ImVec2(1.0f, 0.0f));
		ImGui::SameLine();
		
		ImGui::SetNextItemSpan();
		SearchFilter.Draw();

		ImGui::EndMenuBar();
	}
}

void UTBDebugWindow_Commands::DrawWindowContents()
{
	DrawMenuBar();
	
	if (ImGui::BeginTabBar("##Commands"))
	{
		if (ImGui::BeginTabItem("Commands"))
		{
			DrawCommandList(FilteredConsoleCommandKeys);
			ImGui::EndTabItem();
		}
		
		if (ImGui::BeginTabItem("Variables"))
		{
			DrawVariableList(FilteredConsoleVariableKeys);
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Favourite Commands"))
		{
			DrawCommandList(FavouriteCommands);
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Favourite Variables"))
		{
			DrawVariableList(FavouriteVariables);
			ImGui::EndTabItem();
		}
		
		ImGui::EndTabBar();
	}
}

void UTBDebugWindow_Commands::DrawCommandList(const TArray<FString>& InCommandKeys)
{
	if (InCommandKeys.IsEmpty())
	{
		return;
	}
	
	if (ImGui::BeginTable("", 4, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoResize);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
		
		ImGuiListClipper Clipper;
		TArray<FString> FavouriteCommandsToRemove;
		Clipper.Begin(InCommandKeys.Num());
		while (Clipper.Step())
		{
			for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
			{
				const FString& CommandKey = InCommandKeys[i];
				if (!ConsoleCommands.Contains(CommandKey))
				{
					continue;
				}

				FTBDebugConsoleCommandData* DebugConsoleCommandData = ConsoleCommands.Find(CommandKey);
				if (!DebugConsoleCommandData || !CommandKey.Contains(SearchString))
				{
					continue;
				}

				ImGui::TableNextRowFirstColumn();
				
				IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*CommandKey));
				
				bool bFavourited = FavouriteCommands.Contains(CommandKey);
				if (ImGui::CheckboxButton(ICON_FA_STAR, bFavourited))
				{
					if (bFavourited)
					{
						FavouriteCommands.Add(CommandKey);
					}
					else
					{
						FavouriteCommandsToRemove.Add(CommandKey);
					}

					SaveConfig();
				}
				
				ImGui::TableNextColumn();
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*CommandKey));

				ImGui::TableNextColumn();
				ImGui::SetNextItemSpan();
				ImGui::InputTextWithHint("", "Args...", DebugConsoleCommandData->Args, IM_ARRAYSIZE(DebugConsoleCommandData->Args));
			
				ImGui::TableNextColumn();
				if (ImGui::Button("Exec"))
				{
					const FString Command = CommandKey + " " + UTF8_TO_TCHAR(DebugConsoleCommandData->Args);
					ExecCommand(Command);
				}

				if (!DebugConsoleCommandData->Tooltip.IsEmpty())
				{
					ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*DebugConsoleCommandData->Tooltip));
				}
			}
		}

		if (!FavouriteCommandsToRemove.IsEmpty())
		{
			for (const FString& CommandToRemove : FavouriteCommandsToRemove)
			{
				if (FavouriteCommands.Contains(CommandToRemove))
				{
					FavouriteCommands.Remove(CommandToRemove);
				}
			}

			SaveConfig();
		}
		
		ImGui::EndTable();
	}
}

void UTBDebugWindow_Commands::DrawVariableList(const TArray<FString>& InVariableKeys)
{
	if (InVariableKeys.IsEmpty())
	{
		return;
	}
	
	if (ImGui::BeginTable("", 3, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable |
		ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoResize);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		
		ImGuiListClipper Clipper;
		TArray<FString> FavouriteVariablesToRemove;
		Clipper.Begin(InVariableKeys.Num());
		while (Clipper.Step())
		{
			for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
			{
				const FString& VariableKey = InVariableKeys[i];
				if (!ConsoleVariables.Contains(VariableKey))
				{
					continue;
				}

				IConsoleVariable* const ConsoleVariable = *ConsoleVariables.Find(VariableKey);
				if (!ConsoleVariable || !VariableKey.Contains(SearchString))
				{
					continue;
				}

				ImGui::TableNextRowFirstColumn();

				IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*VariableKey));
				
				bool bFavourited = FavouriteVariables.Contains(VariableKey);
				if (ImGui::CheckboxButton(ICON_FA_STAR, bFavourited))
				{
					if (bFavourited)
					{
						FavouriteVariables.Add(VariableKey);
					}
					else
					{
						FavouriteVariablesToRemove.Add(VariableKey);
					}

					SaveConfig();
				}
				
				ImGui::TableNextColumn();
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*VariableKey));
				
				ImGui::TableNextColumn();
				if (ConsoleVariable->IsVariableBool())
				{
					bool bBool;
					ConsoleVariable->GetValue(bBool);
					ImGui::SetNextItemSpan();
					if (ImGui::Checkbox("##VariableBool", &bBool))
					{
						const FString Command = VariableKey + " " + (bBool ? "true" : "false");
						ExecCommand(Command);
					}
				}
				else if (ConsoleVariable->IsVariableFloat())
				{
					float Float;
					ConsoleVariable->GetValue(Float);
					ImGui::SetNextItemSpan();
					if (ImGui::InputFloat("##VariableFloat", &Float))
					{
						const FString Command = VariableKey + " " + FString::SanitizeFloat(Float);
						ExecCommand(Command);
					}
				}
				else if (ConsoleVariable->IsVariableInt())
				{
					int32 Int;
					ConsoleVariable->GetValue(Int);
					ImGui::SetNextItemSpan();
					if (ImGui::InputInt("##VariableInt", &Int))
					{
						const FString Command = VariableKey + " " + FString::FromInt(Int);
						ExecCommand(Command);
					}
				}
				else if (ConsoleVariable->IsVariableString())
				{
					FString String;
					ConsoleVariable->GetValue(String);

					static char Buffer[256] = "";
					ImStrncpy(Buffer, TCHAR_TO_UTF8(*String), IM_ARRAYSIZE(Buffer));

					ImGui::SetNextItemSpan();
					if (ImGui::InputText("##VariableString", Buffer, IM_ARRAYSIZE(Buffer), ImGuiInputTextFlags_EnterReturnsTrue))
					{
						const FString Command = VariableKey + " " + UTF8_TO_TCHAR(Buffer);
						ExecCommand(Command);
					}
				}
			}
		}
		
		if (!FavouriteVariablesToRemove.IsEmpty())
		{
			for (const FString& VariableToRemove : FavouriteVariablesToRemove)
			{
				if (FavouriteVariables.Contains(VariableToRemove))
				{
					FavouriteVariables.Remove(VariableToRemove);
				}
			}

			SaveConfig();
		}
		
		ImGui::EndTable();
	}
}

void UTBDebugWindow_Commands::ExecCommand(const FString& Command)
{
	UWorld* const CurrentWorld = GetWorld();
	if (!ensureMsgf(IsValid(CurrentWorld), TEXT("Cannot find current game world! Won't execute command!")))
	{
		return;
	}

	APlayerController* const LocalController = CurrentWorld->GetFirstPlayerController();
	if (!ensureMsgf(IsValid(LocalController), TEXT("Cannot find local controller! Won't execite command!")))
	{
		return;
	}

	if (bServerExec)
	{
		LocalController->ServerExec(Command);
		return;
	}
	
	LocalController->ConsoleCommand(Command);
}

void UTBDebugWindow_Commands::FilterLists()
{
	SearchString = SearchFilter.ToString();
	
	FilteredConsoleCommandKeys.Empty();
	FilteredConsoleVariableKeys.Empty();
	
	if (!SearchFilter.IsSearchActive())
	{
		ConsoleCommands.GetKeys(FilteredConsoleCommandKeys);
		ConsoleVariables.GetKeys(FilteredConsoleVariableKeys);
		return;
	}

	for (const TPair<FString, FTBDebugConsoleCommandData>& Command : ConsoleCommands)
	{
		if (!Command.Key.Contains(SearchString))
		{
			continue;
		}

		FilteredConsoleCommandKeys.Add(Command.Key);
	}

	for (const TPair<FString, IConsoleVariable*>& Variable : ConsoleVariables)
	{
		if (!Variable.Key.Contains(SearchString))
		{
			continue;
		}

		FilteredConsoleVariableKeys.Add(Variable.Key);
	}
}
