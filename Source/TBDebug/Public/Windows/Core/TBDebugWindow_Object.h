// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/TBDebugWindow_Base.h"

#include "Widgets/TBDebugWidget_SearchBar.h"
#include "Widgets/TBDebugWidget_PropertyTable.h"

#include "TBDebugWindow_Object.generated.h"

/// @brief Mirrors the functionality of the Unreal Editor details panel.
/// @note If a child exists for this class, it will be used instead of the base class.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Object : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Object();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// @brief Draw the object windows tabs.
	/// By default, this is the info, properties and function panels.
	virtual void DrawWindowTabs();
	
	/// @brief Sets the object rendered within this window.
	/// @param InObject Object being viewed.
	/// @param bReadOnly Should the given objects properties be read-only?
	virtual void SetObject(UObject* InObject, bool bReadOnly = false);

	/// @brief Check if this is the window of the given object.
	bool IsShowing(const UObject* InObject) const;

	/// @brief Returns a pointer to the current set object.
	virtual UObject* GetObject();
	
	/// @brief Returns a pointer to the current set object as the given type.
	template<typename T = UObject UE_REQUIRES(TIsDerivedFrom<T, UObject>::Value)>
	T* GetTypedObject();
	
	/// @brief Return the object class type of this object window.
	/// @note This MUST be implemented if you wish to implement a child object window
	/// class, otherwise it will always open the base object window.
	virtual UClass* GetObjectClassType() const;

	/// @brief Removes the object being viewed.
	void Clear();

protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowCreated() override;
	virtual void OnWorldDestroy(UWorld* InWorld) override;
	/// End UTBDebugWindow Override

	/// @brief Draws ImGui search bar for this object window, with a button to switch between editing and only viewing.
	void DrawSearchBar();

	/// @brief Draw the contents of the info tab, for the window's object by default.
	/// @note Allows passing custom object in as the info object.
	virtual void DrawInfoTab();

	/// @brief Draw details about an object, with information on its references across the project.
	void DrawInfoTab_Internal(UObject* InObject);
	
	/// @brief Clear what the info tab has cached. Called when the tab changes to another object.
	void ResetInfo();
	
	/// @brief Draw a list of objects as rows under a tree node, which is filtered by the search bar.
	/// @param OutObjects List to draw, which is filled when the node is first opened and when it is refreshed.
	/// @param InFindObjects Function that finds the objects.
	void DrawReferences(const char* InLabel, const char* InTooltip, TOptional<TArray<TWeakObjectPtr<UObject>>>& OutObjects, const TFunctionRef<TArray<UObject*>()>& InFindObjects);
	
	FTBDebugWidget_SearchBar SearchFilter;
	FTBDebugWidget_PropertyTable PropertyTable;
	
	FString SearchString = "";

	/// The object for this window.
	UPROPERTY(Transient)
	TObjectPtr<UObject> Object = nullptr;

	/// Objects that reference the object, cached when first viewed.
	TOptional<TArray<TWeakObjectPtr<UObject>>> Referencers;

	/// Objects referenced by the object, cached when first viewed.
	TOptional<TArray<TWeakObjectPtr<UObject>>> References;
	
	/// Memory used by the object in bytes, cached when first viewed.
	TOptional<uint64> InfoMemorySize;
	
	bool bReadObjectOnly = false;
};

template<typename T UE_REQUIRES_DEFINITION(TIsDerivedFrom<T, UObject>::Value)>
T* UTBDebugWindow_Object::GetTypedObject()
{
	return Cast<T>(GetObject());
}
