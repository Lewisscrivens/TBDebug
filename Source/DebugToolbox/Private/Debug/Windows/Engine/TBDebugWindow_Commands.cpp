// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_Commands.h"

#if STATS
#include <Stats/StatsData.h>
#endif

#include <HAL/IConsoleManager.h>
#include <ConsoleSettings.h>
#include <Engine/LevelScriptActor.h>
#include <Misc/DefaultValueHelper.h>

#include <Fonts/FontAwesomeIcons.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "Debug/Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Commands::UTBDebugWindow_Commands()
{
	WindowSettings.WindowTitle = "Commands";
	WindowSettings.MenuTitle = "Commands";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.WindowSize = FVector2D(600.0f, 500.0f);
	WindowSettings.bEnableMenuBar = true;
	WindowSettings.MenuTooltip = "Commands list and visual interface";
}

void UTBDebugWindow_Commands::Initialise()
{
	// Collect default commands from user settings.
	const UConsoleSettings* const ConsoleSettings = GetDefault<UConsoleSettings>();
	if (IsValid(ConsoleSettings))
	{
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
				const FString Command = TEXT("show ") + InName;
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
			// append each property (and it's type) to the help string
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
	
	LoadConfig();
}

void UTBDebugWindow_Commands::DrawWindowContents()
{
	if (ImGui::BeginMenuBar())
	{
		if (ImGui::BeginMenu("Options"))
		{
			ImGui::Text("ServerExec:");
			ImGui::SameLine();
			ImGui::Checkbox("##ServerExecCheckbox", &bServerExec);
			
			ImGui::EndMenu();
		}

		ImGui::SameLine();
		ImGui::Dummy(ImVec2(1.0f, 0.0f));
		ImGui::SameLine();
		
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		SearchFilter.Draw();

		ImGui::EndMenuBar();
	}
	
	if (ImGui::BeginTabBar("##Commands"))
	{
		const FString SearchString = SearchFilter.ToString();
		
		if (ImGui::BeginTabItem("Commands"))
		{
			TArray<FString> AllCommandKeys;
			ConsoleCommands.GetKeys(AllCommandKeys);
			DrawCommandList(SearchString, AllCommandKeys);
			ImGui::EndTabItem();
		}
		
		if (ImGui::BeginTabItem("Variables"))
		{
			TArray<FString> AllVariableKeys;
			ConsoleVariables.GetKeys(AllVariableKeys);
			DrawVariableList(SearchString, AllVariableKeys);
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Favourite Commands"))
		{
			DrawCommandList(SearchString, FavouriteCommands);
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Favourite Variables"))
		{
			DrawVariableList(SearchString, FavouriteVariables);
			ImGui::EndTabItem();
		}
		
		ImGui::EndTabBar();
	}
}

void UTBDebugWindow_Commands::DrawCommandList(const FString& SearchString, const TArray<FString>& CommandKeys)
{
	if (CommandKeys.IsEmpty())
	{
		return;
	}
	
	if (ImGui::BeginTable("", 4, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoResize);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
		
		TArray<FString> FilteredCommandKeys;
		if (!SearchFilter.IsSearchActive())
		{
			FilteredCommandKeys.Append(CommandKeys);
		}
		else
		{
			for (const FString& CommandKey : CommandKeys)
			{
				if (!CommandKey.Contains(SearchString))
				{
					continue;
				}

				FilteredCommandKeys.Add(CommandKey);
			}
		}
		
		ImGuiListClipper Clipper;
		TArray<FString> FavouriteCommandsToRemove;
		Clipper.Begin(FilteredCommandKeys.Num());
		while (Clipper.Step())
		{
			for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
			{
				const FString& CommandKey = FilteredCommandKeys[i];
				if (!ConsoleCommands.Contains(CommandKey))
				{
					continue;
				}

				FTBDebugConsoleCommandData* DebugConsoleCommandData = ConsoleCommands.Find(CommandKey);
				if (!DebugConsoleCommandData || !CommandKey.Contains(SearchString))
				{
					continue;
				}

				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				const char* CommandKeyChar = TCHAR_TO_ANSI(*CommandKey);
			
				UTBDebugWidgetLibrary::DrawCheckboxButton(CommandKeyChar,ICON_FA_STAR,
				FavouriteCommands.Contains(CommandKey), FCheckboxButtonCallback::CreateLambda([this, &CommandKey, &FavouriteCommandsToRemove](bool bChecked)
				{
					if (bChecked)
					{
						FavouriteCommands.Add(CommandKey);
					}
					else
					{
						FavouriteCommandsToRemove.Add(CommandKey);
					}

					SaveConfig();
				}));

				ImGui::PushID(CommandKeyChar);
			
				ImGui::TableNextColumn();
				ImGui::TextUnformatted(CommandKeyChar);

				ImGui::TableNextColumn();
				ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
				ImGui::InputTextWithHint("", "Args...", DebugConsoleCommandData->Args, IM_ARRAYSIZE(DebugConsoleCommandData->Args));
			
				ImGui::TableNextColumn();
				if (ImGui::Button("Exec"))
				{
					const FString Command = CommandKey + " " + ANSI_TO_TCHAR(DebugConsoleCommandData->Args);
					ExecCommand(Command);
				}

				if (!DebugConsoleCommandData->Tooltip.IsEmpty())
				{
					if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
					{
						if (ImGui::BeginTooltipEx(ImGuiTooltipFlags_None, ImGuiWindowFlags_NoFocusOnAppearing))
						{
							ImGui::Text(TCHAR_TO_ANSI(*DebugConsoleCommandData->Tooltip));
							ImGui::EndTooltip();
						}
					}
				}
			
				ImGui::PopID();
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

void UTBDebugWindow_Commands::DrawVariableList(const FString& SearchString, const TArray<FString>& VariableKeys)
{
	if (VariableKeys.IsEmpty())
	{
		return;
	}
	
	if (ImGui::BeginTable("", 3, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoResize);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);

		TArray<FString> FilteredVariableKeys;
		if (!SearchFilter.IsSearchActive())
		{
			FilteredVariableKeys.Append(VariableKeys);
		}
		else
		{
			for (const FString& VariableKey : VariableKeys)
			{
				if (!VariableKey.Contains(SearchString))
				{
					continue;
				}

				FilteredVariableKeys.Add(VariableKey);
			}
		}
		
		ImGuiListClipper Clipper;
		TArray<FString> FavouriteVariablesToRemove;
		Clipper.Begin(FilteredVariableKeys.Num());
		while (Clipper.Step())
		{
			for (int32 i = Clipper.DisplayStart; i < Clipper.DisplayEnd; ++i)
			{
				const FString& VariableKey = FilteredVariableKeys[i];
				if (!ConsoleVariables.Contains(VariableKey))
				{
					continue;
				}

				IConsoleVariable* const ConsoleVariable = *ConsoleVariables.Find(VariableKey);
				if (!ConsoleVariable || !VariableKey.Contains(SearchString))
				{
					continue;
				}

				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				const char* VariableKeyChar = TCHAR_TO_ANSI(*VariableKey);

				UTBDebugWidgetLibrary::DrawCheckboxButton(VariableKeyChar,ICON_FA_STAR,
				FavouriteVariables.Contains(VariableKey), FCheckboxButtonCallback::CreateLambda([this, &VariableKey, &FavouriteVariablesToRemove](bool bChecked)
				{
					if (bChecked)
					{
						FavouriteVariables.Add(VariableKey);
					}
					else
					{
						FavouriteVariablesToRemove.Add(VariableKey);
					}

					SaveConfig();
				}));
				
				ImGui::PushID(VariableKeyChar);
				
				ImGui::TableNextColumn();
				ImGui::TextUnformatted(VariableKeyChar);
				
				ImGui::TableNextColumn();
				if (ConsoleVariable->IsVariableBool())
				{
					bool bBool;
					ConsoleVariable->GetValue(bBool);
					ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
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
					ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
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
					ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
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
					const char* ValueAsChar = TCHAR_TO_ANSI(*String);
					ImStrncpy(Buffer, ValueAsChar, IM_ARRAYSIZE(Buffer));

					ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
					if (ImGui::InputText("##VariableString", Buffer, IM_ARRAYSIZE(Buffer)))
					{
						const FString Command = VariableKey + " " + ANSI_TO_TCHAR(Buffer);
						ExecCommand(Command);
					}
				}

				ImGui::PopID();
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