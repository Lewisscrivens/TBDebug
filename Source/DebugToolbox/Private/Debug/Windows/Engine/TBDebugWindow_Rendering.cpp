// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_Rendering.h"

#include <ShowFlags.h>
#include <BufferVisualizationData.h>

#include <imgui.h>
#include <Fonts/FontAwesomeIcons.h>

#include "Debug/Library/TBDebugImGuiLibrary.h"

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

UTBDebugWindow_Rendering::UTBDebugWindow_Rendering()
{
	WindowSettings.WindowTitle = "Rendering";
	WindowSettings.MenuTitle = "Rendering";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.MenuTooltip = "Unreal engine scalability settings";
}

void UTBDebugWindow_Rendering::OnWindowCreated()
{
	PopulateVisualizationBuffers();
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

#if !UE_BUILD_TEST && !UE_BUILD_SHIPPING
		if (ImGui::BeginTabItem("View Mode"))
		{
			DrawViewModeTab();
			ImGui::EndTabItem();
		}
#endif

		ImGui::EndTabBar();
	}
}

void UTBDebugWindow_Rendering::DrawScalabilityTab()
{
	ImGui::PushID("UTBDebugWindow_Rendering::DrawScalabilitySettings");
	ON_SCOPE_EXIT
	{
		ImGui::PopID();
	};
	
	Scalability::FQualityLevels ScalabilityQuality = Scalability::GetQualityLevels();
	bool bHasChanged = false;
	
	const int32 CurrentQualityLevel = ScalabilityQuality.GetSingleQualityLevel();
	const FString CurrentQualityLevelString = CurrentQualityLevel == -1 ?
		"Custom" : Scalability::GetQualityLevelText(CurrentQualityLevel, 5).ToString();

	const char* CurrentQualityLevelText = TCHAR_TO_ANSI(*CurrentQualityLevelString);
	
	if (ImGui::BeginTable("##ScalabilityTable", 2))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		if (ImGui::Selectable("Reset To Defaults", false, ImGuiSelectableFlags_SpanAllColumns))
		{
			ScalabilityQuality.SetFromSingleQualityLevel(1);
			bHasChanged = true;
		}
		ImGui::Spacing();
				
		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("Quality Level");
		ImGui::TableNextColumn();

		ImGui::SetNextItemSpan();
		if (ImGui::BeginCombo("##QualityLevel", CurrentQualityLevelText))
		{
			for (int32 i = 0; i < 5; ++i)
			{
				const char* QualityLevelText = TCHAR_TO_ANSI(*Scalability::GetQualityLevelText(i, 5).ToString());
				if (ImGui::Selectable(QualityLevelText, i == CurrentQualityLevel))
				{
					ScalabilityQuality.SetFromSingleQualityLevel(i);
					bHasChanged = true;
				}
			}

			ImGui::EndCombo();
		}

		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		ImGui::Text("ResolutionQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		bHasChanged |= ImGui::DragFloat("##Res", &ScalabilityQuality.ResolutionQuality, 0.5f, Scalability::MinResolutionScale, Scalability::MaxResolutionScale);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("ViewDistanceQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		const int32 MaxViewDistanceQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ViewDistanceQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##View", &ScalabilityQuality.ViewDistanceQuality, 0.05f, 0, MaxViewDistanceQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("AntiAliasingQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		const int32 MaxAntiAliasingQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.AntiAliasingQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Alias", &ScalabilityQuality.AntiAliasingQuality, 0.05f, 0, MaxAntiAliasingQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("ShadowQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		const int32 MaxShadowQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ShadowQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Shadow", &ScalabilityQuality.ShadowQuality, 0.05f, 0, MaxShadowQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("GlobalIlluminationQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		const int32 MaxGlobalIlluminationQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.GlobalIlluminationQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##GI", &ScalabilityQuality.GlobalIlluminationQuality, 0.05f, 0, MaxGlobalIlluminationQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("ReflectionQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		const int32 MaxReflectionQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ReflectionQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Refl", &ScalabilityQuality.ReflectionQuality, 0.05f, 0, MaxReflectionQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("PostProcessQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		const int32 MaxPostProcessQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.PostProcessQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##PP", &ScalabilityQuality.PostProcessQuality, 0.05f, 0, MaxPostProcessQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("TextureQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		const int32 MaxTextureQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.TextureQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Texture", &ScalabilityQuality.TextureQuality, 0.05f, 0, MaxTextureQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("EffectsQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		const int32 MaxEffectsQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.EffectsQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Effects", &ScalabilityQuality.EffectsQuality, 0.05f, 0, MaxEffectsQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("FoliageQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		const int32 MaxFoliageQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.FoliageQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Foliage", &ScalabilityQuality.FoliageQuality, 0.05f, 0, MaxFoliageQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("ShadingQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		const int32 MaxShadingQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ShadingQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Shading", &ScalabilityQuality.ShadingQuality, 0.05f, 0, MaxShadingQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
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

void UTBDebugWindow_Rendering::DrawViewModeTab()
{
	ImGui::PushID("UTBDebugWindow_Rendering::DrawViewModeTab");
	ON_SCOPE_EXIT
	{
		ImGui::PopID();
	};
	
	check(IsValid(GEngine));
	if (!ensureMsgf(IsValid(GEngine->GameViewport), TEXT("Trying to set view-mode on non-existant viewport?!")))
	{
		ImGui::Text("No viewport exists?!");
		return;
	}
	
	EViewModeIndex CurrentViewMode = static_cast<EViewModeIndex>(GEngine->GameViewport->ViewModeIndex);
	auto DrawViewModeRow = [this, CurrentViewMode] (const EViewModeIndex ViewMode)
	{
		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		FString ViewModeDisplayName = StaticEnum<EViewModeIndex>()->GetDisplayNameTextByValue(ViewMode).ToString();
		if (ViewModeDisplayName.IsEmpty())
		{
			ViewModeDisplayName = UEnum::GetValueAsString(ViewMode);
		}

		ImGui::PushID(TCHAR_TO_ANSI(*ViewModeDisplayName));
		if (ImGui::Selectable("", false, ImGuiSelectableFlags_SpanAllColumns))
		{
			SetViewMode(ViewMode);
		}
		ImGui::PopID();

		ImGui::SameLine();

		if (CurrentViewMode == ViewMode)
		{
			ImGui::Text(ICON_FA_EYE);
		}
		else
		{
			ImGui::TextColored(ImGui::ToImVec4(FColor(120,120,120)), ICON_FA_EYE);
		}
		
		ImGui::TableNextColumn();
		
		ImGui::Text(TCHAR_TO_ANSI(*ViewModeDisplayName));
	};

	ImGui::Spacing();
	ImGui::Text("General View-modes:");
	ImGui::Separator();
	ImGui::Spacing();
	
	if (ImGui::BeginTable("##GeneralViewModeTable", 2, ImGuiTableFlags_SizingStretchProp))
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

	ImGui::Spacing();
	ImGui::Text("Optimization View-modes:");
	ImGui::Separator();
	ImGui::Spacing();

	if (ImGui::BeginTable("##OptimizationViewModeTable", 2, ImGuiTableFlags_SizingStretchProp))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 25.0f);
		ImGui::TableSetupColumn("");

		DrawViewModeRow(VMI_LightComplexity);
		DrawViewModeRow(VMI_LightmapDensity);
		DrawViewModeRow(VMI_StationaryLightOverlap);
		DrawViewModeRow(VMI_ShaderComplexity);
		DrawViewModeRow(VMI_ShaderComplexityWithQuadOverdraw);
		DrawViewModeRow(VMI_QuadOverdraw);
		DrawViewModeRow(VMI_PrimitiveDistanceAccuracy);
		DrawViewModeRow(VMI_MeshUVDensityAccuracy);
		DrawViewModeRow(VMI_MaterialTextureScaleAccuracy);
		DrawViewModeRow(VMI_RequiredTextureResolution);
		DrawViewModeRow(VMI_VirtualTexturePendingMips);
		
		ImGui::EndTable();
	}

	ImGui::Spacing();
	ImGui::Text("Level of Detail Coloration:");
	ImGui::Separator();
	ImGui::Spacing();

	if (ImGui::BeginTable("##LODViewModeTable", 2, ImGuiTableFlags_SizingStretchProp))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 25.0f);
		ImGui::TableSetupColumn("");

		DrawViewModeRow(VMI_LODColoration);
		DrawViewModeRow(VMI_HLODColoration);

		ImGui::EndTable();
	}

	auto DrawVisualizationModeRow = [this] (const FString& ModeDisplayName, const FString& ModeName, const FString& CurrentModeName)
	{
		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		bool bSelected = false;
			
		ImGui::PushID(TCHAR_TO_ANSI(*ModeName));
		if (ImGui::Selectable("", false, ImGuiSelectableFlags_SpanAllColumns))
		{
			bSelected = true;
		}
		ImGui::PopID();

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
		
		ImGui::Text(TCHAR_TO_ANSI(*ModeDisplayName));
		return bSelected;
	};
	
	if (!BufferVisualizationModes.IsEmpty())
	{
		ImGui::Spacing();
		ImGui::Text("Buffer Visualization:");
		ImGui::Separator();
		ImGui::Spacing();

		if (ImGui::BeginTable("##BufferViewModeTable", 2, ImGuiTableFlags_SizingStretchProp))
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

	// TODO: Add nanite and lumen visualization support here?
}

