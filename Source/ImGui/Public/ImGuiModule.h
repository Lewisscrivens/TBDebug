#pragma once

#include <Misc/EngineVersionComparison.h>
#include <Modules/ModuleManager.h>

class FImGuiContext;
class SWindow;
class UGameViewportClient;

class IMGUI_API FImGuiModule : public IModuleInterface
{
	
public:
	
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/// @brief Returns this module's instance, loading it on demand if needed
	/// @note Beware of calling this during the shutdown phase as the module might have been unloaded already
	static FImGuiModule& Get();

	/// @brief Finds an ImGui context for an editor or game session.
	/// @param PieSessionId Optional target Play-in-Editor instance, defaults to the current instance
	/// @note If nothing is found, an invalid shared ptr is returned.
	TSharedPtr<FImGuiContext> FindSessionContext(const int32 PieSessionId = UE::GetPlayInEditorID());
	
	/// @brief Finds or creates an ImGui context for an editor or game session.
	/// @param PieSessionId Optional target Play-in-Editor instance, defaults to the current instance
	TSharedPtr<FImGuiContext> FindOrCreateSessionContext(const int32 PieSessionId = UE::GetPlayInEditorID());

	/// @brief Creates an ImGui context for a Slate window
	static TSharedPtr<FImGuiContext> CreateWindowContext(const TSharedRef<SWindow>& Window);

	/// @brief Creates an ImGui context for a game viewport
	static TSharedPtr<FImGuiContext> CreateViewportContext(UGameViewportClient* GameViewport);

private:
	
	void OnEndPIE(bool bIsSimulating);
	void OnViewportCreated() const;

	TMap<int32, TSharedPtr<FImGuiContext>> SessionContexts;
};