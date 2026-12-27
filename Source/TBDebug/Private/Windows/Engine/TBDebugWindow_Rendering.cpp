// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Rendering.h"

#include <Engine/Engine.h>
#include <Engine/GameViewportClient.h>
#include <Engine/EngineBaseTypes.h>
#include <GameFramework/PlayerController.h>
#include <BufferVisualizationData.h>
#include <DebugViewModeHelpers.h>
#include <EngineDefines.h>
#include <ShaderCompiler.h>
#include <ShowFlags.h>

#include "Library/TBDebugLibrary.h"
#include "Utils/TBDebugUtils.h"

struct FTBMaterialIteratorWithLambda
{
	typedef TFunction<void(const FString&, const UMaterialInterface*, const FText&)> LambdaFunctionType;
	LambdaFunctionType Lambda;

	inline FTBMaterialIteratorWithLambda(const LambdaFunctionType& InLambda)
		: Lambda(InLambda)
	{
	}

	inline void ProcessValue(const FString& InMaterialName, const UMaterialInterface* InMaterial, const FText& InDisplayName)
	{
		Lambda(InMaterialName, InMaterial, InDisplayName);
	}
};

struct FTBShowFlagGatherer
{
	TArray<TPair<uint32, FString>>& Names;

	bool OnEngineShowFlag(uint32 InIndex, const FString& InName)
	{
		Names.Emplace(InIndex, InName);
		return true;
	}

	bool OnCustomShowFlag(uint32 InIndex, const FString& InName)
	{
		Names.Emplace(InIndex, InName);
		return true;
	}
};

