#pragma once

#include <Templates/SharedPointer.h>

#include <Engine/Texture2D.h>
#include <UObject/StrongObjectPtr.h>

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

struct IMGUI_API FImGuiViewportData
{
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

	/// Activates/Deactivates input for ImGui contexts input processor.
	/// @note OverrideKeys will still be active no matter what.
	void SetInputEnabled(bool bEnabled, bool bFlushInput = false);

	/// Is input enabled for ImGui contexts.
	/// @note OverrideKeys will still be active no matter what.
	bool IsInputEnabled() const;

	/// Activates/Deactivates the engine input in general.
	/// @note OverrideKeys will still be active no matter what.
	void SetEngineInputEnabled(bool bEnabled, bool bFlushInput = false);

	/// Is input enabled for ImGui contexts.
	/// @note OverrideKeys will still be active no matter what.
	bool IsEngineInputEnabled() const;

	/// Should an input event be handled by ImGui?
	bool ShouldHandleKeyEvent(const FKeyEvent& KeyEvent);

	/// Return if the current ImGui context is the foreground window.
	bool IsForegroundWindow() const;

	/// Access to the underlying ImGui context
	operator ImGuiContext*() const;

	/// Access to the underlying ImPlot context
	operator ImPlotContext*() const;

	/// Returns local players input using the cached game viewport.
	UPlayerInput* GetPlayerInput() const;

	/// Returns local players controller using the cached game viewport.
	APlayerController* GetLocalPlayerController() const;

	/// Override a given key where even if ImGui input is disabled this key will still be processed.
	void AddOverrideKey(const FKey Key);

	// Remove a given overriden key.
	void RemoveOverrideKey(const FKey Key);

	/// Override a given list of keys where even if ImGui input is disabled they will still be processed.
	void AddOverrideKeys(const TArray<FKey>& Keys);

	/// Remove a given list of overriden keys.
	void RemoveOverrideKeys(const TArray<FKey>& Keys);

	/// Clears all overriden keys.
	void ClearOverrideKeys();

	/// Returns array containing all current overriden keys.
	const TArray<FKey>& GetOverrideKeys() const;

	/// Returns true if a given key is overriden for ImGui. False otherwise.
	bool IsKeyOverriden(const FKey Key) const;

private:
	
	void Initialize();

	void OnDisplayMetricsChanged(const FDisplayMetrics& DisplayMetrics);

	ImGuiContext* Context = nullptr;
	ImPlotContext* PlotContext = nullptr;

	char IniFilenameUtf8[1024] = {};
	char LogFilenameUtf8[1024] = {};
	TArray<char> ClipboardBuffer;
	
	bool bIsRemote = false;
	bool bInputEnabled = false;
	bool bEngineInputEnabled = true;
	bool bWasCursorVisible = false;

	TStrongObjectPtr<UTexture2D> FontAtlasTexturePtr = nullptr;
	TObjectPtr<UGameViewportClient> GameViewport = nullptr;
	TArray<FKey> OverrideKeys = {};
};