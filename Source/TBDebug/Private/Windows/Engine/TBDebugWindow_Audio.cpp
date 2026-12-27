// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Engine/TBDebugWindow_Audio.h"

#include <Algo/Count.h>
#include <Audio/AudioDebug.h>
#include <AudioCaptureCore.h>
#include <AudioDevice.h>
#include <AudioDeviceManager.h>
#include <AudioMixer.h>
#include <AudioMixerDevice.h>
#include <AudioThread.h>
#include <Engine/World.h>
#include <Sound/SoundBase.h>

#include "Library/TBDebugDrawLibrary.h"
#include "Library/TBDebugLibrary.h"
#include "Library/TBDebugWidgetLibrary.h"
#include "Utils/TBDebugUtils.h"

UTBDebugWindow_Audio::UTBDebugWindow_Audio()
{
	WindowSettings.WindowTitle = "Audio";
	WindowSettings.MenuTitle = "Audio";
	WindowSettings.MenuCategory = "Engine";
	WindowSettings.MenuTooltip = "Sounds playing on the world's audio device";
	WindowSettings.WindowSize = FVector2D(1000.0, 550.0);
	WindowSettings.WindowFlags |= ImGuiWindowFlags_MenuBar;
	WindowSettings.bAllowMultipleInstances = false;
}

