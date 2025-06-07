#include "ImGuiContext.h"

#include <Framework/Application/SlateApplication.h>
#include <HAL/LowLevelMemTracker.h>
#include <HAL/PlatformApplicationMisc.h>
#include <HAL/PlatformProcess.h>
#include <HAL/PlatformString.h>
#include <HAL/UnrealMemory.h>
#include <Misc/EngineVersionComparison.h>
#include <Widgets/SWindow.h>

#if WITH_ENGINE
#include <ImageUtils.h>
#include <Engine/World.h>
#include <GameFramework/PlayerController.h>
#endif

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
#include <imgui_internal.h>
#include <implot.h>
#define NETIMGUI_IMPLEMENTATION
#include <NetImGui_Api.h>
THIRD_PARTY_INCLUDES_END

#include "SImGuiOverlay.h"

#include "Fonts/FontAwesome.h"
#include "Fonts/FontAwesomeHelpers.h"

FImGuiViewportData* FImGuiViewportData::GetOrCreate(ImGuiViewport* Viewport)
{
	if (!Viewport)
	{
		return nullptr;
	}

	FImGuiViewportData* ViewportData = static_cast<FImGuiViewportData*>(Viewport->PlatformUserData);
	if (!ViewportData)
	{
		ViewportData = new FImGuiViewportData();
		Viewport->PlatformUserData = ViewportData;
	}

	return ViewportData;
}

static void* ImGui_MemAlloc(size_t Size, void* UserData)
{
	LLM_SCOPE_BYNAME(TEXT("ImGui"));
	return FMemory::Malloc(Size);
}

static void ImGui_MemFree(void* Ptr, void* UserData)
{
	FMemory::Free(Ptr);
}

static void ImGui_CreateWindow(ImGuiViewport* Viewport)
{
	FImGuiViewportData* ViewportData = FImGuiViewportData::GetOrCreate(Viewport);
	if (ViewportData)
	{
		const FImGuiViewportData* MainViewportData = FImGuiViewportData::GetOrCreate(ImGui::GetMainViewport());
		const TSharedPtr<SWindow> ParentWindow = MainViewportData ? MainViewportData->Window.Pin() : nullptr;

		const bool bTooltipWindow = (Viewport->Flags & ImGuiViewportFlags_TopMost);
		const bool bPopupWindow = (Viewport->Flags & ImGuiViewportFlags_NoTaskBarIcon);
		const bool bNoFocusOnAppearing = (Viewport->Flags & ImGuiViewportFlags_NoFocusOnAppearing);
		
		// #TODO(Ves): Still blits a black background in the window frame :(
		static FWindowStyle WindowStyle = FWindowStyle()
		                                  .SetActiveTitleBrush(FSlateNoResource())
		                                  .SetInactiveTitleBrush(FSlateNoResource())
		                                  .SetFlashTitleBrush(FSlateNoResource())
		                                  .SetOutlineBrush(FSlateNoResource())
		                                  .SetBorderBrush(FSlateNoResource())
		                                  .SetBackgroundBrush(FSlateNoResource())
		                                  .SetChildBackgroundBrush(FSlateNoResource());

		const TSharedRef<SWindow> Window =
			SAssignNew(ViewportData->Window, SWindow)
			.Type(bTooltipWindow ? EWindowType::ToolTip : EWindowType::Normal)
			.Style(&WindowStyle)
			.ScreenPosition(FVector2f(Viewport->Pos))
			.ClientSize(FVector2f(Viewport->Size))
			.SupportsTransparency(EWindowTransparency::PerWindow)
			.SizingRule(ESizingRule::UserSized)
			.IsPopupWindow(bTooltipWindow || bPopupWindow)
			.IsTopmostWindow(bTooltipWindow)
			.FocusWhenFirstShown(!bNoFocusOnAppearing)
			.ActivationPolicy(bNoFocusOnAppearing ? EWindowActivationPolicy::Never : EWindowActivationPolicy::Always)
			.HasCloseButton(false)
			.SupportsMaximize(false)
			.SupportsMinimize(false)
			.CreateTitleBar(false)
			.LayoutBorder(0)
			.UserResizeBorder(0)
			.UseOSWindowBorder(false)
			[
				SAssignNew(ViewportData->Overlay, SImGuiOverlay)
				.MainViewport(false)
				.Context(FImGuiContext::Get(ImGui::GetCurrentContext()))
			];

		if (ParentWindow.IsValid())
		{
			FSlateApplication::Get().AddWindowAsNativeChild(Window, ParentWindow.ToSharedRef());
		}
		else
		{
			FSlateApplication::Get().AddWindow(Window);
		}
	}
}

