// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Core/TBDebugWindow_Delegate.h"

#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Delegate::UTBDebugWindow_Delegate()
{
	WindowSettings.WindowTitle = "Multicast Delegate (None)";
	WindowSettings.bRegisterInMenuBar = false;
	WindowSettings.WindowSize = FVector2D(500.0f, 300.0f);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
}

UTBDebugWindow_Delegate::~UTBDebugWindow_Delegate()
{
	Clear();
}

void UTBDebugWindow_Delegate::DrawMenuBar()
{
	if (ImGui::BeginMenuBar())
	{
		if (ImGui::MenuItem("Clear Bindings"))
		{
			if (FunctionDelegate)
			{
				FunctionDelegate->Clear();
			}
		}
		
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

void UTBDebugWindow_Delegate::DrawWindowContents()
{
	DrawMenuBar();
	
	if (!IsValid())
	{
		ImGui::Text("No delegate set...");
		return;
	}

	const ImVec2 ContentRegionAvailable = ImGui::GetContentRegionAvail();
	ImGui::BeginChild("##DelegateChildWindow", ImVec2(ContentRegionAvailable.x, ContentRegionAvailable.y - ImGui::GetFrameHeightWithSpacing()));
	{
		ImGui::Text(TCHAR_TO_ANSI(*FTBDebugLibrary::GetFunctionString(Function)));
		ImGui::Spacing();
		ImGui::Separator();
		
		if (ImGui::TreeNodeEx("Bindings", ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_DefaultOpen))
		{
			IMGUI_UNINDENT_SCOPE();
			
			FTBDebugWidgetLibrary::DrawMulticastDelegate(FunctionDelegate);

			ImGui::TreePop();
		}
		
		FTBDebugWidgetLibrary::DrawFunctionTable(Function, FunctionParams);
	}
	ImGui::EndChild();

	if (ImGui::Button("Broadcast", ImVec2(ImGui::GetContentRegionAvail().x, 0)))
	{
		FunctionDelegate->ProcessMulticastDelegate<UObject>(FunctionParams);
	}
}

void UTBDebugWindow_Delegate::SetMulticastDelegate(FMulticastScriptDelegate* InDelegate, UFunction* InFunction)
{
	Clear();
	
	FunctionDelegate = InDelegate;
	Function = InFunction;

	if (::IsValid(Function))
	{
		WindowSettings.WindowTitle = FString::Printf(TEXT("Multicast Delegate (%s)"), *InFunction->GetName());
		FunctionParams = FMemory::Malloc(Function->GetStructureSize());
		Function->InitializeStruct(FunctionParams);
	}
}

void UTBDebugWindow_Delegate::Clear()
{
	FunctionDelegate = nullptr;
	Function = nullptr;

	if (FunctionParams)
	{
		FMemory::Free(FunctionParams);
		FunctionParams = nullptr;
	}
}

bool UTBDebugWindow_Delegate::IsValid() const
{
	return FunctionDelegate && ::IsValid(Function) && FunctionParams;
}