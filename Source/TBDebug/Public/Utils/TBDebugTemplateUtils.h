// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

namespace TBDebugTemplateUtils
{
	template<typename T>
	concept HasStaticStruct = requires
	{
		{ T::StaticStruct() } -> std::convertible_to<const UScriptStruct*>;
	};

	template<typename T>
	concept IsUnrealEnum = requires
	{
		{ StaticEnum<T>() } -> std::convertible_to<const UEnum*>;
	};

	template<typename T>
	concept HasEnumToString = requires(T InValue)
	{
		{ EnumToString(InValue) } -> std::convertible_to<FString>;
	};
}