static void ImGui_DestroyWindow(ImGuiViewport* Viewport)
{
	if (const FImGuiViewportData* const ViewportData = FImGuiViewportData::GetOrCreate(Viewport))
	{
		if (!(Viewport->Flags & ImGuiViewportFlags_OwnedByApp))
		{
			if (const TSharedPtr<SWindow> Window = ViewportData->Window.Pin())
			{
				Window->RequestDestroyWindow();
			}
		}
		
		Viewport->PlatformUserData = nullptr;
		delete ViewportData;
	}
}

static void ImGui_ShowWindow(ImGuiViewport* Viewport)
{
	if (const FImGuiViewportData* const ViewportData = FImGuiViewportData::GetOrCreate(Viewport))
	{
		if (const TSharedPtr<SWindow> Window = ViewportData->Window.Pin())
		{
			Window->ShowWindow();
		}
	}
}

static void ImGui_SetWindowPos(ImGuiViewport* Viewport, ImVec2 Pos)
{
	if (const FImGuiViewportData* const ViewportData = FImGuiViewportData::GetOrCreate(Viewport))
	{
		if (const TSharedPtr<SWindow> Window = ViewportData->Window.Pin())
		{
			Window->MoveWindowTo(FVector2f(Pos));
		}
	}
}

static ImVec2 ImGui_GetWindowPos(ImGuiViewport* Viewport)
{
	if (const FImGuiViewportData* const ViewportData = FImGuiViewportData::GetOrCreate(Viewport))
	{
		if (const TSharedPtr<SImGuiOverlay> Overlay = ViewportData->Overlay.Pin())
		{
			return Overlay->GetTickSpaceGeometry().GetAbsolutePosition();
		}
	}

	return FVector2f::ZeroVector;
}

static void ImGui_SetWindowSize(ImGuiViewport* Viewport, ImVec2 Size)
{
	if (const FImGuiViewportData* const ViewportData = FImGuiViewportData::GetOrCreate(Viewport))
	{
		if (const TSharedPtr<SWindow> Window = ViewportData->Window.Pin())
		{
			Window->Resize(FVector2f(Size));
		}
	}
}

static ImVec2 ImGui_GetWindowSize(ImGuiViewport* Viewport)
{
	if (const FImGuiViewportData* const ViewportData = FImGuiViewportData::GetOrCreate(Viewport))
	{
		if (const TSharedPtr<SImGuiOverlay> Overlay = ViewportData->Overlay.Pin())
		{
			return Overlay->GetTickSpaceGeometry().GetAbsoluteSize();
		}
	}

	return FVector2f::ZeroVector;
}

static void ImGui_SetWindowFocus(ImGuiViewport* Viewport)
{
	if (const FImGuiViewportData* const ViewportData = FImGuiViewportData::GetOrCreate(Viewport))
	{
		if (const TSharedPtr<SWindow> Window = ViewportData->Window.Pin())
		{
			if (const TSharedPtr<FGenericWindow> NativeWindow = Window->GetNativeWindow())
			{
				NativeWindow->BringToFront();
				NativeWindow->SetWindowFocus();
			}
		}
	}
}

