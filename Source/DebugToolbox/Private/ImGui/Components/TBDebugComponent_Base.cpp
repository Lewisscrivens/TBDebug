// Copyright Lewis Scrivens. All Rights Reserved.

#include "ImGui/Components/TBDebugComponent_Base.h"

void UTBDebugComponent_Base::SetTickEnabled(bool bEnabled)
{
	bTickEnabled = bEnabled;
}

bool UTBDebugComponent_Base::IsTickEnabled() const
{
	return bTickEnabled;
}