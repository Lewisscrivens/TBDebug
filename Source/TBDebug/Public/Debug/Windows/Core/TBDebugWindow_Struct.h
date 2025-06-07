// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "TBDebugWindow_Struct.generated.h"

/// @brief Struct viewer via ImGui for UStruct types.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Struct : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Struct();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Sets the struct rendered within this window.
	/// @param InScriptsStruct Struct type being viewed.
	/// @param InStructMemory Struct memory being viewed.
	/// @param bReadOnly Should the struct's properties be read-only?
	void SetStruct(const UScriptStruct* InScriptsStruct, void* InStructMemory, bool bReadOnly = false);

	/// @brief Return the struct type of this struct window.
	/// @note This MUST be implemented if you wish to implement a child struct window
	/// class, otherwise it will always open the base struct window.
	/// @note Nullptr will just result in the default struct window being opened.
	virtual UScriptStruct* GetStructType() const;
	
	/// @brief Removes the struct being viewed.
	void Clear();

protected:

	UPROPERTY(Transient)
	TObjectPtr<const UScriptStruct> ScriptStruct = nullptr;

	void* StructMemory = nullptr;
	
	bool bReadStructOnly = false;
};