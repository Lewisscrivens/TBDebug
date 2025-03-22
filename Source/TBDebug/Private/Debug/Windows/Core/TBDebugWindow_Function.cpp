// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Core/TBDebugWindow_Function.h"

#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Function::UTBDebugWindow_Function()
{
	WindowSettings.WindowTitle = "Function (None)";
	WindowSettings.bRegisterInMenuBar = false;
	WindowSettings.WindowSize = FVector2D(500.0f, 300.0f);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
}

UTBDebugWindow_Function::~UTBDebugWindow_Function()
{
	Clear();
}

void UTBDebugWindow_Function::DrawMenuBar()
{
	if (ImGui::BeginMenuBar())
	{
		if (ImGui::MenuItem("Reset Parameters"))
		{
			if (IsValid())
			{
				Function->InitializeStruct(FunctionParams);
			}
		}

		ImGui::EndMenuBar();
	}
}

void UTBDebugWindow_Function::DrawWindowContents()
{
	DrawMenuBar();
	
	if (!IsValid())
	{
		ImGui::Text("No function set...");
		return;
	}

	const ImVec2 ContentRegionAvailable = ImGui::GetContentRegionAvail();
	ImGui::BeginChild("##FunctionChildWindow", ImVec2(ContentRegionAvailable.x, ContentRegionAvailable.y - ImGui::GetFrameHeightWithSpacing()));
	{
		ImGui::Text("Owner: ");
		ImGui::SameLine();
		FTBDebugWidgetLibrary::DrawObject(FunctionOwner, true);
		
		ImGui::Text(TCHAR_TO_ANSI(*FTBDebugLibrary::GetFunctionString(Function)));

		ImGui::Separator();
		ImGui::Spacing();
		
		FTBDebugWidgetLibrary::DrawFunctionTable(Function, FunctionParams);
	}
	ImGui::EndChild();

	if (ImGui::Button("Execute Function", ImVec2(ImGui::GetContentRegionAvail().x, 0)))
	{
		FunctionOwner->ProcessEvent(Function, FunctionParams);
	}
}

void UTBDebugWindow_Function::SetFunction(UObject* InOwner, UFunction* InFunction)
{
	Clear();
	
	FunctionOwner = InOwner;
	Function = InFunction;

	if (::IsValid(Function))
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

bool UTBDebugWindow_Function::IsValid() const
{
	return ::IsValid(FunctionOwner) && ::IsValid(Function) && FunctionParams;
}