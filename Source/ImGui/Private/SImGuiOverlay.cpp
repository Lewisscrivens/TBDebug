#include "SImGuiOverlay.h"

#include <Framework/Application/SlateApplication.h>

#if WITH_ENGINE
#include <GameFramework/InputSettings.h>
#endif

#include "ImGuiContext.h"

FImGuiDrawCmd::FImGuiDrawCmd(ImDrawCmd Source)
{
	ClipRect = Source.ClipRect;
	VtxOffset = Source.VtxOffset;
	IdxOffset = Source.IdxOffset;
	ElemCount = Source.ElemCount;

#if WITH_ENGINE
	Texture = IsValid(Source.GetTexID()) ? Source.GetTexID() : nullptr;
	if (Texture.IsValid() && Texture->GetResource())
	{
		Texture->AddToRoot();
		
		TextureBrush = FSlateBrush();
		TextureBrush.DrawAs = ESlateBrushDrawType::Image;
		TextureBrush.ImageType = ESlateBrushImageType::FullColor;
		
		TextureBrush.SetResourceObject(Texture.Get());
		TextureBrush.SetImageSize(FVector2D(Texture->GetSurfaceWidth(),
			Texture->GetSurfaceHeight()));
	}
#else
	FSlateBrush* const Texture = Source.GetTexID();
	if (Texture)
	{
		TextureBrush = *Texture;
	}
#endif
	else
	{
		TextureBrush = FSlateBrush();
		
		if (IsValid(GEngine) && IsValid(GEngine->DefaultTexture) && GEngine->DefaultTexture->GetResource())
		{
			TextureBrush.DrawAs = ESlateBrushDrawType::Image;
			TextureBrush.ImageType = ESlateBrushImageType::FullColor;
			
			TextureBrush.SetResourceObject(GEngine->DefaultTexture);
			TextureBrush.SetImageSize(FVector2D(GEngine->DefaultTexture->GetSurfaceWidth(),
				GEngine->DefaultTexture->GetSurfaceHeight()));
		}
		else
		{
			TextureBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
			TextureBrush.ImageType = ESlateBrushImageType::NoImage;
			
			TextureBrush.SetResourceObject(nullptr);
			TextureBrush.SetImageSize(FVector2D::ZeroVector);
		}
	}

	TextureHandle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(TextureBrush);
}

FImGuiDrawCmd::~FImGuiDrawCmd()
{
	if (Texture.IsValid())
	{
		Texture->RemoveFromRoot();
	}
}

const FSlateResourceHandle& FImGuiDrawCmd::GetResourceHandle() const
{
	return TextureHandle;
}

FImGuiDrawList::FImGuiDrawList(ImDrawList* Source)
{
	VtxBuffer.swap(Source->VtxBuffer);
	IdxBuffer.swap(Source->IdxBuffer);
	ImGui::CopyArray(Source->CmdBuffer, CmdBuffer);
}

FImGuiDrawData::FImGuiDrawData(const ImDrawData* Source)
{
	bValid = Source->Valid;

	TotalIdxCount = Source->TotalIdxCount;
	TotalVtxCount = Source->TotalVtxCount;

	ImGui::CopyArray(Source->CmdLists, DrawLists);

	DisplayPos = Source->DisplayPos;
	DisplaySize = Source->DisplaySize;
	FrameBufferScale = Source->FramebufferScale;
}

void SImGuiOverlay::Construct(const FArguments& Args)
{
	Context = Args._Context.IsValid() ? Args._Context : FImGuiContext::Create();
	InputModeUpdated = Context->GetInputStateChangedEvent().AddSP(this, &SImGuiOverlay::OnInputStateChangedEvent);
	bMainViewport = Args._MainViewport.Get();
	
	UpdateVisibility();
	ForceVolatile(true);
}

SImGuiOverlay::~SImGuiOverlay()
{
	if (InputModeUpdated.IsValid())
	{
		InputModeUpdated.Reset();
	}
}

