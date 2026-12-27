// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Core/TBDebugWindow_Function.h"

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Function::UTBDebugWindow_Function()
{
	WindowSettings.WindowTitle = "Function (None)";
	WindowSettings.bRegisterInMenuBar = false;
	WindowSettings.WindowSize = FVector2D(650.0, 450.0);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
}

UTBDebugWindow_Function::~UTBDebugWindow_Function()
{
	Clear();
}

void UTBDebugWindow_Function::AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector)
{
	Super::AddReferencedObjects(InThis, Collector);

	// The function params aren't visible to reflection, so report any objects set in them here.
	UTBDebugWindow_Function* const FunctionWindow = CastChecked<UTBDebugWindow_Function>(InThis);
	uint8* const ParamsMemory = FunctionWindow->FunctionParams.GetStructMemory();
	if (FunctionWindow->Function && ParamsMemory)
	{
		Collector.AddPropertyReferences(FunctionWindow->Function, ParamsMemory, FunctionWindow);
	}
}

void UTBDebugWindow_Function::DrawMenuBar()
{
	if (ImGui::BeginMenuBar())
	{
		FTBDebugWidgetLibrary::DrawReadOnlyButton(bReadOnlyMode);
		
		if (ImGui::MenuItem("Open Owner"))
		{
			if (IsValid())
			{
				FTBDebugLibrary::OpenObjectWindow(FunctionOwner, bReadOnlyMode);
			}
		}
		ImGui::HoveredTooltip("Show the owner in an object window.");
		
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadOnlyMode);

			if (ImGui::MenuItem("Reset"))
			{
				if (IsValid())
				{
					FunctionParams.Initialize(Function.Get());
				}
			}
			ImGui::HoveredTooltip("Reset all function parameters to defaults.");
		}
		
		ImGui::EndMenuBar();
	}
}

void UTBDebugWindow_Function::DrawWindowContents()
{
	if (!IsValid())
	{
		CloseWindow();
		return;
	}
	
	DrawMenuBar();
	
	const ImVec2 ContentRegionAvailable = ImGui::GetContentRegionAvail();
	if (ImGui::BeginChild("##FunctionChildWindow", ImVec2(ContentRegionAvailable.x, ContentRegionAvailable.y - ImGui::GetFrameHeightWithSpacing())))
	{
		ImGui::SeparatorText("Info");
		
		if (ImGui::BeginTable("##FunctionInfoTable", 2, ImGuiTableFlags_SizingFixedFit))
		{
			ImGui::TableSetupColumn("");
			ImGui::TableSetupColumn("");
		
			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Owner: ");
			ImGui::TableNextColumn();
			ImGui::TextSelectable(TCHAR_TO_UTF8(*FunctionOwner.GetPath()));
			
			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Function: ");
			ImGui::TableNextColumn();
			ImGui::TextSelectable(TCHAR_TO_UTF8(*FTBDebugLibrary::GetFunctionString(Function)));
			
			ImGui::EndTable();
		}

		ImGui::Spacing();
		
		IMGUI_DISABLE_CONDITION_SCOPE(bReadOnlyMode);
		FTBDebugWidgetLibrary::DrawFunctionPanel(Function, FunctionParams.GetStructMemory());
	}
	
	ImGui::EndChild();
	
	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnlyMode);
	if (ImGui::Button("Execute Function", ImVec2(ImGui::GetContentRegionAvail().x, 0)))
	{
		FunctionOwner->ProcessEvent(Function, FunctionParams.GetStructMemory());
	}
}

void UTBDebugWindow_Function::SetFunction(UObject* InOwner, UFunction* InFunction, bool bReadOnly)
{
	Clear();
	
	FunctionOwner = InOwner;
	Function = InFunction;
	bReadOnlyMode = bReadOnly;

	if (::IsValid(Function))
	{
		WindowSettings.WindowTitle = FString::Printf(TEXT("Function (%s)"), *InFunction->GetName());
		FunctionParams.Initialize(InFunction);
	}
}

bool UTBDebugWindow_Function::IsShowing(const UObject* InOwner, const UFunction* InFunction) const
{
	return FunctionOwner.Get() == InOwner && Function.Get() == InFunction;
}

void UTBDebugWindow_Function::Clear()
{
	FunctionOwner = nullptr;
	Function = nullptr;
	FunctionParams.Reset();
}

bool UTBDebugWindow_Function::IsValid() const
{
	return ::IsValid(FunctionOwner) && ::IsValid(Function) && FunctionParams.IsValid();
}
