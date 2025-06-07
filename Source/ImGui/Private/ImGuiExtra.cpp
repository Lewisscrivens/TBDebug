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
	static const TMap<FKey, ImGuiKey> KeyLookupMap =
	{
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
	static const TMap<FKey, ImGuiMouseButton_> MouseButtonLookupMap =
	{
		{ EKeys::LeftMouseButton, ImGuiMouseButton_Left },
		{ EKeys::RightMouseButton, ImGuiMouseButton_Right },
		{ EKeys::MiddleMouseButton, ImGuiMouseButton_Middle },
	};

	const ImGuiMouseButton_* Result = MouseButtonLookupMap.Find(Key);
	return (Result != nullptr) ? *Result : ImGuiMouseButton_COUNT;
}

FKey ImGui::ToUnrealFKey(const ImGuiKey Key)
{
	static const TMap<ImGuiKey, FKey> KeyLookupMap =
	{
		{ ImGuiKey_Tab, EKeys::Tab },

		{ ImGuiKey_LeftArrow, EKeys::Left },
		{ ImGuiKey_RightArrow, EKeys::Right },
		{ ImGuiKey_UpArrow, EKeys::Up },
		{ ImGuiKey_DownArrow, EKeys::Down },

		{ ImGuiKey_PageUp, EKeys::PageUp },
		{ ImGuiKey_PageDown, EKeys::PageDown },
		{ ImGuiKey_Home, EKeys::Home },
		{ ImGuiKey_End, EKeys::End },
		{ ImGuiKey_Insert, EKeys::Insert },
		{ ImGuiKey_Delete, EKeys::Delete },

		{ ImGuiKey_Backspace, EKeys::BackSpace },
		{ ImGuiKey_Space, EKeys::SpaceBar },
		{ ImGuiKey_Enter, EKeys::Enter },
		{ ImGuiKey_Escape, EKeys::Escape },

		{ ImGuiKey_LeftCtrl, EKeys::LeftControl },
		{ ImGuiKey_LeftShift, EKeys::LeftShift },
		{ ImGuiKey_LeftAlt, EKeys::LeftAlt },
		{ ImGuiKey_LeftSuper, EKeys::LeftCommand },
		{ ImGuiKey_RightCtrl, EKeys::RightControl },
		{ ImGuiKey_RightShift, EKeys::RightShift },
		{ ImGuiKey_RightAlt, EKeys::RightAlt },
		{ ImGuiKey_RightSuper, EKeys::RightCommand },

		{ ImGuiKey_0, EKeys::Zero },
		{ ImGuiKey_1, EKeys::One },
		{ ImGuiKey_2, EKeys::Two },
		{ ImGuiKey_3, EKeys::Three },
		{ ImGuiKey_4, EKeys::Four },
		{ ImGuiKey_5, EKeys::Five },
		{ ImGuiKey_6, EKeys::Six },
		{ ImGuiKey_7, EKeys::Seven },
		{ ImGuiKey_8, EKeys::Eight },
		{ ImGuiKey_9, EKeys::Nine },

		{ ImGuiKey_A, EKeys::A },
		{ ImGuiKey_B, EKeys::B },
		{ ImGuiKey_C, EKeys::C },
		{ ImGuiKey_D, EKeys::D },
		{ ImGuiKey_E, EKeys::E },
		{ ImGuiKey_F, EKeys::F },
		{ ImGuiKey_G, EKeys::G },
		{ ImGuiKey_H, EKeys::H },
		{ ImGuiKey_I, EKeys::I },
		{ ImGuiKey_J, EKeys::J },
		{ ImGuiKey_K, EKeys::K },
		{ ImGuiKey_L, EKeys::L },
		{ ImGuiKey_M, EKeys::M },
		{ ImGuiKey_N, EKeys::N },
		{ ImGuiKey_O, EKeys::O },
		{ ImGuiKey_P, EKeys::P },
		{ ImGuiKey_Q, EKeys::Q },
		{ ImGuiKey_R, EKeys::R },
		{ ImGuiKey_S, EKeys::S },
		{ ImGuiKey_T, EKeys::T },
		{ ImGuiKey_U, EKeys::U },
		{ ImGuiKey_V, EKeys::V },
		{ ImGuiKey_W, EKeys::W },
		{ ImGuiKey_X, EKeys::X },
		{ ImGuiKey_Y, EKeys::Y },
		{ ImGuiKey_Z, EKeys::Z },

		{ ImGuiKey_F1, EKeys::F1 },
		{ ImGuiKey_F2, EKeys::F2 },
		{ ImGuiKey_F3, EKeys::F3 },
		{ ImGuiKey_F4, EKeys::F4 },
		{ ImGuiKey_F5, EKeys::F5 },
		{ ImGuiKey_F6, EKeys::F6 },
		{ ImGuiKey_F7, EKeys::F7 },
		{ ImGuiKey_F8, EKeys::F8 },
		{ ImGuiKey_F9, EKeys::F9 },
		{ ImGuiKey_F10, EKeys::F10 },
		{ ImGuiKey_F11, EKeys::F11 },
		{ ImGuiKey_F12, EKeys::F12 },

		{ ImGuiKey_Apostrophe, EKeys::Apostrophe },
		{ ImGuiKey_Comma, EKeys::Comma },
		{ ImGuiKey_Period, EKeys::Period },
		{ ImGuiKey_Slash, EKeys::Slash },
		{ ImGuiKey_Semicolon, EKeys::Semicolon },
		{ ImGuiKey_LeftBracket, EKeys::LeftBracket },
		{ ImGuiKey_Backslash, EKeys::Backslash },
		{ ImGuiKey_RightBracket, EKeys::RightBracket },

		{ ImGuiKey_CapsLock, EKeys::CapsLock },
		{ ImGuiKey_ScrollLock, EKeys::ScrollLock },
		{ ImGuiKey_NumLock, EKeys::NumLock },
		{ ImGuiKey_Pause, EKeys::Pause },

		{ ImGuiKey_Keypad0, EKeys::NumPadZero },
		{ ImGuiKey_Keypad1, EKeys::NumPadOne },
		{ ImGuiKey_Keypad2, EKeys::NumPadTwo },
		{ ImGuiKey_Keypad3, EKeys::NumPadThree },
		{ ImGuiKey_Keypad4, EKeys::NumPadFour },
		{ ImGuiKey_Keypad5, EKeys::NumPadFive },
		{ ImGuiKey_Keypad6, EKeys::NumPadSix },
		{ ImGuiKey_Keypad7, EKeys::NumPadSeven },
		{ ImGuiKey_Keypad8, EKeys::NumPadEight },
		{ ImGuiKey_Keypad9, EKeys::NumPadNine },

		{ ImGuiKey_KeypadDecimal, EKeys::Decimal },
		{ ImGuiKey_KeypadDivide, EKeys::Divide },
		{ ImGuiKey_KeypadMultiply, EKeys::Multiply },
		{ ImGuiKey_KeypadSubtract, EKeys::Subtract },
		{ ImGuiKey_KeypadAdd, EKeys::Add },
		{ ImGuiKey_KeypadEqual, EKeys::Equals },

		{ ImGuiKey_GamepadStart, EKeys::Gamepad_Special_Right },
		{ ImGuiKey_GamepadBack, EKeys::Gamepad_Special_Left },
		{ ImGuiKey_GamepadFaceLeft, EKeys::Gamepad_FaceButton_Left },
		{ ImGuiKey_GamepadFaceRight, EKeys::Gamepad_FaceButton_Right },
		{ ImGuiKey_GamepadFaceUp, EKeys::Gamepad_FaceButton_Top },
		{ ImGuiKey_GamepadFaceDown, EKeys::Gamepad_FaceButton_Bottom },
		{ ImGuiKey_GamepadDpadLeft, EKeys::Gamepad_DPad_Left },
		{ ImGuiKey_GamepadDpadRight, EKeys::Gamepad_DPad_Right },
		{ ImGuiKey_GamepadDpadUp, EKeys::Gamepad_DPad_Up },
		{ ImGuiKey_GamepadDpadDown, EKeys::Gamepad_DPad_Down },
		{ ImGuiKey_GamepadL1, EKeys::Gamepad_LeftShoulder },
		{ ImGuiKey_GamepadR1, EKeys::Gamepad_RightShoulder },
		{ ImGuiKey_GamepadL2, EKeys::Gamepad_LeftTrigger },
		{ ImGuiKey_GamepadR2, EKeys::Gamepad_RightTrigger },
		{ ImGuiKey_GamepadL3, EKeys::Gamepad_LeftThumbstick },
		{ ImGuiKey_GamepadR3, EKeys::Gamepad_RightThumbstick },
		{ ImGuiKey_GamepadLStickLeft, EKeys::Gamepad_LeftStick_Left },
		{ ImGuiKey_GamepadLStickRight, EKeys::Gamepad_LeftStick_Right },
		{ ImGuiKey_GamepadLStickUp, EKeys::Gamepad_LeftStick_Up },
		{ ImGuiKey_GamepadLStickDown, EKeys::Gamepad_LeftStick_Down },
		{ ImGuiKey_GamepadRStickLeft, EKeys::Gamepad_RightStick_Left },
		{ ImGuiKey_GamepadRStickRight, EKeys::Gamepad_RightStick_Right },
		{ ImGuiKey_GamepadRStickUp, EKeys::Gamepad_RightStick_Up },
		{ ImGuiKey_GamepadRStickDown, EKeys::Gamepad_RightStick_Down }
	};

	const FKey* Result = KeyLookupMap.Find(Key);
	return (Result != nullptr) ? *Result : FKey();
}

