#include "FogTownAudio.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
    TMap<FString, FFogTownAudio::FCachedWave> WaveCache;

    uint16 ReadU16(const TArray<uint8>& Data, int32 Offset)
    {
        return static_cast<uint16>(Data[Offset] | (Data[Offset + 1] << 8));
    }

    uint32 ReadU32(const TArray<uint8>& Data, int32 Offset)
    {
        return static_cast<uint32>(Data[Offset]) |
            (static_cast<uint32>(Data[Offset + 1]) << 8) |
            (static_cast<uint32>(Data[Offset + 2]) << 16) |
            (static_cast<uint32>(Data[Offset + 3]) << 24);
    }

    // Minimal RIFF/WAVE parser: PCM16, mono or stereo (stereo is downmixed
    // by keeping the left channel pairs as-is is wrong, so we only accept
    // the mono files this project ships; anything else fails quietly).
    bool ParseWav(const TArray<uint8>& File, FFogTownAudio::FCachedWave& Out)
    {
        if (File.Num() < 44) { return false; }
        if (FMemory::Memcmp(File.GetData(), "RIFF", 4) != 0 ||
            FMemory::Memcmp(File.GetData() + 8, "WAVE", 4) != 0)
        {
            return false;
        }
        int32 Offset = 12;
        int32 Channels = 0;
        int32 BitsPerSample = 0;
        int32 SampleRate = 0;
        while (Offset + 8 <= File.Num())
        {
            const uint32 ChunkSize = ReadU32(File, Offset + 4);
            const int32 ChunkData = Offset + 8;
            if (ChunkData + static_cast<int32>(ChunkSize) > File.Num()) { return false; }
            if (FMemory::Memcmp(File.GetData() + Offset, "fmt ", 4) == 0 && ChunkSize >= 16)
            {
                const uint16 Format = ReadU16(File, ChunkData);
                Channels = ReadU16(File, ChunkData + 2);
                SampleRate = static_cast<int32>(ReadU32(File, ChunkData + 4));
                BitsPerSample = ReadU16(File, ChunkData + 14);
                if (Format != 1 || Channels != 1 || BitsPerSample != 16) { return false; }
            }
            else if (FMemory::Memcmp(File.GetData() + Offset, "data", 4) == 0)
            {
                Out.PcmData.Append(File.GetData() + ChunkData, static_cast<int32>(ChunkSize));
            }
            Offset = ChunkData + static_cast<int32>(ChunkSize) + (ChunkSize & 1);
        }
        if (SampleRate <= 0 || Out.PcmData.Num() == 0) { return false; }
        Out.SampleRate = SampleRate;
        Out.Duration = static_cast<float>(Out.PcmData.Num() / 2) / SampleRate;
        return true;
    }
}

FFogTownAudio::FCachedWave& FFogTownAudio::GetWave(const TCHAR* FileName)
{
    FCachedWave& Wave = WaveCache.FindOrAdd(FString(FileName));
    if (!Wave.bLoaded && !Wave.bFailed)
    {
        const FString Path = FPaths::ProjectContentDir() / TEXT("Audio") / FileName;
        TArray<uint8> File;
        if (FFileHelper::LoadFileToArray(File, *Path) && ParseWav(File, Wave))
        {
            Wave.bLoaded = true;
        }
        else
        {
            Wave.bFailed = true; // stay silent rather than spam errors
        }
    }
    return Wave;
}

USoundWaveProcedural* FFogTownAudio::MakeProcedural(UObject* Outer, const FCachedWave& Wave)
{
    USoundWaveProcedural* Sound = NewObject<USoundWaveProcedural>(Outer);
    if (!Sound) { return nullptr; }
    Sound->SetSampleRate(Wave.SampleRate);
    Sound->NumChannels = 1;
    Sound->Duration = Wave.Duration;
    Sound->QueueAudio(Wave.PcmData.GetData(), Wave.PcmData.Num());
    return Sound;
}

void FFogTownAudio::Play2D(UObject* WorldContext, const TCHAR* FileName,
    float Volume, float Pitch)
{
    if (!WorldContext) { return; }
    FCachedWave& Wave = GetWave(FileName);
    if (!Wave.bLoaded) { return; }
    if (USoundWaveProcedural* Sound = MakeProcedural(WorldContext, Wave))
    {
        UGameplayStatics::PlaySound2D(WorldContext, Sound, Volume, Pitch);
    }
}

UAudioComponent* FFogTownAudio::StartLoop(UObject* WorldContext,
    const TCHAR* FileName, float Volume)
{
    if (!WorldContext) { return nullptr; }
    FCachedWave& Wave = GetWave(FileName);
    if (!Wave.bLoaded) { return nullptr; }
    USoundWaveProcedural* Sound = MakeProcedural(WorldContext, Wave);
    if (!Sound) { return nullptr; }
    UAudioComponent* Component = UGameplayStatics::SpawnSound2D(
        WorldContext, Sound, Volume, 1.0f, 0.0f, nullptr, false, false);
    return Component;
}

void FFogTownAudio::PumpLoop(UAudioComponent* Component, const TCHAR* FileName)
{
    if (!Component || !Component->IsPlaying()) { return; }
    FCachedWave& Wave = GetWave(FileName);
    if (!Wave.bLoaded) { return; }
    if (USoundWaveProcedural* Sound =
            Cast<USoundWaveProcedural>(Component->GetSound()))
    {
        // Re-queue the whole loop before the queued data runs dry.
        if (Sound->GetAvailableAudioByteCount() < Wave.PcmData.Num() / 2)
        {
            Sound->QueueAudio(Wave.PcmData.GetData(), Wave.PcmData.Num());
        }
    }
}
