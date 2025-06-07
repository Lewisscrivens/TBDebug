// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Core/TBDebugWindow_Object.h"

#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Object::UTBDebugWindow_Object()
{
	WindowSettings.WindowTitle = "Object (None)";
	WindowSettings.bRegisterInMenuBar = false;
	WindowSettings.WindowSize = FVector2D(600.0f, 600.0f);
}

void UTBDebugWindow_Object::DrawWindowContents()
{
	if (!IsValid(Object))
	{
		ImGui::Text("No object set...");
		return;
	}
	
	FTBDebugWidgetLibrary::DrawClassDetailsPanel(Object->GetClass(), Object, SearchFilter, bReadObjectOnly);
}

void UTBDebugWindow_Object::SetObject(UObject* InObject, bool bReadOnly)
{
	const bool bValidObject = IsValid(InObject);
	if (bValidObject)
	{
		if (!ensureMsgf(InObject->GetClass()->IsChildOf(GetObjectClassType()),
			TEXT("Trying to set object to an unsupported type for this window!")))
		{
			return;
		}
	}
	
	Object = InObject;
	bReadObjectOnly = bReadOnly;
	
	if (bValidObject)
	{
		WindowSettings.WindowTitle = FTBDebugLibrary::GetObjectNameWithContext(Object, ETBNameContextLevel::Full);
	}
}

UClass* UTBDebugWindow_Object::GetObjectClassType() const
{
	return UObject::StaticClass();
}

void UTBDebugWindow_Object::Clear()
{
	Object = nullptr;
}