void UTBDebugWindow_Audio::DrawWindowContents()
{
	const UWorld* const CurrentWorld = GetWorld();
	UTBDebugAudioManager* const AudioManager = FTBDebugLibrary::GetAudioManager();
	if (!IsValid(CurrentWorld) || !IsValid(AudioManager))
	{
		return;
	}

	// Keep the sounds up to date, as the history isn't always recorded.
	AudioManager->UpdateSounds();

	DrawMenuBar(CurrentWorld, AudioManager);

	if (bDrawInWorld)
	{
		DrawSoundsInWorld(CurrentWorld, AudioManager);
	}

	if (ImGui::BeginTabBar("##AudioTabBar"))
	{
		if (ImGui::BeginTabItem("Active"))
		{
			DrawSoundsTab(AudioManager, true);
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("History"))
		{
			DrawSoundsTab(AudioManager, false);
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Devices"))
		{
			DrawDevicesTab(CurrentWorld);
			ImGui::EndTabItem();
		}

		ImGui::EndTabBar();
	}
}

void UTBDebugWindow_Audio::DrawMenuBar(const UWorld* InWorld, UTBDebugAudioManager* InAudioManager)
{
	if (ImGui::BeginMenuBar())
	{
		if (ImGui::BeginMenu("Options"))
		{
			ImGui::MenuItem("Draw In World", nullptr, &bDrawInWorld);
			ImGui::HoveredTooltip("Mark each located sound in the world while this window is open.");

			if (ImGui::MenuItem("Always Record History", nullptr, &InAudioManager->bAlwaysRecordHistory))
			{
				InAudioManager->SaveConfig();
			}

			ImGui::HoveredTooltip("Record the sounds that play while this window is closed, even if it has never been opened.");

			if (ImGui::BeginTable("##AudioOptionsTable", 2, ImGuiTableFlags_SizingFixedSame))
			{
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);

				ImGui::TableNextRowFirstColumn();

				ImGui::TextAligned("History Length");
				ImGui::HoveredTooltip("Number of sounds the history keeps track of.");
				ImGui::TableNextColumn();
				ImGui::SetNextItemWidth(100.0f);
				ImGui::DragInt("##AudioHistoryBufferLength", &InAudioManager->HistoryBufferLength, 8.0f, 16, 65536, "%d", ImGuiSliderFlags_AlwaysClamp);
				if (ImGui::IsItemDeactivatedAfterEdit())
				{
					InAudioManager->SaveConfig();
				}

				ImGui::EndTable();
			}

			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Tools"))
		{
			FAudioDeviceManager* const AudioDeviceManager = FAudioDeviceManager::Get();

#if WITH_EDITOR
			const bool bSoloAudio = InAudioManager->IsSoloAudio();
			if (ImGui::MenuItem("Solo Audio", nullptr, bSoloAudio))
			{
				InAudioManager->SetSoloAudio(!bSoloAudio);
			}

			ImGui::HoveredTooltip("Only play this PIE sessions audio. Useful when testing multiple play sessions and listening to third-person audio events.");

			if (AudioDeviceManager)
			{
				if (ImGui::MenuItem("Play All Sessions", nullptr, AudioDeviceManager->IsPlayAllDeviceAudio()))
				{
					AudioDeviceManager->TogglePlayAllDeviceAudio();
				}

				ImGui::HoveredTooltip("Play the audio of every play session in the editor, not only the focused one.");
			}

			ImGui::Separator();
#endif

#if ENABLE_AUDIO_DEBUG
			if (AudioDeviceManager)
			{
				if (ImGui::MenuItem("Clear Audio Debug"))
				{
					AudioDeviceManager->GetDebugger().ClearMutesAndSolos();
				}

				ImGui::HoveredTooltip("Clear every mute and solo set in the engine's audio debugger.");

				if (ImGui::MenuItem("Dump Active Sounds"))
				{
					AudioDeviceManager->GetDebugger().DumpActiveSounds();
				}

				ImGui::HoveredTooltip("Write every active sound and its wave instances to the log.");
			}
#endif

			if (ImGui::MenuItem("Stop All Sounds"))
			{
				if (FAudioDeviceHandle AudioDeviceHandle = InWorld->GetAudioDevice())
				{
					AudioDeviceHandle->StopAllSounds(true);
				}
			}

			ImGui::HoveredTooltip("Stop every sound on the world's audio device, UI sounds included.");

			ImGui::Separator();

			if (ImGui::MenuItem("Refresh Devices"))
			{
				RequestAudioDevices(InWorld);
			}

			ImGui::HoveredTooltip("List the output and input devices again.");

			ImGui::EndMenu();
		}

		ImGui::EndMenuBar();
	}
}

void UTBDebugWindow_Audio::DrawSoundsTab(UTBDebugAudioManager* InAudioManager, bool bPlaying)
{
	const TArray<FTBDebugSoundEntry>& Sounds = InAudioManager->GetSounds();

	if (bPlaying)
	{
		const int32 NumPlayingSounds = static_cast<int32>(Algo::CountIf(Sounds, [] (const FTBDebugSoundEntry& InSound)
		{
			return InSound.bPlaying;
		}));

		ImGui::Text("%d active sounds", NumPlayingSounds);
	}
	else if (ImGui::Button("Clear"))
	{
		InAudioManager->ClearHistory();
	}

	FTBDebugWidget_SearchBar& TabSearchFilter = bPlaying ? SearchFilter : HistorySearchFilter;
	ImGui::SameLine();
	ImGui::SetNextItemSpan();
	TabSearchFilter.Draw();

	const FString SearchString = TabSearchFilter.ToString();
	const double CurrentTime = FPlatformTime::Seconds() - GStartTime;

	// Show the newest sounds first.
	TArray<int32> VisibleSounds;
	for (int32 i = Sounds.Num() - 1; i >= 0; --i)
	{
		const FTBDebugSoundEntry& Sound = Sounds[i];
		if (Sound.bPlaying != bPlaying)
		{
			continue;
		}

		if (!SearchString.IsEmpty() && !Sound.SoundName.Contains(SearchString) && !Sound.OwnerName.Contains(SearchString))
		{
			continue;
		}

		VisibleSounds.Add(i);
	}

	auto DrawSoundContextMenu = [this, InAudioManager] (const FTBDebugSoundEntry& InSound)
	{
		if (InSound.bPlaying)
		{
			if (ImGui::MenuItem(InSound.bPaused ? "Resume" : "Pause"))
			{
				InAudioManager->SetSoundPaused(InSound.PlayOrder, !InSound.bPaused);
			}

			if (ImGui::MenuItem("Stop"))
			{
				InAudioManager->StopSound(InSound.PlayOrder);
			}

#if ENABLE_AUDIO_DEBUG
			FAudioDeviceManager* const AudioDeviceManager = FAudioDeviceManager::Get();
			if (AudioDeviceManager)
			{
				const FName SoundName = FName(*InSound.SoundName);
				if (ImGui::MenuItem("Mute", nullptr, InSound.bMuteAudio))
				{
					AudioDeviceManager->GetDebugger().ToggleMuteSoundCue(SoundName);
				}

				if (ImGui::MenuItem("Solo", nullptr, InSound.bSoloAudio))
				{
					AudioDeviceManager->GetDebugger().ToggleSoloSoundCue(SoundName);
				}
			}
#endif
		}
		else
		{
			if (ImGui::MenuItem("Replay", nullptr, false, InSound.SoundWeak.IsValid()))
			{
				InAudioManager->ReplaySound(InSound);
			}

			ImGui::HoveredTooltip("Play the sound again with the volume, pitch and location it was originally played with.");
		}

		ImGui::Separator();

		if (ImGui::MenuItem("Open Owner", nullptr, false, InSound.OwnerKey != FObjectKey()))
		{
			UObject* const Owner = InSound.OwnerKey.ResolveObjectPtr();
			if (IsValid(Owner))
			{
				FTBDebugLibrary::OpenObjectWindow(Owner);
			}
			else
			{
				DestroyedOwnerName = InSound.OwnerName;
			}
		}

		USoundBase* const Sound = InSound.SoundWeak.Get();
		if (ImGui::MenuItem("Open Sound", nullptr, false, IsValid(Sound)))
		{
			FTBDebugLibrary::OpenObjectWindow(Sound, true);
		}

		if (ImGui::MenuItem("Copy Sound Path"))
		{
			ImGui::SetClipboardText(TCHAR_TO_UTF8(*InSound.SoundPath));
		}
	};

	// Only show the details in the tab that lists the selected sound.
	const FTBDebugSoundEntry* SelectedSound = SelectedPlayOrder.IsSet() ? InAudioManager->FindSound(SelectedPlayOrder.GetValue()) : nullptr;
	if (SelectedSound && SelectedSound->bPlaying != bPlaying)
	{
		SelectedSound = nullptr;
	}

	const float AvailableHeight = ImGui::GetContentRegionAvail().y;
	const float DetailsHeight = SelectedSound ? AvailableHeight * DetailsHeightRatio : 0.0f;

	if (ImGui::BeginTable(bPlaying ? "##ActiveSoundsTable" : "##SoundHistoryTable", 5, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_Resizable
		| ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY, ImVec2(0.0f, AvailableHeight - DetailsHeight)))
	{
		ImGui::TableSetupColumn("Sound", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		ImGui::TableSetupColumn("Owner", ImGuiTableColumnFlags_WidthStretch, 0.2f);
		ImGui::TableSetupColumn("Started", ImGuiTableColumnFlags_WidthStretch, 0.13f);
		ImGui::TableSetupColumn("Length", ImGuiTableColumnFlags_WidthStretch, 0.13f);
		ImGui::TableSetupColumn("Location", ImGuiTableColumnFlags_WidthStretch, 0.24f);

		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableHeadersRow();

		ImGuiListClipper Clipper;
		Clipper.Begin(VisibleSounds.Num());
		while (Clipper.Step())
		{
			for (int32 Row = Clipper.DisplayStart; Row < Clipper.DisplayEnd; ++Row)
			{
				const FTBDebugSoundEntry& Sound = Sounds[VisibleSounds[Row]];
				IMGUI_ID_SCOPE(static_cast<int32>(Sound.PlayOrder));

				ImGui::TableNextRowFirstColumn();
				if (Sound.bPaused)
				{
					ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::ToImU32(FColor(150, 40, 40, 120)));
				}

				const bool bSelected = SelectedPlayOrder.IsSet() && SelectedPlayOrder.GetValue() == Sound.PlayOrder;
				if (ImGui::Selectable("##SoundSelectable", bSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap))
				{
					if (bSelected)
					{
						SelectedPlayOrder.Reset();
					}
					else
					{
						SelectedPlayOrder = Sound.PlayOrder;
					}
				}

				if (ImGui::BeginPopupContextItem("##SoundContextMenu"))
				{
					DrawSoundContextMenu(Sound);
					ImGui::EndPopup();
				}

				ImGui::SameLine();
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*Sound.SoundName));
				if (Sound.bSoloAudio || Sound.bMuteAudio)
				{
					ImGui::SameLine();
					ImGui::TextDisabled(Sound.bSoloAudio ? "(Solo)" : "(Muted)");
				}

				ImGui::TableNextColumn();
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*Sound.OwnerName));

				ImGui::TableNextColumn();
				ImGui::Text("%.1f (s) ago", CurrentTime - Sound.StartTime);

				ImGui::TableNextColumn();
				ImGui::Text(Sound.bPaused ? "%.1f (s) Paused" : "%.1f (s)", Sound.PlaybackTime);

				ImGui::TableNextColumn();
				ImGui::TextUnformatted(Sound.bHasLocation && Sound.bSpatialized ? TCHAR_TO_UTF8(*Sound.Location.ToCompactString()) : "2D Sound");
			}
		}

		ImGui::EndTable();
	}

	if (SelectedSound)
	{
		ImGui::VerticalSplitter("##SoundDetailsSplitter", AvailableHeight, DetailsHeightRatio);

		if (ImGui::BeginChild("##SoundDetails"))
		{
			DrawSoundDetails(*SelectedSound);
		}

		ImGui::EndChild();
	}

	// The context menu finds out that the owner was destroyed, but the popup has to be opened here where we draw it.
	constexpr const char* OwnerDestroyedPopupName = "Owner Destroyed";
	if (!DestroyedOwnerName.IsEmpty() && !ImGui::IsPopupOpen(OwnerDestroyedPopupName))
	{
		ImGui::OpenPopup(OwnerDestroyedPopupName);
	}

	bool bPopupOpen = true;
	if (ImGui::BeginPopupModal(OwnerDestroyedPopupName, &bPopupOpen, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoDocking))
	{
		ImGui::Text("%s has been destroyed, so it cannot be opened.", TCHAR_TO_UTF8(*DestroyedOwnerName));
		ImGui::Separator();

		if (ImGui::Button("Ok", ImVec2(120.0f, 0.0f)))
		{
			DestroyedOwnerName.Empty();
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}

	// Popup was closed using the title bar button.
	if (!bPopupOpen)
	{
		DestroyedOwnerName.Empty();
	}
}

