// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Core/TBDebugWindow_Delegate.h"

#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"

UTBDebugWindow_Delegate::UTBDebugWindow_Delegate()
{
	WindowSettings.WindowTitle = "Multicast Delegate (None)";
	WindowSettings.bRegisterInMenuBar = false;
	WindowSettings.WindowSize = FVector2D(500.0f, 300.0f);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
}

UTBDebugWindow_Delegate::~UTBDebugWindow_Delegate()
{
	Clear();
}

void UTBDebugWindow_Delegate::AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector)
{
	Super::AddReferencedObjects(InThis, Collector);

	// The function params aren't visible to reflection, so report any objects set in them here.
	UTBDebugWindow_Delegate* const DelegateWindow = CastChecked<UTBDebugWindow_Delegate>(InThis);
	uint8* const ParamsMemory = DelegateWindow->FunctionParams.GetStructMemory();
	if (DelegateWindow->Function && ParamsMemory)
	{
		Collector.AddPropertyReferences(DelegateWindow->Function, ParamsMemory, DelegateWindow);
	}
}

void UTBDebugWindow_Delegate::DrawMenuBar()
{
	if (ImGui::BeginMenuBar())
	{
		FTBDebugWidgetLibrary::DrawReadOnlyButton(bReadOnlyMode);
		
		if (ImGui::MenuItem("Open Owner"))
		{
			if (IsValid())
			{
				FTBDebugLibrary::OpenObjectWindow(DelegateOwner.Get(), bReadOnlyMode);
			}
		}
		ImGui::HoveredTooltip("Show the owner in an object window.");
			
		{
			IMGUI_DISABLE_CONDITION_SCOPE(bReadOnlyMode);
				
			if (ImGui::MenuItem("Reset"))
			{
				if (IsValid())
				{
					FunctionParams.Initialize(Function.Get());
				}
			}
			ImGui::HoveredTooltip("Reset all delegate parameters to defaults.");
		}
		
		ImGui::EndMenuBar();
	}
}

void UTBDebugWindow_Delegate::DrawWindowContents()
{
	if (!IsValid())
	{
		CloseWindow();
		return;
	}

	DrawMenuBar();

	const ImVec2 ContentRegionAvailable = ImGui::GetContentRegionAvail();
	if (ImGui::BeginChild("##DelegateChildWindow", ImVec2(ContentRegionAvailable.x, ContentRegionAvailable.y - ImGui::GetFrameHeightWithSpacing())))
	{
		ImGui::SeparatorText("Info");
		
		if (ImGui::BeginTable("##DelegateInfoTable", 2, ImGuiTableFlags_SizingFixedFit))
		{
			ImGui::TableSetupColumn("");
			ImGui::TableSetupColumn("");
		
			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Owner: ");
			ImGui::TableNextColumn();
			ImGui::TextSelectable(TCHAR_TO_UTF8(*(DelegateOwner.Get()->GetPathName())));
			
			ImGui::TableNextRowFirstColumn();
			ImGui::TextAligned("Delegate: ");
			ImGui::TableNextColumn();
			ImGui::TextSelectable(TCHAR_TO_UTF8(*FTBDebugLibrary::GetFunctionString(Function)));
			
			ImGui::EndTable();
		}

		ImGui::Spacing();
		
		ImGui::SeparatorText("Bindings");
		{
			const TArray<UObject*> BoundObjects = FunctionDelegate->GetAllObjectsEvenIfUnreachable();
			const TArray<FString> BoundFunctionNames = FTBDebugLibrary::GetMulticastDelegateFunctionNames(FunctionDelegate);
			if (ensureMsgf(BoundObjects.Num() == BoundFunctionNames.Num(), TEXT("Bound function names don't match object binding count!")))
			{
				if (BoundObjects.IsEmpty())
				{
					ImGui::Text("None");
				}
				else
				{
					if (ImGui::BeginTable("##MulticastDelegateTable", 4, ImGuiTableFlags_SizingStretchSame))
					{
						ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
						ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
						ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
						ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);

						for (int32 i = 0; i < BoundObjects.Num(); i++)
						{
							UObject* const BoundObject = BoundObjects[i];
							const FName BoundFunctionName = FName(BoundFunctionNames[i]);

							if (!ensureMsgf(FunctionDelegate->Contains(BoundObject, BoundFunctionName), TEXT("Invalid list of bound objects/names!")))
							{
								continue;
							}
				
							IMGUI_ID_SCOPE(i);

							ImGui::TableNextRowFirstColumn();
							ImGui::TextAligned("[%i]", i);

							ImGui::TableNextColumn();
							FTBDebugWidgetLibrary::DrawObjectButton(BoundObject, bReadOnlyMode);

							ImGui::TableNextColumn();
							UFunction* const BoundFunction = BoundObject->FindFunction(BoundFunctionName);
							FTBDebugWidgetLibrary::DrawFunction(BoundFunction, BoundObject, bReadOnlyMode);

							{
								IMGUI_DISABLE_CONDITION_SCOPE(bReadOnlyMode);
								
								ImGui::TableNextColumn();
								if (ImGui::TextButton(ICON_FA_TRASH_CAN))
								{
									FunctionDelegate->Remove(BoundObject, BoundFunctionName);
								}
							}
						}
			
						ImGui::EndTable();
					}
				}
			}
		}

		if (!bReadOnlyMode)
		{
			FTBDebugWidgetLibrary::DrawFunctionPanel(Function, FunctionParams.GetStructMemory());
		}
	}
	
	ImGui::EndChild();

	{
		IMGUI_DISABLE_CONDITION_SCOPE(bReadOnlyMode);
								
		if (ImGui::Button("Broadcast", ImVec2(ImGui::GetContentRegionAvail().x, 0)))
		{
			FunctionDelegate->ProcessDelegate<UObject>(FunctionParams.GetStructMemory());
		}
	}
}

void UTBDebugWindow_Delegate::SetMulticastDelegate(FMulticastScriptDelegate* InDelegate, UFunction* InFunction, UObject* InDelegateOwner, bool bReadOnly)
{
	Clear();
	
	FunctionDelegate = InDelegate;
	DelegateOwner = InDelegateOwner;
	bHasDelegateOwner = ::IsValid(InDelegateOwner);
	Function = InFunction;
	bReadOnlyMode = bReadOnly;
	
	if (::IsValid(Function))
	{
		WindowSettings.WindowTitle = FString::Printf(TEXT("Multicast Delegate (%s)"), *InFunction->GetName());
		FunctionParams.Initialize(InFunction);
	}
}

bool UTBDebugWindow_Delegate::IsShowing(const FMulticastScriptDelegate* InDelegate) const
{
	return IsValid() && FunctionDelegate == InDelegate;
}

void UTBDebugWindow_Delegate::Clear()
{
	FunctionDelegate = nullptr;
	DelegateOwner = nullptr;
	bHasDelegateOwner = false;
	Function = nullptr;
	FunctionParams.Reset();
}

bool UTBDebugWindow_Delegate::IsValid() const
{
	// The delegate is stored in its owner, so don't read it once the owner has been destroyed.
	if (bHasDelegateOwner && !DelegateOwner.IsValid())
	{
		return false;
	}

	if (FunctionDelegate && ::IsValid(Function) && FunctionParams.IsValid())
	{
		return !FunctionDelegate->GetAllObjectsEvenIfUnreachable().IsEmpty();
	}
	
	return false;
}
