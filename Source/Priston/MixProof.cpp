#include "MarketSquare.h"
#if !UE_BUILD_SHIPPING
#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "SunwellCast.h"
#include "Engine/GameInstance.h"
#include "PristonAudio.h"
#include "Engine/World.h"
#include "ISubmixBufferListener.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// Optional local QA tap at the engine's main submix, including dialogue.
// One producer publishes only completed blocks. No allocation or IO in callback.
class FPristonMixProof final : public ISubmixBufferListener
{
public:
    TArray<float> Data;
    TWeakObjectPtr<UAudioComponent> Line;
    bool Exercise=false,Primed=false;
    int Stage=0,Next=48000;
    TUniquePtr<FArchive> Film;
    int32 LastShot=0;
    void Shot(int32 Width,int32 Height,const TArray<FColor>& Screen)
    {
        if(!Film || Screen.Num()!=Width*Height || !Written.Load()) return;
        const int32 Stamp=Written.Load()/Channels;
        Film->Serialize(const_cast<FColor*>(Screen.GetData()),int64(Screen.Num())*sizeof(FColor));
        UE_LOG(LogTemp,Display,TEXT("MIX_SHOT stamp=%d size=%dx%d game=%llu"),Stamp,Width,Height,(unsigned long long)GFrameCounter);
    }
    int32 Rate=0,Channels=0;
    TAtomic<int32> Written{0},Overflow{0};
    virtual void OnNewSubmixBuffer(const USoundSubmix*,float* Buffer,int32 Count,int32 Width,
        const int32 Hz,double) override
    {
        const int32 Pos=Written.Load();
        if(Pos==0) { Rate=Hz; Channels=Width; }
        if(Pos+Count>Data.Num() || Hz!=Rate || Width!=Channels) { ++Overflow; return; }
        FMemory::Memcpy(Data.GetData()+Pos,Buffer,Count*sizeof(float));
        Written.Store(Pos+Count);
    }
};

void AMarketSquare::StartMixProof()
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("MixProof"))) return;
    if(auto* Device=GetWorld()->GetAudioDeviceRaw())
    {
        MixProof=MakeShared<FPristonMixProof,ESPMode::ThreadSafe>();
        MixProof->Exercise=FParse::Param(FCommandLine::Get(),TEXT("MixExercise"));
        if(FParse::Param(FCommandLine::Get(),TEXT("MixFilm")) && !FParse::Param(FCommandLine::Get(),TEXT("MarketShots")))
        {
            const auto Path=FPaths::ProjectSavedDir()/(bVale?TEXT("MixVale.bgra"):TEXT("MixCity.bgra"));
            MixProof->Film.Reset(IFileManager::Get().CreateFileWriter(*Path));
            if(MixProof->Film) UGameViewportClient::OnScreenshotCaptured().AddRaw(MixProof.Get(),&FPristonMixProof::Shot);
        }
        MixProof->Data.SetNumUninitialized(48000*2*240);
        Device->RegisterSubmixBufferListener(MixProof.ToSharedRef(),Device->GetMainSubmixObject());
        UE_LOG(LogTemp,Display,TEXT("MIX_START scene=%.2f music=%.2f rain=%.2f path=%s"),
            AmbienceVolume,MusicVolume,RainVolume,*FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()));
    }
}

int32 AMarketSquare::ProofFrame() const
{
    if(!MixProof) return -1;
    const int32 N=MixProof->Written.Load();
    return N ? N/MixProof->Channels : 0;
}