void UTBDebugWindow_Audio::DrawSoundDetails(const FTBDebugSoundEntry& InSound) const
{
	ImGui::Spacing(2);
	ImGui::SameLine();
	ImGui::TextAligned("%s", TCHAR_TO_UTF8(*InSound.SoundName));
	ImGui::Separator();

	auto DrawDetailRow = [] (const char* InLabel, const FString& InValue)
	{
		IMGUI_ID_SCOPE(InLabel);

		ImGui::TableNextRowFirstColumn();
		ImGui::TextUnformatted(InLabel);
		ImGui::TableNextColumn();
		ImGui::TextSelectable("%s", TCHAR_TO_UTF8(*InValue));
	};

	if (ImGui::BeginTable("##SoundDetailsTable", 2, FTBDebugUtils::DebugTableFlags | ImGuiTableFlags_ScrollY))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

		const double CurrentTime = FPlatformTime::Seconds() - GStartTime;
		const bool bHasOwner = InSound.OwnerKey != FObjectKey();
		const bool bOwnerDestroyed = bHasOwner && !IsValid(InSound.OwnerKey.ResolveObjectPtr());

		DrawDetailRow("Sound", InSound.SoundPath);
		DrawDetailRow("Sound Class", InSound.SoundClassName);
		DrawDetailRow("Owner", bOwnerDestroyed ? InSound.OwnerName + TEXT(" (Destroyed)") : InSound.OwnerName);
		DrawDetailRow("Audio Component", InSound.AudioComponentID > 0 ? InSound.AudioComponentName : FString("None"));
		DrawDetailRow("State", InSound.bPlaying ? (InSound.bPaused ? "Paused" : "Playing") : "Stopped");
		DrawDetailRow("Play Order", FString::Printf(TEXT("%u"), InSound.PlayOrder));
		DrawDetailRow("Started", FString::Printf(TEXT("%.1f (s) ago"), CurrentTime - InSound.StartTime));
		if (!InSound.bPlaying)
		{
			DrawDetailRow("Stopped", FString::Printf(TEXT("%.1f (s) ago"), CurrentTime - InSound.EndTime));
		}

		DrawDetailRow("Length", FString::Printf(TEXT("%.2f (s)"), InSound.PlaybackTime));
		DrawDetailRow("Volume", FString::Printf(TEXT("%.2f"), InSound.Volume));
		DrawDetailRow("Volume Multiplier", FString::Printf(TEXT("%.2f"), InSound.VolumeMultiplier));
		DrawDetailRow("Pitch Multiplier", FString::Printf(TEXT("%.2f"), InSound.PitchMultiplier));
		DrawDetailRow("Priority", FString::Printf(TEXT("%.2f"), InSound.Priority));
		DrawDetailRow("Wave Instances", FString::FromInt(InSound.NumWaveInstances));
		DrawDetailRow("Looping", BOOL_STRING(InSound.bLooping));
		DrawDetailRow("Virtualized", BOOL_STRING(InSound.bVirtualized));
		DrawDetailRow("UI Sound", BOOL_STRING(InSound.bUISound));
		DrawDetailRow("Music", BOOL_STRING(InSound.bMusic));
		DrawDetailRow("Muted", BOOL_STRING(InSound.bMuteAudio));
		DrawDetailRow("Soloed", BOOL_STRING(InSound.bSoloAudio));
		DrawDetailRow("Spatialized", BOOL_STRING(InSound.bSpatialized));

		const bool bLocated = InSound.bHasLocation && InSound.bSpatialized;
		DrawDetailRow("Location", bLocated ? InSound.Location.ToCompactString() : FString("2D Sound"));
		if (bLocated)
		{
			DrawDetailRow("Rotation", InSound.Rotation.ToCompactString());
			DrawDetailRow("Distance", FString::Printf(TEXT("%.0f"), InSound.Distance));
		}

		if (InSound.bHasAttenuation)
		{
			DrawDetailRow("Max Distance", FString::Printf(TEXT("%.0f"), InSound.MaxDistance));

			ImGui::TableNextRowFirstColumn();
			ImGui::TextUnformatted("Attenuation Shape");
			ImGui::TableNextColumn();
			FTBDebugWidgetLibrary::DrawEnumText(InSound.AttenuationShape.GetValue());

			ImGui::TableNextRowFirstColumn();
			ImGui::TextUnformatted("Distance Model");
			ImGui::TableNextColumn();
			FTBDebugWidgetLibrary::DrawEnumText(InSound.DistanceModel);

			DrawDetailRow("Attenuation Extents", InSound.AttenuationExtents.ToCompactString());
			DrawDetailRow("Falloff Distance", FString::Printf(TEXT("%.0f"), InSound.FalloffDistance));
		}

		ImGui::EndTable();
	}
}

