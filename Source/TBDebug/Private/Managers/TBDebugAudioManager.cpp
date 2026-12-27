// Copyright Lewis Scrivens. All Rights Reserved.

#include "Managers/TBDebugAudioManager.h"

#include <ActiveSound.h>
#include <Audio/AudioDebug.h>
#include <AudioDevice.h>
#include <AudioDeviceManager.h>
#include <AudioThread.h>
#include <Engine/World.h>
#include <GameFramework/Actor.h>
#include <Kismet/GameplayStatics.h>
#include <Sound/SoundBase.h>
#include <Sound/SoundClass.h>

#include "Subsystems/TBDebugSubsystem.h"

#if WITH_EDITOR
static TWeakObjectPtr<const UTBDebugAudioManager> SoloAudioManagerWeak = nullptr;
#endif

/// @brief Run a function on the audio thread with a playing sound, found by its play order.
static void RunOnActiveSound(const UWorld* InWorld, uint32 InPlayOrder, TFunction<void(FAudioDevice&, FActiveSound&)> InFunction)
{
	if (!IsValid(InWorld))
	{
		return;
	}

	const FAudioDeviceHandle AudioDeviceHandle = InWorld->GetAudioDevice();
	if (!AudioDeviceHandle.IsValid())
	{
		return;
	}

	const Audio::FDeviceId DeviceID = AudioDeviceHandle.GetDeviceID();
	FAudioThread::RunCommandOnAudioThread([DeviceID, InPlayOrder, Function = MoveTemp(InFunction)]
	{
		FAudioDeviceManager* const AudioDeviceManager = FAudioDeviceManager::Get();
		FAudioDevice* const AudioDevice = AudioDeviceManager ? AudioDeviceManager->GetAudioDeviceRaw(DeviceID) : nullptr;
		if (!AudioDevice)
		{
			return;
		}

		for (FActiveSound* const ActiveSound : AudioDevice->GetActiveSounds())
		{
			if (ActiveSound && ActiveSound->GetPlayOrder() == InPlayOrder)
			{
				Function(*AudioDevice, *ActiveSound);
				break;
			}
		}
	});
}

void UTBDebugAudioManager::Initialize()
{
	LoadConfig();

	UTBDebugSubsystem* const DebugSubsystem = Cast<UTBDebugSubsystem>(GetOuter());
	if (IsValid(DebugSubsystem))
	{
		DebugSubsystem->OnTick().AddUObject(this, &ThisClass::Tick);
		DebugSubsystem->OnShutdown().AddUObject(this, &ThisClass::HandleShutdown);
	}
}

void UTBDebugAudioManager::Tick(float DeltaSeconds)
{
	if (bAlwaysRecordHistory)
	{
		UpdateSounds();
	}
}

void UTBDebugAudioManager::HandleShutdown()
{
#if WITH_EDITOR
	// Avoid muting every session the next time PIE starts.
	SetSoloAudio(false);
#endif
}

