#include "MarketSquare.h"
#include "MarketPlay.h"
#include "PristonClimate.h"
#include "SunwellSound.h"
#include "TownFigure.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"

#if !UE_BUILD_SHIPPING
double AMarketSquare::StreamSeconds() const
{
    return Air ? double(FramesQueued-Air->GetAvailableAudioByteCount()/4)/FSunwellSound::Rate : 0.;
}
#endif

void AMarketSquare::StartAmbience()
{
    if (!GetWorld()->AllowAudioPlayback() || AmbienceVolume<=0) return;
    Air=NewObject<USoundWaveProcedural>(this);
    Air->SetSampleRate(FSunwellSound::Rate);
    Air->NumChannels=2;
    Air->Duration=INDEFINITELY_LOOPING_DURATION;
    Soundscape=MakeShared<FSunwellSound>(Seed+FMath::FloorToInt(Calendar->Hour*3600));
    auto* Sound=NewObject<UAudioComponent>(this,NAME_None,RF_Transient);
    Sound->SetupAttachment(GetRootComponent());
    Sound->bAutoActivate=false;
    Sound->bAllowSpatialization=false;
    Sound->RegisterComponent();
    Sound->SetSound(Air);
    Sound->SetVolumeMultiplier(AmbienceVolume);
    MixAmbience();
    Sound->Play();
}

void AMarketSquare::MixAmbience()
{
    if(!Air || !Soundscape) return;
    const int Hour=FMath::FloorToInt(Calendar->Hour);
    if(LastChime!=INDEX_NONE && Hour!=LastChime && Hour>=7 && Hour<=21 &&
       WeatherTime-ChimeTime>38.f)
    {
        Soundscape->Chime();
        ChimeTime=WeatherTime;
    }
    LastChime=Hour;
    // Keep 120–150 ms queued. The procedural wave consumes interleaved
    // stereo bytes and never reads the controller from its render thread.
    constexpr int Block=FSunwellSound::Rate/40;
    const int Missing=FSunwellSound::Rate*4*12/100-Air->GetAvailableAudioByteCount();
    if(Missing<=0) return;
    const auto* PC=GetWorld()->GetFirstPlayerController();
    const auto* Player=PC ? Cast<ATraveler>(PC->GetPawn()):nullptr;
    const FVector Place=Player ? Player->GetActorLocation() : FVector::ZeroVector;
    FSunwellMix Mix=FSunwellMix::At(GetActorTransform().InverseTransformPosition(Place),
        Player ? Player->Heading():0,*Calendar,RainVolume,TwilightLights.Fire,ActiveRoom,InsidePottery(Place));
    Mix.SetMusicLevel(bMusicEnabled ? MusicVolume : 0.f);
    if(const auto* Local=Cast<AMarketController>(PC); Local && Local->ReadingAloud())
    {
        // Duck the scene under the voice with the same sample-clock fades.
        for(int I=0;I<FSunwellMix::Count;++I)
        {
            const float Gain=I==FSunwellMix::Bell?.8f:I==FSunwellMix::Music?.48f:.58f;
            Mix.Left[I]*=Gain;
            Mix.Right[I]*=Gain;
        }
    }
    const int Frames=Block*FMath::DivideAndRoundUp(Missing,4*Block);
    Samples.SetNumUninitialized(2*Frames,EAllowShrinking::No);
    Soundscape->Render(Mix,Samples.GetData(),Frames);
    FramesQueued+=Frames;
    Air->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Frames*4);
}