void UTBDebugWindow_Audio::DrawDevicesTab(const UWorld* InWorld)
{
	const double CurrentTime = FPlatformTime::Seconds() - GStartTime;
	const bool bRefreshDue = DeviceRefreshTime > 0.0 && CurrentTime >= DeviceRefreshTime;
	if (!bDevicesRequested || bRefreshDue)
	{
		RequestAudioDevices(InWorld);
	}

	auto DrawDeviceRow = [] (const char* InLabel, const FString& InValue)
	{
		ImGui::TableNextRowFirstColumn();
		ImGui::TextAligned("%s", InLabel);
		ImGui::TableNextColumn();
		ImGui::TextAligned("%s", TCHAR_TO_UTF8(*InValue));
	};

	auto DrawDeviceTable = [this, InWorld] (const char* InTableID, const TArray<FTBDebugAudioDeviceEntry>& InDevices, bool bOutput)
	{
		if (InDevices.IsEmpty())
		{
			ImGui::TextDisabled("None");
			return;
		}

		if (ImGui::BeginTable(InTableID, 4, ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("Device", ImGuiTableColumnFlags_WidthStretch, 0.5f);
			ImGui::TableSetupColumn("Channels", ImGuiTableColumnFlags_WidthStretch, 0.15f);
			ImGui::TableSetupColumn("Sample Rate", ImGuiTableColumnFlags_WidthStretch, 0.2f);
			ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 0.15f);
			ImGui::TableHeadersRow();

			for (int32 i = 0; i < InDevices.Num(); ++i)
			{
				const FTBDebugAudioDeviceEntry& Device = InDevices[i];
				IMGUI_ID_SCOPE(i);

				ImGui::TableNextRowFirstColumn();
				ImGui::TableRowHighlightOnHovered();
				ImGui::TextUnformatted(TCHAR_TO_UTF8(*Device.DeviceName));

				ImGui::TableNextColumn();
				ImGui::Text("%d", Device.NumChannels);

				ImGui::TableNextColumn();
				ImGui::Text("%d (Hz)", Device.SampleRate);

				ImGui::TableNextColumn();
				ImGui::TextUnformatted(Device.bCurrent ? "Current" : (Device.bSystemDefault ? "Default" : ""));

				if (ImGui::TableRowBeginPopupContextItem("##AudioDeviceMenu"))
				{
					if (ImGui::MenuItem("Set As Active Device", nullptr, Device.bCurrent, bOutput && !Device.bCurrent))
					{
						SetOutputDevice(InWorld, Device.DeviceID);
					}

					if (!bOutput)
					{
						ImGui::HoveredTooltipEx(ImGuiHoveredFlags_AllowWhenDisabled, "The engine has no active input device, each capture opens the device it asks for.");
					}

					if (ImGui::MenuItem("Copy Device Name"))
					{
						ImGui::SetClipboardText(TCHAR_TO_UTF8(*Device.DeviceName));
					}

					ImGui::EndPopup();
				}
			}

			ImGui::EndTable();
		}
	};

	if (ImGui::BeginTable("##AudioDeviceTable", 2, FTBDebugUtils::DebugTableFlags))
	{
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.3f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 0.7f);

		DrawDeviceRow("Platform API", DeviceInfo.PlatformApi);
		DrawDeviceRow("Sample Rate", FString::Printf(TEXT("%.0f (Hz)"), DeviceInfo.SampleRate));
		DrawDeviceRow("Buffer Length", FString::Printf(TEXT("%d frames"), DeviceInfo.BufferLength));
		DrawDeviceRow("Max Channels", FString::FromInt(DeviceInfo.MaxChannels));
		DrawDeviceRow("Max Sources", FString::FromInt(DeviceInfo.MaxSources));

		ImGui::EndTable();
	}

	if (ImGui::TreeNodeEx("Output Devices", ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed))
	{
		IMGUI_UNINDENT_SCOPE();

		DrawDeviceTable("##OutputDevicesTable", DeviceInfo.OutputDevices, true);

		ImGui::TreePop();
	}

	if (ImGui::TreeNodeEx("Input Devices", ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed))
	{
		IMGUI_UNINDENT_SCOPE();

		DrawDeviceTable("##InputDevicesTable", InputDevices, false);

		ImGui::TreePop();
	}
}

