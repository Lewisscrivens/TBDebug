#pragma once

#include <Widgets/SLeafWidget.h>

#include <imgui.h>

struct FImGuiDrawCmd
{
	FImGuiDrawCmd() = default;
	explicit FImGuiDrawCmd(ImDrawCmd Source);
	~FImGuiDrawCmd();
	
	const FSlateResourceHandle& GetResourceHandle() const;
	
	ImVec4 ClipRect = ImVec4();
	uint32 VtxOffset = 0;
	uint32 IdxOffset = 0;
	uint32 ElemCount = 0;
	
private:

	FSlateBrush TextureBrush;
	mutable FSlateResourceHandle TextureHandle;
	
#if WITH_ENGINE
	TWeakObjectPtr<UTexture> Texture = nullptr;
#endif
};

struct FImGuiDrawList
{
	FImGuiDrawList() = default;
	explicit FImGuiDrawList(ImDrawList* Source);

	ImVector<ImDrawVert> VtxBuffer;
	ImVector<ImDrawIdx> IdxBuffer;
	
	TArray<FImGuiDrawCmd> CmdBuffer;
};

struct FImGuiDrawData
{
	FImGuiDrawData() = default;
	explicit FImGuiDrawData(const ImDrawData* Source);

	bool bValid = false;
	
	int32 TotalIdxCount = 0;
	int32 TotalVtxCount = 0;
	
	TArray<FImGuiDrawList> DrawLists;
	
	FVector2f DisplayPos = FVector2f::ZeroVector;
	FVector2f DisplaySize = FVector2f::ZeroVector;
	FVector2f FrameBufferScale = FVector2f::ZeroVector;
};

class SImGuiOverlay : public SLeafWidget
{
public:

	SLATE_BEGIN_ARGS(SImGuiOverlay)
		: _MainViewport(true)
	{}
		SLATE_ATTRIBUTE(bool, MainViewport)
		SLATE_ARGUMENT(TSharedPtr<FImGuiContext>, Context);
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	~SImGuiOverlay();

	/// Begin SLeafWidget Override
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;
	/// End SLeafWidget Override

	/// Begin SWidget Override
	virtual bool SupportsKeyboardFocus() const override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& Event) override;
	virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& Event) override;
	virtual FReply OnKeyChar(const FGeometry& MyGeometry, const FCharacterEvent& Event) override;
	virtual FReply OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& Event) override;
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& FocusEvent) override;
	virtual void OnFocusLost(const FFocusEvent& InFocusEvent) override;
	/// End SWidget Override

	TSharedPtr<FImGuiContext> GetContext() const;
	void SetDrawData(const ImDrawData* InDrawData);
	
protected:

	/// @brief Update widgets visibility state based off input mode.
	void UpdateVisibility();

	/// @brief Ran when this overlays context ImGui input is enabled/disabled.
	void OnInputStateChangedEvent(bool bInputEnabled);

	/// @brief Handle any Key event and pass it through to the ImGui input layer.
	FReply HandleKeyEvent(const FKeyEvent& Event, bool bKeyDown);
	
	/// @brief Handle any Mouse Button event and pass it through to the ImGui input layer.
	FReply HandleMouseButtonEvent(const FPointerEvent& Event, bool bKeyDown);

	/// @brief Should an input event be handled by ImGui?
	bool ShouldHandleKeyEvent(const FKeyEvent& KeyEvent) const;

	/// @brief Should an input event be consumed and ignored?
	bool ShouldConsumeAndIgnoreKey(const FKey& Key) const;

	/// @brief Should input from the keyboard be marked unhandled and passed through the widget?
	bool ShouldPassthroughKeyboardInput() const;

	/// @brief Should input from the mouse be marked unhandled and passed through the widget?
	bool ShouldPassthroughMouseInput() const;
	
private:
	
	TSharedPtr<FImGuiContext> Context = nullptr;
	FImGuiDrawData DrawData;
	FDelegateHandle InputModeUpdated;
	bool bMainViewport = false;
};