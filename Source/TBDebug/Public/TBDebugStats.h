// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <UObject/NameTypes.h>

/// @brief Names of the stats that are registered as graph sources.
namespace TBDebugStats
{
	TBDEBUG_API extern const FName Player_Speed;
	TBDEBUG_API extern const FName Player_SpeedXY;
	TBDEBUG_API extern const FName Player_VelocityZ;

	TBDEBUG_API extern const FName Performance_FrameTime;
	TBDEBUG_API extern const FName Performance_GameThreadTime;
	TBDEBUG_API extern const FName Performance_RenderThreadTime;
	TBDEBUG_API extern const FName Performance_RHIThreadTime;
	TBDEBUG_API extern const FName Performance_GPUTime;
	TBDEBUG_API extern const FName Performance_FrameBudget;
	TBDEBUG_API extern const FName Performance_Hitch;

	TBDEBUG_API extern const FName Memory_Physical;
	TBDEBUG_API extern const FName Memory_Texture;
	TBDEBUG_API extern const FName Memory_TexturePool;
	TBDEBUG_API extern const FName Memory_Virtual;
	TBDEBUG_API extern const FName Memory_GarbageCollection;

	TBDEBUG_API extern const FName Net_Ping;
	TBDEBUG_API extern const FName Net_PacketsIn;
	TBDEBUG_API extern const FName Net_PacketsOut;
	TBDEBUG_API extern const FName Net_PacketLossIn;
	TBDEBUG_API extern const FName Net_PacketLossOut;
	TBDEBUG_API extern const FName Net_BandwidthIn;
	TBDEBUG_API extern const FName Net_BandwidthOut;
}
