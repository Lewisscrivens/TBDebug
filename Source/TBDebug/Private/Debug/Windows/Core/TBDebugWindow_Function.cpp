// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Core/TBDebugWindow_Function.h"

#include <imgui.h>

#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Function::UTBDebugWindow_Function()
{
	WindowSettings.WindowTitle = "Function (None)";
	WindowSettings.bRegisterInMenuBar = false;
	WindowSettings.WindowSize = FVector2D(500.0f, 300.0f);
	WindowSettings.bAllowMultipleInstances = true;
	WindowSettings.bEnableMenuBar = true;
}

UTBDebugWindow_Function::~UTBDebugWindow_Function()
{
	Clear();
}

void UTBDebugWindow_Function::DrawMenuBar()
{
	if (ImGui::MenuItem("Exec") && IsValid(FunctionOwner))
	{
		FunctionOwner->ProcessEvent(Function, FunctionParams);
	}
}

void UTBDebugWindow_Function::DrawWindowContents()
{
	if (!IsValid(FunctionOwner) || !IsValid(Function))
	{
		ImGui::Text("No function set...");
	}
	
	FTBDebugWidgetLibrary::DrawObject(FunctionOwner, false);
	
	ImGui::Text(TCHAR_TO_ANSI(*FTBDebugLibrary::GetFunctionString(Function)));

	TArray<FProperty*> InputProperties;
	TArray<FProperty*> OutputProperties;

	for (TFieldIterator<FProperty> PropIt(Function); PropIt && (PropIt->PropertyFlags & CPF_Parm); ++PropIt)
	{
		FProperty* const Property = *PropIt;
		if (!Property)
		{
			continue;
		}

		// If the param has some sort of output, add it to the output properties.
		if ((Property->PropertyFlags & (CPF_OutParm | CPF_ReturnParm)) != 0)
		{
			const bool bIsReferenceParam = (Property->PropertyFlags & CPF_ReferenceParm) != 0;
			const bool bIsConstParam = (Property->PropertyFlags & CPF_ConstParm) != 0;
			if (bIsReferenceParam)
			{
				// Add to both input and output properties if the parameter is a non-const reference.
				// If it is, it should only be used as input.
				if (!bIsConstParam)
				{
					OutputProperties.Add(Property);
				}
			}
			else
			{
				OutputProperties.Add(Property);
				continue;
			}
		}

		InputProperties.Add(Property);
	}

	ImGui::Separator();
	ImGui::Spacing();

	if (!InputProperties.IsEmpty() && ImGui::TreeNodeEx("Input", ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Unindent();
			
		if (ImGui::BeginTable("##FunctionInputTable", 3, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_Borders))
		{
			ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.2f);
			ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 0.3f);
			ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.5f);
			ImGui::TableHeadersRow();
			
			for (const FProperty* const Property : InputProperties)
			{
				if (!Property)
				{
					continue;
				}

				ImGui::TableNextRowFirstColumn();
				ImGui::Text(TCHAR_TO_ANSI(*Property->GetName()));
				
				ImGui::TableNextColumn();
				ImGui::Text(TCHAR_TO_ANSI(*Property->GetCPPType()));
	
				ImGui::TableNextColumn();
				FTBDebugWidgetLibrary::DrawProperty(Property, FunctionParams, false);
			}
			
			ImGui::EndTable();
		}

		ImGui::Indent();
		ImGui::TreePop();
	}

	if (!OutputProperties.IsEmpty() && ImGui::TreeNodeEx("Output", ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Unindent();
				
		if (ImGui::BeginTable("##FunctionOutputTable", 3, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable | ImGuiTableFlags_Borders))
		{
			ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.2f);
			ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 0.3f);
			ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.5f);
			ImGui::TableHeadersRow();
			
			for (const FProperty* const Property : OutputProperties)
			{
				if (!Property)
				{
					continue;
				}
	
				ImGui::TableNextRowFirstColumn();
				ImGui::Text(TCHAR_TO_ANSI(*Property->GetName()));
	
				ImGui::TableNextColumn();
				ImGui::Text(TCHAR_TO_ANSI(*Property->GetCPPType()));
	
				ImGui::TableNextColumn();
				FTBDebugWidgetLibrary::DrawProperty(Property, FunctionParams, true);
			}
			
			ImGui::EndTable();
		}

		ImGui::Indent();
		ImGui::TreePop();
	}
}

void UTBDebugWindow_Function::SetFunction(UObject* InOwner, UFunction* InFunction)
{
	Clear();
	
	FunctionOwner = InOwner;
	Function = InFunction;

	if (IsValid(Function))
	{
		WindowSettings.WindowTitle = FString::Printf(TEXT("Function (%s)"), *InFunction->GetName());
		FunctionParams = FMemory::Malloc(Function->GetStructureSize());
		Function->InitializeStruct(FunctionParams);
	}
}

void UTBDebugWindow_Function::Clear()
{
	FunctionOwner = nullptr;
	Function = nullptr;

	if (FunctionParams)
	{
		FMemory::Free(FunctionParams);
		FunctionParams = nullptr;
	}
}