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

DECLARE_MULTICAST_DELEGATE_OneParam(FImGuiStateChangedEvent, bool /* Enabled or Disabled? */);

struct IMGUI_API FImGuiViewportData
{
	/// Returns the existing viewport data or creates one.
	static FImGuiViewportData* GetOrCreate(ImGuiViewport* Viewport);
	
	TWeakPtr<SWindow> Window = nullptr;
	TWeakPtr<SImGuiOverlay> Overlay = nullptr;
};

struct IMGUI_API FImGuiInputWhitelist
{
	FImGuiInputWhitelist() = default;
	FImGuiInputWhitelist(const TArray<FKey>& InKeys);

	const TArray<FKey>& GetKeys() const;
	
protected:
	
	TArray<FKey> Keys;
};

class IMGUI_API FImGuiContext : public TSharedFromThis<FImGuiContext>
{
public:
	
	/// @brief Creates a managed ImGui context
	static TSharedRef<FImGuiContext> Create();

	/// @brief Returns an existing managed ImGui context
	static TSharedPtr<FImGuiContext> Get(const ImGuiContext* Context);

	~FImGuiContext();

	/// @brief Begins a new frame
	void BeginFrame();

	/// @brief Ends the current frame
	void EndFrame();

	/// @brief Listens for remote connections
	bool Listen(int16 Port);

	/// @brief Connects to a remote host
	bool Connect(const FString& Host, int16 Port);

	/// @brief Closes all remote connections
	void Disconnect();

	/// @brief Set's this context's ImGui input state.
	/// @param bEnableInput Enable/disable the input.
	/// @param bFlushInput Flush/Reset all ImGui input states if the input state has changed?
	void SetInputEnabled(bool bEnableInput, bool bFlushInput = true);

	/// @brief Returns true if input is enabled.
	/// @note This does check other flags other than bIsInputEnabled.
	bool IsInputEnabled() const;

	/// @brief Flush any internally tracked input states for ImGui IO.
	void FlushInput();

	/// @brief Set this context's main viewport to allow input passthrough.
	void SetInputMousePassthrough(bool bPassthrough);

	/// @brief Set this context's main viewport to allow keyboard passthrough.
	void SetInputKeyboardPassthrough(bool bPassthrough);

	/// @brief Can the main viewport allow mouse input passthrough to the game viewport.
	bool CanMousePassthrough() const;

	/// @brief Can the main viewport allow keyboard input passthrough to the game viewport.
	bool CanKeyboardPassthrough() const;

	/// @brief Add new input whitelist.
	/// @note Remember to remove it when no longer needed!
	/// @note Whitelist for keys, if any are registered at-all only input in the whitelists will be processed.
	/// Everything else will be consumed and ignored.
	void AddInputWhitelist(const FString& ContextID, const TArray<FKey>& ContextKeys);

	/// @brief Remove new input whitelist.
	void RemoveInputWhitelist(const FString& ContextID);

	/// @brief Get active input whitelists.
	const TMap<FString, FImGuiInputWhitelist>& GetInputWhitelists() const;

	/// @brief Get the ImGui config file path for this context.
	FString GetImGuiConfigPath() const;
	
	/// @brief Get a custom ImGui config file path for this context.
	FString GetCustomImGuiConfigPath(const FString& FileName) const;

	/// @brief Get the ImGui log file path for this context.
	FString GetImGuiLogPath() const;
	
#if WITH_ENGINE
	/// @brief Returns the engines game viewport.
	UGameViewportClient* GetGameViewport() const;
	
	/// @brief Returns local players controller using the cached game viewport.
	APlayerController* GetPlayerControllerFromViewport() const;
#endif

	/// @brief Returns this contexts main viewport widget.
	TSharedPtr<SWidget> GetMainViewportWidget() const;
	
	/// @brief Returns delegate called for this context when input is enabled/disabled.
	FImGuiStateChangedEvent& GetInputStateChangedEvent();

	/// @brief Access to the underlying ImGui context
	operator ImGuiContext*() const;

	/// @brief Access to the underlying ImPlot context
	operator ImPlotContext*() const;

private:
	
	void Initialize();
	void OnDisplayMetricsChanged(const FDisplayMetrics& DisplayMetrics);
	void OnApplicationActivationChanged(bool bIsActive);
	void RefreshInputState();

	ImGuiContext* Context = nullptr;
	ImPlotContext* PlotContext = nullptr;
	
	char IniFilenameUtf8[1024] = {};
	char LogFilenameUtf8[1024] = {};
	TArray<char> ClipboardBuffer;
	
	bool bIsInputEnabled = false;
	bool bInputMousePassthrough = false;
	bool bInputKeyboardPassthrough = false;
	
	bool bIsRemote = false;
	bool bSlateThrottleDisabled = false;
	
	TMap<FString, FImGuiInputWhitelist> InputWhitelists;

#if WITH_ENGINE
	TStrongObjectPtr<UTexture2D> FontAtlasTexturePtr = nullptr;
	TObjectPtr<UGameViewportClient> GameViewport = nullptr;
#else
	TSharedPtr<FSlateBrush> FontAtlasTexturePtr = nullptr;
#endif

	FImGuiStateChangedEvent OnInputStateChangedEvent;
};