void UTBDebugAudioManager::UpdateSounds()
{
	constexpr double UpdateInterval = 0.1;
	const double CurrentTime = FPlatformTime::Seconds() - GStartTime;
	if (bRequestPending || CurrentTime - LastRequestTime < UpdateInterval)
	{
		return;
	}

	LastRequestTime = CurrentTime;

	const UWorld* const CurrentWorld = GetWorld();
	const FAudioDeviceHandle AudioDeviceHandle = IsValid(CurrentWorld) ? CurrentWorld->GetAudioDevice() : FAudioDeviceHandle();
	if (!AudioDeviceHandle.IsValid())
	{
		HandleSoundsUpdated(TArray<FTBDebugSoundEntry>());
		return;
	}

	bRequestPending = true;

	// Active sounds belong to the audio thread, so copy them there and hand them back to the game thread.
	const Audio::FDeviceId DeviceID = AudioDeviceHandle.GetDeviceID();
	const TWeakObjectPtr<UTBDebugAudioManager> ManagerWeak = this;
	FAudioThread::RunCommandOnAudioThread([DeviceID, ManagerWeak]
	{
		TArray<FTBDebugSoundEntry> Entries;

		FAudioDeviceManager* const AudioDeviceManager = FAudioDeviceManager::Get();
		const FAudioDevice* const AudioDevice = AudioDeviceManager ? AudioDeviceManager->GetAudioDeviceRaw(DeviceID) : nullptr;
		if (AudioDevice)
		{
			const TArray<FListener>& Listeners = AudioDevice->GetListeners();
			for (const FActiveSound* const ActiveSound : AudioDevice->GetActiveSounds())
			{
				if (!ActiveSound)
				{
					continue;
				}

				USoundBase* const Sound = ActiveSound->GetSound();

				FTBDebugSoundEntry& Entry = Entries.AddDefaulted_GetRef();
				Entry.SoundName = GetNameSafe(Sound);
				Entry.SoundPath = GetPathNameSafe(Sound);
				Entry.SoundClassName = GetNameSafe(ActiveSound->GetSoundClass());
				Entry.OwnerName = ActiveSound->GetOwnerName();
				Entry.SoundWeak = Sound;
				Entry.OwnerKey = ActiveSound->GetOwnerKey();
				Entry.AudioComponentID = ActiveSound->GetAudioComponentID();
				Entry.PlayOrder = ActiveSound->GetPlayOrder();
				Entry.Location = ActiveSound->Transform.GetLocation();
				Entry.Rotation = ActiveSound->Transform.Rotator();
				Entry.Volume = ActiveSound->GetVolume();
				Entry.VolumeMultiplier = ActiveSound->VolumeMultiplier;
				Entry.PitchMultiplier = ActiveSound->PitchMultiplier;
				Entry.Priority = ActiveSound->Priority;
				Entry.PlaybackTime = ActiveSound->PlaybackTime;
				Entry.NumWaveInstances = ActiveSound->GetWaveInstances().Num();
				Entry.bPaused = ActiveSound->bIsPaused;
				Entry.bHasLocation = ActiveSound->bLocationDefined;
				Entry.bLooping = ActiveSound->IsLooping();
				Entry.bVirtualized = ActiveSound->bHasVirtualized;
				Entry.bUISound = ActiveSound->bIsUISound;
				Entry.bMusic = ActiveSound->bIsMusic;

				if (Entry.AudioComponentID > 0)
				{
					Entry.AudioComponentName = ActiveSound->GetAudioComponentName();
				}

#if ENABLE_AUDIO_DEBUG
				const FName SoundName = FName(*Entry.SoundName);
				Entry.bMuteAudio = AudioDeviceManager->GetDebugger().IsMuteSoundCue(SoundName);
				Entry.bSoloAudio = AudioDeviceManager->GetDebugger().IsSoloSoundCue(SoundName);
#endif

				Entry.MaxDistance = ActiveSound->MaxDistance;
				Entry.bSpatialized = ActiveSound->bAllowSpatialization;
				Entry.bHasAttenuation = ActiveSound->bHasAttenuationSettings;
				Entry.AttenuationShape = ActiveSound->AttenuationSettings.AttenuationShape;
				Entry.DistanceModel = ActiveSound->AttenuationSettings.DistanceAlgorithm;
				Entry.AttenuationExtents = ActiveSound->AttenuationSettings.AttenuationShapeExtents;
				Entry.FalloffDistance = ActiveSound->AttenuationSettings.FalloffDistance;

				const int32 ListenerIndex = ActiveSound->GetClosestListenerIndex();
				if (Listeners.IsValidIndex(ListenerIndex))
				{
					Entry.Distance = static_cast<float>(FVector::Dist(Entry.Location, Listeners[ListenerIndex].Transform.GetLocation()));
				}
			}
		}

		FAudioThread::RunCommandOnGameThread([ManagerWeak, Entries = MoveTemp(Entries)] () mutable
		{
			UTBDebugAudioManager* const Manager = ManagerWeak.Get();
			if (!IsValid(Manager))
			{
				return;
			}

			Manager->bRequestPending = false;
			Manager->HandleSoundsUpdated(MoveTemp(Entries));
		});
	});
}

void UTBDebugAudioManager::HandleSoundsUpdated(TArray<FTBDebugSoundEntry>&& InPlayingSounds)
{
	const double CurrentTime = FPlatformTime::Seconds() - GStartTime;

	// If we haven't updated in a while, assume the sound stopped at the last update.
	constexpr double MaxUpdateGap = 1.0;
	const double StopTime = CurrentTime - LastUpdateTime > MaxUpdateGap ? LastUpdateTime : CurrentTime;
	LastUpdateTime = CurrentTime;

	TMap<uint32, int32> PlayingIndices;
	for (int32 i = 0; i < Sounds.Num(); ++i)
	{
		if (Sounds[i].bPlaying)
		{
			PlayingIndices.Add(Sounds[i].PlayOrder, i);
		}
	}

	for (FTBDebugSoundEntry& PlayingSound : InPlayingSounds)
	{
		int32 SoundIndex = INDEX_NONE;
		if (PlayingIndices.RemoveAndCopyValue(PlayingSound.PlayOrder, SoundIndex))
		{
			PlayingSound.StartTime = Sounds[SoundIndex].StartTime;
			Sounds[SoundIndex] = MoveTemp(PlayingSound);
		}
		else
		{
			PlayingSound.StartTime = CurrentTime - PlayingSound.PlaybackTime;
			Sounds.Add(MoveTemp(PlayingSound));
		}
	}

	// Anything left was playing during the last update, but has stopped since.
	for (const TPair<uint32, int32>& StoppedIndex : PlayingIndices)
	{
		FTBDebugSoundEntry& StoppedSound = Sounds[StoppedIndex.Value];
		StoppedSound.bPlaying = false;
		StoppedSound.bPaused = false;
		StoppedSound.EndTime = StopTime;
	}

	int32 NumStoppedSounds = 0;
	for (const FTBDebugSoundEntry& Sound : Sounds)
	{
		if (!Sound.bPlaying)
		{
			++NumStoppedSounds;
		}
	}

	// Remove the oldest stopped sounds first. Sounds that are still playing are always kept.
	int32 NumToRemove = NumStoppedSounds - FMath::Max(HistoryBufferLength, 0);
	if (NumToRemove > 0)
	{
		Sounds.RemoveAll([&NumToRemove] (const FTBDebugSoundEntry& Sound)
		{
			if (Sound.bPlaying || NumToRemove <= 0)
			{
				return false;
			}

			--NumToRemove;
			return true;
		});
	}
}