FKey ImGui::ToUnrealFKey_Mouse(const ImGuiMouseButton_ Key)
{
	static const TMap<ImGuiMouseButton_, FKey> MouseButtonLookupMap =
	{
		{ ImGuiMouseButton_Left, EKeys::LeftMouseButton },
		{ ImGuiMouseButton_Right, EKeys::RightMouseButton },
		{ ImGuiMouseButton_Middle, EKeys::MiddleMouseButton },
	};

	const FKey* Result = MouseButtonLookupMap.Find(Key);
	return (Result != nullptr) ? *Result : FKey();
}

void ImGui::TextSelectable(const char* InText)
{
	PushStyleVar(ImGuiStyleVar_FramePadding, {0.0f, 0.0f});
	PushStyleColor(ImGuiCol_FrameBg, {0.0f, 0.0f, 0.0f, 0.0f});

	PushID(InText);
	{
		InputTextEx("", nullptr, const_cast<char*>(InText), std::strlen(InText),
			CalcTextSize(InText), ImGuiInputTextFlags_ReadOnly);
	}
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

bool ImGui::CheckboxButton(const char* InText, bool& bChecked, TOptional<FColor> InCheckedColor)
{
	int32 StyleCount = 0;
	PushStyleColor(ImGuiCol_Button, ToImU32(FColor::Transparent));
	StyleCount++;

	if (bChecked)
	{
		if (InCheckedColor.IsSet())
		{
			PushStyleColor(ImGuiCol_Text, ImGui::ToImU32(InCheckedColor.GetValue()));
			StyleCount++;
		}
	}
	else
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

bool ImGui::TextButton(const char* InText)
{
	int32 StyleCount = 0;
	PushStyleColor(ImGuiCol_Button, ToImU32(FColor::Transparent));
	StyleCount++;

	const bool bPressed = Button(InText);
	PopStyleColor(StyleCount);
	return bPressed;
}

bool ImGui::CheckboxSelectable(const char* InText, bool& bCheckedState, ImGuiSelectableFlags InFlags)
{
	if (bCheckedState)
	{
		Text(ICON_FA_CHECK);
	}
	else
	{
		Dummy(ImVec2(CalcTextSize(ICON_FA_CHECK).x, 1.0f));
	}

	SameLine();
	const bool bPressed = Selectable(InText, false, InFlags);
	if (bPressed)
	{
		bCheckedState = !bCheckedState;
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

bool ImGui::InputKey(FKey& OutKey)
{
	const FScopedContext ScopedContext;
	if (!ScopedContext)
	{
		return false;
	}
	
	// TODO: Implement widget that can listen for latest input key while in a selected state.

	return false;
}

ImGuiKey ImGui::LatestInputKey(bool bPressed)
{
	ImGuiContext& g = *GImGui;
	
	for (int32 i = g.InputEventsQueue.Size - 1; i >= 0; i--)
	{
		ImGuiInputEvent* e = &g.InputEventsQueue[i];
		if (e->Type == ImGuiInputEventType_Key && e->Key.Down == bPressed)
		{
			return e->Key.Key;
		}
	}

	return ImGuiKey_None;
}

ImGuiMouseButton_ ImGui::LatestInputMouseButton(bool bPressed)
{
	ImGuiContext& g = *GImGui;
	
	for (int32 i = g.InputEventsQueue.Size - 1; i >= 0; i--)
	{
		ImGuiInputEvent* e = &g.InputEventsQueue[i];
		if (e->Type == ImGuiInputEventType_MouseButton && e->MouseButton.Down == bPressed)
		{
			return static_cast<ImGuiMouseButton_>(e->MouseButton.Button);
		}
	}

	return ImGuiMouseButton_COUNT;
}

FKey ImGui::LatestUnrealInputKey(bool bPressed)
{
	const ImGuiMouseButton_ LatestMouseButton = LatestInputMouseButton(bPressed);
	if (LatestMouseButton != ImGuiMouseButton_COUNT)
	{
		return ToUnrealFKey_Mouse(LatestMouseButton);
	}

	const ImGuiKey LatestKey = LatestInputKey(bPressed);
	if (LatestKey != ImGuiKey_None)
	{
		return ToUnrealFKey(LatestKey);
	}

	return FKey();
}