static bool ImGui_GetWindowFocus(ImGuiViewport* Viewport)
{
	if (const FImGuiViewportData* const ViewportData = FImGuiViewportData::GetOrCreate(Viewport))
	{
		if (const TSharedPtr<SWindow> Window = ViewportData->Window.Pin())
		{
			if (const TSharedPtr<FGenericWindow> NativeWindow = Window->GetNativeWindow())
			{
				return NativeWindow->IsForegroundWindow();
			}
		}
	}

	return false;
}

static bool ImGui_GetWindowMinimized(ImGuiViewport* Viewport)
{
	if (const FImGuiViewportData* const ViewportData = FImGuiViewportData::GetOrCreate(Viewport))
	{
		if (const TSharedPtr<SWindow> Window = ViewportData->Window.Pin())
		{
			return Window->IsWindowMinimized();
		}
	}

	return false;
}

static void ImGui_SetWindowTitle(ImGuiViewport* Viewport, const char* Title)
{
	if (const FImGuiViewportData* const ViewportData = FImGuiViewportData::GetOrCreate(Viewport))
	{
		if (const TSharedPtr<SWindow> Window = ViewportData->Window.Pin())
		{
			Window->SetTitle(FText::FromString(UTF8_TO_TCHAR(Title)));
		}
	}
}

static void ImGui_SetWindowAlpha(ImGuiViewport* Viewport, float Alpha)
{
	if (const FImGuiViewportData* const ViewportData = FImGuiViewportData::GetOrCreate(Viewport))
	{
		if (const TSharedPtr<SWindow> Window = ViewportData->Window.Pin())
		{
			Window->SetOpacity(Alpha);
		}
	}
}

static void ImGui_RenderWindow(ImGuiViewport* Viewport, void* UserData)
{
	if (const FImGuiViewportData* const ViewportData = FImGuiViewportData::GetOrCreate(Viewport))
	{
		if (const TSharedPtr<SImGuiOverlay> Overlay = ViewportData->Overlay.Pin())
		{
			Overlay->SetDrawData(Viewport->DrawData);
		}
	}
}

const char* ImGui_GetClipboardText(ImGuiContext* Context)
{
	TArray<char>* ClipboardBuffer = static_cast<TArray<char>*>(Context->PlatformIO.Platform_ClipboardUserData);
	if (ClipboardBuffer)
	{
		FString ClipboardText;
		FPlatformApplicationMisc::ClipboardPaste(ClipboardText);
		ClipboardBuffer->SetNumUninitialized(FPlatformString::ConvertedLength<UTF8CHAR>(*ClipboardText));
		FPlatformString::Convert(reinterpret_cast<UTF8CHAR*>(ClipboardBuffer->GetData()), ClipboardBuffer->Num(), *ClipboardText, ClipboardText.Len() + 1);
		return ClipboardBuffer->GetData();
	}
	return nullptr;
}

void ImGui_SetClipboardText(ImGuiContext* Context, const char* ClipboardText)
{
	FPlatformApplicationMisc::ClipboardCopy(UTF8_TO_TCHAR(ClipboardText));
}

static bool ImGui_OpenInShell(ImGuiContext* Context, const char* Path)
{
	return FPlatformProcess::LaunchFileInDefaultExternalApplication(UTF8_TO_TCHAR(Path));
}

FImGuiInputWhitelist::FImGuiInputWhitelist(const TArray<FKey>& InKeys)
{
	Keys = InKeys;
}

const TArray<FKey>& FImGuiInputWhitelist::GetKeys() const
{
	return Keys;
}

TSharedRef<FImGuiContext> FImGuiContext::Create()
{
	TSharedRef<FImGuiContext> Context = MakeShared<FImGuiContext>();
	Context->Initialize();
	return Context;
}

