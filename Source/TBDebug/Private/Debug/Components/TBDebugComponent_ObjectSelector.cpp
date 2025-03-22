// Copyright Lewis Scrivens. All Rights Reserved.

#include "Debug/Components/TBDebugComponent_ObjectSelector.h"

#include <imgui.h>

#include "Debug/Library/TBDebugDrawLibrary.h"
#include "Debug/Library/TBDebugLibrary.h"
#include "Debug/Library/TBDebugWidgetLibrary.h"

void UTBDebugComponent_ObjectSelector::Draw()
{
	if (bSelectionChanged)
	{
		bSelectionChanged = false;
	}

	ImGui::SetNextItemSpan();
	if (ImGui::BeginCombo("##Combo", TCHAR_TO_ANSI(*FTBDebugLibrary::GetObjectNameWithContext(SelectedObject.Get()))))
	{
		ImGui::SetNextItemSpan();
		SearchFilter.Draw();
		ImGui::Separator();
		DrawObjectList();
		ImGui::EndCombo();
	}
	
	if (bDrawSelection)
	{
		TryDrawObjectsBounds(SelectedObject.Get(), FColor::Blue);
	}
}

TArray<UObject*> UTBDebugComponent_ObjectSelector::GetObjectList() const
{
	switch (SelectorType)
	{
		case ETBSelectorType::None:
		{
			return {};
		}
		case ETBSelectorType::PresetList:
		{
			return PresetObjectList;
		}
		default: break;
	}
	
	if (!IsValid(ObjectClassType))
	{
		return {};
	}

	return FTBDebugLibrary::GetObjectList(ObjectClassType, ObjectFilter);
}

TArray<UObject*> UTBDebugComponent_ObjectSelector::GetSortedObjectList() const
{
	TArray<UObject*> ObjectList = GetObjectList();
	FTBDebugLibrary::SortObjectList(ObjectList);
	return ObjectList;
}

void UTBDebugComponent_ObjectSelector::DrawObjectList()
{
	if (ImGui::Selectable("None", false))
	{
		SetSelectedObject(nullptr);
	}
	
	TArray<UObject*> ObjectList = GetSortedObjectList();
	if (ObjectList.IsEmpty())
	{
		return;
	}

	const FString SearchString = SearchFilter.ToString();
	
	TArray<UObject*> FilteredObjectList;
	if (FText::FromString(SearchString).IsEmptyOrWhitespace())
	{
		FilteredObjectList.Append(ObjectList);
	}
	else
	{
		for (UObject* const Object : ObjectList)
		{
			const FString ObjectName = FTBDebugLibrary::GetObjectNameWithContext(Object);
			if (!ObjectName.Contains(SearchString))
			{
				continue;
			}
		
			FilteredObjectList.Add(Object);
		}
	}

	for (UObject* const Object : FilteredObjectList)
	{
		const FString ObjectName = FTBDebugLibrary::GetObjectNameWithContext(Object);
		if (ImGui::Selectable(TCHAR_TO_ANSI(*ObjectName), false))
		{
			SetSelectedObject(Object);
		}

		if (ImGui::IsItemHovered())
		{
			TryDrawObjectsBounds(Object);
		}
	}
}

void UTBDebugComponent_ObjectSelector::SetObjectClassType(const TSubclassOf<UObject>& InObjectClassType)
{
	ObjectClassType = InObjectClassType;
	SelectorType = ETBSelectorType::TypeList;
}

void UTBDebugComponent_ObjectSelector::SetPresetObjectList(const TArray<UObject*>& InObjectList)
{
	PresetObjectList = InObjectList;
	SelectorType = ETBSelectorType::PresetList;
}

UObject* UTBDebugComponent_ObjectSelector::GetSelectedObject() const
{
	return SelectedObject.Get();
}

void UTBDebugComponent_ObjectSelector::SetSelectedObject(UObject* ObjectToSelect)
{
	if (SelectedObject == ObjectToSelect)
	{
		return;
	}
	
	if (IsValid(ObjectToSelect) && ObjectToSelect->IsA(ObjectClassType) &&
		!ObjectToSelect->GetClass()->HasAnyClassFlags(CLASS_Abstract) && IsValid(ObjectToSelect->GetWorld()))
	{
		SelectedObject = ObjectToSelect;
	}
	else
	{
		SelectedObject = nullptr;
	}
	
	bSelectionChanged = true;
}

void UTBDebugComponent_ObjectSelector::ClearSelection()
{
	SetSelectedObject(nullptr);
}

void UTBDebugComponent_ObjectSelector::SetDrawSelectionEnabled(bool bEnable)
{
	bDrawSelection = bEnable;
}

void UTBDebugComponent_ObjectSelector::SetObjectFilter(const ETBObjectFilter Filter)
{
	ObjectFilter = Filter;
}

bool UTBDebugComponent_ObjectSelector::HasSelectionChanged() const
{
	return bSelectionChanged;
}

void UTBDebugComponent_ObjectSelector::TryDrawObjectsBounds(UObject* Object, const FColor& Color) const
{
	if (!IsValid(Object))
	{
		return;
	}
	
	AActor* FoundActor = nullptr;
	if (AActor* const IsActor = Cast<AActor>(Object))
	{
		FoundActor = IsActor;
	}
	else if (const UActorComponent* const IsActorComponent = Cast<UActorComponent>(Object))
	{
		FoundActor = IsActorComponent->GetOwner();
	}

	if (IsValid(FoundActor))
	{
		FTBDebugDrawLibrary::DrawActor(FoundActor->GetWorld(), FoundActor, { .Color = Color, .Thickness = 3.0f });
	}
}