int32 SImGuiOverlay::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (!DrawData.bValid)
	{
		return LayerId;
	}

	const FSlateRenderTransform Transform(AllottedGeometry.GetAccumulatedRenderTransform().GetTranslation() - FVector2d(DrawData.DisplayPos));

	TArray<FSlateVertex> Vertices;
	TArray<SlateIndex> Indices;

	for (const FImGuiDrawList& DrawList : DrawData.DrawLists)
	{
		Vertices.SetNumUninitialized(DrawList.VtxBuffer.Size);

		ImDrawVert* SrcVertex = DrawList.VtxBuffer.Data;
		FSlateVertex* DstVertex = Vertices.GetData();

		for (int32 BufferIdx = 0; BufferIdx < Vertices.Num(); ++BufferIdx, ++SrcVertex, ++DstVertex)
		{
			DstVertex->TexCoords[0] = SrcVertex->uv.x;
			DstVertex->TexCoords[1] = SrcVertex->uv.y;
			DstVertex->TexCoords[2] = 1;
			DstVertex->TexCoords[3] = 1;
			DstVertex->Position = TransformPoint(Transform, FVector2f(SrcVertex->pos));
			DstVertex->Color.Bits = SrcVertex->col;
		}

		ImGui::CopyArray(DrawList.IdxBuffer, Indices);

		for (const FImGuiDrawCmd& DrawCmd : DrawList.CmdBuffer)
		{
			FSlateRect ClipRect(DrawCmd.ClipRect.x, DrawCmd.ClipRect.y, DrawCmd.ClipRect.z, DrawCmd.ClipRect.w);
			ClipRect = TransformRect(Transform, ClipRect);
			
			OutDrawElements.PushClip(FSlateClippingZone(ClipRect));

			FSlateDrawElement::MakeCustomVerts(
				OutDrawElements, LayerId, DrawCmd.GetResourceHandle(),
				TArray(Vertices.GetData() + DrawCmd.VtxOffset, Vertices.Num() - DrawCmd.VtxOffset),
				TArray(Indices.GetData() + DrawCmd.IdxOffset, DrawCmd.ElemCount),
				nullptr, 0, 0
			);

			OutDrawElements.PopClip();
		}
	}

	return LayerId;
}

FVector2D SImGuiOverlay::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D::ZeroVector;
}

FReply SImGuiOverlay::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& Event)
{
	return HandleKeyEvent(Event, true);
}

FReply SImGuiOverlay::OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& Event)
{
	return HandleKeyEvent(Event, false);
}

FReply SImGuiOverlay::OnKeyChar(const FGeometry& MyGeometry, const FCharacterEvent& Event)
{
	ImGui::FScopedContext ScopedContext(Context);

	ImGuiIO& IO = ImGui::GetIO();

	IO.AddInputCharacter(CharCast<ANSICHAR>(Event.GetCharacter()));

	return IO.WantTextInput ? FReply::Handled() : FReply::Unhandled();
}

FReply SImGuiOverlay::OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& Event)
{
	ImGui::FScopedContext ScopedContext(Context);
	
	if (!ScopedContext->IsInputEnabled())
	{
		return FReply::Unhandled();
	}

	ImGuiIO& IO = ImGui::GetIO();
	const float Value = Event.GetAnalogValue();
	IO.AddKeyAnalogEvent(ImGui::ToImGuiKey(Event.GetKey()), FMath::Abs(Value) > 0.1f, Value);
	
	return FReply::Handled();
}

FReply SImGuiOverlay::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& Event)
{
	return HandleMouseButtonEvent(Event, true);
}

FReply SImGuiOverlay::OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& Event)
{
	return HandleMouseButtonEvent(Event, true);
}

FReply SImGuiOverlay::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& Event)
{
	return HandleMouseButtonEvent(Event, false);
}

FReply SImGuiOverlay::OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& Event)
{
	ImGui::FScopedContext ScopedContext(Context);

	if (!ScopedContext->IsInputEnabled())
	{
		return FReply::Unhandled();
	}

	if (ShouldPassthroughMouseInput())
	{
		return FReply::Unhandled();
	}

	ImGuiIO& IO = ImGui::GetIO();
	IO.AddMouseWheelEvent(0.0f, Event.GetWheelDelta());
	
	return FReply::Handled();
}

