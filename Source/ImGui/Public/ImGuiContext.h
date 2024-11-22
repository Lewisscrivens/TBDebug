#pragma once

#include <Templates/SharedPointer.h>

#if WITH_ENGINE
#include <Engine/Texture2D.h>
#include <UObject/StrongObjectPtr.h>
#endif

class SWindow;
class SImGuiOverlay;
class UGameViewportClient;
class ULocalPlayer;
class UPlayerInput;
class APlayerController;

struct FKey;
struct FDisplayMetrics;
struct FSlateBrush;
struct ImGuiContext;
struct ImGuiViewport;
struct ImPlotContext;

enum class EImGuiInputMode : uint8
{
	None,			// ImGui input processing is disabled.
	AllInput,		// All keystrokes and mouse input is processed by the FImGuiInputProcessor.
	ConsumeInput	// All keystrokes and mouse input are consumed and keys are only processed when added to the BoundKeys list.
};

struct IMGUI_API FImGuiViewportData
{
	/// Returns the existing viewport data
	static FImGuiViewportData* Get(ImGuiViewport* Viewport);
	
	/// Returns the existing viewport data or creates one
	static FImGuiViewportData* GetOrCreate(ImGuiViewport* Viewport);

	TWeakPtr<SWindow> Window = nullptr;
	TWeakPtr<SImGuiOverlay> Overlay = nullptr;
};

class IMGUI_API FImGuiContext : public TSharedFromThis<FImGuiContext>
{
public:
	
	/// Creates a managed ImGui context
	static TSharedRef<FImGuiContext> Create();

	/// Returns an existing managed ImGui context
	static TSharedPtr<FImGuiContext> Get(const ImGuiContext* Context);

	~FImGuiContext();

	/// Begins a new frame
	void BeginFrame();

	/// Ends the current frame
	void EndFrame();

	/// Listens for remote connections
	bool Listen(int16 Port);

	/// Connects to a remote host
	bool Connect(const FString& Host, int16 Port);

	/// Closes all remote connections
	void Disconnect();

	/// Set's this contexts ImGui input mode.
	void SetInputMode(const EImGuiInputMode InInputMode, bool bFlushInput);

	/// Returns this contexts ImGui input mode.
	EImGuiInputMode GetInputMode() const;

	/// Returns true if input is enabled.
	/// @note This does check other flags other than the input mode.
	bool IsInputEnabled() const;

	/// Flush any internally tracked input states for ImGui IO.
	void FlushInput() const;

	/// Should an input event be handled by ImGui?
	bool ShouldHandleKeyEvent(const FKeyEvent& KeyEvent);

	/// Return the current slate window belonging to the active ImGui window.
	TSharedPtr<SWindow> GetCurrentSlateWindow() const;
	
	/// Return true if the current active ImGui window is the foreground window. False otherwise.
	bool IsForegroundWindow() const;

	/// Returns local players controller using the cached game viewport.
	APlayerController* GetPlayerControllerFromViewport() const;

	/// Access to the underlying ImGui context
	operator ImGuiContext*() const;

	/// Access to the underlying ImPlot context
	operator ImPlotContext*() const;

#pragma region BoundInputOnly
	
	/// Add key to process in BoundInputOnly ImGui input mode.
	void AddBoundKey(const FKey& Key);

	/// Remove key to process in BoundInputOnly ImGui input mode.
	void RemoveBoundKey(const FKey& Key);

	/// Add keys to process in BoundInputOnly ImGui input mode.
	void AddBoundKeys(const TArray<FKey>& Keys);

	/// Remove keys to process in BoundInputOnly ImGui input mode.
	void RemoveBoundKeys(const TArray<FKey>& Keys);

	/// Clears all bound keys processed when in BoundInputOnly ImGui input mode.
	void ClearBoundKeys();

	/// Returns list of all bound keys processed when in BoundInputOnly ImGui input mode.
	const TArray<FKey>& GetBoundKeys() const;

	/// Returns true if a given key is bound for ImGui when in the BoundInputOnly ImGui input mode. False otherwise.
	bool IsKeyBound(const FKey& Key) const;

#pragma endregion 

private:
	
	void Initialize();
	void OnDisplayMetricsChanged(const FDisplayMetrics& DisplayMetrics);

	ImGuiContext* Context = nullptr;
	ImPlotContext* PlotContext = nullptr;

	char IniFilenameUtf8[1024] = {};
	char LogFilenameUtf8[1024] = {};
	TArray<char> ClipboardBuffer;
	
	bool bIsRemote = false;

#if WITH_ENGINE
	TStrongObjectPtr<UTexture2D> FontAtlasTexturePtr = nullptr;
#else
	TSharedPtr<FSlateBrush> FontAtlasTexturePtr = nullptr;
#endif

	TObjectPtr<UGameViewportClient> GameViewport = nullptr;
	EImGuiInputMode InputMode = EImGuiInputMode::None;
	TArray<FKey> BoundKeys;
};