TSharedPtr<FImGuiContext> FImGuiContext::Get(const ImGuiContext* Context)
{
	if (Context && Context->IO.UserData)
	{
		// Expects that the provided context is owned by a live FImGuiContext
		return static_cast<FImGuiContext*>(Context->IO.UserData)->AsShared();
	}

	return nullptr;
}

void FImGuiContext::Initialize()
{
	ImGui::SetAllocatorFunctions(ImGui_MemAlloc, ImGui_MemFree);

	IMGUI_CHECKVERSION();

	Context = ImGui::CreateContext();
	PlotContext = ImPlot::CreateContext();

#if WITH_ENGINE
	GameViewport = GEngine->GameViewport;
#endif

	ImGui::FScopedContext ScopedContext(AsShared());

	NetImgui::Startup();

	ImGuiIO& IO = ImGui::GetIO();
	IO.UserData = this;

	IO.ConfigNavMoveSetMousePos = true;
	IO.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	IO.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
	IO.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	IO.ConfigFlags |= ImGuiConfigFlags_DpiEnableScaleViewports;

	IO.BackendFlags |= ImGuiBackendFlags_HasMouseCursors;
	IO.BackendFlags |= ImGuiBackendFlags_HasSetMousePos;
	IO.BackendFlags |= ImGuiBackendFlags_PlatformHasViewports;
	IO.BackendFlags |= ImGuiBackendFlags_RendererHasViewports;
	IO.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;

	const FString IniFilename = GetImGuiConfigPath();
	FPlatformString::Convert(reinterpret_cast<UTF8CHAR*>(IniFilenameUtf8), UE_ARRAY_COUNT(IniFilenameUtf8), *IniFilename, IniFilename.Len() + 1);
	IO.IniFilename = IniFilenameUtf8;

	const FString LogFilename = GetImGuiLogPath();
	FPlatformString::Convert(reinterpret_cast<UTF8CHAR*>(LogFilenameUtf8), UE_ARRAY_COUNT(LogFilenameUtf8), *LogFilename, LogFilename.Len() + 1);
	IO.LogFilename = LogFilenameUtf8;
	
	ImGuiPlatformIO& PlatformIO = ImGui::GetPlatformIO();

	PlatformIO.Platform_CreateWindow = ImGui_CreateWindow;
	PlatformIO.Platform_DestroyWindow = ImGui_DestroyWindow;
	PlatformIO.Platform_ShowWindow = ImGui_ShowWindow;
	PlatformIO.Platform_SetWindowPos = ImGui_SetWindowPos;
	PlatformIO.Platform_GetWindowPos = ImGui_GetWindowPos;
	PlatformIO.Platform_SetWindowSize = ImGui_SetWindowSize;
	PlatformIO.Platform_GetWindowSize = ImGui_GetWindowSize;
	PlatformIO.Platform_SetWindowFocus = ImGui_SetWindowFocus;
	PlatformIO.Platform_GetWindowFocus = ImGui_GetWindowFocus;
	PlatformIO.Platform_GetWindowMinimized = ImGui_GetWindowMinimized;
	PlatformIO.Platform_SetWindowTitle = ImGui_SetWindowTitle;
	PlatformIO.Platform_SetWindowAlpha = ImGui_SetWindowAlpha;
	PlatformIO.Platform_RenderWindow = ImGui_RenderWindow;

	PlatformIO.Platform_ClipboardUserData = &ClipboardBuffer;
	PlatformIO.Platform_GetClipboardTextFn = ImGui_GetClipboardText;
	PlatformIO.Platform_SetClipboardTextFn = ImGui_SetClipboardText;
	PlatformIO.Platform_OpenInShellFn = ImGui_OpenInShell;

	// Add default font.
	const FString FontPath = FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Regular.ttf");
	if (FPaths::FileExists(*FontPath))
	{
		IO.Fonts->AddFontFromFileTTF(TCHAR_TO_UTF8(*FontPath), 16);
	}

	// Add FA Solid font.
	ImFontConfig AwesomeFontConfig = ImFontConfig();
	static constexpr ImWchar IconRanges[] = { ICON_MIN_FA, ICON_MAX_FA, 0 };

	// Prevent data from being cleared on ImGui shutdown since it doesn't own the data.
	AwesomeFontConfig.FontDataOwnedByAtlas = false;
	AwesomeFontConfig.FontData = (void*)GetFontAwesomeSolidData();
	AwesomeFontConfig.FontDataSize = fa_solid_900_size;
	AwesomeFontConfig.SizePixels = 14.0f;
	AwesomeFontConfig.GlyphRanges = IconRanges;
	AwesomeFontConfig.MergeMode = true;
	
	// With MergeMode false, this will allow the font to show up in the metric's ImGui window for better debugging.
	ImFormatString(AwesomeFontConfig.Name, IM_ARRAYSIZE(AwesomeFontConfig.Name), "%s, %.0fpx", "fa-solid-900.tff", AwesomeFontConfig.SizePixels);
	IO.Fonts->AddFont(&AwesomeFontConfig);

	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication& SlateApp = FSlateApplication::Get();
		
		// Enable multi-viewports support for Slate applications
		IO.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
		
		RefreshInputState();

		if (const TSharedPtr<GenericApplication> PlatformApplication = SlateApp.GetPlatformApplication())
		{
			FDisplayMetrics DisplayMetrics;
			FDisplayMetrics::RebuildDisplayMetrics(DisplayMetrics);
			PlatformApplication->OnDisplayMetricsChanged().AddSP(this, &FImGuiContext::OnDisplayMetricsChanged);
			OnDisplayMetricsChanged(DisplayMetrics);
		}

		SlateApp.OnApplicationActivationStateChanged().AddRaw(this, &FImGuiContext::OnApplicationActivationChanged);
		OnApplicationActivationChanged(true);
	}

	FCoreDelegates::OnBeginFrame.AddSP(this, &FImGuiContext::BeginFrame);
	FCoreDelegates::OnEndFrame.AddSP(this, &FImGuiContext::EndFrame);

	// Ensure main viewport data is created ahead of time
	FImGuiViewportData::GetOrCreate(ImGui::GetMainViewport());
}

