// Copyright Lewis Scrivens. All Rights Reserved.

#pragma once

#include "Windows/Core/TBDebugWindow_Object.h"

#include "TBDebugWindow_Sound.generated.h"

class UAudioComponent;
class USoundBase;
class USoundWave;

/// @brief Base object window for sounds, which adds controls to play the sound in 2D.
UCLASS(Abstract)
class TBDEBUG_API UTBDebugWindow_Sound : public UTBDebugWindow_Object
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow Override
	virtual void DrawWindowContents() override;
	/// End UTBDebugWindow Override

	/// Begin UTBDebugWindow_Object Override
	virtual void SetObject(UObject* InObject, bool bReadOnly = false) override;
	/// End UTBDebugWindow_Object Override

protected:

	/// Begin UTBDebugWindow Override
	virtual void OnWindowRemoved() override;
	/// End UTBDebugWindow Override

	/// @brief Draw the play or pause button, the loop checkbox and the progress bar on one line.
	void DrawPlaybackControls(USoundBase* InSound);

	/// @brief Play the sound in 2D from its start.
	void PlaySound(USoundBase* InSound);

	/// @brief Stop the sound if it is playing.
	void StopSound();

	/// @brief Called when the sound finishes, plays it again if it is set to loop.
	void HandleAudioFinished(UAudioComponent* InAudioComponent);

	/// @brief Called as the sound plays, keeps the progress the progress bar shows.
	void HandleAudioPlaybackPercent(const UAudioComponent* InAudioComponent, const USoundWave* InSoundWave, float InPlaybackPercent);

	/// Component playing the sound, null when nothing is playing.
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> AudioComponent = nullptr;

	/// Play the sound again each time it finishes.
	bool bLoop = false;

	/// Wave the progress bar follows, as a cue can play several at once.
	TWeakObjectPtr<const USoundWave> PlaybackWave = nullptr;

	/// How far through the followed wave the sound is, from zero to one.
	float PlaybackPercent = 0.0f;

	/// First progress reported by the followed wave. Unset once the progress has changed.
	TOptional<float> FirstPlaybackPercent;

	/// Time the followed wave last reported its progress.
	double PlaybackReportTime = 0.0;
};

/// @brief Object window for sound waves.
UCLASS()
class TBDEBUG_API UTBDebugWindow_SoundWave : public UTBDebugWindow_Sound
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow_Object Override
	virtual UClass* GetObjectClassType() const override;
	/// End UTBDebugWindow_Object Override
};

/// @brief Object window for sound cues.
UCLASS()
class TBDEBUG_API UTBDebugWindow_SoundCue : public UTBDebugWindow_Sound
{
	GENERATED_BODY()

public:

	/// Begin UTBDebugWindow_Object Override
	virtual UClass* GetObjectClassType() const override;
	/// End UTBDebugWindow_Object Override
};
