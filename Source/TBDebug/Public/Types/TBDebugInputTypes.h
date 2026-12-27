// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Framework/Application/IInputProcessor.h>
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

/// @brief Hides the cursor and keeps mouse input from everything but a debug camera while registered with Slate.
class FTBDebugMouseCapture : public IInputProcessor
{
public:

	/// Begin IInputProcessor Override
	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override;
	virtual bool HandleMouseMoveEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override;
	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override;
	virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override;
	virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& InWheelEvent, const FPointerEvent* InGestureEvent) override;
	virtual const TCHAR* GetDebugName() const override;
	/// End IInputProcessor Override

	/// @brief Hold the mouse for this frame, called every frame the capture is wanted.
	void KeepAlive();

	/// @brief Let go of the mouse and show the cursor again.
	void Release();

	/// @brief Returns true once if the left mouse button was pressed since the last call.
	bool ConsumeLeftClick();

	/// @brief Returns true once if the right mouse button was pressed since the last call.
	bool ConsumeRightClick();

	/// @brief Get how far the mouse wheel has turned since the last call.
	float ConsumeWheelDelta();

private:

	/// @brief Returns true while the capture is being kept alive.
	bool IsCapturing() const;

	/// @brief Hide the cursor while capturing and show it again afterwards.
	void UpdateCursorVisibility();

	double LastKeepAliveTime = 0.0;
	float WheelDelta = 0.0f;
	bool bLeftClicked = false;
	bool bRightClicked = false;
	bool bCursorHidden = false;
};