const TArray<FTBDebugSoundEntry>& UTBDebugAudioManager::GetSounds() const
{
	return Sounds;
}

const FTBDebugSoundEntry* UTBDebugAudioManager::FindSound(uint32 InPlayOrder) const
{
	return Sounds.FindByPredicate([InPlayOrder] (const FTBDebugSoundEntry& Sound)
	{
		return Sound.PlayOrder == InPlayOrder;
	});
}

void UTBDebugAudioManager::ClearHistory()
{
	Sounds.RemoveAll([] (const FTBDebugSoundEntry& Sound)
	{
		return !Sound.bPlaying;
	});
}

void UTBDebugAudioManager::SetSoundPaused(uint32 InPlayOrder, bool bPaused)
{
	RunOnActiveSound(GetWorld(), InPlayOrder, [bPaused] (FAudioDevice& AudioDevice, FActiveSound& ActiveSound)
	{
		ActiveSound.bIsPaused = bPaused;
	});
}

void UTBDebugAudioManager::StopSound(uint32 InPlayOrder)
{
	RunOnActiveSound(GetWorld(), InPlayOrder, [] (FAudioDevice& AudioDevice, FActiveSound& ActiveSound)
	{
		AudioDevice.AddSoundToStop(&ActiveSound);
	});
}

bool UTBDebugAudioManager::ReplaySound(const FTBDebugSoundEntry& InSound)
{
	const UWorld* const CurrentWorld = GetWorld();
	USoundBase* const Sound = InSound.SoundWeak.Get();
	if (!IsValid(CurrentWorld) || !IsValid(Sound))
	{
		return false;
	}

	const AActor* const OwningActor = Cast<AActor>(InSound.OwnerKey.ResolveObjectPtr());
	if (InSound.bHasLocation && InSound.bSpatialized)
	{
		UGameplayStatics::PlaySoundAtLocation(CurrentWorld, Sound, InSound.Location, InSound.Rotation, InSound.VolumeMultiplier, InSound.PitchMultiplier, 0.0f, nullptr, nullptr, OwningActor);
	}
	else
	{
		UGameplayStatics::PlaySound2D(CurrentWorld, Sound, InSound.VolumeMultiplier, InSound.PitchMultiplier, 0.0f, nullptr, OwningActor);
	}

	return true;
}

#if WITH_EDITOR
bool UTBDebugAudioManager::IsSoloAudio() const
{
	return SoloAudioManagerWeak == this;
}

void UTBDebugAudioManager::SetSoloAudio(bool bSolo)
{
	if (bSolo == IsSoloAudio())
	{
		return;
	}

	FAudioDeviceManager* const AudioDeviceManager = FAudioDeviceManager::Get();
	if (!AudioDeviceManager)
	{
		return;
	}

	const UWorld* const CurrentWorld = GetWorld();
	const FAudioDeviceHandle AudioDeviceHandle = IsValid(CurrentWorld) ? CurrentWorld->GetAudioDevice() : FAudioDeviceHandle();
	if (bSolo)
	{
		if (AudioDeviceHandle.IsValid())
		{
			SoloAudioManagerWeak = this;
			AudioDeviceManager->SetSoloDevice(AudioDeviceHandle.GetDeviceID());
		}

		return;
	}

	SoloAudioManagerWeak = nullptr;
	AudioDeviceManager->SetSoloDevice(static_cast<Audio::FDeviceId>(INDEX_NONE));

	// Clearing the solo leaves the other sessions muted, so set an active device to un-mute them.
	if (AudioDeviceHandle.IsValid())
	{
		AudioDeviceManager->SetActiveDevice(AudioDeviceHandle.GetDeviceID());
	}
}
#endif