FImGuiContext::~FImGuiContext()
{
	FCoreDelegates::OnBeginFrame.RemoveAll(this);
	FCoreDelegates::OnEndFrame.RemoveAll(this);
	
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication& SlateApp = FSlateApplication::Get();
		if (const TSharedPtr<GenericApplication> PlatformApplication = SlateApp.GetPlatformApplication())
		{
			PlatformApplication->OnDisplayMetricsChanged().RemoveAll(this);
		}
		
		SlateApp.OnApplicationActivationStateChanged().RemoveAll(this);
		
		if (bSlateThrottleDisabled)
		{
			FSlateThrottleManager::Get().DisableThrottle(false);
		}
	}
	
	NetImgui::Shutdown();
	
	if (PlotContext)
	{
		ImPlot::DestroyContext(PlotContext);
		PlotContext = nullptr;
	}

	if (Context)
	{
		ImGui::DestroyContext(Context);
		Context = nullptr;
	}
}

bool FImGuiContext::Listen(int16 Port)
{
	ImGui::FScopedContext ScopedContext(AsShared());

	TAnsiStringBuilder<128> ClientName;
	ClientName << FApp::GetProjectName();

	const int32 PieSessionId = UE::GetPlayInEditorID();
	if (PieSessionId > 0)
	{
		ClientName << " (" << PieSessionId << ")";
	}
	
	NetImgui::ConnectFromApp(ClientName.ToString(), Port);
	bIsRemote = true;

	return true;
}

