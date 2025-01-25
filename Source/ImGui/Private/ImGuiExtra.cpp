#include "ImGuiExtra.h"

#include <InputCoreTypes.h>
#include <HAL/PlatformApplicationMisc.h>

#include <imgui.h>
#include <imgui_internal.h>

#include "ImGuiContext.h"
#include "SImGuiOverlay.h"
#include "Fonts/FontAwesomeHelpers.h"

FColor ImGui::ToFColor(const uint32 Color)
{
	return FColor(Color);
}

FLinearColor ImGui::ToFLinearColor(const uint32 Color)
{
	return FLinearColor(FColor(Color));
}

ImColor ImGui::ToImColor(const FColor& Color)
{
	return ImColor(Color.R, Color.G, Color.B, Color.A);
}

ImU32 ImGui::ToImU32(const FColor& Color)
{
	return ToImColor(Color);
}

ImColor ImGui::ToImColor(const FLinearColor& Color)
{
	return ImColor(Color.R, Color.G, Color.B, Color.A);
}

ImVec4 ImGui::ToImVec4(const FColor& Color)
{
	return ToImColor(Color).Value;
}

ImVec4 ImGui::ToImVec4(const FLinearColor& Color)
{
	return ImVec4(Color.R, Color.G, Color.B, Color.A);
}

