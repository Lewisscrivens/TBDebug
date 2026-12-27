// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/Class.h>

#include "Types/TBDebugTypes.h"

/// @brief Draws a value of the type it was registered for, returns true if modified, false otherwise.
/// @note InValue points to the value itself, so cast it to the registered type.
typedef TFunction<bool(void* /* InValue */, bool /* bReadOnly */)> FTBDebugDrawFunction;

/// @brief ImGui draw utility functions specifically for Unreals FProperty types.
class TBDEBUG_API FTBDebugPropertyLibrary
{
	
public:

	/// @brief Register a function to draw a given type, replacing one already registered for it.
	/// @param InType Struct or enum type to draw, such as FMyStruct::StaticStruct() or StaticEnum<EMyEnum>().
	/// @param InDrawFunction Called instead of the default drawing for the type.
	/// @note The module that registers a function must unregister it when it shuts down.
	static void RegisterDrawFunction(const UField* InType, const FTBDebugDrawFunction& InDrawFunction);

	/// @brief Register a function to draw a given struct or enum type, replacing one already registered for it.
	/// @param InDrawFunction Called instead of the default drawing for the type.
	template<typename T>
	static void RegisterDrawFunction(const FTBDebugDrawFunction& InDrawFunction);

	/// @brief Remove the draw function registered for a type.
	static void UnregisterDrawFunction(const UField* InType);

	/// @brief Remove the draw function registered for a given struct or enum type.
	template<typename T>
	static void UnregisterDrawFunction();

	/// @brief Find the draw function registered for a type.
	/// @returns Null if there is no registered draw function.
	static const FTBDebugDrawFunction* FindDrawFunction(const UField* InType);

	/// @brief Find the draw function registered for the struct or enum type of a property.
	/// @returns Null if the property is another type, or its type has no registered draw function.
	static const FTBDebugDrawFunction* FindDrawFunction(const FProperty* InProperty);

	/// @brief Draws ImGui FProperty value, will filter down into the correct draw function.
	/// @note Draw functions registered for the property's type are used first.
	/// @param InProperty Generic property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param InOwner The object the container memory belongs to, if known. A window opened from the property closes once it is destroyed.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawProperty(const FProperty* InProperty, void* InContainer, UObject* InOwner = nullptr, bool bReadOnly = false);
	
	/// @brief Draws ImGui FBoolProperty within a container.
	/// @param InProperty Bool property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawBoolProperty(const FBoolProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FIntProperty within a container.
	/// @param InProperty Signed 32-bit integer property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawIntProperty(const FIntProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FFloatProperty within a container.
	/// @param InProperty Float property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawFloatProperty(const FFloatProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FDoubleProperty within a container.
	/// @param InProperty Double property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawDoubleProperty(const FDoubleProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FInt8Property within a container.
	/// @param InProperty Signed 8-bit integer property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawInt8Property(const FInt8Property* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FInt16Property within a container.
	/// @param InProperty Signed 16-bit integer property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawInt16Property(const FInt16Property* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FInt64Property within a container.
	/// @param InProperty Signed 64-bit integer property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawInt64Property(const FInt64Property* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FUInt16Property within a container.
	/// @param InProperty Unsigned 16-bit integer property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawUInt16Property(const FUInt16Property* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FUInt32Property within a container.
	/// @param InProperty Unsigned 32-bit integer property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawUInt32Property(const FUInt32Property* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FUInt64Property within a container.
	/// @param InProperty Unsigned 64-bit integer property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawUInt64Property(const FUInt64Property* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FByteProperty within a container.
	/// @param InProperty Byte property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawByteProperty(const FByteProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FStrProperty within a container.
	/// @param InProperty String property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawStrProperty(const FStrProperty* InProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Draws ImGui FUtf8StrProperty within a container.
	/// @param InProperty Utf8 string property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawUtf8StrProperty(const FUtf8StrProperty* InProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Draws ImGui FAnsiStrProperty within a container.
	/// @param InProperty Ansi string property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawAnsiStrProperty(const FAnsiStrProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FNameProperty within a container.
	/// @param InProperty Name property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawNameProperty(const FNameProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FTextProperty within a container.
	/// @param InProperty Text property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawTextProperty(const FTextProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FEnumProperty within a container.
	/// @param InProperty Enum property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawEnumProperty(const FEnumProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FObjectProperty within a container.
	/// @param InProperty Object property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawObjectProperty(const FObjectProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FWeakObjectProperty within a container.
	/// @param InProperty Weak object property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawWeakObjectProperty(const FWeakObjectProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FSoftObjectProperty within a container.
	/// @param InProperty Soft object property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawSoftObjectProperty(const FSoftObjectProperty* InProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Draws ImGui FClassProperty within a container.
	/// @param InProperty Class property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawClassProperty(const FClassProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FSoftClassProperty within a container.
	/// @param InProperty Soft class property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawSoftClassProperty(const FSoftClassProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FArrayProperty within a container.
	/// @param InProperty Array property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawArrayProperty(const FArrayProperty* InProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Draws ImGui FSetProperty within a container.
	/// @param InProperty Set property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawSetProperty(const FSetProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FMapProperty within a container.
	/// @param InProperty Map property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawMapProperty(const FMapProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FDelegateProperty within a container.
	/// @param InProperty Delegate property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawDelegateProperty(const FDelegateProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FMulticastDelegateProperty within a container.
	/// @param InProperty Multicast delegate property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param InOwner The object the delegate is a member of, if known. The delegate window closes once it is destroyed.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawMulticastDelegateProperty(const FMulticastDelegateProperty* InProperty, void* InContainer, UObject* InOwner = nullptr, bool bReadOnly = false);
	