bool FImGuiContext::Connect(const FString& Host, int16 Port)
{
	ImGui::FScopedContext ScopedContext(AsShared());

	TAnsiStringBuilder<128> ClientName;
	ClientName << FApp::GetProjectName();
	
	const int32 PieSessionId = UE::GetPlayInEditorID();
	if (PieSessionId > 0)
	{
		ClientName << " (" << PieSessionId << ")";
	}
	
	NetImgui::ConnectToApp(ClientName.ToString(), TCHAR_TO_ANSI(*Host), Port);
	bIsRemote = true;

	return true;
}

void FImGuiContext::Disconnect()
{
	if (bIsRemote)
	{
		NetImgui::Disconnect();
		bIsRemote = false;
	}
}

void FImGuiContext::SetInputEnabled(bool bEnableInput, bool bFlushInput)
{
	if (bIsInputEnabled == bEnableInput)
	{
		return;
	}
	
	bIsInputEnabled = bEnableInput;
	if (bFlushInput)
	{
		FlushInput();
	}

	OnInputStateChangedEvent.Broadcast(IsInputEnabled());
}

bool FImGuiContext::IsInputEnabled() const
{
#if WITH_EDITORONLY_DATA
	if (GIntraFrameDebuggingGameThread)
	{
		// Discard input events when the game thread is paused for debugging
		return false;
	}
#endif
	
	return bIsInputEnabled;
}

void FImGuiContext::FlushInput()
{
	ImGuiIO& IO = ImGui::GetIO();
	IO.ClearInputKeys();
	IO.ClearInputMouse();
}

void FImGuiContext::SetInputMousePassthrough(bool bPassthrough)
{
	bInputMousePassthrough = bPassthrough;
}

void FImGuiContext::SetInputKeyboardPassthrough(bool bPassthrough)
{
	bInputKeyboardPassthrough = bPassthrough;
}

bool FImGuiContext::CanMousePassthrough() const
{
	return bInputMousePassthrough;
}

bool FImGuiContext::CanKeyboardPassthrough() const
{
	return bInputKeyboardPassthrough;
}

void FImGuiContext::AddInputWhitelist(const FString& ContextID, const TArray<FKey>& ContextKeys)
{
	InputWhitelists.Add(ContextID, ContextKeys);
}

void FImGuiContext::RemoveInputWhitelist(const FString& ContextID)
{
	InputWhitelists.Remove(ContextID);
}

const TMap<FString, FImGuiInputWhitelist>& FImGuiContext::GetInputWhitelists() const
{
	return InputWhitelists;
}

FString FImGuiContext::GetImGuiConfigPath() const
{
	// Ensure each PIE session has a uniquely identifiable context
	const int32 PieSessionId = UE::GetPlayInEditorID();
	const FString ContextName = (PieSessionId > 0 ? FString::Printf(TEXT("ImGui_%i"), PieSessionId) : TEXT("ImGui"));
	return ImGui::ConfigDir() / ContextName + TEXT(".ini");
}

FString FImGuiContext::GetCustomImGuiConfigPath(const FString& FileName) const
{
	// Ensure each PIE session has a uniquely identifiable context
	const int32 PieSessionId = UE::GetPlayInEditorID();
	const FString ContextName = (PieSessionId > 0 ? FString::Printf(TEXT("ImGui_%i_%s"), PieSessionId, *FileName) : TEXT("ImGui"));
	return ImGui::ConfigDir() / ContextName + TEXT(".ini");
}

FString FImGuiContext::GetImGuiLogPath() const
{
	// Ensure each PIE session has a uniquely identifiable context
	const int32 PieSessionId = UE::GetPlayInEditorID();
	const FString ContextName = (PieSessionId > 0 ? FString::Printf(TEXT("ImGui_%i"), PieSessionId) : TEXT("ImGui"));
	return FPaths::ProjectLogDir() / ContextName + TEXT(".log");
}

FImGuiContext::operator ImGuiContext*() const
{
	return Context;
}

FImGuiContext::operator ImPlotContext*() const
{
	return PlotContext;
}