void UTBDebugWindow_Audio::DrawSoundsInWorld(const UWorld* InWorld, const UTBDebugAudioManager* InAudioManager) const
{
	const FLinearColor SoundColor = FLinearColor(0.3f, 0.8f, 1.0f);
	const FLinearColor FalloffColor = FLinearColor(0.3f, 0.5f, 1.0f);

	for (const FTBDebugSoundEntry& Sound : InAudioManager->GetSounds())
	{
		if (!Sound.bPlaying || !Sound.bHasLocation || !Sound.bSpatialized)
		{
			continue;
		}

		FTBDebugDrawParams LocationParams;
		LocationParams.Color = SoundColor;
		LocationParams.ContextString = Sound.SoundName;
		FTBDebugDrawLibrary::DrawLocation(InWorld, Sound.Location, 20.0f, LocationParams);

		if (Sound.bHasAttenuation && Sound.AttenuationShape == EAttenuationShape::Sphere)
		{
			const float InnerRadius = static_cast<float>(Sound.AttenuationExtents.X);
			FTBDebugDrawLibrary::DrawWireSphere(InWorld, Sound.Location, FQuat::Identity, InnerRadius, 24.0f, { .Color = SoundColor });
			FTBDebugDrawLibrary::DrawWireSphere(InWorld, Sound.Location, FQuat::Identity, InnerRadius + Sound.FalloffDistance, 24.0f, { .Color = FalloffColor });
		}
	}
}

