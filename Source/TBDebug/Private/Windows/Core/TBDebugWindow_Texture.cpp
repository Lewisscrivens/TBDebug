// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Core/TBDebugWindow_Texture.h"

#include <Engine/Texture2D.h>
#include <Engine/TextureRenderTarget2D.h>
#include <PixelFormat.h>

#include "Library/TBDebugWidgetLibrary.h"
#include "Utils/TBDebugUtils.h"

void UTBDebugWindow_Texture::DrawWindowTabs()
{
	UTexture* const Texture = GetTypedObject<UTexture>();
	if (IsValid(Texture) && ImGui::BeginTabItem("View"))
	{
		if (ImGui::BeginChild("##ViewChildPanel", ImVec2()))
		{
			DrawViewTab(Texture);
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	Super::DrawWindowTabs();
}

void UTBDebugWindow_Texture::DrawViewTab(UTexture* InTexture)
{
	const float TextureWidth = InTexture->GetSurfaceWidth();
	const float TextureHeight = InTexture->GetSurfaceHeight();

	ImGui::SeparatorText("Info");

	if (ImGui::BeginTable("##TextureInfoTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		DrawInfoRowName("Resolution");
		ImGui::Text("%.0f x %.0f", TextureWidth, TextureHeight);
		
		DrawInfoRows(InTexture);
		
		ImGui::EndTable();
	}

	ImGui::SeparatorText("Texture");

	// Keep a minimum height, so that the tab scrolls when the window is too short.
	constexpr float MinViewHeight = 200.0f;

	const float AvailableWidth = ImGui::GetContentRegionAvail().x;
	const float AvailableHeight = FMath::Max(ImGui::GetContentRegionAvail().y, MinViewHeight);
	if (TextureWidth <= 0.0f || TextureHeight <= 0.0f || AvailableWidth <= 0.0f)
	{
		return;
	}

	// Scale the texture to fit the tab while keeping its aspect ratio.
	const float Scale = FMath::Min(AvailableWidth / TextureWidth, AvailableHeight / TextureHeight);
	ImGui::Image(ImTextureRef(InTexture), ImVec2(TextureWidth * Scale, TextureHeight * Scale));
}

void UTBDebugWindow_Texture::DrawInfoRows(UTexture* InTexture)
{
	DrawInfoRowName("Memory");
	ImGui::TextUnformatted(TCHAR_TO_UTF8(*FText::AsMemory(InTexture->CalcTextureMemorySizeEnum(TMC_ResidentMips)).ToString()));

	DrawInfoRowName("Filter");
	FTBDebugWidgetLibrary::DrawEnumText(InTexture->Filter);

	DrawInfoRowName("Address X");
	FTBDebugWidgetLibrary::DrawEnumText(InTexture->GetTextureAddressX());

	DrawInfoRowName("Address Y");
	FTBDebugWidgetLibrary::DrawEnumText(InTexture->GetTextureAddressY());

	DrawInfoRowName("Texture Group");
	FTBDebugWidgetLibrary::DrawEnumText(InTexture->LODGroup);
}

void UTBDebugWindow_Texture::DrawInfoRowName(const char* InName)
{
	ImGui::TableNextRowFirstColumn();
	ImGui::TextAligned("%s", InName);
	ImGui::TableNextColumn();
	ImGui::AlignTextToFramePadding();
}

UClass* UTBDebugWindow_Texture2D::GetObjectClassType() const
{
	return UTexture2D::StaticClass();
}

void UTBDebugWindow_Texture2D::DrawInfoRows(UTexture* InTexture)
{
	UTexture2D* const Texture = Cast<UTexture2D>(InTexture);
	if (IsValid(Texture))
	{
		DrawInfoRowName("Format");
		ImGui::TextUnformatted(TCHAR_TO_UTF8(GetPixelFormatString(Texture->GetPixelFormat())));

		DrawInfoRowName("Compression");
		FTBDebugWidgetLibrary::DrawEnumText(Texture->CompressionSettings);

		DrawInfoRowName("sRGB");
		ImGui::TextUnformatted(Texture->SRGB ? "Yes" : "No");

		DrawInfoRowName("Mips");
		ImGui::Text("%d (%d loaded)", Texture->GetNumMips(), Texture->GetNumResidentMips());

		DrawInfoRowName("Streamed");
		ImGui::TextUnformatted(Texture->IsStreamable() ? "Yes" : "No");

		DrawInfoRowName("Virtual Texture");
		ImGui::TextUnformatted(Texture->IsCurrentlyVirtualTextured() ? "Yes" : "No");
	}

	Super::DrawInfoRows(InTexture);
}

UClass* UTBDebugWindow_TextureRenderTarget2D::GetObjectClassType() const
{
	return UTextureRenderTarget2D::StaticClass();
}

void UTBDebugWindow_TextureRenderTarget2D::DrawInfoRows(UTexture* InTexture)
{
	const UTextureRenderTarget2D* const RenderTarget = Cast<UTextureRenderTarget2D>(InTexture);
	if (IsValid(RenderTarget))
	{
		DrawInfoRowName("Format");
		ImGui::TextUnformatted(TCHAR_TO_UTF8(GetPixelFormatString(RenderTarget->GetFormat())));

		DrawInfoRowName("sRGB");
		ImGui::TextUnformatted(RenderTarget->IsSRGB() ? "Yes" : "No");

		DrawInfoRowName("Mips");
		ImGui::Text("%d", RenderTarget->GetNumMips());

		DrawInfoRowName("Clear Color");
		ImGui::TextUnformatted(TCHAR_TO_UTF8(*RenderTarget->ClearColor.ToString()));
	}

	Super::DrawInfoRows(InTexture);
}