#if WITH_ENGINE
UGameViewportClient* FImGuiContext::GetGameViewport() const
{
	return GameViewport;
}

APlayerController* FImGuiContext::GetPlayerControllerFromViewport() const
{
	if (!ensureMsgf(IsValid(GameViewport), TEXT("No game viewport for this context? Cannot retrieve player controller!")))
	{
		return nullptr;
	}

	const UWorld* const CurrentWorld = GameViewport->GetWorld();
	if (!IsValid(CurrentWorld))
	{
		return nullptr;
	}

	return CurrentWorld->GetFirstPlayerController();
}
#endif

TSharedPtr<SWidget> FImGuiContext::GetMainViewportWidget() const
{
	if (const FImGuiViewportData* MainViewportData = FImGuiViewportData::GetOrCreate(ImGui::GetMainViewport()))
	{
		if (MainViewportData->Overlay.IsValid())
		{
			return MainViewportData->Overlay.Pin();
		}
	}

	return nullptr;
}

FImGuiStateChangedEvent& FImGuiContext::GetInputStateChangedEvent()
{
	return OnInputStateChangedEvent;
}

void FImGuiContext::OnDisplayMetricsChanged(const FDisplayMetrics& DisplayMetrics)
{
	ImGui::FScopedContext ScopedContext(AsShared());

	ImGuiPlatformIO& PlatformIO = ImGui::GetPlatformIO();
	PlatformIO.Monitors.resize(0);

	if (DisplayMetrics.MonitorInfo.IsEmpty())
	{
		ImGuiPlatformMonitor ImGuiMonitor;
		ImGuiMonitor.MainPos = FIntPoint(0, 0);
		ImGuiMonitor.MainSize = FIntPoint(DisplayMetrics.PrimaryDisplayWidth, DisplayMetrics.PrimaryDisplayHeight);
		ImGuiMonitor.WorkPos = FIntPoint(DisplayMetrics.PrimaryDisplayWorkAreaRect.Left, DisplayMetrics.PrimaryDisplayWorkAreaRect.Top);
		ImGuiMonitor.WorkSize = FIntPoint(DisplayMetrics.PrimaryDisplayWorkAreaRect.Right - DisplayMetrics.PrimaryDisplayWorkAreaRect.Left, DisplayMetrics.PrimaryDisplayWorkAreaRect.Bottom - DisplayMetrics.PrimaryDisplayWorkAreaRect.Top);
		ImGuiMonitor.DpiScale = 1.0f;

		PlatformIO.Monitors.push_front(ImGuiMonitor);
	}
	else
	{
		for (const FMonitorInfo& Monitor : DisplayMetrics.MonitorInfo)
		{
			ImGuiPlatformMonitor ImGuiMonitor;
			ImGuiMonitor.MainPos = FIntPoint(Monitor.DisplayRect.Left, Monitor.DisplayRect.Top);
			ImGuiMonitor.MainSize = FIntPoint(Monitor.DisplayRect.Right - Monitor.DisplayRect.Left, Monitor.DisplayRect.Bottom - Monitor.DisplayRect.Top);
			ImGuiMonitor.WorkPos = FIntPoint(Monitor.WorkArea.Left, Monitor.WorkArea.Top);
			ImGuiMonitor.WorkSize = FIntPoint(Monitor.WorkArea.Right - Monitor.WorkArea.Left, Monitor.WorkArea.Bottom - Monitor.WorkArea.Top);
			ImGuiMonitor.DpiScale = Monitor.DPI / 96.0f;
 
			if (Monitor.bIsPrimary)
			{
				PlatformIO.Monitors.push_front(ImGuiMonitor);
			}
			else
			{
				PlatformIO.Monitors.push_back(ImGuiMonitor);
			}
		}
	}
}

void FImGuiContext::OnApplicationActivationChanged(bool bIsActive)
{
	ImGui::FScopedContext ScopedContext(AsShared());
	
	ImGuiIO& IO = ImGui::GetIO();
	IO.AddFocusEvent(bIsActive);
}

