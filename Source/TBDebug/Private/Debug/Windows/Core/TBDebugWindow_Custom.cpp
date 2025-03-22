// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Core/TBDebugWindow_Custom.h"

UTBDebugWindow_Custom::UTBDebugWindow_Custom()
{
	WindowSettings.bRegisterInMenuBar = false;
}

void UTBDebugWindow_Custom::DrawWindowContents()
{
	OnDrawEvent.ExecuteIfBound();
}

void UTBDebugWindow_Custom::Initialise(const FTBDebugWindowEvent InDrawDelegate)
{
	OnDrawEvent = InDrawDelegate;
}

void UTBDebugWindow_Custom::Initialise(const FString& InWindowTitle, const FTBDebugWindowEvent InDrawDelegate)
{
	WindowSettings.WindowTitle = InWindowTitle;
	WindowSettings.bRegisterInMenuBar = false;
	Initialise(InDrawDelegate);
}

void UTBDebugWindow_Custom::Initialise(const FTBDebugWindowSettings& InWindowSettings, const FTBDebugWindowEvent InDrawDelegate)
{
	WindowSettings = InWindowSettings;
	Initialise(InDrawDelegate);
}