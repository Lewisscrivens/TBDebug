// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Types/TBDebugInputTypes.h"

#include "Debug/Library/TBDebugImGuiLibrary.h"

#if UE_ENABLE_DEBUG_DRAWING
const FString& FInputModeImGui::GetDebugDisplayName() const
{
	static const FString DebugName = TEXT("ImGui (Input will only be consumed by ImGui, not the player!)");
	return DebugName;
}
#endif

void FInputModeImGui::ApplyInputMode(FReply& SlateOperations, UGameViewportClient& GameViewportClient) const
{
	TSharedPtr<SWidget> ImGuiMainViewportWidget = UTBDebugImGuiLibrary::GetMainViewportWidget();
	if (ImGuiMainViewportWidget.IsValid())
	{
		SlateOperations.SetUserFocus(ImGuiMainViewportWidget.ToSharedRef());
	}
	
	SlateOperations.ReleaseMouseLock();
	SlateOperations.ReleaseMouseCapture();
	GameViewportClient.SetMouseLockMode(EMouseLockMode::DoNotLock);
	GameViewportClient.SetMouseCaptureMode(EMouseCaptureMode::CaptureDuringMouseDown);
}