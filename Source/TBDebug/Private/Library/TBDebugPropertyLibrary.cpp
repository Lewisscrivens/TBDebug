// Copyright Lewis Scrivens. All Rights Reserved.

#include "Library/TBDebugPropertyLibrary.h"

#include <StructUtils/InstancedStruct.h>
#include <Templates/Casts.h>
#include <UObject/UnrealType.h>
#include <UObject/TextProperty.h>
#include <UObject/EnumProperty.h>
#include <UObject/StrProperty.h>
#include <UObject/Utf8StrProperty.h>
#include <UObject/AnsiStrProperty.h>
#include <UObject/PropertyOptional.h>
#include <AssetRegistry/IAssetRegistry.h>
#include <Misc/ScopeExit.h>

THIRD_PARTY_INCLUDES_START
#include <imgui.h>
#include <imgui_internal.h>
THIRD_PARTY_INCLUDES_END

#include <Fonts/IconsFontAwesome.h>

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Utils/TBDebugUtils.h"

// Draw functions registered for custom struct and enum types.
static TMap<const UField*, FTBDebugDrawFunction> RegisteredDrawFunctions;

void FTBDebugPropertyLibrary::RegisterDrawFunction(const UField* InType, const FTBDebugDrawFunction& InDrawFunction)
{
	if (!ensureMsgf(IsValid(InType) && InDrawFunction, TEXT("Invalid type or draw function! Cannot register draw function!")))
	{
		return;
	}

	RegisteredDrawFunctions.Add(InType, InDrawFunction);
}

void FTBDebugPropertyLibrary::UnregisterDrawFunction(const UField* InType)
{
	RegisteredDrawFunctions.Remove(InType);
}

const FTBDebugDrawFunction* FTBDebugPropertyLibrary::FindDrawFunction(const UField* InType)
{
	return RegisteredDrawFunctions.Find(InType);
}

const FTBDebugDrawFunction* FTBDebugPropertyLibrary::FindDrawFunction(const FProperty* InProperty)
{
	if (const FStructProperty* const StructProperty = CastField<FStructProperty>(InProperty))
	{
		return FindDrawFunction(StructProperty->Struct);
	}

	if (const FEnumProperty* const EnumProperty = CastField<FEnumProperty>(InProperty))
	{
		return FindDrawFunction(EnumProperty->GetEnum());
	}

	return nullptr;
}

bool FTBDebugPropertyLibrary::DrawProperty(const FProperty* InProperty, void* Container, UObject* InOwner, bool bReadOnly)
{
	if (!InProperty || !Container)
	{
		return false;
	}
	
	IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*InProperty->GetPathName()));

	// Registered draw functions take priority over the default draw functions.
	if (const FTBDebugDrawFunction* const DrawFunction = FindDrawFunction(InProperty))
	{
		return (*DrawFunction)(InProperty->ContainerPtrToValuePtr<void>(Container), bReadOnly);
	}

	if (InProperty->IsA(FBoolProperty::StaticClass()))
	{
		return DrawBoolProperty(CastField<FBoolProperty>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FIntProperty::StaticClass()))
	{
		return DrawIntProperty(CastField<FIntProperty>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FFloatProperty::StaticClass()))
	{
		return DrawFloatProperty(CastField<FFloatProperty>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FDoubleProperty::StaticClass()))
	{
		return DrawDoubleProperty(CastField<FDoubleProperty>(InProperty), Container, bReadOnly);
	}
	
	if (InProperty->IsA(FInt8Property::StaticClass()))
	{
		return DrawInt8Property(CastField<FInt8Property>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FInt16Property::StaticClass()))
	{
		return DrawInt16Property(CastField<FInt16Property>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FInt64Property::StaticClass()))
	{
		return DrawInt64Property(CastField<FInt64Property>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FUInt16Property::StaticClass()))
	{
		return DrawUInt16Property(CastField<FUInt16Property>(InProperty), Container, bReadOnly);
	}
	
	if (InProperty->IsA(FUInt32Property::StaticClass()))
	{
		return DrawUInt32Property(CastField<FUInt32Property>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FUInt64Property::StaticClass()))
	{
		return DrawUInt64Property(CastField<FUInt64Property>(InProperty), Container, bReadOnly);
	}
	
	if (InProperty->IsA(FByteProperty::StaticClass()))
	{
		return DrawByteProperty(CastField<FByteProperty>(InProperty), Container, bReadOnly);
	}
	
	if (InProperty->IsA(FStrProperty::StaticClass()))
	{
		return DrawStrProperty(CastField<FStrProperty>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FUtf8StrProperty::StaticClass()))
	{
		return DrawUtf8StrProperty(CastField<FUtf8StrProperty>(InProperty), Container, bReadOnly);
	}
	
	if (InProperty->IsA(FAnsiStrProperty::StaticClass()))
	{
		return DrawAnsiStrProperty(CastField<FAnsiStrProperty>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FNameProperty::StaticClass()))
	{
		return DrawNameProperty(CastField<FNameProperty>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FTextProperty::StaticClass()))
	{
		return DrawTextProperty(CastField<FTextProperty>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FEnumProperty::StaticClass()))
	{
		return DrawEnumProperty(CastField<FEnumProperty>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FClassProperty::StaticClass()))
	{
		return DrawClassProperty(CastField<FClassProperty>(InProperty), Container, bReadOnly);
	}
	
	if (InProperty->IsA(FSoftClassProperty::StaticClass()))
	{
		return DrawSoftClassProperty(CastField<FSoftClassProperty>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FObjectProperty::StaticClass()))
	{
		return DrawObjectProperty(CastField<FObjectProperty>(InProperty), Container, bReadOnly);
	}
		
	if (InProperty->IsA(FWeakObjectProperty::StaticClass()))
	{
		return DrawWeakObjectProperty(CastField<FWeakObjectProperty>(InProperty), Container, bReadOnly);
	}
		
	if (InProperty->IsA(FSoftObjectProperty::StaticClass()))
	{
		return DrawSoftObjectProperty(CastField<FSoftObjectProperty>(InProperty), Container, bReadOnly);
	}
	
	if (InProperty->IsA(FArrayProperty::StaticClass()))
	{
		return DrawArrayProperty(CastField<FArrayProperty>(InProperty), Container, bReadOnly);
	}
	
	if (InProperty->IsA(FMapProperty::StaticClass()))
	{
		return DrawMapProperty(CastField<FMapProperty>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FSetProperty::StaticClass()))
	{
		return DrawSetProperty(CastField<FSetProperty>(InProperty), Container, bReadOnly);
	}
	
	if (InProperty->IsA(FDelegateProperty::StaticClass()))
	{
		return DrawDelegateProperty(CastField<FDelegateProperty>(InProperty), Container, bReadOnly);
	}

	if (InProperty->IsA(FMulticastDelegateProperty::StaticClass()))
	{
		return DrawMulticastDelegateProperty(CastField<FMulticastDelegateProperty>(InProperty), Container, InOwner, bReadOnly);
	}
	
	if (InProperty->IsA(FOptionalProperty::StaticClass()))
	{
		return DrawOptionalProperty(CastField<FOptionalProperty>(InProperty), Container, bReadOnly);
	}
	
	if (InProperty->IsA(FStructProperty::StaticClass()))
	{
		return DrawStructProperty(CastField<FStructProperty>(InProperty), Container, bReadOnly);
	}
	
	ImGui::Text(TCHAR_TO_UTF8(*FString::Printf(TEXT("Type %s not implemented!"), *InProperty->GetClass()->GetName())));
	return false;
}

