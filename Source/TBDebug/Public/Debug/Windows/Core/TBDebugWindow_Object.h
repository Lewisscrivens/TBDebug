// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Debug/Windows/TBDebugWindow_Base.h"

#include "Debug/Widgets/TBDebugSearchBar.h"

#include "TBDebugWindow_Object.generated.h"

/// @brief Debug Window that mirrors the functionality of unreal editors details panel.
/// This offers a detailed view of any UObject type. This will query for existing templated classes
/// registered for specific types too.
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
	void SetObject(UObject* InObject, bool bReadOnly = false);

	/// @brief Removes the object being viewed.
	void Clear();

protected:
	
	FTBDebugSearchBar SearchFilter;

	UPROPERTY(Transient)
	TObjectPtr<UObject> Object = nullptr;

	bool bReadObjectOnly = false;
};