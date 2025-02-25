// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <GameFramework/PlayerController.h>

class UGameViewportClient;

/// @brief Input mode used for ImGui interaction via the mouse and keyboard while in a runtime session.
struct TBDEBUG_API FInputModeImGui : public FInputModeDataBase
{
	/// Begin FInputModeDataBase Override
#if UE_ENABLE_DEBUG_DRAWING
	virtual const FString& GetDebugDisplayName() const override;
#endif
protected:
	virtual void ApplyInputMode(FReply& SlateOperations, UGameViewportClient& GameViewportClient) const override;
	/// End FInputModeDataBase Override
};