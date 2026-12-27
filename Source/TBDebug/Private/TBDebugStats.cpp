// Copyright Lewis Scrivens. All Rights Reserved.

#include "TBDebugStats.h"

namespace TBDebugStats
{
	const FName Player_Speed = TEXT("Speed");
	const FName Player_SpeedXY = TEXT("XY Speed");
	const FName Player_VelocityZ = TEXT("Z Velocity");

	const FName Performance_FrameTime = TEXT("Frame Time");
	const FName Performance_GameThreadTime = TEXT("Game Thread Time");
	const FName Performance_RenderThreadTime = TEXT("Render Thread Time");
	const FName Performance_RHIThreadTime = TEXT("RHI Thread Time");
	const FName Performance_GPUTime = TEXT("GPU Time");
	const FName Performance_FrameBudget = TEXT("Frame Budget");
	const FName Performance_Hitch = TEXT("Hitch");

	const FName Memory_Physical = TEXT("Physical Memory");
	const FName Memory_Texture = TEXT("Texture Memory");
	const FName Memory_TexturePool = TEXT("Texture Pool Size");
	const FName Memory_Virtual = TEXT("Virtual Memory");
	const FName Memory_GarbageCollection = TEXT("GC");

	const FName Net_Ping = TEXT("Ping (ms)");
	const FName Net_PacketsIn = TEXT("Packets In");
	const FName Net_PacketsOut = TEXT("Packets Out");
	const FName Net_PacketLossIn = TEXT("Packet Loss In %");
	const FName Net_PacketLossOut = TEXT("Packet Loss Out %");
	const FName Net_BandwidthIn = TEXT("KB/s In");
	const FName Net_BandwidthOut = TEXT("KB/s Out");
}
