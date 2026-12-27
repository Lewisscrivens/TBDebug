// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include <Engine/Attenuation.h>
#include <UObject/Object.h>
#include <UObject/ObjectKey.h>

#include "TBDebugAudioManager.generated.h"

class USoundBase;

/// @brief A sound on the world's audio device, copied from the audio thread while it plays and kept once it stops.
struct FTBDebugSoundEntry
{
	FString SoundName = "";
	FString SoundPath = "";
	FString SoundClassName = "";
	FString OwnerName = "";
	FString AudioComponentName = "";

	TWeakObjectPtr<USoundBase> SoundWeak = nullptr;

	/// Finds the actor that owns the sound while it still exists.
	FObjectKey OwnerKey;

	/// Zero when the sound was played without an audio component.
	uint64 AudioComponentID = 0;

	/// Order the sound started playing in, unique to each sound that is played.
	uint32 PlayOrder = 0;

	FVector Location = FVector::ZeroVector;
	FRotator Rotation = FRotator::ZeroRotator;

	/// Volume after every gain stage of the sound.
	float Volume = 0.0f;

	/// Volume the sound was played with.
	float VolumeMultiplier = 1.0f;

	/// Pitch the sound was played with.
	float PitchMultiplier = 1.0f;

	float Priority = 0.0f;
	float PlaybackTime = 0.0f;

	/// Time the sound started, in seconds since the engine started.
	double StartTime = 0.0;

	/// Time the sound was found to have stopped, in seconds since the engine started.
	double EndTime = 0.0;

	/// Distance to the closest listener.
	float Distance = 0.0f;

	/// Furthest distance the sound can be heard from.
	float MaxDistance = 0.0f;

	TEnumAsByte<EAttenuationShape::Type> AttenuationShape = EAttenuationShape::Sphere;
	EAttenuationDistanceModel DistanceModel = EAttenuationDistanceModel::Linear;

	/// Size of the attenuation shape, for a sphere X is the radius.
	FVector AttenuationExtents = FVector::ZeroVector;

	/// Distance past the attenuation shape that the sound fades out over.
	float FalloffDistance = 0.0f;

	int32 NumWaveInstances = 0;

	/// False once the sound has stopped and is only kept as history.
	bool bPlaying = true;
	bool bPaused = false;

	bool bHasLocation = false;
	bool bSpatialized = false;
	bool bHasAttenuation = false;

	bool bLooping = false;
	bool bVirtualized = false;
	bool bUISound = false;
	bool bMusic = false;

	/// True when the sound's name is muted or soloed in the engine's audio debugger.
	bool bMuteAudio = false;
	bool bSoloAudio = false;
};

/// @brief Records the sounds played on the world's audio device, so they can be cached for debugging.
UCLASS(Config = "TBDebugUser")
class TBDEBUG_API UTBDebugAudioManager : public UObject
{
	GENERATED_BODY()

	friend class UTBDebugSubsystem;

public:

	/// @brief Ask the audio thread for the sounds playing now, at most once every update interval.
	/// @note Ran every tick while bAlwaysRecordHistory is set, otherwise the audio window calls it while it is drawn.
	void UpdateSounds();

	/// @brief Get the playing sounds and the stopped sounds kept as history, oldest first.
	const TArray<FTBDebugSoundEntry>& GetSounds() const;

	/// @brief Find a playing or stopped sound by its play order.
	/// @returns Null if the sound was never recorded or has left the history.
	const FTBDebugSoundEntry* FindSound(uint32 InPlayOrder) const;

	/// @brief Forget every stopped sound.
	void ClearHistory();

	/// @brief Pause or resume a playing sound.
	void SetSoundPaused(uint32 InPlayOrder, bool bPaused);

	/// @brief Stop a playing sound.
	void StopSound(uint32 InPlayOrder);

	/// @brief Play a recorded sound again with the volume, pitch and transform it was played with.
	/// @returns False if the sound asset is no longer loaded.
	bool ReplaySound(const FTBDebugSoundEntry& InSound);

#if WITH_EDITOR
	/// @brief Returns true if this play session is the only one whose audio is played, false otherwise.
	bool IsSoloAudio() const;

	/// @brief Play only this PIE sessions audio, or go back to playing the focused session's audio.
	void SetSoloAudio(bool bSolo);
#endif

	/// Number of stopped sounds the history keeps.
	UPROPERTY(Config)
	int32 HistoryBufferLength = 2048;

	/// If true, sounds are recorded while no audio window is open.
	UPROPERTY(Config)
	bool bAlwaysRecordHistory = true;

private:

	/// @brief Read the config and start recording.
	void Initialize();

	/// @brief Record the playing sounds while the history is always recorded.
	void Tick(float DeltaSeconds);

	/// @brief Undo what would otherwise outlive the play session.
	void HandleShutdown();

	/// @brief Update the recorded sounds from the sounds the audio thread found playing.
	void HandleSoundsUpdated(TArray<FTBDebugSoundEntry>&& InPlayingSounds);

	TArray<FTBDebugSoundEntry> Sounds;

	/// Time we last asked the audio thread for the playing sounds, in seconds since the engine started.
	double LastRequestTime = 0.0;

	/// Time the audio thread last gave us the playing sounds, in seconds since the engine started.
	double LastUpdateTime = 0.0;

	/// True while waiting for the audio thread, so that we only send one request at a time.
	bool bRequestPending = false;
};
