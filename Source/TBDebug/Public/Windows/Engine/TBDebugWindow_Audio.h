// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Managers/TBDebugAudioManager.h"
#include "Windows/TBDebugWindow_Base.h"
#include "Widgets/TBDebugWidget_SearchBar.h"

#include "TBDebugWindow_Audio.generated.h"

/// @brief An audio output or input device, listed in the audio window's devices tab.
struct FTBDebugAudioDeviceEntry
{
	FString DeviceName = "";
	FString DeviceID = "";
	int32 NumChannels = 0;
	int32 SampleRate = 0;
	bool bSystemDefault = false;

	/// True for the output device the world's audio device is playing through.
	bool bCurrent = false;
};

/// @brief Settings of the world's audio device and its output devices, copied from the audio thread.
struct FTBDebugAudioDeviceInfo
{
	FString PlatformApi = "";
	float SampleRate = 0.0f;
	int32 BufferLength = 0;
	int32 MaxChannels = 0;
	int32 MaxSources = 0;
	TArray<FTBDebugAudioDeviceEntry> OutputDevices;
};

/// @brief Lists the sounds that are playing on the world's audio device, the ones that have played, and its devices.
UCLASS()
class TBDEBUG_API UTBDebugWindow_Audio : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UTBDebugWindow_Audio();

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

protected:

	/// @brief Draw the options and tools menus.
	void DrawMenuBar(const UWorld* InWorld, UTBDebugAudioManager* InAudioManager);

	/// @brief Draw the table of active or inactive sounds, with the details of the selected sound below it.
	/// @param bPlaying True to list the sounds playing now, false to historic sounds.
	void DrawSoundsTab(UTBDebugAudioManager* InAudioManager, bool bPlaying);

	/// @brief Draw detailed information about a given sound.
	void DrawSoundDetails(const FTBDebugSoundEntry& InSound) const;

	/// @brief Draw the audio device's settings with the output and input devices.
	void DrawDevicesTab(const UWorld* InWorld);

	/// @brief Mark each located sound in the world, with its attenuation spheres.
	void DrawSoundsInWorld(const UWorld* InWorld, const UTBDebugAudioManager* InAudioManager) const;

	/// @brief List the input devices and ask the audio thread for the audio device's settings and output devices.
	void RequestAudioDevices(const UWorld* InWorld);

	/// @brief Move the world's audio device to another output device.
	void SetOutputDevice(const UWorld* InWorld, const FString& InDeviceID);

private:

	/// Filters the playing sounds by sound name or owner name.
	FTBDebugWidget_SearchBar SearchFilter;

	/// Filters the history by sound name or owner name.
	FTBDebugWidget_SearchBar HistorySearchFilter;

	/// Play order of the sound whose details are shown.
	TOptional<uint32> SelectedPlayOrder = TOptional<uint32>();

	/// Share of the height given to the details of the selected sound.
	float DetailsHeightRatio = 0.4f;

	/// Name shown by the popup that says a sound's owner has been destroyed.
	FString DestroyedOwnerName = "";

	FTBDebugAudioDeviceInfo DeviceInfo;
	TArray<FTBDebugAudioDeviceEntry> InputDevices;

	/// True once the devices have been asked for, so they are only listed on the first open and on Refresh Devices.
	bool bDevicesRequested = false;

	/// Time the devices are listed again after the output device was changed, zero when no change is waiting.
	double DeviceRefreshTime = 0.0;

	/// True while located sounds are marked in the world.
	bool bDrawInWorld = false;
};