ImGuiKey ImGui::ToImGuiKey(const FKey& Key)
{
	static const TMap<FKey, ImGuiKey> KeyLookupMap = {
		{ EKeys::Tab, ImGuiKey_Tab },

		{ EKeys::Left, ImGuiKey_LeftArrow },
		{ EKeys::Right, ImGuiKey_RightArrow },
		{ EKeys::Up, ImGuiKey_UpArrow },
		{ EKeys::Down, ImGuiKey_DownArrow },

		{ EKeys::PageUp, ImGuiKey_PageUp },
		{ EKeys::PageDown, ImGuiKey_PageDown },
		{ EKeys::Home, ImGuiKey_Home },
		{ EKeys::End, ImGuiKey_End },
		{ EKeys::Insert, ImGuiKey_Insert },
		{ EKeys::Delete, ImGuiKey_Delete },

		{ EKeys::BackSpace, ImGuiKey_Backspace },
		{ EKeys::SpaceBar, ImGuiKey_Space },
		{ EKeys::Enter, ImGuiKey_Enter },
		{ EKeys::Escape, ImGuiKey_Escape },

		{ EKeys::LeftControl, ImGuiKey_LeftCtrl },
		{ EKeys::LeftShift, ImGuiKey_LeftShift },
		{ EKeys::LeftAlt, ImGuiKey_LeftAlt },
		{ EKeys::LeftCommand, ImGuiKey_LeftSuper },
		{ EKeys::RightControl, ImGuiKey_RightCtrl },
		{ EKeys::RightShift, ImGuiKey_RightShift },
		{ EKeys::RightAlt, ImGuiKey_RightAlt },
		{ EKeys::RightCommand, ImGuiKey_RightSuper },

		{ EKeys::Zero, ImGuiKey_0 },
		{ EKeys::One, ImGuiKey_1 },
		{ EKeys::Two, ImGuiKey_2 },
		{ EKeys::Three, ImGuiKey_3 },
		{ EKeys::Four, ImGuiKey_4 },
		{ EKeys::Five, ImGuiKey_5 },
		{ EKeys::Six, ImGuiKey_6 },
		{ EKeys::Seven, ImGuiKey_7 },
		{ EKeys::Eight, ImGuiKey_8 },
		{ EKeys::Nine, ImGuiKey_9 },

		{ EKeys::A, ImGuiKey_A },
		{ EKeys::B, ImGuiKey_B },
		{ EKeys::C, ImGuiKey_C },
		{ EKeys::D, ImGuiKey_D },
		{ EKeys::E, ImGuiKey_E },
		{ EKeys::F, ImGuiKey_F },
		{ EKeys::G, ImGuiKey_G },
		{ EKeys::H, ImGuiKey_H },
		{ EKeys::I, ImGuiKey_I },
		{ EKeys::J, ImGuiKey_J },
		{ EKeys::K, ImGuiKey_K },
		{ EKeys::L, ImGuiKey_L },
		{ EKeys::M, ImGuiKey_M },
		{ EKeys::N, ImGuiKey_N },
		{ EKeys::O, ImGuiKey_O },
		{ EKeys::P, ImGuiKey_P },
		{ EKeys::Q, ImGuiKey_Q },
		{ EKeys::R, ImGuiKey_R },
		{ EKeys::S, ImGuiKey_S },
		{ EKeys::T, ImGuiKey_T },
		{ EKeys::U, ImGuiKey_U },
		{ EKeys::V, ImGuiKey_V },
		{ EKeys::W, ImGuiKey_W },
		{ EKeys::X, ImGuiKey_X },
		{ EKeys::Y, ImGuiKey_Y },
		{ EKeys::Z, ImGuiKey_Z },

		{ EKeys::F1, ImGuiKey_F1 },
		{ EKeys::F2, ImGuiKey_F2 },
		{ EKeys::F3, ImGuiKey_F3 },
		{ EKeys::F4, ImGuiKey_F4 },
		{ EKeys::F5, ImGuiKey_F5 },
		{ EKeys::F6, ImGuiKey_F6 },
		{ EKeys::F7, ImGuiKey_F7 },
		{ EKeys::F8, ImGuiKey_F8 },
		{ EKeys::F9, ImGuiKey_F9 },
		{ EKeys::F10, ImGuiKey_F10 },
		{ EKeys::F11, ImGuiKey_F11 },
		{ EKeys::F12, ImGuiKey_F12 },

		{ EKeys::Apostrophe, ImGuiKey_Apostrophe },
		{ EKeys::Comma, ImGuiKey_Comma },
		{ EKeys::Period, ImGuiKey_Period },
		{ EKeys::Slash, ImGuiKey_Slash },
		{ EKeys::Semicolon, ImGuiKey_Semicolon },
		{ EKeys::LeftBracket, ImGuiKey_LeftBracket },
		{ EKeys::Backslash, ImGuiKey_Backslash },
		{ EKeys::RightBracket, ImGuiKey_RightBracket },

		{ EKeys::CapsLock, ImGuiKey_CapsLock },
		{ EKeys::ScrollLock, ImGuiKey_ScrollLock },
		{ EKeys::NumLock, ImGuiKey_NumLock },
		{ EKeys::Pause, ImGuiKey_Pause },

		{ EKeys::NumPadZero, ImGuiKey_Keypad0 },
		{ EKeys::NumPadOne, ImGuiKey_Keypad1 },
		{ EKeys::NumPadTwo, ImGuiKey_Keypad2 },
		{ EKeys::NumPadThree, ImGuiKey_Keypad3 },
		{ EKeys::NumPadFour, ImGuiKey_Keypad4 },
		{ EKeys::NumPadFive, ImGuiKey_Keypad5 },
		{ EKeys::NumPadSix, ImGuiKey_Keypad6 },
		{ EKeys::NumPadSeven, ImGuiKey_Keypad7 },
		{ EKeys::NumPadEight, ImGuiKey_Keypad8 },
		{ EKeys::NumPadNine, ImGuiKey_Keypad9 },

		{ EKeys::Decimal, ImGuiKey_KeypadDecimal },
		{ EKeys::Divide, ImGuiKey_KeypadDivide },
		{ EKeys::Multiply, ImGuiKey_KeypadMultiply },
		{ EKeys::Subtract, ImGuiKey_KeypadSubtract },
		{ EKeys::Add, ImGuiKey_KeypadAdd },
		{ EKeys::Equals, ImGuiKey_KeypadEqual },

		{ EKeys::Gamepad_Special_Right, ImGuiKey_GamepadStart },
		{ EKeys::Gamepad_Special_Left, ImGuiKey_GamepadBack },
		{ EKeys::Gamepad_FaceButton_Left, ImGuiKey_GamepadFaceLeft },
		{ EKeys::Gamepad_FaceButton_Right, ImGuiKey_GamepadFaceRight },
		{ EKeys::Gamepad_FaceButton_Top, ImGuiKey_GamepadFaceUp },
		{ EKeys::Gamepad_FaceButton_Bottom, ImGuiKey_GamepadFaceDown },
		{ EKeys::Gamepad_DPad_Left, ImGuiKey_GamepadDpadLeft },
		{ EKeys::Gamepad_DPad_Right, ImGuiKey_GamepadDpadRight },
		{ EKeys::Gamepad_DPad_Up, ImGuiKey_GamepadDpadUp },
		{ EKeys::Gamepad_DPad_Down, ImGuiKey_GamepadDpadDown },
		{ EKeys::Gamepad_LeftShoulder, ImGuiKey_GamepadL1 },
		{ EKeys::Gamepad_RightShoulder, ImGuiKey_GamepadR1 },
		{ EKeys::Gamepad_LeftTrigger, ImGuiKey_GamepadL2 },
		{ EKeys::Gamepad_RightTrigger, ImGuiKey_GamepadR2 },
		{ EKeys::Gamepad_LeftThumbstick, ImGuiKey_GamepadL3 },
		{ EKeys::Gamepad_RightThumbstick, ImGuiKey_GamepadR3 },
		{ EKeys::Gamepad_LeftStick_Left, ImGuiKey_GamepadLStickLeft },
		{ EKeys::Gamepad_LeftStick_Right, ImGuiKey_GamepadLStickRight },
		{ EKeys::Gamepad_LeftStick_Up, ImGuiKey_GamepadLStickUp },
		{ EKeys::Gamepad_LeftStick_Down, ImGuiKey_GamepadLStickDown },
		{ EKeys::Gamepad_RightStick_Left, ImGuiKey_GamepadRStickLeft },
		{ EKeys::Gamepad_RightStick_Right, ImGuiKey_GamepadRStickRight },
		{ EKeys::Gamepad_RightStick_Up, ImGuiKey_GamepadRStickUp },
		{ EKeys::Gamepad_RightStick_Down, ImGuiKey_GamepadRStickDown }
	};

	const ImGuiKey* Result = KeyLookupMap.Find(Key);
	return (Result != nullptr) ? *Result : ImGuiKey_None;
}

