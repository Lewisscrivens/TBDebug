// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugWindow_Object.generated.h"

/// @brief Mirrors the functionality of unreal editors details panel for UObjects.
/// Alternatively, this will render an ImGui view registered by the object via // TODO
UCLASS()
class TBDEBUG_API UTBDebugWindow_Object : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Object();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Sets the object rendered within this window.
	/// @param InObject Object being viewed.
	/// @param bReadOnly Should the objects properties be read only?
	void SetObject(UObject* InObject, bool bReadOnly = false);

	/// @brief Removes the object being viewed.
	void Clear();

protected:
	
	FTBDebugWidget_SearchBar SearchFilter;

	UPROPERTY(Transient)
	TObjectPtr<UObject> Object = nullptr;

	bool bReadObjectOnly = false;
};