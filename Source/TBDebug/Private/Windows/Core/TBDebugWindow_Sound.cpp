// Copyright Lewis Scrivens. All Rights Reserved.

#include "Windows/Core/TBDebugWindow_Sound.h"

#include <Components/AudioComponent.h>
#include <Kismet/GameplayStatics.h>
#include <Sound/SoundCue.h>
#include <Sound/SoundWave.h>

void UTBDebugWindow_Sound::DrawWindowContents()
{
	USoundBase* const Sound = GetTypedObject<USoundBase>();
	if (IsValid(Sound))
	{
		DrawPlaybackControls(Sound);
	}

	Super::DrawWindowContents();
}

void UTBDebugWindow_Sound::SetObject(UObject* InObject, bool bReadOnly)
{
	StopSound();

	Super::SetObject(InObject, bReadOnly);
}

void UTBDebugWindow_Sound::OnWindowRemoved()
{
	StopSound();

	Super::OnWindowRemoved();
}

void UTBDebugWindow_Sound::DrawPlaybackControls(USoundBase* InSound)
{
	const bool bPlaying = IsValid(AudioComponent) && AudioComponent->IsPlaying();
	const bool bPaused = bPlaying && AudioComponent->GetPlayState() == EAudioComponentPlayState::Paused;
	const bool bShowPause = bPlaying && !bPaused;
	if (ImGui::Button(bShowPause ? ICON_FA_PAUSE "###PlaySound" : ICON_FA_PLAY "###PlaySound", ImVec2(ImGui::GetFrameHeight(), 0.0f)))
	{
		if (bPlaying)
		{
			AudioComponent->SetPaused(!bPaused);
		}
		else
		{
			PlaySound(InSound);
		}
	}

	ImGui::HoveredTooltip("%s", bShowPause ? "Pause" : "Play");

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::MenuItem("Restart", nullptr, false, bPlaying))
		{
			PlaySound(InSound);
		}

		if (ImGui::MenuItem("Stop", nullptr, false, bPlaying))
		{
			StopSound();
		}

		ImGui::EndPopup();
	}

	ImGui::SameLine();
	ImGui::Checkbox("Loop", &bLoop);
	ImGui::HoveredTooltip("Play the sound again each time it finishes.");

	ImGui::SameLine();

	// Use empty text when nothing is playing, otherwise the bar would show a percentage.
	const USoundWave* const Wave = PlaybackWave.Get();
	const char* const ProgressText = bPlaying && IsValid(Wave) ? ImGui::FormatTemp("%.1fs / %.1fs", PlaybackPercent * Wave->Duration, Wave->Duration) : "";
	ImGui::ProgressBar(bPlaying ? PlaybackPercent : 0.0f, ImVec2(-FLT_MIN, 0.0f), ProgressText);
}

void UTBDebugWindow_Sound::PlaySound(USoundBase* InSound)
{
	StopSound();

	const UWorld* const CurrentWorld = GetWorld();
	if (!IsValid(CurrentWorld) || !IsValid(InSound))
	{
		return;
	}

	// Don't auto-destroy this, so that we can play it again when looping.
	AudioComponent = UGameplayStatics::CreateSound2D(CurrentWorld, InSound, 1.0f, 1.0f, 0.0f, nullptr, false, false);
	if (!IsValid(AudioComponent))
	{
		return;
	}

	// This needs to be bound before the sound plays, otherwise the engine doesn't report any progress.
	AudioComponent->OnAudioPlaybackPercentNative.AddUObject(this, &ThisClass::HandleAudioPlaybackPercent);
	AudioComponent->OnAudioFinishedNative.AddUObject(this, &ThisClass::HandleAudioFinished);
	AudioComponent->Play();
}

void UTBDebugWindow_Sound::StopSound()
{
	UAudioComponent* const PlayingComponent = AudioComponent;
	AudioComponent = nullptr;
	PlaybackWave = nullptr;
	PlaybackPercent = 0.0f;

	if (IsValid(PlayingComponent))
	{
		PlayingComponent->OnAudioPlaybackPercentNative.RemoveAll(this);
		PlayingComponent->OnAudioFinishedNative.RemoveAll(this);
		PlayingComponent->Stop();
		PlayingComponent->DestroyComponent();
	}
}

void UTBDebugWindow_Sound::HandleAudioFinished(UAudioComponent* InAudioComponent)
{
	if (!IsValid(AudioComponent) || InAudioComponent != AudioComponent)
	{
		return;
	}

	if (bLoop)
	{
		PlaybackWave = nullptr;
		PlaybackPercent = 0.0f;
		AudioComponent->Play();
	}
	else
	{
		StopSound();
	}
}

void UTBDebugWindow_Sound::HandleAudioPlaybackPercent(const UAudioComponent* InAudioComponent, const USoundWave* InSoundWave, float InPlaybackPercent)
{
	if (InAudioComponent != AudioComponent.Get() || !IsValid(InSoundWave))
	{
		return;
	}

	// A cue can play several waves at once, so follow the longest one until it stops.
	constexpr double FollowedWaveTimeout = 0.25;

	const double CurrentTime = FPlatformTime::Seconds();
	const USoundWave* const FollowedWave = PlaybackWave.Get();
	if (InSoundWave != FollowedWave)
	{
		const bool bFollowedWavePlaying = IsValid(FollowedWave) && CurrentTime - PlaybackReportTime < FollowedWaveTimeout;
		if (bFollowedWavePlaying && InSoundWave->Duration <= FollowedWave->Duration)
		{
			return;
		}

		PlaybackWave = InSoundWave;
		PlaybackReportTime = CurrentTime;
		PlaybackPercent = 0.0f;
		FirstPlaybackPercent = InPlaybackPercent;
		return;
	}

	PlaybackReportTime = CurrentTime;

	// Ignore this until the new sound has loaded, as the engine reports the progress of the previous one until then.
	if (FirstPlaybackPercent.IsSet() && InPlaybackPercent == FirstPlaybackPercent.GetValue())
	{
		return;
	}

	FirstPlaybackPercent.Reset();
	PlaybackPercent = FMath::Clamp(InPlaybackPercent, 0.0f, 1.0f);
}

UClass* UTBDebugWindow_SoundWave::GetObjectClassType() const
{
	return USoundWave::StaticClass();
}

UClass* UTBDebugWindow_SoundCue::GetObjectClassType() const
{
	return USoundCue::StaticClass();
}
