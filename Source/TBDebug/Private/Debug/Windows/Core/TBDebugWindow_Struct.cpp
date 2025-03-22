// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Core/TBDebugWindow_Struct.h"

#include "Debug/Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Struct::UTBDebugWindow_Struct()
{
	WindowSettings.WindowTitle = "Object (None)";
	WindowSettings.bRegisterInMenuBar = false;
	WindowSettings.WindowSize = FVector2D(600.0f, 600.0f);
}

void UTBDebugWindow_Struct::DrawWindowContents()
{
	if (!IsValid(ScriptStruct) || !StructMemory)
	{
		ImGui::Text("No struct set...");
		return;
	}

	FTBDebugWidgetLibrary::DrawStructProperties(ScriptStruct, StructMemory, bReadStructOnly);
}

void UTBDebugWindow_Struct::SetStruct(const UScriptStruct* InScriptsStruct, void* InStructMemory, bool bReadOnly)
{
	if (!IsValid(InScriptsStruct) || !InStructMemory)
	{
		return;
	}

	ScriptStruct = InScriptsStruct;
	StructMemory = InStructMemory;
	bReadStructOnly = bReadOnly;

	WindowSettings.WindowTitle = FString::Printf(TEXT("%s (%s)"), *ScriptStruct->GetStructCPPName(), *ScriptStruct->GetPathName());
}

void UTBDebugWindow_Struct::Clear()
{
	ScriptStruct = nullptr;
	StructMemory = nullptr;
	bReadStructOnly = false;
}