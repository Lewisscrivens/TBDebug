#pragma once

/// @note See ImGuiConfig.h this is defined to be included at the bottom of "imgui.h" via IMGUI_INCLUDE_IMGUI_USER_H

struct ImGuiWindow;

namespace ImGui
{
	/// @brief Converts ImGui 32-bit color types to Unreal FColor type.
	IMGUI_API FColor ToFColor(const uint32 Color);

	/// @brief Converts ImGui 32-bit color types to Unreal FLinearColor type.
	IMGUI_API FLinearColor ToFLinearColor(const uint32 Color);
	
	/// @brief Converts Unreal FColor type to ImGui ImColor type.
	IMGUI_API ImColor ToImColor(const FColor& Color);

	/// @brief Converts Unreal FColor type to ImGui ImU32 type.
	IMGUI_API ImU32 ToImU32(const FColor& Color);

	/// @brief Converts Unreal FLinearColor type to ImGui ImColor type.
	IMGUI_API ImColor ToImColor(const FLinearColor& Color);

	/// @brief Converts Unreal FColor type to ImGui ImVec4 type.
	IMGUI_API ImVec4 ToImVec4(const FColor& Color);

	/// @brief Converts Unreal FLinearColor type to ImGui ImVec4 type.
	IMGUI_API ImVec4 ToImVec4(const FLinearColor& Color);
	
	/// @brief Converts Unreal FKey type to ImGuiKey type.
	IMGUI_API ImGuiKey ToImGuiKey(const FKey& Key);

	/// @brief Converts Unreal FKey type to ImGuiMouseButton_ type.
	IMGUI_API ImGuiMouseButton_ ToImGuiMouseButton(const FKey& Key);

	/// @brief Draws text similar to ImGui::Text that can be selected and copied.
	IMGUI_API void TextSelectable(const char* InText);

	/// @brief Draws ImGui::Text with copy button at the end.
	IMGUI_API void TextCopy(const char* InText);

	/// @brief Returns the screenspace absolute position from the main ImGui widget assigned to the main viewport.
	IMGUI_API FVector2f GetScreenSpaceAbsolutePosition();
	
	/// @brief Return true if the current active ImGui window is the foreground window. False otherwise.
	IMGUI_API bool IsForegroundWindow(const ImGuiWindow* InWindow);
	
	/// @brief Copies ImGui array to UE array.
	template<typename SrcType, typename DstType UE_REQUIRES(std::is_constructible_v<DstType, SrcType>)>
	void CopyArray(const ImVector<SrcType>& SrcArray, TArray<DstType>& DstArray)
	{
		DstArray = TArrayView<SrcType>(SrcArray.Data, SrcArray.Size);
	}
}