UTBDebugWindow_Rendering::UTBDebugWindow_Rendering()
{
	WindowSettings.WindowTitle = "Rendering";
	WindowSettings.MenuTitle = "Rendering";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Unreal engine rendering settings";
	WindowSettings.WindowSize = FVector2D(600.0, 550.0);
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_Rendering::OnWindowCreated()
{
	PopulateVisualizationBuffers();
	PopulateShowFlags();
}

void UTBDebugWindow_Rendering::DrawWindowContents()
{
	if (ImGui::BeginTabBar("##Rendering"))
	{
		if (ImGui::BeginTabItem("Scalability"))
		{
			DrawScalabilityTab();
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("View Mode"))
		{
			DrawViewModeTab();
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Show Flags"))
		{
			DrawShowFlagsTab();
			ImGui::EndTabItem();
		}

		ImGui::EndTabBar();
	}
}

void UTBDebugWindow_Rendering::DrawScalabilityTab()
{
	if (ImGui::BeginChild("##ScalabilityContents"))
	{
		Scalability::FQualityLevels ScalabilityQuality = Scalability::GetQualityLevels();
		bool bHasChanged = false;
		
		const int32 CurrentQualityLevel = ScalabilityQuality.GetSingleQualityLevel();
		const FString CurrentQualityLevelString = CurrentQualityLevel == -1 ?
			"Custom" : Scalability::GetQualityLevelText(CurrentQualityLevel, 5).ToString();
		
		if (ImGui::BeginTable("##ScalabilityTable", 2, FTBDebugUtils::DebugTableFlags))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
	
			ImGui::TableNextRowFirstColumn();
	
			if (ImGui::Selectable("Reset To Defaults", false, ImGuiSelectableFlags_SpanAllColumns))
			{
				ScalabilityQuality.SetFromSingleQualityLevel(1);
				bHasChanged = true;
			}

			ImGui::Spacing();
					
			ImGui::TableNextRowFirstColumn();
			
			ImGui::Text("Quality Level");
			ImGui::TableNextColumn();
	
			ImGui::SetNextItemSpan();
			if (ImGui::BeginCombo("##QualityLevel", TCHAR_TO_UTF8(*CurrentQualityLevelString)))
			{
				for (int32 i = 0; i < 5; ++i)
				{
					const FString QualityLevelString = Scalability::GetQualityLevelText(i, 5).ToString();
					if (ImGui::Selectable(TCHAR_TO_UTF8(*QualityLevelString), i == CurrentQualityLevel))
					{
						ScalabilityQuality.SetFromSingleQualityLevel(i);
						bHasChanged = true;
					}
				}
	
				ImGui::EndCombo();
			}
	
			ImGui::TableNextRowFirstColumn();
	
			ImGui::Text("ResolutionQuality");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			bHasChanged |= ImGui::DragFloat("##Res", &ScalabilityQuality.ResolutionQuality, 0.5f, Scalability::MinResolutionScale, Scalability::MaxResolutionScale);
	
			ImGui::TableNextRowFirstColumn();
			
			ImGui::Text("ViewDistanceQuality");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			const int32 MaxViewDistanceQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ViewDistanceQuality.NumLevels"))->GetInt();
			bHasChanged |= ImGui::DragInt("##View", &ScalabilityQuality.ViewDistanceQuality, 0.05f, 0, MaxViewDistanceQualityLevels - 1);
	
			ImGui::TableNextRowFirstColumn();
			
			ImGui::Text("AntiAliasingQuality");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			const int32 MaxAntiAliasingQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.AntiAliasingQuality.NumLevels"))->GetInt();
			bHasChanged |= ImGui::DragInt("##Alias", &ScalabilityQuality.AntiAliasingQuality, 0.05f, 0, MaxAntiAliasingQualityLevels - 1);
	
			ImGui::TableNextRowFirstColumn();
			
			ImGui::Text("ShadowQuality");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			const int32 MaxShadowQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ShadowQuality.NumLevels"))->GetInt();
			bHasChanged |= ImGui::DragInt("##Shadow", &ScalabilityQuality.ShadowQuality, 0.05f, 0, MaxShadowQualityLevels - 1);
	
			ImGui::TableNextRowFirstColumn();
			
			ImGui::Text("GlobalIlluminationQuality");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			const int32 MaxGlobalIlluminationQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.GlobalIlluminationQuality.NumLevels"))->GetInt();
			bHasChanged |= ImGui::DragInt("##GI", &ScalabilityQuality.GlobalIlluminationQuality, 0.05f, 0, MaxGlobalIlluminationQualityLevels - 1);
	
			ImGui::TableNextRowFirstColumn();
			
			ImGui::Text("ReflectionQuality");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			const int32 MaxReflectionQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ReflectionQuality.NumLevels"))->GetInt();
			bHasChanged |= ImGui::DragInt("##Refl", &ScalabilityQuality.ReflectionQuality, 0.05f, 0, MaxReflectionQualityLevels - 1);
	
			ImGui::TableNextRowFirstColumn();
			
			ImGui::Text("PostProcessQuality");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			const int32 MaxPostProcessQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.PostProcessQuality.NumLevels"))->GetInt();
			bHasChanged |= ImGui::DragInt("##PP", &ScalabilityQuality.PostProcessQuality, 0.05f, 0, MaxPostProcessQualityLevels - 1);
	
			ImGui::TableNextRowFirstColumn();
			
			ImGui::Text("TextureQuality");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			const int32 MaxTextureQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.TextureQuality.NumLevels"))->GetInt();
			bHasChanged |= ImGui::DragInt("##Texture", &ScalabilityQuality.TextureQuality, 0.05f, 0, MaxTextureQualityLevels - 1);
	
			ImGui::TableNextRowFirstColumn();
			
			ImGui::Text("EffectsQuality");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			const int32 MaxEffectsQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.EffectsQuality.NumLevels"))->GetInt();
			bHasChanged |= ImGui::DragInt("##Effects", &ScalabilityQuality.EffectsQuality, 0.05f, 0, MaxEffectsQualityLevels - 1);
	
			ImGui::TableNextRowFirstColumn();
			
			ImGui::Text("FoliageQuality");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			const int32 MaxFoliageQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.FoliageQuality.NumLevels"))->GetInt();
			bHasChanged |= ImGui::DragInt("##Foliage", &ScalabilityQuality.FoliageQuality, 0.05f, 0, MaxFoliageQualityLevels - 1);
	
			ImGui::TableNextRowFirstColumn();
			
			ImGui::Text("ShadingQuality");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			const int32 MaxShadingQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ShadingQuality.NumLevels"))->GetInt();
			bHasChanged |= ImGui::DragInt("##Shading", &ScalabilityQuality.ShadingQuality, 0.05f, 0, MaxShadingQualityLevels - 1);
	
			ImGui::TableNextRowFirstColumn();
			
			ImGui::Text("LandscapeQuality");
			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			const int32 MaxLandscapeQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.LandscapeQuality.NumLevels"))->GetInt();
			bHasChanged |= ImGui::DragInt("##Landscape", &ScalabilityQuality.LandscapeQuality, 0.05f, 0, MaxLandscapeQualityLevels - 1);
	
			ImGui::EndTable();
		}
	
		if (bHasChanged)
		{
			Scalability::SetQualityLevels(ScalabilityQuality);
		}
	}

	ImGui::EndChild();
}

void UTBDebugWindow_Rendering::DrawViewModeTab()
{
	// For the time being, nanite visualization debuggers are not packaged into non-editor buildings in the source code.
	// So I'm not supporting it here since PIE already has tools for showing it.

	check(IsValid(GEngine));
	if (!ensureMsgf(IsValid(GEngine->GameViewport), TEXT("Trying to set view-mode on non-existent viewport?!")))
	{
		ImGui::Text("No viewport exists?!");
		return;
	}
	
	if (ImGui::BeginChild("##ViewModeContents"))
	{
		auto DrawSelectableRow = [this] (const FString& RowName, bool bIsSelected, TFunctionRef<void()> OnSelection)
		{
			ImGui::TableNextRowFirstColumn();
	
			{
				IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*RowName));
				if (ImGui::Selectable("", false, ImGuiSelectableFlags_SpanAllColumns))
				{
					OnSelection();
				}
			}
	
			ImGui::SameLine();
	
			if (bIsSelected)
			{
				ImGui::Text(ICON_FA_EYE);
			}
			else
			{
				ImGui::TextColored(ImGui::ToImVec4(FColor(120,120,120)), ICON_FA_EYE);
			}
			
			ImGui::TableNextColumn();
			ImGui::Text(TCHAR_TO_UTF8(*RowName));
		};
		
		EViewModeIndex CurrentViewMode = static_cast<EViewModeIndex>(GEngine->GameViewport->ViewModeIndex);
		auto DrawViewModeRow = [this, CurrentViewMode, DrawSelectableRow] (const EViewModeIndex ViewMode)
		{
			if (!IsViewModeSupported(ViewMode))
			{
				return;
			}
			
			FString ViewModeDisplayName = UEnum::GetValueOrBitfieldAsString(ViewMode);
			if (ViewModeDisplayName.IsEmpty())
			{
				ViewModeDisplayName = UEnum::GetValueAsString(ViewMode);
			}
			
			DrawSelectableRow(ViewModeDisplayName, CurrentViewMode == ViewMode, 
				[this, ViewMode]
				{
					SetViewMode(ViewMode);
				});
		};
		
		if (IsViewModeSupported(VMI_Wireframe))
		{
			ImGui::SeparatorText("Options");
			if (ImGui::BeginTable("##OptionsTable", 2, FTBDebugUtils::DebugTableFlags))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 25.0f);
				ImGui::TableSetupColumn("");
				
				static bool bShowWireframe = false;
				DrawSelectableRow(TEXT("Show Wireframe"), bShowWireframe, 
					[this]
					{
						if (IsValid(GEngine->GameViewport))
						{
							bShowWireframe = !bShowWireframe;
							GEngine->GameViewport->EngineShowFlags.SetMeshEdges(bShowWireframe);
						}
					});
				
				ImGui::EndTable();
			}
		}
		
		ImGui::SeparatorText("General");
		if (ImGui::BeginTable("##GeneralViewModeTable", 2, FTBDebugUtils::DebugTableFlags))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 25.0f);
			ImGui::TableSetupColumn("");
			
			DrawViewModeRow(VMI_Lit);
			DrawViewModeRow(VMI_Unlit);
			DrawViewModeRow(VMI_Wireframe);
			DrawViewModeRow(VMI_BrushWireframe);
			DrawViewModeRow(VMI_Lit_DetailLighting);
			DrawViewModeRow(VMI_LightingOnly);
			DrawViewModeRow(VMI_ReflectionOverride);
			DrawViewModeRow(VMI_CollisionPawn);
			DrawViewModeRow(VMI_CollisionVisibility);
			
			ImGui::EndTable();
		}
	
		ImGui::SeparatorText("Optimization");
		if (ImGui::BeginTable("##OptimizationViewModeTable", 2, FTBDebugUtils::DebugTableFlags))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 25.0f);
			ImGui::TableSetupColumn("");
	
			DrawViewModeRow(VMI_LightComplexity);
			DrawViewModeRow(VMI_LightmapDensity);
			DrawViewModeRow(VMI_ShaderComplexity);
			DrawViewModeRow(VMI_ShaderComplexityWithQuadOverdraw);
			DrawViewModeRow(VMI_QuadOverdraw);
			DrawViewModeRow(VMI_PrimitiveDistanceAccuracy);
			DrawViewModeRow(VMI_MeshUVDensityAccuracy);
			DrawViewModeRow(VMI_MaterialTextureScaleAccuracy);
			DrawViewModeRow(VMI_RequiredTextureResolution);
			DrawViewModeRow(VMI_VisualizeVirtualTexture);
			
			ImGui::EndTable();
		}
	
		if (IsViewModeSupported(VMI_LODColoration))
		{
			ImGui::SeparatorText("Level of Detail Coloration");
			if (ImGui::BeginTable("##LODViewModeTable", 2, FTBDebugUtils::DebugTableFlags))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 25.0f);
				ImGui::TableSetupColumn("");
		
				DrawViewModeRow(VMI_LODColoration);
				DrawViewModeRow(VMI_HLODColoration);
		
				ImGui::EndTable();
			}
		}
	
		auto DrawVisualizationModeRow = [this] (const FString& ModeDisplayName, const FString& ModeName, const FString& CurrentModeName)
		{
			ImGui::TableNextRowFirstColumn();
	
			bool bSelected = false;
			{
				IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*ModeName));
				if (ImGui::Selectable("", false, ImGuiSelectableFlags_SpanAllColumns))
				{
					bSelected = true;
				}
			}
	
			ImGui::SameLine();
	
			if (ModeName == CurrentModeName)
			{
				ImGui::Text(ICON_FA_EYE);
			}
			else
			{
				ImGui::TextColored(ImGui::ToImVec4(FColor(120,120,120)), ICON_FA_EYE);
			}
			
			ImGui::TableNextColumn();
			
			ImGui::Text(TCHAR_TO_UTF8(*ModeDisplayName));
			return bSelected;
		};
		
		if (!BufferVisualizationModes.IsEmpty())
		{
			ImGui::SeparatorText("Buffer Visualization");
			if (ImGui::BeginTable("##BufferViewModeTable", 2, FTBDebugUtils::DebugTableFlags))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 25.0f);
				ImGui::TableSetupColumn("");
	
				for (const TPair<FString, FString> BufferVisualizationMaterialPair : BufferVisualizationModes)
				{
					if (DrawVisualizationModeRow(BufferVisualizationMaterialPair.Value,
						BufferVisualizationMaterialPair.Key, SelectedBufferVisualizationModeName))
					{
						SetViewMode(VMI_VisualizeBuffer);
						SetBufferVisualizationMode(BufferVisualizationMaterialPair.Key);
						SelectedBufferVisualizationModeName = BufferVisualizationMaterialPair.Key;
					}
				}
	
				ImGui::EndTable();
			}
		}
	}

	ImGui::EndChild();
}

