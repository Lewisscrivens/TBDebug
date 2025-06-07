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

void UTBDebugWindow_Custom::Initialize(const FTBDebugWindowEvent InDrawDelegate)
{
	OnDrawEvent = InDrawDelegate;
}

void UTBDebugWindow_Custom::Initialize(const FString& InWindowTitle, const FTBDebugWindowEvent InDrawDelegate)
{
	WindowSettings.WindowTitle = InWindowTitle;
	WindowSettings.bRegisterInMenuBar = false;
	Initialize(InDrawDelegate);
}

void UTBDebugWindow_Custom::Initialize(const FTBDebugWindowSettings& InWindowSettings, const FTBDebugWindowEvent InDrawDelegate)
{
	WindowSettings = InWindowSettings;
	Initialize(InDrawDelegate);
}