void UTBDebugWindow_Audio::RequestAudioDevices(const UWorld* InWorld)
{
	bDevicesRequested = true;
	DeviceRefreshTime = 0.0;

	InputDevices.Reset();

	Audio::FAudioCapture AudioCapture;
	Audio::FCaptureDeviceInfo DefaultCaptureDevice;
	const bool bHasDefaultCaptureDevice = AudioCapture.GetCaptureDeviceInfo(DefaultCaptureDevice);

	TArray<Audio::FCaptureDeviceInfo> CaptureDevices;
	AudioCapture.GetCaptureDevicesAvailable(CaptureDevices);
	for (const Audio::FCaptureDeviceInfo& CaptureDevice : CaptureDevices)
	{
		FTBDebugAudioDeviceEntry& Entry = InputDevices.AddDefaulted_GetRef();
		Entry.DeviceName = CaptureDevice.DeviceName;
		Entry.DeviceID = CaptureDevice.DeviceId;
		Entry.NumChannels = CaptureDevice.InputChannels;
		Entry.SampleRate = CaptureDevice.PreferredSampleRate;
		Entry.bSystemDefault = bHasDefaultCaptureDevice && CaptureDevice.DeviceId == DefaultCaptureDevice.DeviceId;
	}

	const FAudioDeviceHandle AudioDeviceHandle = InWorld->GetAudioDevice();
	if (!AudioDeviceHandle.IsValid())
	{
		DeviceInfo = FTBDebugAudioDeviceInfo();
		return;
	}

	// Get the output devices on the audio thread, the same way the engine does.
	const Audio::FDeviceId DeviceID = AudioDeviceHandle.GetDeviceID();
	const TWeakObjectPtr<UTBDebugWindow_Audio> WindowWeak = this;
	FAudioThread::RunCommandOnAudioThread([DeviceID, WindowWeak]
	{
		FTBDebugAudioDeviceInfo Info;

		FAudioDeviceManager* const AudioDeviceManager = FAudioDeviceManager::Get();
		const FAudioDevice* const AudioDevice = AudioDeviceManager ? AudioDeviceManager->GetAudioDeviceRaw(DeviceID) : nullptr;
		if (AudioDevice)
		{
			Info.SampleRate = AudioDevice->GetSampleRate();
			Info.BufferLength = AudioDevice->GetBufferLength();
			Info.MaxChannels = AudioDevice->GetMaxChannels();
			Info.MaxSources = AudioDevice->GetMaxSources();

			// Every audio device is a mixer device. The engine uses the same cast.
			Audio::IAudioMixerPlatformInterface* const MixerPlatform = static_cast<const Audio::FMixerDevice*>(AudioDevice)->GetAudioMixerPlatform();
			if (MixerPlatform)
			{
				Info.PlatformApi = MixerPlatform->GetPlatformApi();

				const Audio::FAudioPlatformDeviceInfo CurrentDevice = MixerPlatform->GetPlatformDeviceInfo();

				uint32 NumOutputDevices = 0;
				MixerPlatform->GetNumOutputDevices(NumOutputDevices);
				for (uint32 i = 0; i < NumOutputDevices; ++i)
				{
					Audio::FAudioPlatformDeviceInfo OutputDevice;
					if (!MixerPlatform->GetOutputDeviceInfo(i, OutputDevice))
					{
						continue;
					}

					FTBDebugAudioDeviceEntry& Entry = Info.OutputDevices.AddDefaulted_GetRef();
					Entry.DeviceName = OutputDevice.Name;
					Entry.DeviceID = OutputDevice.DeviceId;
					Entry.NumChannels = OutputDevice.NumChannels;
					Entry.SampleRate = OutputDevice.SampleRate;
					Entry.bSystemDefault = OutputDevice.bIsSystemDefault;
					Entry.bCurrent = OutputDevice.DeviceId == CurrentDevice.DeviceId;
				}
			}
		}

		FAudioThread::RunCommandOnGameThread([WindowWeak, Info = MoveTemp(Info)] () mutable
		{
			UTBDebugWindow_Audio* const Window = WindowWeak.Get();
			if (!IsValid(Window))
			{
				return;
			}

			Window->DeviceInfo = MoveTemp(Info);
		});
	});
}