void FImGuiContext::BeginFrame()
{
	if (Context->WithinFrameScope || (bIsRemote && !NetImgui::IsConnected()))
	{
		return;
	}

	ImGui::FScopedContext ScopedContext(AsShared());

	ImGuiIO& IO = ImGui::GetIO();

	IO.DeltaTime = FApp::GetDeltaTime();
	IO.DisplaySize = ImGui_GetWindowSize(ImGui::GetMainViewport());

	if (!IO.Fonts->IsBuilt() || !FontAtlasTexturePtr.IsValid())
	{
		uint8* TextureData;
		int32 TextureWidth, TextureHeight, BytesPerPixel;
		IO.Fonts->GetTexDataAsRGBA32(&TextureData, &TextureWidth, &TextureHeight, &BytesPerPixel);

#if WITH_ENGINE
		const FImageView TextureView(TextureData, TextureWidth, TextureHeight, ERawImageFormat::BGRA8);
		FontAtlasTexturePtr.Reset(FImageUtils::CreateTexture2DFromImage(TextureView));
#else
		FontAtlasTexturePtr = FSlateDynamicImageBrush::CreateWithImageData(
			 TEXT("ImGuiFontAtlas"), FVector2D(TextureWidth, TextureHeight),
			 TArray(TextureDataRaw, TextureWidth * TextureHeight * BytesPerPixel));
#endif
		
		IO.Fonts->SetTexID(FontAtlasTexturePtr.Get());
	}

	if (ScopedContext->IsInputEnabled())
	{
		RefreshInputState();
	}
	
	ImGui::NewFrame();
}

void FImGuiContext::EndFrame()
{
	if (!Context->WithinFrameScope)
	{
		return;
	}

	ImGui::FScopedContext ScopedContext(AsShared());
	
	if (FSlateApplication::IsInitialized())
	{
		ImGuiIO& IO = ImGui::GetIO();

		/// If any ImGui content is active, disable slate throttle.
		/// This ensures ImGui responsiveness outside of the app's tick state.
		const bool bShouldDisableSlateThrottle = IO.MetricsRenderWindows > 0;
		if (bSlateThrottleDisabled != bShouldDisableSlateThrottle)
		{
			bSlateThrottleDisabled = bShouldDisableSlateThrottle;
			FSlateThrottleManager::Get().DisableThrottle(bSlateThrottleDisabled);
		}
	}
	
	ImGui::Render();
	ImGui::UpdatePlatformWindows();
	
	if (!bIsRemote)
	{
		ImGui_RenderWindow(ImGui::GetMainViewport(), nullptr);
		ImGui::RenderPlatformWindowsDefault();
	}
}

void FImGuiContext::RefreshInputState()
{
	ImGui::FScopedContext ScopedContext(AsShared());
	
	ImGuiIO& IO = ImGui::GetIO();
	
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication& SlateApp = FSlateApplication::Get();

		// Refresh gamepad connection state from slate app.
		
		const bool bHasGamepad = (IO.BackendFlags & ImGuiBackendFlags_HasGamepad);
		if (bHasGamepad != SlateApp.IsGamepadAttached())
		{
			IO.BackendFlags ^= ImGuiBackendFlags_HasGamepad;
		}
		
		// Refresh mouse position from slate app.
		// This fixed the issues with dragging windows around outside-of the main viewport.
		
		if (IO.WantCaptureMouse)
		{
			FVector2f SlateMousePosition = SlateApp.GetCursorPos();
			if (!(IO.ConfigFlags & ImGuiConfigFlags_ViewportsEnable))
			{
				// Mouse position for single viewport mode is in client space
				SlateMousePosition -= ImGui::GetScreenSpaceAbsolutePosition();
			}

			IO.AddMousePosEvent(SlateMousePosition.X, SlateMousePosition.Y);
		}
	}
}