ImGuiMouseButton_ ImGui::ToImGuiMouseButton(const FKey& Key)
{
	static const TMap<FKey, ImGuiMouseButton_> MouseButtonLookupMap = {
		{ EKeys::LeftMouseButton, ImGuiMouseButton_Left },
		{ EKeys::RightMouseButton, ImGuiMouseButton_Right },
		{ EKeys::MiddleMouseButton, ImGuiMouseButton_Middle },
	};

	const ImGuiMouseButton_* Result = MouseButtonLookupMap.Find(Key);
	return (Result != nullptr) ? *Result : ImGuiMouseButton_COUNT;
}

void ImGui::TextSelectable(const char* InText)
{
	PushStyleVar(ImGuiStyleVar_FramePadding, {0.0f, 0.0f});
	PushStyleColor(ImGuiCol_FrameBg, {0.0f, 0.0f, 0.0f, 0.0f});
	
	const ImVec2 TextSize = CalcTextSize(InText);
	PushID(InText);
	InputTextEx("", nullptr, const_cast<char*>(InText), std::strlen(InText),
		TextSize, ImGuiInputTextFlags_ReadOnly);
	PopID();
	
	PopStyleColor();
	PopStyleVar();
}

void ImGui::TextCopy(const char* InText, ...)
{
	va_list Args;
	va_start(Args, InText);
	TextV(InText, Args);
	va_end(Args);
	
	SameLine();
	if (Button(ICON_FA_COPY))
	{
		FPlatformApplicationMisc::ClipboardCopy(ANSI_TO_TCHAR(InText));
	}
}

void ImGui::TextAligned(const char* InText, ...)
{
	AlignTextToFramePadding();
	va_list Args;
	va_start(Args, InText);
	TextV(InText, Args);
	va_end(Args);
}

bool ImGui::CheckboxButton(const char* InText, bool& bChecked)
{
	int32 StyleCount = 0;
	PushStyleColor(ImGuiCol_Button, ToImU32(FColor::Transparent));
	StyleCount++;
			
	PushStyleColor(ImGuiCol_ButtonHovered, ToImU32(FColor::Transparent));
	StyleCount++;
			
	PushStyleColor(ImGuiCol_ButtonActive, ToImU32(FColor::Transparent));
	StyleCount++;

	if (!bChecked)
	{
		PushStyleColor(ImGuiCol_Text, ImGui::ToImU32(FColor(120,120,120)));
		StyleCount++;
	}

	const bool bPressed = Button(InText);
	if (bPressed)
	{
		bChecked = !bChecked;
	}
	
	PopStyleColor(StyleCount);
	return bPressed;
}

bool ImGui::CheckboxSelectable(const char* InText, bool& bCheckedState)
{
	const bool bPressed = Selectable(InText);
	if (bPressed)
	{
		bCheckedState = !bCheckedState;
	}

	if (bCheckedState)
	{
		SameLine();
		Text(ICON_FA_CHECK);
	}

	return bPressed;
}

bool ImGui::FColorEdit(const char* InLabel, FColor& OutColor, ImGuiColorEditFlags InFlags)
{
	FLinearColor LinearColor = OutColor;
	
	const bool bEdited = ColorEdit4(InLabel, &LinearColor.R, InFlags | ImGuiColorEditFlags_Uint8);
	if (bEdited)
	{
		OutColor = LinearColor.ToFColor(true);
	}
	
	return bEdited;
}