void UTBDebugWindow_Audio::SetOutputDevice(const UWorld* InWorld, const FString& InDeviceID)
{
	const FAudioDeviceHandle AudioDeviceHandle = InWorld->GetAudioDevice();
	if (!AudioDeviceHandle.IsValid())
	{
		return;
	}

	const Audio::FDeviceId DeviceID = AudioDeviceHandle.GetDeviceID();
	FAudioThread::RunCommandOnAudioThread([DeviceID, InDeviceID]
	{
		FAudioDeviceManager* const AudioDeviceManager = FAudioDeviceManager::Get();
		const FAudioDevice* const AudioDevice = AudioDeviceManager ? AudioDeviceManager->GetAudioDeviceRaw(DeviceID) : nullptr;
		if (AudioDevice == nullptr)
		{
			return;
		}

		// Every audio device is a mixer device. The engine uses the same cast.
		Audio::IAudioMixerPlatformInterface* const MixerPlatform = static_cast<const Audio::FMixerDevice*>(AudioDevice)->GetAudioMixerPlatform();
		if (MixerPlatform)
		{
			MixerPlatform->RequestDeviceSwap(InDeviceID, false, TEXT("TBDebug audio window"));
		}
	});

	// Swapping the device finishes on another thread, so refresh the devices a moment later.
	constexpr double DeviceRefreshDelay = 1.0;
	DeviceRefreshTime = FPlatformTime::Seconds() - GStartTime + DeviceRefreshDelay;
}
