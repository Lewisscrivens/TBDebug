// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Windows/Engine/TBDebugWindow_Rendering.h"

#include <imgui.h>

UTBDebugWindow_Rendering::UTBDebugWindow_Rendering()
{
	WindowSettings.WindowTitle = "Rendering";
	WindowSettings.MenuTitle = "Rendering";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.WindowSize = FVector2D(600.0f, 400.0f);
	WindowSettings.bEnableMenuBar = true;
	WindowSettings.MenuTooltip = "Unreal engine scalability settings";
}

void UTBDebugWindow_Rendering::DrawWindowContents()
{
	ImGui::PushID("UTBDebugWindow_Rendering::DrawWindowContents");
	ON_SCOPE_EXIT
	{
		ImGui::PopID();
	};
	
	Scalability::FQualityLevels ScalabilityQuality = Scalability::GetQualityLevels();
	bool bHasChanged = false;
	
	if (ImGui::BeginMenuBar())
	{
		if (ImGui::MenuItem("Reset"))
		{
			ScalabilityQuality.SetFromSingleQualityLevel(1);
			bHasChanged = true;
		}
		
		ImGui::EndMenuBar();
	}
	
	const int32 CurrentQualityLevel = ScalabilityQuality.GetSingleQualityLevel();
	const FString CurrentQualityLevelString = CurrentQualityLevel == -1 ?
		"Custom" : Scalability::GetQualityLevelText(CurrentQualityLevel, 5).ToString();

	const char* CurrentQualityLevelText = TCHAR_TO_ANSI(*CurrentQualityLevelString);

	if (ImGui::BeginTable("##BuildInfoTable", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		ImGui::Text("Quality Level");
		ImGui::TableNextColumn();

		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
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
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		bHasChanged |= ImGui::DragFloat("##Res", &ScalabilityQuality.ResolutionQuality, 0.5f, Scalability::MinResolutionScale, Scalability::MaxResolutionScale);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("ViewDistanceQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		const int32 MaxViewDistanceQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ViewDistanceQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##View", &ScalabilityQuality.ViewDistanceQuality, 0.05f, 0, MaxViewDistanceQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("AntiAliasingQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		const int32 MaxAntiAliasingQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.AntiAliasingQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Alias", &ScalabilityQuality.AntiAliasingQuality, 0.05f, 0, MaxAntiAliasingQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("ShadowQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		const int32 MaxShadowQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ShadowQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Shadow", &ScalabilityQuality.ShadowQuality, 0.05f, 0, MaxShadowQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("GlobalIlluminationQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		const int32 MaxGlobalIlluminationQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.GlobalIlluminationQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##GI", &ScalabilityQuality.GlobalIlluminationQuality, 0.05f, 0, MaxGlobalIlluminationQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("ReflectionQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		const int32 MaxReflectionQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ReflectionQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Refl", &ScalabilityQuality.ReflectionQuality, 0.05f, 0, MaxReflectionQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("PostProcessQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		const int32 MaxPostProcessQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.PostProcessQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##PP", &ScalabilityQuality.PostProcessQuality, 0.05f, 0, MaxPostProcessQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("TextureQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		const int32 MaxTextureQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.TextureQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Texture", &ScalabilityQuality.TextureQuality, 0.05f, 0, MaxTextureQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("EffectsQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		const int32 MaxEffectsQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.EffectsQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Effects", &ScalabilityQuality.EffectsQuality, 0.05f, 0, MaxEffectsQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("FoliageQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		const int32 MaxFoliageQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.FoliageQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Foliage", &ScalabilityQuality.FoliageQuality, 0.05f, 0, MaxFoliageQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("ShadingQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		const int32 MaxShadingQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ShadingQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Shading", &ScalabilityQuality.ShadingQuality, 0.05f, 0, MaxShadingQualityLevels - 1);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		
		ImGui::Text("LandscapeQuality");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		const int32 MaxLandscapeQualityLevels = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.LandscapeQuality.NumLevels"))->GetInt();
		bHasChanged |= ImGui::DragInt("##Landscape", &ScalabilityQuality.LandscapeQuality, 0.05f, 0, MaxLandscapeQualityLevels - 1);

		ImGui::EndTable();
	}

	if (bHasChanged)
	{
		Scalability::SetQualityLevels(ScalabilityQuality);
	}
}