bool ImGui::FLinearColorEdit(const char* InLabel, FLinearColor& OutColor, ImGuiColorEditFlags InFlags)
{
	return ColorEdit4(InLabel, &OutColor.R, InFlags | ImGuiColorEditFlags_Uint8);
}

bool ImGui::DragDouble(const char* InLabel, double* OutValue, float InSpeed, double InMin, double InMax, const char* InFormat, ImGuiSliderFlags flags)
{
	return DragScalar(InLabel, ImGuiDataType_Double, OutValue, InSpeed, &InMin, &InMax, InFormat, flags);
}

void ImGui::HoveredTooltip(const char* InText, ...)
{
	if (IsItemHovered(ImGuiHoveredFlags_ForTooltip))
	{
		if (BeginTooltipEx(ImGuiTooltipFlags_OverridePrevious, ImGuiWindowFlags_NoFocusOnAppearing))
		{
			va_list Args;
			va_start(Args, InText);
			TextV(InText, Args);
			va_end(Args);
			EndTooltip();
		}
	}
}

void ImGui::HoveredTooltipEx(ImGuiHoveredFlags Flags, const char* InText, ...)
{
	if (IsItemHovered(Flags))
	{
		if (BeginTooltipEx(ImGuiTooltipFlags_OverridePrevious, ImGuiWindowFlags_NoFocusOnAppearing))
		{
			va_list Args;
			va_start(Args, InText);
			TextV(InText, Args);
			va_end(Args);
			EndTooltip();
		}
	}
}

int ImGui::InputTextFilter_UnrealFileSystemTypes(ImGuiInputTextCallbackData* InData)
{
	const FString RestrictedChars = FPaths::GetInvalidFileSystemChars();
	const FString InputChar = FString::Chr(static_cast<TCHAR>(InData->EventChar));
	if (RestrictedChars.Contains(InputChar) || InputChar == " ")
	{
		return 1;
	}

	return 0;
}

void ImGui::SetNextItemSpan()
{
	SetNextItemWidth(GetContentRegionAvail().x);
}

bool ImGui::TableNextRowFirstColumn()
{
	ImGuiContext& g = *GImGui;
	ImGuiTable* CurrentTable = g.CurrentTable;
	if (!CurrentTable)
	{
		return false;
	}
	
	TableNextRow();
	TableBeginCell(CurrentTable, 0);
	return true;
}

FVector2f ImGui::GetScreenSpaceAbsolutePosition()
{
	if (const FImGuiViewportData* const MainViewportData = FImGuiViewportData::GetOrCreate(GetMainViewport()))
	{
		if (MainViewportData->Overlay.IsValid())
		{
			return MainViewportData->Overlay.Pin()->GetTickSpaceGeometry().AbsolutePosition;
		}
	}

	return FVector2f::ZeroVector;
}

bool ImGui::IsForegroundWindow(const ImGuiWindow* InWindow)
{
	ImGuiContext& g = *GImGui;
	return g.PlatformIO.Platform_GetWindowFocus(InWindow->Viewport);
}

FString ImGui::ConfigDir()
{
	return FPaths::GeneratedConfigDir() / FPlatformProperties::PlatformName();
}

void ImGui::ClearAllWindowSettings()
{
	ImGuiContext& g = *GImGui;
	for (ImGuiStoragePair& WindowData : g.WindowsById.Data)
	{
		if (ImGuiWindow* const Window = static_cast<ImGuiWindow*>(WindowData.val_p))
		{
			ClearWindowSettings(Window->Name);
		}
	}
	
	for (ImGuiWindowSettings* settings = g.SettingsWindows.begin(); settings != nullptr; settings = g.SettingsWindows.next_chunk(settings))
	{
		if (settings)
		{
			settings->WantDelete = true;
		}
	}
}

void ImGui::SaveIniSettings()
{
	const FScopedContext ScopedContext;
	if (!ScopedContext)
	{
		return;
	}

	SaveIniSettingsToDisk(TCHAR_TO_ANSI(*ScopedContext->GetImGuiConfigPath()));
}

void ImGui::LoadIniSettings()
{
	const FScopedContext ScopedContext;
	if (!ScopedContext)
	{
		return;
	}

	LoadIniSettingsFromDisk(TCHAR_TO_ANSI(*ScopedContext->GetImGuiConfigPath()));
}