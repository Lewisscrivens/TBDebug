// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Core/TBDebugWindow_Object.h"

#include <imgui.h>

#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Object::UTBDebugWindow_Object()
{
	WindowSettings.WindowTitle = "Object (None)";
	WindowSettings.bRegisterInMenuBar = false;
	WindowSettings.WindowSize = FVector2D(600.0f, 600.0f);
	WindowSettings.bAllowMultipleInstances = true;
}

void UTBDebugWindow_Object::DrawWindowContents()
{
	if (!IsValid(Object))
	{
		ImGui::Text("No object set...");
		return;
	}

	// TODO: Look for implementations of the ITBDebugObjectWindow

	FTBDebugWidgetLibrary::DrawClassDetailsPanel(Object->GetClass(), Object, SearchFilter, bReadObjectOnly);
}

void UTBDebugWindow_Object::SetObject(UObject* InObject, bool bReadOnly)
{
	Object = InObject;
	bReadObjectOnly = bReadOnly;
	
	if (IsValid(Object))
	{
		WindowSettings.WindowTitle = FTBDebugLibrary::GetObjectNameWithContext(Object, ETBNameContextLevel::Full);
	}
}

void UTBDebugWindow_Object::Clear()
{
	Object = nullptr;
}