bool FTBDebugPropertyLibrary::DrawBoolProperty(const FBoolProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	bool Value = InProperty->GetPropertyValue_InContainer(InContainer);

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);
	
	if (ImGui::Checkbox("", &Value))
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
		return true;
	}

	return false;
}

bool FTBDebugPropertyLibrary::DrawIntProperty(const FIntProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	int32 Value = InProperty->GetPropertyValue_InContainer(InContainer);

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	const bool bModified = ImGui::DragScalar("", ImGuiDataType_S32, &Value, 1.0f, nullptr, nullptr, "%d");
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawFloatProperty(const FFloatProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}

	float Value = InProperty->GetPropertyValue_InContainer(InContainer);

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	const bool bModified = ImGui::DragScalar("", ImGuiDataType_Float, &Value, 1.0f, nullptr, nullptr, "%.3f");
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawDoubleProperty(const FDoubleProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}

	double Value = InProperty->GetPropertyValue_InContainer(InContainer);

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	const bool bModified = ImGui::DragScalar("", ImGuiDataType_Double, &Value, 1.0f, nullptr, nullptr, "%.6f");
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawInt8Property(const FInt8Property* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}

	int8 Value = InProperty->GetPropertyValue_InContainer(InContainer);

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	const bool bModified = ImGui::DragScalar("", ImGuiDataType_S8, &Value, 1.0f, nullptr, nullptr, "%d");
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawInt16Property(const FInt16Property* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	int16 Value = InProperty->GetPropertyValue_InContainer(InContainer);

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	const bool bModified = ImGui::DragScalar("", ImGuiDataType_S16, &Value, 1.0f, nullptr, nullptr, "%d");
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawInt64Property(const FInt64Property* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	int64 Value = InProperty->GetPropertyValue_InContainer(InContainer);

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	const bool bModified = ImGui::DragScalar("", ImGuiDataType_S64, &Value, 1.0f, nullptr, nullptr, "%d");
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawUInt16Property(const FUInt16Property* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	uint16 Value = InProperty->GetPropertyValue_InContainer(InContainer);

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	const bool bModified = ImGui::DragScalar("", ImGuiDataType_U16, &Value, 1.0f, nullptr, nullptr, "%d");
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawUInt32Property(const FUInt32Property* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	uint32 Value = InProperty->GetPropertyValue_InContainer(InContainer);

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	const bool bModified = ImGui::DragScalar("", ImGuiDataType_U32, &Value, 1.0f, nullptr, nullptr, "%d");
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawUInt64Property(const FUInt64Property* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	uint64 Value = InProperty->GetPropertyValue_InContainer(InContainer);

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	const bool bModified = ImGui::DragScalar("", ImGuiDataType_U64, &Value, 1.0f, nullptr, nullptr, "%d");
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawByteProperty(const FByteProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}

	bool bModified = false;
	
	int64 Value = InProperty->GetPropertyValue_InContainer(InContainer);
	if (InProperty->IsEnum())
	{
		IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);
			
		ImGui::SetNextItemSpan();
		if (FTBDebugWidgetLibrary::DrawEnumComboBox(Value, InProperty->Enum))
		{
			InProperty->SetPropertyValue_InContainer(InContainer, Value);
			bModified = true;
		}
		
		return bModified;
	}

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

	bModified = ImGui::DragScalar("", ImGuiDataType_U8, &Value, 1.0f, nullptr, nullptr, "%d");
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, Value);
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawStrProperty(const FStrProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	const FString Value = InProperty->GetPropertyValue_InContainer(InContainer);

	static char Buffer[256] = "";
	ImStrncpy(Buffer, TCHAR_TO_UTF8(*Value), IM_ARRAYSIZE(Buffer));

	const bool bModified = DrawTextInput(Buffer, IM_ARRAYSIZE(Buffer), bReadOnly);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, UTF8_TO_TCHAR(Buffer));
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawUtf8StrProperty(const FUtf8StrProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	const FUtf8String Utf8Value = InProperty->GetPropertyValue_InContainer(InContainer);
	
	static char Buffer[256] = "";
	if (const char* String = reinterpret_cast<const char*>(GetData(Utf8Value)))
	{
		ImStrncpy(Buffer, String, IM_ARRAYSIZE(Buffer));
	}
	else
	{
		Buffer[0] = '\0';
	}

	const bool bModified = DrawTextInput(Buffer, IM_ARRAYSIZE(Buffer), bReadOnly);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, FUtf8String(Buffer));
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawAnsiStrProperty(const FAnsiStrProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	const FAnsiString AnsiValue = InProperty->GetPropertyValue_InContainer(InContainer);

	static char Buffer[256] = "";
	if (const ANSICHAR* AnsiPtr = GetData(AnsiValue))
	{
		ImStrncpy(Buffer, AnsiPtr, IM_ARRAYSIZE(Buffer));
	}
	else
	{
		Buffer[0] = '\0';
	}

	const bool bModified = DrawTextInput(Buffer, IM_ARRAYSIZE(Buffer), bReadOnly);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, FAnsiString(Buffer));
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawNameProperty(const FNameProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	const FName Value = InProperty->GetPropertyValue_InContainer(InContainer);

	static char Buffer[256] = "";
	ImStrncpy(Buffer, TCHAR_TO_UTF8(*Value.ToString()), IM_ARRAYSIZE(Buffer));

	const bool bModified = DrawTextInput(Buffer, IM_ARRAYSIZE(Buffer), bReadOnly);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, FName(UTF8_TO_TCHAR(Buffer)));
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawTextProperty(const FTextProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	const FText Value = InProperty->GetPropertyValue_InContainer(InContainer);
		
	static char Buffer[256] = "";
	ImStrncpy(Buffer, TCHAR_TO_UTF8(*Value.ToString()), IM_ARRAYSIZE(Buffer));

	const bool bModified = DrawTextInput(Buffer, IM_ARRAYSIZE(Buffer), bReadOnly);
	
	if (bModified)
	{
		InProperty->SetPropertyValue_InContainer(InContainer, FText::FromString(UTF8_TO_TCHAR(Buffer)));
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawEnumProperty(const FEnumProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	const FNumericProperty* const EnumNumericProperty = InProperty->GetUnderlyingProperty();
	if (!ensure(EnumNumericProperty))
	{
		return false;
	}
		
	void* const ValuePtr = InProperty->ContainerPtrToValuePtr<void>(InContainer);
	int64 EnumValue = EnumNumericProperty->GetSignedIntPropertyValue(ValuePtr);

	IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);
		
	ImGui::SetNextItemSpan();
	if (FTBDebugWidgetLibrary::DrawEnumComboBox(EnumValue, InProperty->GetEnum()) && !bReadOnly)
	{
		EnumNumericProperty->SetIntPropertyValue(ValuePtr, EnumValue);
		return true;
	}
	
	return false;
}

bool FTBDebugPropertyLibrary::DrawObjectProperty(const FObjectProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	UObject* Object = InProperty->GetPropertyValue_InContainer(InContainer);
	const bool bModified = FTBDebugWidgetLibrary::DrawObject(Object, InProperty->PropertyClass, bReadOnly);
	if (bModified)
	{
		InProperty->SetObjectPropertyValue(InProperty->ContainerPtrToValuePtr<void>(InContainer), Object);
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawWeakObjectProperty(const FWeakObjectProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	const FWeakObjectPtr& WeakObject = InProperty->GetPropertyValue_InContainer(InContainer);
	UObject* Object = WeakObject.Get();
	const bool bModified = FTBDebugWidgetLibrary::DrawObject(Object, InProperty->PropertyClass, bReadOnly);
	if (bModified)
	{
		InProperty->SetObjectPropertyValue(InProperty->ContainerPtrToValuePtr<void>(InContainer), Object);
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawSoftObjectProperty(const FSoftObjectProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	void* const ValuePtr = InProperty->ContainerPtrToValuePtr<void>(InContainer);
	const FSoftObjectPtr& SoftObject = InProperty->GetPropertyValue(ValuePtr);
	const FSoftObjectPath SoftObjectPath = SoftObject.ToSoftObjectPath();

	// We can only list actors and components that are loaded, so use the regular object picker for them.
	const bool bIsAssetType = !IsValid(InProperty->PropertyClass) ||
		!(InProperty->PropertyClass->IsChildOf(AActor::StaticClass()) || InProperty->PropertyClass->IsChildOf(UActorComponent::StaticClass()));

	if (!bIsAssetType)
	{
		UObject* Object = SoftObject.Get();
		if (FTBDebugWidgetLibrary::DrawObject(Object, InProperty->PropertyClass, bReadOnly) && !bReadOnly)
		{
			InProperty->SetObjectPropertyValue(ValuePtr, Object);
			return true;
		}

		return false;
	}

	if (bReadOnly)
	{
		// Only allow opening the asset if it's loaded, so that we don't load it by looking at it.
		if (SoftObjectPath.IsNull() || SoftObject.IsValid())
		{
			FTBDebugWidgetLibrary::DrawObjectButton(SoftObject.Get(), bReadOnly);
		}
		else
		{
			ImGui::AlignTextToFramePadding();
			ImGui::TextSelectable("%s", TCHAR_TO_UTF8(*SoftObjectPath.ToString()));
			ImGui::HoveredTooltip("Not loaded");
		}

		return false;
	}

	// Select it from the asset registry so that we don't need to load the asset.
	FAssetData SelectedAsset;
	if (!SoftObjectPath.IsNull())
	{
		SelectedAsset = IAssetRegistry::GetChecked().GetAssetByObjectPath(SoftObjectPath);
	}

	FARFilter AssetFilter;
	AssetFilter.bRecursiveClasses = true;
	if (IsValid(InProperty->PropertyClass))
	{
		AssetFilter.ClassPaths.Add(InProperty->PropertyClass->GetClassPathName());
	}

	if (FTBDebugWidgetLibrary::DrawAssetComboBox(SelectedAsset, AssetFilter))
	{
		InProperty->SetPropertyValue(ValuePtr, SelectedAsset.IsValid() ? FSoftObjectPtr(SelectedAsset.GetSoftObjectPath()) : FSoftObjectPtr());
		return true;
	}

	if (!SoftObjectPath.IsNull())
	{
		ImGui::HoveredTooltip("%s%s", TCHAR_TO_UTF8(*SoftObjectPath.ToString()), SoftObject.IsValid() ? "" : " (Not loaded)");
	}

	return false;
}

bool FTBDebugPropertyLibrary::DrawClassProperty(const FClassProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	UClass* Class = Cast<UClass>(InProperty->GetPropertyValue_InContainer(InContainer));
	const bool bModified = FTBDebugWidgetLibrary::DrawClass(Class, InProperty->MetaClass, bReadOnly);
	if (bModified)
	{
		InProperty->SetObjectPropertyValue(InProperty->ContainerPtrToValuePtr<void>(InContainer), Class);
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawSoftClassProperty(const FSoftClassProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	const FSoftObjectPtr& SoftClass = InProperty->GetPropertyValue_InContainer(InContainer);
	UClass* Class = Cast<UClass>(SoftClass.Get());
	const bool bModified = FTBDebugWidgetLibrary::DrawClass(Class, InProperty->MetaClass, bReadOnly);
	if (bModified && !bReadOnly)
	{
		// SetPropertyValue_InContainer applies the property offset for us, so pass in the container instead of the value.
		InProperty->SetPropertyValue_InContainer(InContainer, FSoftObjectPtr(Class));
		return true;
	}

	return false;
}

bool FTBDebugPropertyLibrary::DrawArrayProperty(const FArrayProperty* InProperty, void* InContainer, bool bReadOnly)
{
	bool bModified = false;

	if (!InProperty)
	{
		return false;
	}
	
	if (ImGui::BeginTable("##ArrayPropertyTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		ImGui::TableNextRowFirstColumn();
		bModified |= DrawArrayPropertyRow(InProperty, InContainer, bReadOnly);

		ImGui::EndTable();
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawSetProperty(const FSetProperty* InProperty, void* InContainer, bool bReadOnly)
{
	bool bModified = false;

	if (!InProperty)
	{
		return false;
	}
	
	if (ImGui::BeginTable("##SetPropertyTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		ImGui::TableNextRowFirstColumn();
		bModified |= DrawSetPropertyRow(InProperty, InContainer, bReadOnly);

		ImGui::EndTable();
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawMapProperty(const FMapProperty* InProperty, void* InContainer, bool bReadOnly)
{
	bool bModified = false;

	if (!InProperty)
	{
		return false;
	}
	
	if (ImGui::BeginTable("##MapPropertyTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		ImGui::TableNextRowFirstColumn();
		bModified |= DrawMapPropertyRow(InProperty, InContainer, bReadOnly);

		ImGui::EndTable();
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawDelegateProperty(const FDelegateProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}
	
	FScriptDelegate* const ScriptDelegate = InProperty->GetPropertyValuePtr_InContainer(InContainer);
	
	if (!ScriptDelegate || !ScriptDelegate->IsBound())
	{
		ImGui::TextDisabled("Unbound");
		return false;
	}
	
	IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*InProperty->GetName()));

	bool bModified = false;
	if (ImGui::BeginTable("##DelegateTable", 3, ImGuiTableFlags_SizingStretchSame))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
		
		ImGui::TableNextRowFirstColumn();
		UObject* const BoundObject = ScriptDelegate->GetUObjectEvenIfUnreachable();
		FTBDebugWidgetLibrary::DrawObjectButton(BoundObject, bReadOnly);

		ImGui::TableNextColumn();
		const FName BoundFunctionName = ScriptDelegate->GetFunctionName();
		UFunction* const BoundFunction = BoundObject->FindFunction(BoundFunctionName);
		FTBDebugWidgetLibrary::DrawFunction(BoundFunction, BoundObject, bReadOnly);

		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

			if (ImGui::Button("Clear"))
			{
				ScriptDelegate->Clear();
				bModified = true;
			}
		}

		ImGui::EndTable();
	}
	
	return bModified;
}

bool FTBDebugPropertyLibrary::DrawMulticastDelegateProperty(const FMulticastDelegateProperty* InProperty, void* InContainer, UObject* InOwner, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}

	void* const PropertyValuePtr = InProperty->ContainerPtrToValuePtr<void>(InContainer);
	FMulticastScriptDelegate* const MulticastScriptDelegate = const_cast<FMulticastScriptDelegate*>(
		InProperty->GetMulticastDelegate(PropertyValuePtr));

	if (!MulticastScriptDelegate || !MulticastScriptDelegate->IsBound())
	{
		ImGui::TextDisabled("Bindings [0]");
		return false;
	}

	IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*InProperty->GetName()));

	const int32 NumBindings = MulticastScriptDelegate->GetAllObjectsEvenIfUnreachable().Num();

	{
		IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);
		ImGui::Text("Bindings [%i]", NumBindings);
	}

	ImGui::SameLine();
	if (ImGui::Button(ICON_FA_LINK))
	{
		FTBDebugLibrary::OpenDelegateWindow(MulticastScriptDelegate, InProperty->SignatureFunction, InOwner, bReadOnly);
	}

	ImGui::HoveredTooltip("Open delegate window to view bindings.");

	bool bModified = false;
	if (ImGui::BeginPopupContextItem())
	{
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

			if (ImGui::Selectable("Clear"))
			{
				InProperty->ClearDelegate(nullptr, PropertyValuePtr);
				bModified = true;
			}
		}

		ImGui::EndPopup();
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawStructProperty(const FStructProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty || !InProperty->Struct)
	{
		return false;
	}
	
	if (void* const StructValuePtr = InProperty->ContainerPtrToValuePtr<void>(InContainer))
	{
		return FTBDebugWidgetLibrary::DrawStruct(InProperty->Struct, StructValuePtr, bReadOnly);
	}

	return false;
}

bool FTBDebugPropertyLibrary::DrawOptionalProperty(const FOptionalProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty || !InContainer)
	{
		return false;
	}
	
	const FProperty* InnerProperty = InProperty->GetValueProperty();
	if (!InnerProperty)
	{
		return false;
	}
	
	void* const OptionalMemory = InProperty->ContainerPtrToValuePtr<void>(InContainer);

	bool bModified = false;
	bool bIsSet = InProperty->IsSet(OptionalMemory);

	{
		IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

		if (ImGui::Checkbox("##OptionalIsSet", &bIsSet))
		{
			if (bIsSet)
			{
				InProperty->MarkSetAndGetInitializedValuePointerToReplace(OptionalMemory);
			}
			else
			{
				InProperty->MarkUnset(OptionalMemory);
			}

			bModified = true;
		}
	}

	ImGui::HoveredTooltip(bIsSet ? "Untick to clear the optional." : "Tick to give the optional a default value.");
	ImGui::SameLine();

	void* const ValueMemory = InProperty->GetValuePointerForReplaceIfSet(OptionalMemory);
	if (!ValueMemory)
	{
		ImGui::TextDisabled("Unset");
		return bModified;
	}

	ImGui::SetNextItemSpan();
	bModified |= DrawProperty(InnerProperty, ValueMemory, nullptr, bReadOnly);
	return bModified;
}

bool FTBDebugPropertyLibrary::DrawStructProperties(const UScriptStruct* InScriptStruct, void* InStructMemory, bool bReadOnly)
{
	bool bModified = false;

	if (!InScriptStruct->PropertyLink)
	{
		ImGui::TextDisabled("Unsupported...");
		ImGui::HoveredTooltip("Non uproperty variables cannot be shown since there is no\nreflection, a custom draw function must be implemented or registered for\nthis type.");
		return false;
	}
	
	if (ImGui::BeginTable("##StructPropertyTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.6f);
		
		for (TFieldIterator<FProperty> It(InScriptStruct); It; ++It)
		{
			FProperty* const InnerStructProperty = *It;
			if (!InnerStructProperty)
			{
				continue;
			}
			
			bModified |= DrawPropertyRow_Recursive(InnerStructProperty, InStructMemory, bReadOnly);
		}
	
		ImGui::EndTable();
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawObjectProperties(UObject* InObject, bool bReadOnly)
{
	bool bModified = false;

	UClass* const ObjectClass = IsValid(InObject) ? InObject->GetClass() : nullptr;
	if (!IsValid(ObjectClass))
	{
		ImGui::TextDisabled("Invalid Object...");
		return false;
	}

	if (ImGui::BeginTable("##ObjectPropertyTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		for (TFieldIterator<FProperty> It(ObjectClass); It; ++It)
		{
			FProperty* const Property = *It;
			if (!Property)
			{
				continue;
			}

			bModified |= DrawPropertyRow_Recursive(Property, InObject, bReadOnly);
		}

		ImGui::EndTable();
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawProperties(const TArray<const FProperty*>& InProperties, void* InContainer, bool bReadOnly)
{
	bool bModified = false;

	if (InProperties.IsEmpty() || !InContainer)
	{
		ImGui::TextDisabled("Empty...");
		return false;
	}
	
	if (ImGui::BeginTable("##PropertyTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.4f);
		ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.6f);

		for (const FProperty* const Property : InProperties)
		{
			if (!Property)
			{
				continue;
			}

			bModified |= DrawPropertyRow_Recursive(Property, InContainer, bReadOnly);
		}

		ImGui::EndTable();
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawPropertyRow_Recursive(const FProperty* InProperty, void* InContainer, bool bReadOnly)
{
	if (!InProperty)
	{
		return false;
	}

	IMGUI_ID_SCOPE(TCHAR_TO_UTF8(*InProperty->GetPathName()));
	ImGui::TableNextRowFirstColumn();
	ImGui::TableSetBgColorByDepth();

	// Struct tree view
	if (const FStructProperty* const StructProperty = CastField<FStructProperty>(InProperty))
	{
		return DrawStructPropertyRow(StructProperty, InContainer, bReadOnly);
	}

	// Array tree view.
	if (const FArrayProperty* const ArrayProperty = CastField<FArrayProperty>(InProperty))
	{
		return DrawArrayPropertyRow(ArrayProperty, InContainer, bReadOnly);
	}

	// Set tree view.
	if (const FSetProperty* const SetProperty = CastField<FSetProperty>(InProperty))
	{
		return DrawSetPropertyRow(SetProperty, InContainer, bReadOnly);
	}

	// Map tree view.
	if (const FMapProperty* const MapProperty = CastField<FMapProperty>(InProperty))
	{
		return DrawMapPropertyRow(MapProperty, InContainer, bReadOnly);
	}
	
	// If we are none of the above, fall-back to the default draw property function.
	ImGui::AlignTextToTreeNode();
	ImGui::TextAligned("%s", TCHAR_TO_UTF8(*InProperty->GetName()));
	ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*InProperty->GetCPPType()));

	ImGui::TableNextColumn();
	ImGui::SetNextItemSpan();
	return DrawProperty(InProperty, InContainer, nullptr, bReadOnly);
}

bool FTBDebugPropertyLibrary::DrawStructPropertyRow(const FStructProperty* InStructProperty, void* InContainer, bool bReadOnly, const FString& InCustomName)
{
	const FString RowName = InCustomName.IsEmpty() ? InStructProperty->GetName() : InCustomName;
	
	const FTBStructInfo StructInfo = GetStructInfo(InStructProperty, InContainer);
	if (!StructInfo.IsValid())
	{
		ImGui::AlignTextToTreeNode();
		ImGui::TextAligned(TCHAR_TO_UTF8(*RowName));

		ImGui::TableNextColumn();
		ImGui::TextAligned("Invalid struct");
		return false;
	}

	bool bModified = false;

	if (StructInfo.Properties.IsEmpty())
	{
		ImGui::AlignTextToTreeNode();
		ImGui::TextAligned(TCHAR_TO_UTF8(*RowName));

		ImGui::TableNextColumn();
		if (StructSupportsInlineView(StructInfo.StructType))
		{
			ImGui::SetNextItemSpan();
			bModified |= DrawStructProperty(InStructProperty, InContainer, bReadOnly);
		}
		else
		{
			ImGui::TextAligned("[0]");
		}
		
		return bModified;
	}
	
	ImGui::AlignTextToFramePadding();
	const bool bStructNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_UTF8(*RowName), ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAllColumns);
	ImGui::HoveredTooltip(TCHAR_TO_UTF8(*StructInfo.StructType->GetStructCPPName()));

	if (ImGui::BeginPopupContextItem())
	{
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

			if (ImGui::Selectable("Clear Value"))
			{
				if (InStructProperty->Struct == FInstancedStruct::StaticStruct())
				{
					InStructProperty->Struct->DestroyStruct(InStructProperty->ContainerPtrToValuePtr<void>(InContainer));
					InStructProperty->Struct->InitializeDefaultValue(static_cast<uint8*>(InStructProperty->ContainerPtrToValuePtr<void>(InContainer)));
				}
				else
				{
					StructInfo.StructType->DestroyStruct(StructInfo.StructMemory);
					StructInfo.StructType->InitializeDefaultValue(static_cast<uint8*>(StructInfo.StructMemory));
				}

				bModified = true;
			}
		}

		ImGui::EndPopup();
	}
	
	ImGui::TableNextColumn();
	if (StructSupportsInlineView(StructInfo.StructType))
	{
		ImGui::SetNextItemSpan();
		bModified |= DrawStructProperty(InStructProperty, InContainer, bReadOnly);
	}
	else
	{
		IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);
		ImGui::TextAligned("[%i]", StructInfo.Properties.Num());
	}

	if (bStructNodeOpen)
	{
		for (const FProperty* const StructChildProperty : StructInfo.Properties)
		{
			if (!StructChildProperty)
			{
				continue;
			}

			bModified |= DrawPropertyRow_Recursive(StructChildProperty, StructInfo.StructMemory, bReadOnly);
		}
		
		ImGui::TreePop();
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawArrayPropertyRow(const FArrayProperty* InArrayProperty, void* InContainer, bool bReadOnly)
{
	check(InArrayProperty->Inner);
	FScriptArrayHelper ArrayHelper(InArrayProperty, InArrayProperty->ContainerPtrToValuePtr<void>(InContainer));
	const int32 ArrayNum = ArrayHelper.Num();

	if (ArrayNum <= 0)
	{
		ImGui::AlignTextToTreeNode();
		ImGui::TextAligned(TCHAR_TO_UTF8(*InArrayProperty->GetName()));

		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		return FTBDebugWidgetLibrary::DrawArrayControls(ArrayHelper, bReadOnly);
	}
	
	ImGui::AlignTextToFramePadding();
	const bool bArrayNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_UTF8(*InArrayProperty->GetName()), ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAllColumns);
	ImGui::HoveredTooltip(TCHAR_TO_UTF8(*FString::Printf(TEXT("TArray<%s>"), *InArrayProperty->Inner->GetCPPType())));
	
	ImGui::TableNextColumn();
	ImGui::SetNextItemSpan();
	bool bModified = FTBDebugWidgetLibrary::DrawArrayControls(ArrayHelper, bReadOnly);
	
	if (bArrayNodeOpen)
	{
		TArray<int32> RemovedIndices;
			
		for (int32 i = 0; i < ArrayHelper.Num(); ++i)
		{
			IMGUI_ID_SCOPE(i);
				
			void* const ValuePtr = ArrayHelper.GetRawPtr(i);
				
			ImGui::TableNextRowFirstColumn();
			ImGui::TableSetBgColorByDepth();
			if (DrawListElementRow(i, InArrayProperty->Inner, ValuePtr, bReadOnly))
			{
				RemovedIndices.Add(i);
			}
		}

		if (!RemovedIndices.IsEmpty())
		{
			for (const int32 i : RemovedIndices)
			{
				if (!ArrayHelper.IsValidIndex(i))
				{
					continue;
				}
				
				ArrayHelper.RemoveValues(i);
			}
			
			bModified = true;
		}
		
		ImGui::TreePop();
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawSetPropertyRow(const FSetProperty* InSetProperty, void* InContainer, bool bReadOnly)
{
	check(InSetProperty->ElementProp);
	FScriptSetHelper SetHelper(InSetProperty, InSetProperty->ContainerPtrToValuePtr<void>(InContainer));
	const int32 SetNum = SetHelper.Num();

	if (SetNum <= 0)
	{
		ImGui::AlignTextToTreeNode();
		ImGui::TextAligned(TCHAR_TO_UTF8(*InSetProperty->GetName()));

		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		return FTBDebugWidgetLibrary::DrawSetControls(SetHelper, bReadOnly);
	}
	
	ImGui::AlignTextToFramePadding();
	const bool bSetNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_UTF8(*InSetProperty->GetName()), ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAllColumns);
	ImGui::HoveredTooltip(TCHAR_TO_UTF8(*FString::Printf(TEXT("TSet<%s>"), *InSetProperty->ElementProp->GetCPPType())));
	
	ImGui::TableNextColumn();
	ImGui::SetNextItemSpan();
	bool bModified = FTBDebugWidgetLibrary::DrawSetControls(SetHelper, bReadOnly);
	
	if (bSetNodeOpen)
	{
		TArray<int32> RemovedIndices;
			
		for (FScriptSetHelper::FIterator It = SetHelper.CreateIterator(); It; ++It)
		{
			const int32 Index = It.GetInternalIndex();
			IMGUI_ID_SCOPE(Index);
				
			void* const ElementPtr = SetHelper.GetElementPtr(It);
			check(ElementPtr);
			
			ImGui::TableNextRowFirstColumn();
			ImGui::TableSetBgColorByDepth();
			if (DrawListElementRow(Index, InSetProperty->ElementProp, ElementPtr, bReadOnly))
			{
				RemovedIndices.AddUnique(Index);
			}
		}

		if (!RemovedIndices.IsEmpty())
		{
			for (const int32 i : RemovedIndices)
			{
				if (!SetHelper.IsValidIndex(i))
				{
					continue;
				}

				SetHelper.RemoveAt(i);
			}
				
			SetHelper.Rehash();
			bModified = true;
		}

		ImGui::TreePop();
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawMapPropertyRow(const FMapProperty* InMapProperty, void* InContainer, bool bReadOnly)
{
	check(InMapProperty->KeyProp);
	check(InMapProperty->ValueProp);
	FScriptMapHelper MapHelper(InMapProperty, InMapProperty->ContainerPtrToValuePtr<void>(InContainer));
	const int32 MapNum = MapHelper.Num();

	if (MapNum <= 0)
	{
		ImGui::AlignTextToTreeNode();
		ImGui::TextAligned(TCHAR_TO_UTF8(*InMapProperty->GetName()));

		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		return FTBDebugWidgetLibrary::DrawMapControls(MapHelper, bReadOnly);
	}
	
	ImGui::AlignTextToFramePadding();
	const bool bMapNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_UTF8(*InMapProperty->GetName()), ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAllColumns);
	
	ImGui::HoveredTooltip(TCHAR_TO_UTF8(*FString::Printf(TEXT("TMap<%s, %s>"), *InMapProperty->KeyProp->GetCPPType(),
		*InMapProperty->ValueProp->GetCPPType())));
	
	ImGui::TableNextColumn();
	ImGui::SetNextItemSpan();
	bool bModified = FTBDebugWidgetLibrary::DrawMapControls(MapHelper, bReadOnly);
	
	if (bMapNodeOpen)
	{
		TArray<int32> RemovedIndices;
			
		for (FScriptMapHelper::FIterator It = MapHelper.CreateIterator(); It; ++It)
		{
			const int32 Index = It.GetInternalIndex();
			IMGUI_ID_SCOPE(Index);
				
			void* const PairPtr = MapHelper.GetPairPtr(It);
			check(PairPtr);
				
			ImGui::TableNextRowFirstColumn();
			ImGui::TableSetBgColorByDepth();
			if (DrawMapElementRow(Index, InMapProperty->KeyProp, InMapProperty->ValueProp, PairPtr, bReadOnly))
			{
				RemovedIndices.AddUnique(Index);
			}
		}

		if (!RemovedIndices.IsEmpty())
		{
			for (const int32 i : RemovedIndices)
			{
				if (!MapHelper.IsValidIndex(i))
				{
					continue;
				}

				MapHelper.RemoveAt(i);
			}
				
			MapHelper.Rehash();
			bModified = true;
		}

		ImGui::TreePop();
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawListElementRow(const int32 InIndex, const FProperty* InProperty, void* InContainer, bool bReadOnly)
{
	IMGUI_ID_SCOPE(InIndex);
	
	bool bRemoved;
	const FString ElementName = FString::Printf(TEXT("Index [%i]"), InIndex);
	
	// Draw the element as a tree node for elements struct property.
	if (InProperty->IsA(FStructProperty::StaticClass()))
	{
		const FStructProperty* const StructProperty = CastField<FStructProperty>(InProperty);
		check(StructProperty);

		const FString StructTooltip = IsValid(StructProperty->Struct) ? StructProperty->Struct->GetStructCPPName() : "Invalid struct type";

		const FTBStructInfo StructInfo = GetStructInfo(StructProperty, InContainer);
		if (!StructInfo.IsValid())
		{
			ImGui::AlignTextToTreeNode();
			ImGui::TextAligned(TCHAR_TO_UTF8(*ElementName));
			ImGui::HoveredTooltip(TCHAR_TO_UTF8(*StructTooltip));

			ImGui::TableNextColumn();
			bRemoved = DrawElementValue("Invalid Struct", bReadOnly);
		}
		else if (StructInfo.Properties.IsEmpty())
		{
			ImGui::AlignTextToTreeNode();
			ImGui::TextAligned(TCHAR_TO_UTF8(*ElementName));
			ImGui::HoveredTooltip(TCHAR_TO_UTF8(*StructTooltip));

			ImGui::TableNextColumn();
			if (StructSupportsInlineView(StructInfo.StructType))
			{
				bRemoved = DrawPropertyElementValue(InProperty, InContainer, bReadOnly);
			}
			else
			{
				bRemoved = DrawElementValue("[0]", bReadOnly);
			}
		}
		else
		{
			ImGui::AlignTextToFramePadding();
			const bool bStructNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_UTF8(*ElementName), ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAllColumns);
			ImGui::HoveredTooltip(TCHAR_TO_UTF8(*StructTooltip));
	
			ImGui::TableNextColumn();
			if (StructSupportsInlineView(StructInfo.StructType))
			{
				bRemoved = DrawPropertyElementValue(InProperty, InContainer, bReadOnly);
			}
			else
			{
				const FString ElementString = FString::Printf(TEXT("[%i]"), StructInfo.Properties.Num());
				bRemoved = DrawElementValue(ElementString, bReadOnly);
			}

			if (bStructNodeOpen)
			{
				for (const FProperty* const StructChildProperty : StructInfo.Properties)
				{
					if (!StructChildProperty)
					{
						continue;
					}

					DrawPropertyRow_Recursive(StructChildProperty, StructInfo.StructMemory, bReadOnly);
				}			

				ImGui::TreePop();
			}
		}
	}
	// Draw as a regular inline list element
	else
	{
		ImGui::AlignTextToTreeNode();
		ImGui::TextAligned(TCHAR_TO_UTF8(*ElementName));

		ImGui::TableNextColumn();
		ImGui::SetNextItemSpan();
		bRemoved = DrawPropertyElementValue(InProperty, InContainer, bReadOnly);
	}

	return bRemoved;
}

bool FTBDebugPropertyLibrary::DrawMapElementRow(const int32 InIndex, const FProperty* InKeyProperty, const FProperty* InValueProperty, void* InContainer, bool bReadOnly)
{
	IMGUI_ID_SCOPE(InIndex);
	
	ImGui::AlignTextToFramePadding();
	const FString ElementName = FString::Printf(TEXT("Index [%i]"), InIndex);
	const bool bElementNodeOpen = ImGui::TreeNodeEx(TCHAR_TO_UTF8(*ElementName), ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAllColumns);
	
	ImGui::TableNextColumn();
	bool bRemoved = DrawElementValue("[2]", bReadOnly);

	if (bElementNodeOpen)
	{
		ImGui::TableNextRowFirstColumn();
		ImGui::TableSetBgColorByDepth();
		if (InKeyProperty->IsA(FStructProperty::StaticClass()))
		{
			const FStructProperty* const KeyStructProperty = CastField<FStructProperty>(InKeyProperty);
			check(KeyStructProperty);
			DrawStructPropertyRow(KeyStructProperty, InContainer, bReadOnly, "Key");
		}
		else
		{
			ImGui::AlignTextToTreeNode();
			ImGui::TextAligned("Key");
			ImGui::HoveredTooltip(TCHAR_TO_UTF8(*InKeyProperty->GetCPPType()));

			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			DrawProperty(InKeyProperty, InContainer, nullptr, bReadOnly);
		}

		ImGui::TableNextRowFirstColumn();
		ImGui::TableSetBgColorByDepth();
		if (InValueProperty->IsA(FStructProperty::StaticClass()))
		{
			const FStructProperty* const ValueStructProperty = CastField<FStructProperty>(InValueProperty);
			check(InValueProperty);
			DrawStructPropertyRow(ValueStructProperty, InContainer, bReadOnly, "Value");
		}
		else
		{
			ImGui::AlignTextToTreeNode();
			ImGui::TextAligned("Value");
			ImGui::HoveredTooltip(TCHAR_TO_UTF8(*InValueProperty->GetCPPType()));

			ImGui::TableNextColumn();
			ImGui::SetNextItemSpan();
			DrawProperty(InValueProperty, InContainer, nullptr, bReadOnly);
		}

		ImGui::TreePop();
	}

	return bRemoved;
}

bool FTBDebugPropertyLibrary::DrawTextInput(char* OutBuffer, int32 InBufferSize, bool bReadOnly)
{
	// Gray out read-only text instead of disabling it, so that it can still be selected and copied.
	if (bReadOnly)
	{
		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
	}

	const bool bModified = ImGui::InputText("", OutBuffer, InBufferSize, bReadOnly ? ImGuiInputTextFlags_ReadOnly : ImGuiInputTextFlags_None);
	if (bReadOnly)
	{
		ImGui::PopStyleColor();
	}

	return bModified;
}

bool FTBDebugPropertyLibrary::DrawElementValue(const FString& OptionalText, bool bReadOnly)
{
	bool bRemoved = false;
	
	ImGui::PushStyleVarY(ImGuiStyleVar_CellPadding, 0.0f);
	{
		if (ImGui::BeginTable("##ElementTable", 2, ImGuiTableFlags_SizingStretchSame))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);

			{
				IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

				ImGui::TableNextRowFirstColumn();
				ImGui::SetNextItemSpan();
				ImGui::TextAligned(TCHAR_TO_UTF8(*OptionalText));

				ImGui::TableNextColumn();
				if (ImGui::TextButton(ICON_FA_TRASH_CAN))
				{
					bRemoved = true;
				}
				ImGui::HoveredTooltip("Removes this element.");
			}
		
			ImGui::EndTable();
		}
	}
	ImGui::PopStyleVar();

	return bRemoved;
}

bool FTBDebugPropertyLibrary::DrawPropertyElementValue(const FProperty* InProperty, void* InContainer, bool bReadOnly)
{
	bool bRemoved = false;
	
	ImGui::PushStyleVarY(ImGuiStyleVar_CellPadding, 0.0f);
	{
		if (ImGui::BeginTable("##PropertyElementTable", 2, ImGuiTableFlags_SizingStretchSame))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);

			ImGui::TableNextRowFirstColumn();
			ImGui::SetNextItemSpan();
			DrawProperty(InProperty, InContainer, nullptr, bReadOnly);

			{
				IMGUI_DISABLE_CONDITION_SCOPE(bReadOnly);

				ImGui::TableNextColumn();
				if (ImGui::TextButton(ICON_FA_TRASH_CAN))
				{
					bRemoved = true;
				}
				ImGui::HoveredTooltip("Removes this element.");
			}
						
			ImGui::EndTable();
		}
	}
	ImGui::PopStyleVar();

	return bRemoved;
}

bool FTBDebugPropertyLibrary::StructSupportsInlineView(const UScriptStruct* InStruct)
{
	if (!InStruct)
	{
		return false;
	}
	
	return FTBDebugWidgetLibrary::HasDrawStructWidget(InStruct) || InStruct == FInstancedStruct::StaticStruct();
}

FString FTBDebugPropertyLibrary::GetPropertyDisplayName(const FProperty* InProperty)
{
	// Use the C++ name for deprecated properties, as the authored name doesn't show that they're deprecated.
	return InProperty->HasAnyPropertyFlags(CPF_Deprecated) ? InProperty->GetNameCPP() : InProperty->GetAuthoredName();
}

FTBStructInfo FTBDebugPropertyLibrary::GetStructInfo(const FStructProperty* InStructProperty, void* InContainer, bool bIncludeProperties)
{
	if (!InStructProperty)
	{
		return {};
	}
	
	return GetStructInfo(InStructProperty->Struct, InStructProperty->ContainerPtrToValuePtr<void>(InContainer), bIncludeProperties);
}

FTBStructInfo FTBDebugPropertyLibrary::GetStructInfo(const UScriptStruct* InStruct, void* InStructMemory, bool bIncludeProperties)
{
	if (!IsValid(InStruct))
	{
		return {};
	}
	
	FTBStructInfo OutPropertyData;
	OutPropertyData.StructType = InStruct;
	OutPropertyData.StructMemory = InStructMemory;
	if (OutPropertyData.StructMemory)
	{
		if (OutPropertyData.StructType == FInstancedStruct::StaticStruct())
		{
			if (FInstancedStruct* const InstancedStruct = static_cast<FInstancedStruct*>(OutPropertyData.StructMemory))
			{
				if (InstancedStruct->IsValid())
				{
					OutPropertyData.StructType = InstancedStruct->GetScriptStruct();
					OutPropertyData.StructMemory = InstancedStruct->GetMutableMemory();
				}
			}
		}

		if (bIncludeProperties)
		{
			for (TFieldIterator<FProperty> It(OutPropertyData.StructType); It; ++It)
			{
				OutPropertyData.Properties.Add(*It);
			}
		}
	}
	
	return OutPropertyData;
}