FReply SImGuiOverlay::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& Event)
{
	ImGui::FScopedContext ScopedContext(Context);
	
	if (!ScopedContext->IsInputEnabled())
	{
		return FReply::Unhandled();
	}

	ImGuiIO& IO = ImGui::GetIO();
	
	FVector2f MousePosition = Event.GetScreenSpacePosition();
	if (!(IO.ConfigFlags & ImGuiConfigFlags_ViewportsEnable))
	{
		// Mouse position for single viewport mode is in client space
		MousePosition -= ImGui::GetScreenSpaceAbsolutePosition();
	}

	IO.AddMousePosEvent(MousePosition.X, MousePosition.Y);
	
	return ShouldPassthroughMouseInput() ?  FReply::Unhandled() : FReply::Handled();
}

FReply SImGuiOverlay::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	ImGui::FScopedContext ScopedContext(Context);
	
	ImGuiIO& IO = ImGui::GetIO();
	IO.AddFocusEvent(true);
	
	return FReply::Handled();
}

void SImGuiOverlay::OnFocusLost(const FFocusEvent& InFocusEvent)
{
	ImGui::FScopedContext ScopedContext(Context);
	
	ImGuiIO& IO = ImGui::GetIO();
	IO.AddFocusEvent(false);
}

bool SImGuiOverlay::SupportsKeyboardFocus() const
{
	return true;
}

TSharedPtr<FImGuiContext> SImGuiOverlay::GetContext() const
{
	return Context;
}

void SImGuiOverlay::SetDrawData(const ImDrawData* InDrawData)
{
	DrawData = FImGuiDrawData(InDrawData);
}

void SImGuiOverlay::OnInputStateChangedEvent(bool bInputEnabled)
{
	UpdateVisibility();
}

void SImGuiOverlay::UpdateVisibility()
{
	ImGui::FScopedContext ScopedContext(Context);
	
	if (ScopedContext->IsInputEnabled())
	{
		SetVisibility(EVisibility::Visible);
		return;
	}
	
	SetVisibility(EVisibility::HitTestInvisible);
}

FReply SImGuiOverlay::HandleKeyEvent(const FKeyEvent& Event, bool bKeyDown)
{
	ImGui::FScopedContext ScopedContext(Context);
	
	if (!ScopedContext->IsInputEnabled())
	{
		return FReply::Unhandled();
	}

	const FKey& Key = Event.GetKey();
	if (ShouldConsumeAndIgnoreKey(Key))
	{
		return FReply::Handled();
	}
	
	if (!ShouldHandleKeyEvent(Event) || ShouldPassthroughKeyboardInput())
	{
		return FReply::Unhandled();
	}

	ImGuiIO& IO = ImGui::GetIO();
	IO.AddKeyEvent(ImGui::ToImGuiKey(Key), bKeyDown);
	IO.AddKeyEvent(ImGuiMod_Ctrl, Event.IsControlDown());
	IO.AddKeyEvent(ImGuiMod_Shift, Event.IsShiftDown());
	IO.AddKeyEvent(ImGuiMod_Alt, Event.IsAltDown());
	IO.AddKeyEvent(ImGuiMod_Super, Event.IsCommandDown());
	
	return FReply::Handled();
}

FReply SImGuiOverlay::HandleMouseButtonEvent(const FPointerEvent& Event, bool bKeyDown)
{
	ImGui::FScopedContext ScopedContext(Context);
	
	if (!ScopedContext->IsInputEnabled())
	{
		return FReply::Unhandled();
	}
	
	const FKey Key = Event.GetEffectingButton();
	if (ShouldConsumeAndIgnoreKey(Key))
	{
		return FReply::Handled();
	}

	if (ShouldPassthroughMouseInput())
	{
		return FReply::Unhandled();
	}
	
	ImGuiIO& IO = ImGui::GetIO();
	
	const ImGuiMouseButton_ MouseButton = ImGui::ToImGuiMouseButton(Key);
	if (MouseButton < 3)
	{
		IO.AddMouseButtonEvent(MouseButton, bKeyDown);
	}
	
	return bKeyDown ? FReply::Handled().CaptureMouse(AsShared()) : FReply::Handled().ReleaseMouseCapture();
}

