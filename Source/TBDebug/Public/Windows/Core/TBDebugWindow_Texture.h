// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/Core/TBDebugWindow_Object.h"

#include "TBDebugWindow_Texture.generated.h"

class UTexture;

/// @brief Base object window for textures, which adds a tab showing the texture.
UCLASS(Abstract)
class TBDEBUG_API UTBDebugWindow_Texture : public UTBDebugWindow_Object
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow_Object Override
	virtual void DrawWindowTabs() override;
	/// End UTBDebugWindow_Object Override

protected:

	/// @brief Draw the info of the texture, with the texture under it.
	void DrawViewTab(UTexture* InTexture);

	/// @brief Draw a row of the info table for each detail of the texture.
	virtual void DrawInfoRows(UTexture* InTexture);

	/// @brief Start a row of the info table, leaving the value to be drawn next.
	static void DrawInfoRowName(const char* InName);
};

/// @brief Object window for 2D textures.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Texture2D : public UTBDebugWindow_Texture
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow_Object Override
	virtual UClass* GetObjectClassType() const override;
	/// End UTBDebugWindow_Object Override

protected:

	/// Begin UTBDebugWindow_Texture Override
	virtual void DrawInfoRows(UTexture* InTexture) override;
	/// End UTBDebugWindow_Texture Override
};

/// @brief Object window for 2D render targets.
UCLASS()
class TBDEBUG_API UTBDebugWindow_TextureRenderTarget2D : public UTBDebugWindow_Texture
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow_Object Override
	virtual UClass* GetObjectClassType() const override;
	/// End UTBDebugWindow_Object Override

protected:

	/// Begin UTBDebugWindow_Texture Override
	virtual void DrawInfoRows(UTexture* InTexture) override;
	/// End UTBDebugWindow_Texture Override
};