void UTBDebugWindow_Rendering::PopulateVisualizationBuffers()
{
	// Gather visualization buffer mode names and display names.
	
	FTBMaterialIteratorWithLambda Iterator([this](const FString& InMaterialName, const UMaterialInterface* InMaterial, const FText& InDisplayName)
	{
		if (InMaterialName.IsEmpty())
		{
			return;	
		}
		
		BufferVisualizationModes.Add(InMaterialName, InDisplayName.ToString());
	});

	GetBufferVisualizationData().IterateOverAvailableMaterials(Iterator);
}

bool UTBDebugWindow_Rendering::SetViewMode(const EViewModeIndex ViewMode)
{
	check(IsValid(GEngine));
	if (!ensureAlwaysMsgf(IsValid(GEngine->GameViewport), TEXT("Trying to set view-mode on non-existant viewport?!")))
	{
		return false;
	}

	const int32 NewViewModeIndex = ViewMode;
	if (!FMath::IsWithin(NewViewModeIndex, 0, static_cast<int32>(EViewModeIndex::VMI_Max)))
	{
		return false;
	}

	int32& ViewModeIndex = GEngine->GameViewport->ViewModeIndex;
	if (NewViewModeIndex == ViewModeIndex)
	{
		return false;
	}

	ViewModeIndex = NewViewModeIndex;

	if (ViewModeIndex == VMI_StationaryLightOverlap)
	{
		ViewModeIndex = VMI_Lit;
	}

	if ((ViewModeIndex != VMI_Lit && ViewModeIndex != VMI_ShaderComplexity) && !AllowDebugViewmodes())
	{
		ViewModeIndex = VMI_Lit;
	}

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

bool UTBDebugWindow_Rendering::SetBufferVisualizationMode(const FString& BufferModeName)
{
	APlayerController* PlayerController = UTBDebugImGuiLibrary::GetLocalPlayerController();
	if (IsValid(PlayerController))
	{
		const FString BufferCommand = "r.BufferVisualizationTarget " + BufferModeName;
		PlayerController->ConsoleCommand(BufferCommand);
		return true;
	}

	return false;
}