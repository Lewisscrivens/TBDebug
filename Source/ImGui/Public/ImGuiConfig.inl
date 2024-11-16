#pragma once

namespace ImGui
{
	/// Converts ImGui 32-bit color types to Unreal FColor type.
	IMGUI_API FORCEINLINE FColor ConvertToFColor(const uint32 Color)
	{
		return FColor(Color);
	}

	/// Copies ImGui array to UE array
	template<typename SrcType, typename DstType UE_REQUIRES(std::is_constructible_v<DstType, SrcType>)>
	void CopyArray(const ImVector<SrcType>& SrcArray, TArray<DstType>& DstArray)
	{
		DstArray = TArrayView<SrcType>(SrcArray.Data, SrcArray.Size);
	}
	
	/// Converts Unreal FColor type to ImGui ImColor type.
	IMGUI_API FORCEINLINE ImColor ConvertToImColor(const FColor& Color)
	{
		return ImColor(Color.R, Color.G, Color.B, Color.A);
	}

	/// Converts Unreal FColor type to ImGui ImU32 type.
	IMGUI_API FORCEINLINE ImU32 ConvertToImU32(const FColor& Color)
	{
		return ConvertToImColor(Color);
	}

	/// Converts Unreal FLinearColor type to ImGui ImColor type.
	IMGUI_API FORCEINLINE ImColor ConvertToImColor(const FLinearColor& Color)
	{
		return ImColor(Color.R, Color.G, Color.B, Color.A);
	}

	/// Converts Unreal FColor type to ImGui ImVec4 type.
	IMGUI_API FORCEINLINE ImVec4 ConvertToImVec4(const FColor& Color)
	{
		return ConvertToImColor(Color).Value;
	}

	/// Converts Unreal FLinearColor type to ImGui ImVec4 type.
	IMGUI_API FORCEINLINE ImVec4 ConvertToImVec4(const FLinearColor& Color)
	{
		return ImVec4(Color.R, Color.G, Color.B, Color.A);
	}
}