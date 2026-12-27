// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Core/TBDebugWindow_Object.h"

#include <Engine/World.h>
#include <GameFramework/Actor.h>
#include <UObject/Package.h>
#include <UObject/ReferencerFinder.h>

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Utils/TBDebugUtils.h"

UTBDebugWindow_Object::UTBDebugWindow_Object()
{
	WindowSettings.WindowTitle = "Object (None)";
	WindowSettings.bRegisterInMenuBar = false;
	WindowSettings.WindowSize = FVector2D(600.0, 750.0);

	PropertyTable.bUpdateTreeStateOnSearch = true;
	PropertyTable.SetColumnFlags(ETBPropertyTreeColumnFlags::Minimal);
}

void UTBDebugWindow_Object::OnWindowCreated()
{
	Super::OnWindowCreated();

	SearchFilter.OnSearchUpdatedEvent.AddLambda([this]
	{
		PropertyTable.UpdateSearchString(SearchFilter.ToString());
	});
}

void UTBDebugWindow_Object::OnWorldDestroy(UWorld* InWorld)
{
	if (!IsValid(Object))
	{
		PropertyTable.Clear();
		CloseWindow();
		return;
	}
	
	const UWorld* const ObjectWorld = Object->GetWorld();
	if (!ObjectWorld || ObjectWorld->bIsTearingDown)
	{
		CloseWindow();
	}
}

void UTBDebugWindow_Object::DrawWindowContents()
{
	if (!IsValid(Object))
	{
		ImGui::Text("No object set...");
		PropertyTable.Clear();
		return;
	}

	DrawSearchBar();
	
	if (ImGui::BeginTabBar("##ObjectTabBar"))
	{
		DrawWindowTabs();
		ImGui::EndTabBar();
	}
}