bool SImGuiOverlay::ShouldHandleKeyEvent(const FKeyEvent& KeyEvent) const
{
	ImGui::FScopedContext ScopedContext(Context);
	
#if WITH_EDITOR
	// If it's the end PIE session key, do not handle it.
	static TSharedPtr<FUICommandInfo> StopPieCommand = FInputBindingManager::Get().FindCommandInContext("PlayWorld", "StopPlaySession");
	if (StopPieCommand.IsValid())
	{
		const FInputChord InputChord = FInputChord(KeyEvent.GetKey(), KeyEvent.IsShiftDown(), KeyEvent.IsControlDown(), KeyEvent.IsAltDown(), KeyEvent.IsCommandDown());
		if (StopPieCommand->HasActiveChord(InputChord))
		{
			return false;
		}
	}
#endif

#if WITH_ENGINE
	const bool bControlPressed = KeyEvent.IsControlDown();
	const bool bShiftPressed = KeyEvent.IsShiftDown();
	const bool bAltPressed = KeyEvent.IsAltDown();
	const bool bCmdPressed = KeyEvent.IsCommandDown();
	
	// If it's bound to open the console, do not handle it.
	if (!bControlPressed && !bShiftPressed && !bAltPressed && !bCmdPressed)
	{
		const UInputSettings* const InputSettings = GetDefault<UInputSettings>();
		if (IsValid(InputSettings) && InputSettings->ConsoleKeys.Contains(KeyEvent.GetKey()))
		{
			return false;
		}
	}
	
	// If it's bound to any existing commands for this viewports player controller, do not handle it.
	APlayerController* const PlayerController = ScopedContext->GetPlayerControllerFromViewport();
	if (IsValid(PlayerController) && IsValid(PlayerController->PlayerInput))
	{
		for (const FKeyBind& KeyBind : PlayerController->PlayerInput->DebugExecBindings)
		{
			// Taken from UPlayerInput::GetBind
			const FKey Key = KeyEvent.GetKey();
			if (KeyBind.Key == Key && !KeyBind.bDisabled)
			{
				if ((!KeyBind.Control || bControlPressed) && (!KeyBind.Shift || bShiftPressed) && (!KeyBind.Alt || bAltPressed) && (!KeyBind.Cmd || bCmdPressed)
					&&	(!KeyBind.bIgnoreCtrl || !bControlPressed) && (!KeyBind.bIgnoreShift || !bShiftPressed) && (!KeyBind.bIgnoreAlt || !bAltPressed) && (!KeyBind.bIgnoreCmd || !bCmdPressed))
				{
					return false;
				}
			}
		}
	}
#endif
	
	return true;
}

bool SImGuiOverlay::ShouldConsumeAndIgnoreKey(const FKey& Key) const
{
	ImGui::FScopedContext ScopedContext(Context);

	for (const TPair<FString, FImGuiInputWhitelist>& Whitelist : ScopedContext->GetInputWhitelists())
	{
		const TArray<FKey>& Keys = Whitelist.Value.GetKeys();
		if (!Keys.Contains(Key))
		{
			return true;
		}
	}

	return false;
}

bool SImGuiOverlay::ShouldPassthroughKeyboardInput() const
{
	ImGui::FScopedContext ScopedContext(Context);
	if (!bMainViewport || !ScopedContext->GetInputWhitelists().IsEmpty())
	{
		return false;
	}
	
	ImGuiIO& IO = ImGui::GetIO();
	if (!IO.WantCaptureKeyboard && Context->CanKeyboardPassthrough())
	{
		return true;
	}

	return false;
}

bool SImGuiOverlay::ShouldPassthroughMouseInput() const
{
	ImGui::FScopedContext ScopedContext(Context);
	if (!bMainViewport || !ScopedContext->GetInputWhitelists().IsEmpty())
	{
		return false;
	}
	
	ImGuiIO& IO = ImGui::GetIO();
	if (!IO.WantCaptureMouse && Context->CanMousePassthrough())
	{
		return true;
	}

	return false;
}