	/// @brief Draws ImGui FStructProperty within a container.
	/// @param InProperty Struct property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawStructProperty(const FStructProperty* InProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Draws ImGui FOptionalProperty within a container.
	/// @param InProperty Optional property to draw.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly If read-only, the property cannot be modified.
	/// @returns True if modified, false otherwise.
	static bool DrawOptionalProperty(const FOptionalProperty* InProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Draw ImGui representation of a UStruct's properties' in a table.
	/// @param InScriptStruct Script struct type of the struct being drawn.
	/// @param InStructMemory Struct values memory ptr.
	/// @param bReadOnly Can the structures' properties' be modified? True if so, false otherwise.
	/// @note This is used for drawing non-implemented struct properties, before using take a look at the FTBDebugWidget_ObjectTable.
	/// @returns True if modified, false otherwise.
	static bool DrawStructProperties(const UScriptStruct* InScriptStruct, void* InStructMemory, bool bReadOnly = false);

	/// @brief Draw ImGui representation of a UObject's properties' in a table.
	/// @note WARNING: This is not a very performance-friendly function instead use the FTBDebugWidget_ObjectTable.
	/// which supports searching and caching of properties.
	/// @note If you want to have search support, you will have to populate your own property list and use DrawProperties.
	/// @param InObject Object which properties' we wish to draw.
	/// @param bReadOnly Can the object's properties' be modified? True if so, false otherwise.
	/// @returns True if modified, false otherwise.
	static bool DrawObjectProperties(UObject* InObject, bool bReadOnly = false);

	/// @brief Draw ImGui representation of a list of properties' in a table.
	/// @param InProperties List of properties' we wish to draw.
	/// @param InContainer Containing memory for the properties.
	/// @param bReadOnly Can the properties' be modified? True if so, false otherwise.
	/// @returns True if modified, false otherwise.
	static bool DrawProperties(const TArray<const FProperty*>& InProperties, void* InContainer, bool bReadOnly = false);

	/// @brief Draws ImGui property row in a table [Name | Value] with tree node chaining support.
	/// @param InProperty Property to draw in a property table format.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly Can the properties' be modified? True if so, false otherwise.
	/// @note This is used for drawing non-implemented struct properties, for object property tables please use the FTBDebugWidget_ObjectTable.
	/// @returns True if modified, false otherwise.
	static bool DrawPropertyRow_Recursive(const FProperty* InProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Draws ImGui struct property row in a table [Name | Value] with tree node chaining support.
	/// @param InStructProperty Struct property to draw as a tree node in the property table format.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly Can the property be modified? True if so, false otherwise.
	/// @param InCustomName Custom name column value. @note Mainly used for map key/value structures, not ideal but avoids code duplication :)
	/// @returns True if modified, false otherwise.
	static bool DrawStructPropertyRow(const FStructProperty* InStructProperty, void* InContainer, bool bReadOnly = false, const FString& InCustomName = "");

	/// @brief Draws ImGui array property row in a table [Name | Value] with tree node chaining support.
	/// @param InArrayProperty Array property to draw as a tree node in the property table format.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly Can the property be modified? True if so, false otherwise.
	/// @returns True if modified, false otherwise.
	static bool DrawArrayPropertyRow(const FArrayProperty* InArrayProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Draws ImGui set property row in a table [Name | Value] with tree node chaining support.
	/// @param InSetProperty Set property to draw as a tree node in the property table format.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly Can the property be modified? True if so, false otherwise.
	/// @returns True if modified, false otherwise.
	static bool DrawSetPropertyRow(const FSetProperty* InSetProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Draws ImGui map property row in a table [Name | Value] with tree node chaining support.
	/// @param InMapProperty Map property to draw as a tree node in the property table format.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly Can the property be modified? True if so, false otherwise.
	/// @returns True if modified, false otherwise.
	static bool DrawMapPropertyRow(const FMapProperty* InMapProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Draw ImGui array or set element row in a table [Name | Value] with tree node chaining support.
	/// @param InIndex Array/Set element index.
	/// @param InProperty Property being drawn as an array element in the table.
	/// @param InContainer Container memory holding the elements property value data.
	/// @param bReadOnly Can the element be modified?
	/// @returns True when the element has been removed, false otherwise.
	static bool DrawListElementRow(const int32 InIndex, const FProperty* InProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Draw ImGui map element row in a table [Name | Value] with tree node chaining support.
	/// @param InIndex Index of the map element.
	/// @param InKeyProperty Key property for the map element.
	/// @param InValueProperty Value property for the map element.
	/// @param InContainer Container memory holding the properties' value data.
	/// @param bReadOnly Can the element be modified?
	/// @returns True when the element has been removed, false otherwise.
	static bool DrawMapElementRow(const int32 InIndex, const FProperty* InKeyProperty, const FProperty* InValueProperty, void* InContainer, bool bReadOnly = false);
	
	/// @brief Returns true if the given struct type supports inlining, false otherwise.
	/// @param InStruct The struct to check.
	static bool StructSupportsInlineView(const UScriptStruct* InStruct);

	/// @brief Returns the name a property was given, without the ID a Blueprint struct adds to the end of it.
	static FString GetPropertyDisplayName(const FProperty* InProperty);
	
	/// @brief Return a struct's properties' and container memory address, supports regular and instanced structs.
	/// @note InContainer Is required for getting instanced struct property data.
	/// @param InStructProperty The struct property to build OutProperties from.
	/// @param InContainer Containing memory holding the property value data.
	/// @param bIncludeProperties Should include a list of properties' in info.
	static FTBStructInfo GetStructInfo(const FStructProperty* InStructProperty, void* InContainer, bool bIncludeProperties = true);

	/// @brief Return a struct's properties' and container memory address, supports regular and instanced structs.
	/// @note InContainer Is required for getting instanced struct property data.
	/// @param InStruct The type of struct class.
	/// @param InStructMemory Containing memory holding the struct data.
	/// @param bIncludeProperties Should include a list of properties' in info.
	static FTBStructInfo GetStructInfo(const UScriptStruct* InStruct, void* InStructMemory, bool bIncludeProperties = true);

protected:

	/// @brief Draw the text input of a property value.
	/// @param OutBuffer Text to draw, holds the edited text if modified.
	/// @param InBufferSize Size of the buffer.
	/// @param bReadOnly If read-only, the text is grayed out and can only be selected.
	/// @returns True if modified, false otherwise.
	static bool DrawTextInput(char* OutBuffer, int32 InBufferSize, bool bReadOnly = false);

	/// @brief Draw the given text with a removal button next to it.
	/// @param OptionalText Optional text value to draw next to removal button.
	/// @param bReadOnly Can the element be modified?
	/// @returns True if the element is to be removed, false otherwise.
	static bool DrawElementValue(const FString& OptionalText, bool bReadOnly = false);
	
	/// @brief Draw a property value that is an element in a sort of list (Array / Map / Set)
	/// @param InProperty Property value to draw.
	/// @param InContainer Containing memory holding the property value data.
	/// @param bReadOnly Can the element be modified?
	/// @returns True if the element is to be removed, false otherwise.
	static bool DrawPropertyElementValue(const FProperty* InProperty, void* InContainer, bool bReadOnly = false);

	/// @brief Get the reflected type of a struct or enum.
	template<typename T>
	static const UField* GetReflectedType();
};

template<typename T>
FORCEINLINE void FTBDebugPropertyLibrary::RegisterDrawFunction(const FTBDebugDrawFunction& InDrawFunction)
{
	RegisterDrawFunction(GetReflectedType<T>(), InDrawFunction);
}

template<typename T>
FORCEINLINE void FTBDebugPropertyLibrary::UnregisterDrawFunction()
{
	UnregisterDrawFunction(GetReflectedType<T>());
}

template<typename T>
const UField* FTBDebugPropertyLibrary::GetReflectedType()
{
	if constexpr (TIsEnum<T>::Value)
	{
		return StaticEnum<T>();
	}
	else
	{
		return TBaseStructure<T>::Get();
	}
}