void UTBDebugWindow_Rendering::DrawShowFlagsTab()
{
	UGameViewportClient* const ViewportClient = GEngine->GameViewport;
	if (!IsValid(ViewportClient))
	{
		ImGui::TextDisabled("No game viewport.");
		return;
	}

	FEngineShowFlags& ShowFlags = ViewportClient->EngineShowFlags;

	if (ImGui::Button(ICON_FA_ROTATE_LEFT "###ResetShowFlags", ImVec2(ImGui::GetFrameHeight(), 0.0f)))
	{
		// The view mode controls some of the show flags, so apply it again after resetting them.
		ShowFlags = FEngineShowFlags(ESFIM_Game);
		ApplyViewMode(static_cast<EViewModeIndex>(ViewportClient->ViewModeIndex), true, ShowFlags);
	}
	ImGui::HoveredTooltip("Reset every show flag to the game default.");

	ImGui::SameLine();
	ImGui::SetNextItemSpan();
	ShowFlagSearch.Draw();

	if (!ImGui::BeginTable("##ShowFlags", 3, FTBDebugUtils::DebugTableFlags | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	const FString SearchString = ShowFlagSearch.ToString();
	for (const TPair<uint32, FString>& ShowFlag : ShowFlagNames)
	{
		if (ShowFlagSearch.IsSearchActive() && !ShowFlag.Value.Contains(SearchString))
		{
			continue;
		}

		ImGui::TableNextColumn();

		bool bEnabled = ShowFlags.GetSingleFlag(ShowFlag.Key);
		if (ImGui::Checkbox(TCHAR_TO_UTF8(*ShowFlag.Value), &bEnabled))
		{
			ShowFlags.SetSingleFlag(ShowFlag.Key, bEnabled);
		}
	}

	ImGui::EndTable();
}

void UTBDebugWindow_Rendering::PopulateVisualizationBuffers()
{
	// Gather visualization buffer mode names and display names.
	
	FTBMaterialIteratorWithLambda Iterator([this] (const FString& InMaterialName, const UMaterialInterface* InMaterial, const FText& InDisplayName)
	{
		if (InMaterialName.IsEmpty())
		{
			return;	
		}
		
		BufferVisualizationModes.Add(InMaterialName, InDisplayName.ToString());
	});

	GetBufferVisualizationData().IterateOverAvailableMaterials(Iterator);
}

void UTBDebugWindow_Rendering::PopulateShowFlags()
{
	ShowFlagNames.Reset();

	FTBShowFlagGatherer Gatherer = { ShowFlagNames };
	FEngineShowFlags::IterateAllFlags(Gatherer);

	ShowFlagNames.Sort([] (const TPair<uint32, FString>& First, const TPair<uint32, FString>& Second)
	{
		return First.Value < Second.Value;
	});
}

bool UTBDebugWindow_Rendering::SetViewMode(const EViewModeIndex InViewMode)
{
	check(IsValid(GEngine));
	if (!ensureAlwaysMsgf(IsValid(GEngine->GameViewport), TEXT("Trying to set view-mode on non-existent viewport?!")))
	{
		return false;
	}

	const int32 NewViewModeIndex = InViewMode;
	if (!FMath::IsWithin(NewViewModeIndex, 0, static_cast<int32>(EViewModeIndex::VMI_Max)) || !IsViewModeSupported(InViewMode))
	{
		return false;
	}

	int32& ViewModeIndex = GEngine->GameViewport->ViewModeIndex;
	if (NewViewModeIndex == ViewModeIndex)
	{
		return false;
	}

	ViewModeIndex = NewViewModeIndex;

#if RHI_RAYTRACING
	if (!GRHISupportsRayTracing || !GRHISupportsRayTracingShaders)
	{
		if (ViewModeIndex == VMI_PathTracing)
		{
			ViewModeIndex = VMI_Lit;
		}

		if (ViewModeIndex == VMI_RayTracingDebug)
		{
			ViewModeIndex = VMI_Lit;
		}
	}
#endif

	if (ViewModeIndex != VMI_VisualizeBuffer)
	{
		SelectedBufferVisualizationModeName.Empty();
		SetBufferVisualizationMode("Overview");
	}

	ApplyViewMode(static_cast<EViewModeIndex>(ViewModeIndex), true, GEngine->GameViewport->EngineShowFlags);
	return true;
}

bool UTBDebugWindow_Rendering::IsViewModeSupported(EViewModeIndex InViewMode)
{
	switch (InViewMode)
	{
		// These only change how the scene is lit, so they work in every build.
		case VMI_Lit:
		case VMI_Unlit:
		case VMI_Lit_DetailLighting:
		case VMI_LightingOnly:
		case VMI_ReflectionOverride:
		case VMI_LightComplexity:
		{
			return true;
		}
		case VMI_LightmapDensity:
		case VMI_VisualizeBuffer:
		{
			return AllowDebugViewmodes();
		}
		// The engine leaves the code that draws wireframes and collision out of Test builds.
		case VMI_Wireframe:
		case VMI_BrushWireframe:
		{
			return WITH_DEBUG_VIEW_MODES && AllowDebugViewmodes();
		}
		case VMI_CollisionPawn:
		case VMI_CollisionVisibility:
		{
			return UE_ENABLE_DEBUG_DRAWING && AllowDebugViewmodes();
		}
		case VMI_VisualizeVirtualTexture:
		{
			return AllowDebugViewmodes() && ShouldCompileODSCOnlyShaders();
		}
		default: break;
	}

	// The rest use debug shaders, some of which need editor data so they never work in packaged builds.
	static const TMap<EViewModeIndex, EDebugViewShaderMode> ShaderModes =
	{
		{ VMI_ShaderComplexity, DVSM_ShaderComplexity },
		{ VMI_ShaderComplexityWithQuadOverdraw, DVSM_ShaderComplexityContainedQuadOverhead },
		{ VMI_QuadOverdraw, DVSM_QuadComplexity },
		{ VMI_PrimitiveDistanceAccuracy, DVSM_PrimitiveDistanceAccuracy },
		{ VMI_MeshUVDensityAccuracy, DVSM_MeshUVDensityAccuracy },
		{ VMI_MaterialTextureScaleAccuracy, DVSM_MaterialTextureScaleAccuracy },
		{ VMI_RequiredTextureResolution, DVSM_RequiredTextureResolution },
		{ VMI_LODColoration, DVSM_LODColoration },
		{ VMI_HLODColoration, DVSM_LODColoration }
	};

	const EDebugViewShaderMode* const ShaderMode = ShaderModes.Find(InViewMode);
	return ShaderMode && AllowDebugViewmodes() && AllowDebugViewShaderMode(*ShaderMode, GMaxRHIShaderPlatform, GMaxRHIFeatureLevel);
}

bool UTBDebugWindow_Rendering::SetBufferVisualizationMode(const FString& InBufferModeName)
{
	APlayerController* const PlayerController = FTBDebugLibrary::GetLocalPlayerController();
	if (IsValid(PlayerController))
	{
		const FString BufferCommand = "r.BufferVisualizationTarget " + InBufferModeName;
		PlayerController->ConsoleCommand(BufferCommand);
		return true;
	}

	return false;
}