// A real-time packaged pass. The clock is main-submix frames, not tick count.
// Uses a disposable test settings file even outside the normal tour.
void AMarketSquare::CheckMix()
{
    auto& Q=*MixProof;
    const int32 Frame=ProofFrame();
    if(Q.Film && Frame-Q.LastShot>=Q.Rate/40 && Frame<Q.Rate*90 && !FScreenshotRequest::IsScreenshotRequested())
    {
        Q.LastShot=Frame;
        FScreenshotRequest::RequestScreenshot(false);
    }
    if(!Q.Exercise || Frame<Q.Next) return;
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!PC || !PC->GetPawn()) return;
    auto& A=*GetGameInstance()->GetSubsystem<UPristonAudio>();
    auto Fail=[&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Error,TEXT("MIX_EXERCISE FAIL step=%d reason=%s"),Q.Stage,Reason);
        Q.Exercise=false;
        FPlatformMisc::RequestExitWithStatus(false,1);
    };
    auto Key=[&](EInputEvent Event)
    {
        PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
            FInputDeviceId::CreateFromInternalId(0),EKeys::M,Event,Event==IE_Pressed?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    if(Q.Stage==0)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("AudioReload")))
        {
            if(!A.ReducedDynamics) { Fail(TEXT("missing dynamics setting")); return; }
            for(int I=0;I<A.Count;++I)
                if(FMath::Abs(A.GetLevel(I)-.1f*(I+1))>.001f) { Fail(TEXT("reload")); return; }
            UE_LOG(LogTemp,Display,TEXT("MIX_RELOAD PASS all seven faders and reduced dynamics"));
        }
        A.ResetLevels();
        A.SetLevel(A.Music,.6f);
        Key(IE_Pressed);
    }
    else if(Q.Stage<=3)
    {
        if(MusicEnabled()!=(Q.Stage==3) || !FMath::IsNearlyEqual(A.GetLevel(A.Music),.6f))
        { Fail(TEXT("music toggle")); return; }
        Key(Q.Stage==2?IE_Pressed:IE_Released);
        if(Q.Stage==3) for(int I=1;I<A.Count;++I) A.SetLevel(I,0);
    }
    else if(Q.Stage<25)
    {
        const int Bus=(Q.Stage-4)/3,Level=(Q.Stage-4)%3;
        // Measure steady-state gain independently of the fader's short de-click ramp.
        if(!Q.Primed)
        {
            if(Q.Line.IsValid()) Q.Line->Stop();
            if(!Level && Bus>1) A.SetLevel(Bus-1,0);
            if(Bus==0) A.SetLevel(A.Interface,1);
            if(Bus==1 && !Level) A.SetLevel(A.Interface,0);
            A.SetLevel(Bus,Level*.5f);
            Q.Next=Frame+Q.Rate/4;
            Q.Primed=true;
            return;
        }
        Q.Primed=false;
        if(Bus==A.Dialogue)
        {
            auto* Wave=SunwellCast::Voice(SunwellCast::At(0),false);
            if(!Wave) { Fail(TEXT("Mira")); return; }
            if(Level) Q.Line=UGameplayStatics::SpawnSound2D(this,Wave,.34f*A.VoiceLevel());
        }
        if(Bus==A.Master || Bus==A.Interface) A.UI(TEXT("Confirm"));
        if(Bus==A.Effects) A.Effect(EPristonCue::Forge);
        if(Bus==A.Footsteps) A.Send({EPristonCue::Step,0,-.77f});
        UE_LOG(LogTemp,Display,TEXT("MIX_TEST bus=%d level=%d frame=%d rate=%d"),Bus,Level,ProofFrame(),Q.Rate);
    }
    else if(Q.Stage<37)
    {
        const int Side=Q.Stage%2?1:-1;
        if(Q.Stage==25) { A.SetLevel(A.Interface,0); A.SetLevel(A.Footsteps,1); }
        A.Send({EPristonCue::Step,0,.81f*Side,1,Side>0});
        UE_LOG(LogTemp,Display,TEXT("MIX_PLANT side=%d frame=%d rate=%d"),Side,ProofFrame(),Q.Rate);
    }
    else
    {
        A.ResetLevels();
        for(int I=0;I<A.Count;++I) if(A.GetLevel(I)!=1) { Fail(TEXT("reset")); return; }
        if(!FParse::Param(FCommandLine::Get(),TEXT("AudioReload")))
        {
            for(int I=0;I<A.Count;++I) A.SetLevel(I,.1f*(I+1));
            A.SetReducedDynamics(true);
        }
        if(!A.Saved) { Fail(TEXT("save")); return; }
        UE_LOG(LogTemp,Display,TEXT("MIX_EXERCISE PASS stages=%d"),Q.Stage);
        Q.Exercise=false;
        FPlatformMisc::RequestExit(false);
    }
    Q.Next=Frame+int32(Q.Rate*(Q.Stage<4?.31:Q.Stage<25?1.27:.43));
    ++Q.Stage;
}

void AMarketSquare::EndPlay(const EEndPlayReason::Type Reason)
{
    GetGameInstance()->GetSubsystem<UPristonAudio>()->Report();
    if(MixProof)
    {
        if(MixProof->Film)
        {
            UGameViewportClient::OnScreenshotCaptured().RemoveAll(MixProof.Get());
            MixProof->Film.Reset();
        }
        if(auto* Device=GetWorld()->GetAudioDeviceRaw())
            Device->UnregisterSubmixBufferListener(MixProof.ToSharedRef(),Device->GetMainSubmixObject());
        const int32 N=MixProof->Written.Load();
        if(N)
        {
            static int32 Take=0;
            const FString Name=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Mix-%02d-%s.f32"),Take++,bVale?TEXT("Vale"):TEXT("City"));
            const bool Saved=FFileHelper::SaveArrayToFile(TArrayView<const uint8>(
                reinterpret_cast<const uint8*>(MixProof->Data.GetData()),N*sizeof(float)),*Name);
            UE_LOG(LogTemp,Display,TEXT("MIX_END file=%s hz=%d channels=%d frames=%d overflow=%d saved=%d"),
                *Name,MixProof->Rate,MixProof->Channels,N/MixProof->Channels,MixProof->Overflow.Load(),Saved);
        }
        MixProof.Reset();
    }
    Super::EndPlay(Reason);
}
#endif
