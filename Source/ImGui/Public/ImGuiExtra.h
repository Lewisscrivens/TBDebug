#pragma once

/// @note See ImGuiConfig.h this is defined to be included at the bottom of "imgui.h" via IMGUI_INCLUDE_IMGUI_USER_H

struct ImGuiWindow;

#define IMGUI_ID_SCOPE(id)	\
	ImGui::PushID(id);		\
	ON_SCOPE_EXIT			\
	{						\
		ImGui::PopID();		\
	}

#define IMGUI_DISABLE_SCOPE()	\
	ImGui::BeginDisabled(true);	\
	ON_SCOPE_EXIT				\
	{							\
		ImGui::EndDisabled();	\
	}

#define IMGUI_INDENT_SCOPE()	\
	ImGui::Indent();			\
	ON_SCOPE_EXIT				\
	{							\
		ImGui::Unindent();		\
	}

#define IMGUI_UNINDENT_SCOPE()	\
	ImGui::Unindent();			\
	ON_SCOPE_EXIT				\
	{							\
		ImGui::Indent();		\
	}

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

	/// @brief Converts ImGuiKey type to Unreal FKey type.
	IMGUI_API FKey ToUnrealFKey(const ImGuiKey Key);

	/// @brief Converts ImGuiMouseButton_ type to Unreal FKey type.
	IMGUI_API FKey ToUnrealFKey_Mouse(const ImGuiMouseButton_ Key);

	/// @brief Draws text similar to ImGui::Text that can be selected and copied.
	IMGUI_API void TextSelectable(const char* InText);

	/// @brief Draws ImGui::Text with copy button at the end.
	IMGUI_API void TextCopy(const char* InText, ...) IM_FMTARGS(1);

	/// @brief Draws ImGui::Text after calling ImGui::AlignTextToFramePadding.
	/// @note Use this when drawing text in horizontal columns to align it with the adjacent widgets vertically.
	IMGUI_API void TextAligned(const char* InText, ...) IM_FMTARGS(1);
	
	/// @brief Draws ImGui::Button with checkbox functionality.
	IMGUI_API bool CheckboxButton(const char* InText, bool& bCheckedState, TOptional<FColor> InCheckedColor = {});

	/// @brief Draws ImGui::Selectable with checkbox functionality.
    IMGUI_API bool CheckboxSelectable(const char* InText, bool& bCheckedState, ImGuiSelectableFlags InFlags = 0);

	/// @brief Draws ImGui::Button text only unless hovered.
	IMGUI_API bool TextButton(const char* InText);

	/// @brief Draws ImGui::ColorEdit4 but supports a FColor.
	IMGUI_API bool FColorEdit(const char* InLabel, FColor& OutColor, ImGuiColorEditFlags InFlags = 0);

	/// @brief Draws ImGui::ColorEdit4 but supports a FColor.
	IMGUI_API bool FLinearColorEdit(const char* InLabel, FLinearColor& OutColor, ImGuiColorEditFlags InFlags = 0);

	/// @brief Draws a drag scalar that accepts doubles.
	IMGUI_API bool DragDouble(const char* InLabel, double* OutValue, float InSpeed = 1.0f, double InMin = 0.0, double InMax = 0.0, const char* InFormat = "%.3d", ImGuiSliderFlags flags = 0);

	/// @brief Draws a tooltip if the last item was hovered.
	/// @note This defaults to ImGuiHoveredFlags_ForTooltip use HoveredTooltipEx if you wish to change this.
	IMGUI_API void HoveredTooltip(const char* InText, ...) IM_FMTARGS(1);

	/// @brief Draws a tooltip if the last item was hovered.
	IMGUI_API void HoveredTooltipEx(ImGuiHoveredFlags Flags, const char* InText, ...) IM_FMTARGS(1);
	
	/// @brief Filters out invalid file system characters for InputText widget types.
	IMGUI_API int InputTextFilter_UnrealFileSystemTypes(ImGuiInputTextCallbackData* InData);
	
	/// @brief Sets the next item width to use the content region available on the x-axis.
	IMGUI_API void SetNextItemSpan();

	/// @brief Sets the row and column index for the current table to the next row in the first column.
	IMGUI_API bool TableNextRowFirstColumn();

	/// @brief Returns the screenspace absolute position from the main ImGui widget assigned to the main viewport.
	IMGUI_API FVector2f GetScreenSpaceAbsolutePosition();
	
	/// @brief Return true if the current active ImGui window is the foreground window. False otherwise.
	IMGUI_API bool IsForegroundWindow(const ImGuiWindow* InWindow);

	/// @brief Return the Unreal ImGui config directory.
	IMGUI_API FString ConfigDir();

	/// @brief Clear any and all window settings.
	IMGUI_API void ClearAllWindowSettings();
	
	/// @brief Save the current ImGui ini Settings to the default ConfigDir for the current context.
	IMGUI_API void SaveIniSettings();

	/// @brief Load the current ImGui ini Settings to the default ConfigDir for the current context.
	IMGUI_API void LoadIniSettings();

	/// @brief Draw an optional box that can set an input key.
	IMGUI_API bool InputKey(FKey& OutKey);

	/// @brief Returns the latest pressed or released ImGui input key yet to be processed.
	IMGUI_API ImGuiKey LatestInputKey(bool bPressed = true);

	/// @brief Returns the latest pressed or released ImGui input mouse button yet to be processed.
	IMGUI_API ImGuiMouseButton_ LatestInputMouseButton(bool bPressed = true);

	/// @brief Returns the latest pressed or released unreal input key yet to be processed.
	IMGUI_API FKey LatestUnrealInputKey(bool bPressed = true);
	
	/// @brief Copies ImGui array to UE array.
	template<typename SrcType, typename DstType UE_REQUIRES(std::is_constructible_v<DstType, SrcType>)>
	void CopyArray(const ImVector<SrcType>& SrcArray, TArray<DstType>& DstArray)
	{
		DstArray = TArrayView<SrcType>(SrcArray.Data, SrcArray.Size);
	}
}