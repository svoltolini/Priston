#include "MarketSquare.h"
#include "PristonClimate.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"

void AMarketSquare::StartAmbience()
{
    if (!GetWorld()->AllowAudioPlayback() || AmbienceVolume<=0) return;
    constexpr int Rate=24000, Period=19;
    FRandomStream R(Seed);
    float Rustle=0, WaterNoise=0;
    Samples.SetNumUninitialized(Rate*Period);
    // Wind in the plane trees, running water and two answering birds.
    for (int I=0; I<Samples.Num(); ++I)
    {
        float T=I/float(Rate);
        float Noise=R.FRandRange(-1.f,1.f);
        Rustle += (Noise-Rustle)*.034f;
        WaterNoise += (Noise-WaterNoise)*.39f;
        float A=Rustle*(.27f+.09f*FMath::Sin(T*1.3f)) + .05f*(WaterNoise-Rustle);
        for (float Start : {2.f,2.24f,2.62f,7.6f,7.88f,14.1f,14.32f,14.68f})
        {
            float Time=T-Start;
            if (Time>=0 && Time<.16f)
            {
                float Envelope=FMath::Sin(UE_PI*Time/.16f);
                float Note=(Start>7 && Start<8) ? 1720 : 2180;
                A+=.037f*Envelope*Envelope*FMath::Sin(2*UE_PI*Time*(Note+120*FMath::Sin(Time*20)));
            }
        }
        Samples[I]=int16(A*30000.f*FMath::Clamp(FMath::Min(T,Period-T)*5.f,0.f,1.f));
    }
    Air=NewObject<USoundWaveProcedural>(this);
    Air->SetSampleRate(Rate);
    Air->NumChannels=1;
    Air->Duration=INDEFINITELY_LOOPING_DURATION;
    Air->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
    auto* Ambience=NewObject<UAudioComponent>(this,NAME_None,RF_Transient);
    Ambience->SetupAttachment(GetRootComponent());
    Ambience->bAutoActivate=false;
    Ambience->bAllowSpatialization=false;
    Ambience->RegisterComponent();
    Ambience->SetSound(Air);
    Ambience->SetVolumeMultiplier(AmbienceVolume);
    Ambience->Play();
    BirdsAudio=Ambience;

    // A separate continuous layer of filtered noise and sparse, damped
    // impacts. Stream it even while muted so a shower can fade in smoothly.
    RainSamples.SetNumUninitialized(Samples.Num());
    float Fast=0, Slow=0, Last=0, Drop=0;
    for (int I=0;I<RainSamples.Num();++I)
    {
        const float Noise=R.FRandRange(-1.f,1.f);
        Fast+=(Noise-Fast)*.40f;
        Slow+=(Noise-Slow)*.04f;
        if (R.FRand()<.0024f) Drop=R.FRandRange(.16f,.58f);
        Drop*=.989f;
        Last+=(Noise-Last)*.17f;
        RainSamples[I]=int16(25500*FMath::Clamp(.26f*Last+.13f*(Fast-Slow)+Drop*(Fast-Last),-.96f,.96f));
    }
    Downpour=NewObject<USoundWaveProcedural>(this);
    Downpour->SetSampleRate(Rate);
    Downpour->NumChannels=1;
    Downpour->Duration=INDEFINITELY_LOOPING_DURATION;
    Downpour->QueueAudio(reinterpret_cast<const uint8*>(RainSamples.GetData()),RainSamples.Num()*sizeof(int16));
    auto* Shower=NewObject<UAudioComponent>(this,NAME_None,RF_Transient);
    Shower->SetupAttachment(GetRootComponent());
    Shower->bAutoActivate=false;
    Shower->bAllowSpatialization=false;
    Shower->RegisterComponent();
    Shower->SetSound(Downpour);
    RainAudio=Shower;
    MixAmbience();
    Shower->Play();
}

void AMarketSquare::MixAmbience()
{
    if (!Downpour || !RainAudio.IsValid() || !BirdsAudio.IsValid()) return;
    if (Downpour->GetAvailableAudioByteCount()<48000)
        Downpour->QueueAudio(reinterpret_cast<const uint8*>(RainSamples.GetData()),RainSamples.Num()*sizeof(int16));
    const auto* PC=GetWorld()->GetFirstPlayerController();
    const bool Sheltered=PC && PC->GetPawn() && InsidePottery(PC->GetPawn()->GetActorLocation());
    const float Quiet = 1.f-.46f*Calendar->Weights.A-.25f*Calendar->Snow;
    BirdsAudio->SetVolumeMultiplier(AmbienceVolume*Quiet*(1-.76f*Rain)*(.86f+.24f*Wind));
    RainAudio->SetVolumeMultiplier(FMath::Max(.0002f,AmbienceVolume*Rain*RainVolume*(Sheltered?.30f:1.f)));
}