void UTBDebugWindow_Object::DrawWindowTabs()
{
	UObject* const CurrentObject = GetObject();
	if (!IsValid(CurrentObject))
	{
		return;
	}
	
	if (ImGui::BeginTabItem("Info"))
	{
		DrawInfoTab();
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Properties"))
	{
		if (ImGui::BeginChild("##PropertiesChildPanel", ImVec2()))
		{
			PropertyTable.Draw();
		}

		ImGui::EndChild();
		ImGui::EndTabItem();
	}
	
	if (ImGui::BeginTabItem("Functions"))
	{
		if (ImGui::BeginChild("##FunctionsChildPanel", ImVec2()))
		{
			FTBDebugWidgetLibrary::DrawFunctionsTable(CurrentObject, SearchFilter.ToString(), true, bReadObjectOnly);
		}
		
		ImGui::EndChild();
		ImGui::EndTabItem();
	}

	const bool bHasTransform = CurrentObject->IsA(AActor::StaticClass()) || CurrentObject->IsA(USceneComponent::StaticClass());
	if (bHasTransform && ImGui::BeginTabItem("Transform"))
	{
		FTBDebugWidgetLibrary::DrawObjectTransform(CurrentObject, bReadObjectOnly);
		ImGui::EndTabItem();
	}
}

void UTBDebugWindow_Object::SetObject(UObject* InObject, bool bReadOnly)
{
	if (!IsValid(InObject))
	{
		Object = nullptr;
		PropertyTable.Clear();
		WindowSettings.WindowTitle = "Actor";
		return;
	}
	
	if (!ensureMsgf(InObject->GetClass()->IsChildOf(GetObjectClassType()),
			TEXT("Trying to set object to an unsupported type for this window!")))
	{
		return;
	}
	
	Object = InObject;
	ResetInfo();
	PropertyTable.SetObject(Object);
	bReadObjectOnly = bReadOnly;
	PropertyTable.bReadOnlyMode = bReadOnly;
	WindowSettings.WindowTitle = FTBDebugLibrary::GetObjectNameWithContext(InObject, ETBNameContextLevel::Partial);
}

bool UTBDebugWindow_Object::IsShowing(const UObject* InObject) const
{
	return Object.Get() == InObject;
}

UObject* UTBDebugWindow_Object::GetObject()
{
	return Object;
}

UClass* UTBDebugWindow_Object::GetObjectClassType() const
{
	return UObject::StaticClass();
}

void UTBDebugWindow_Object::Clear()
{
	Object = nullptr;
}

void UTBDebugWindow_Object::DrawSearchBar()
{
	if (FTBDebugWidgetLibrary::DrawReadOnlyButton(bReadObjectOnly))
	{
		PropertyTable.bReadOnlyMode = bReadObjectOnly;
	}
	
	ImGui::SameLine();
	ImGui::SetNextItemSpan();
	SearchFilter.Draw();
	SearchString = SearchFilter.ToString();
}

void UTBDebugWindow_Object::DrawInfoTab()
{
	DrawInfoTab_Internal(Object);
}

void UTBDebugWindow_Object::DrawInfoTab_Internal(UObject* InObject)
{
	if (!ImGui::BeginTable("##ObjectInfoTable", 2, FTBDebugUtils::DebugTableFlags | ImGuiTableFlags_ScrollY))
	{
		return;
	}

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

	if (!InfoMemorySize.IsSet())
	{
		InfoMemorySize = InObject->GetResourceSizeBytes(EResourceSizeMode::EstimatedTotal);
	}

	auto DrawTextRow = [] (const char* InLabel, const FString& InValue)
	{
		FTBDebugWidgetLibrary::DrawDetailsRow(InLabel, InValue, true);
		ImGui::HoveredTooltip("%s", TCHAR_TO_UTF8(*InValue));
	};

	auto DrawObjectRow = [this] (const char* InLabel, UObject* InRowObject)
	{
		if (IsValid(InRowObject))
		{
			FTBDebugWidgetLibrary::DrawDetailsRow(InLabel, InRowObject, true, bReadObjectOnly);
		}
	};

	TArray<FString> ParentClassNames;
	for (const UClass* ParentClass = InObject->GetClass()->GetSuperClass(); IsValid(ParentClass); ParentClass = ParentClass->GetSuperClass())
	{
		ParentClassNames.Add(FTBDebugLibrary::GetClassName(ParentClass));
	}

	DrawTextRow("Name", InObject->GetName());
	DrawTextRow("Path", InObject->GetPathName());
	DrawObjectRow("Class", InObject->GetClass());
	DrawTextRow("Parent Classes", FString::Join(ParentClassNames, TEXT(", ")));

	// Assets get a button that opens them in the asset window.
	if (InObject->IsAsset())
	{
		DrawObjectRow("Asset", InObject);
	}

	AActor* const OwningActor = InObject->GetTypedOuter<AActor>();
	if (OwningActor != InObject)
	{
		DrawObjectRow("Owning Actor", OwningActor);
	}

	DrawObjectRow("Outer", InObject->GetOuter());
	DrawObjectRow("World", InObject->GetWorld());
	DrawObjectRow("Archetype", InObject->GetArchetype());
	DrawTextRow("Package", InObject->GetPackage()->GetName());
	DrawTextRow("Memory", FText::AsMemory(InfoMemorySize.GetValue()).ToString());
	DrawTextRow("Flags", LexToString(InObject->GetFlags()));
	DrawTextRow("Rooted", BOOL_STRING(InObject->IsRooted()));
	DrawTextRow("Unique ID", FString::Printf(TEXT("%u"), InObject->GetUniqueID()));
	DrawTextRow("Address", FString::Printf(TEXT("0x%p"), InObject));

	DrawReferences("Referenced", "Objects referencing this object.", Referencers, [this, InObject]
	{
		// Ignore this window, as it also references the object.
		const TArray<UObject*> TargetObjects = { InObject };
		const TSet<UObject*> IgnoredObjects = { this };
		return FReferencerFinder::GetAllReferencers(TargetObjects, &IgnoredObjects, EReferencerFinderFlags::SkipWeakReferences);
	});

	DrawReferences("References", "Objects referenced by this object.", References, [InObject]
	{
		TArray<UObject*> FoundObjects;
		FReferenceFinder ReferenceFinder(FoundObjects);
		ReferenceFinder.FindReferences(InObject);
		return FoundObjects;
	});

	ImGui::EndTable();
}

void UTBDebugWindow_Object::ResetInfo()
{
	InfoMemorySize.Reset();
	Referencers.Reset();
	References.Reset();
}

void UTBDebugWindow_Object::DrawReferences(const char* InLabel, const char* InTooltip, TOptional<TArray<TWeakObjectPtr<UObject>>>& OutObjects, const TFunctionRef<TArray<UObject*>()>& InFindObjects)
{
	IMGUI_ID_SCOPE(InLabel);

	ImGui::TableNextRowFirstColumn();
	const bool bOpen = ImGui::TreeNodeEx("##References", ImGuiTreeNodeFlags_FramePadding, "%s", InLabel);
	ImGui::HoveredTooltip("%s", InTooltip);

	ImGui::TableNextColumn();

	// This searches every object, so don't do it until the references are opened.
	bool bFindObjects = bOpen && !OutObjects.IsSet();
	if (OutObjects.IsSet())
	{
		bFindObjects |= ImGui::Button(ICON_FA_ARROWS_ROTATE "###Refresh", ImVec2(ImGui::GetFrameHeight(), 0.0f));
		ImGui::HoveredTooltip("Refresh");

		ImGui::SameLine();
		ImGui::TextAligned("[%d]", OutObjects->Num());
	}

	if (bFindObjects)
	{
		TArray<UObject*> FoundObjects = InFindObjects();
		FoundObjects.Sort([] (const UObject& First, const UObject& Second)
		{
			const FName FirstClass = First.GetClass()->GetFName();
			const FName SecondClass = Second.GetClass()->GetFName();
			return FirstClass != SecondClass ? FirstClass.LexicalLess(SecondClass) : First.GetFName().LexicalLess(Second.GetFName());
		});

		OutObjects.Emplace(FoundObjects);
	}

	if (!bOpen)
	{
		return;
	}

	TArray<UObject*> VisibleObjects;
	for (const TWeakObjectPtr<UObject>& ObjectWeak : OutObjects.GetValue())
	{
		UObject* const FoundObject = ObjectWeak.Get();
		if (IsValid(FoundObject) && (SearchString.IsEmpty() || FoundObject->GetName().Contains(SearchString) || FoundObject->GetClass()->GetName().Contains(SearchString)))
		{
			VisibleObjects.Add(FoundObject);
		}
	}

	ImGuiListClipper Clipper;
	Clipper.Begin(VisibleObjects.Num());
	while (Clipper.Step())
	{
		for (int32 RowIdx = Clipper.DisplayStart; RowIdx < Clipper.DisplayEnd; ++RowIdx)
		{
			UObject* const VisibleObject = VisibleObjects[RowIdx];

			IMGUI_ID_SCOPE(VisibleObject);
			FTBDebugWidgetLibrary::DrawDetailsRow(TCHAR_TO_UTF8(*FTBDebugLibrary::GetClassName(VisibleObject->GetClass())), VisibleObject, true, bReadObjectOnly);
		}
	}

	ImGui::TreePop();
}
