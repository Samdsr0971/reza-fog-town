#pragma once

#include "CoreMinimal.h"

class UAudioComponent;
class USoundWaveProcedural;
class UObject;

// Runtime WAV playback for the procedurally generated sounds in
// Content/Audio (see Content/Python/generate_audio.py). Files are parsed
// as PCM16 WAV and queued into USoundWaveProcedural, so no editor import
// step is needed. This is best-effort and untested in a real engine:
// if a file is missing or unparsable, playback silently does nothing.
class FFogTownAudio
{
public:
    // One-shot 2D sound, e.g. Play2D(WorldContext, TEXT("gunshot.wav"), 0.9f).
    static void Play2D(UObject* WorldContext, const TCHAR* FileName,
        float Volume = 1.0f, float Pitch = 1.0f);

    // Looping 2D sound; returns a component whose volume the caller drives.
    // Keep calling PumpLoop() on it so audio data keeps being queued.
    static UAudioComponent* StartLoop(UObject* WorldContext, const TCHAR* FileName,
        float Volume);
    static void PumpLoop(UAudioComponent* Component, const TCHAR* FileName);

    struct FCachedWave
    {
        TArray<uint8> PcmData; // raw PCM16 mono samples
        int32 SampleRate = 22050;
        float Duration = 0.0f;
        bool bLoaded = false;
        bool bFailed = false;
    };

private:
    static FCachedWave& GetWave(const TCHAR* FileName);
    static USoundWaveProcedural* MakeProcedural(UObject* Outer, const FCachedWave& Wave);
};
