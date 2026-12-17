#include "PristonAudio.h"
#include "PristonPerf.h"
#include "SunwellSound.h"
#include "Engine/GameInstance.h"
#if !UE_BUILD_SHIPPING
#include "MarketSquare.h"
#endif
#include "Sound/SoundGenerator.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"

// Bounded mailbox. The renderer skips a state update if the producer happens
// to be writing, continuing the previous scene without ever waiting.
struct FPristonPipe
{
    explicit FPristonPipe(int32 Seed,bool Menu,bool HasOutput):Renderer(Seed),bMenu(Menu),bOutput(HasOutput) {}
    FCriticalSection Guard;
    FSunwellSound Renderer;
    const bool bMenu,bOutput;
    FSunwellMix Pending,Current;
    static constexpr int Capacity=128;
    FPristonEvent Events[Capacity]{};
    int Actors[Capacity]{};
    uint64 BatchFrame=0;
    int First=0,Silent=0,Combined=0,Bypassed=0;
    int Num=0,Issued=0,Dropped=0,Culled=0,HighWater=0;
    TAtomic<int64> Frames{0};
    TAtomic<int32> Peak{0},Stolen{0},Missed{0},Grouped{0},Read{0},PeakTime{0},MaxBlock{0};
    TAtomic<int64> Micros{0};
    // Only combine repeats of the same gesture from the same actor within
    // one game frame and one unread buffer. A launch, impact or foot plant
    // always keeps its own entry, even if the target is unchanged.
    void Push(FPristonEvent Event,int Actor=INDEX_NONE)
    {
        if(!bOutput) { ++Bypassed; return; }
        if(Event.Gain<=0) { ++Silent; return; }
        FScopeLock Lock(&Guard);
        if(BatchFrame!=GFrameCounter) { First=Num; BatchFrame=GFrameCounter; }
        using C=EPristonCue;
        const bool Repeatable=Event.Cue==C::Route || (Actor!=INDEX_NONE &&
            (Event.Cue==C::Warning || Event.Cue==C::Incoming || Event.Cue==C::Begin ||
             Event.Cue==C::Cancel || Event.Cue==C::Retreat || Event.Cue==C::Fall || Event.Cue==C::Loot));
        if(Repeatable)
        {
            for(int I=Num-1;I>=First;--I)
                if(Actors[I]==Actor && Events[I].Cue==Event.Cue && Events[I].Kind==Event.Kind)
                {
                    if(Event.Gain>=Events[I].Gain) Events[I]=Event;
                    ++Combined;
                    return;
                }
        }
        ++Issued;
        if(Num==Capacity) { ++Dropped; return; }
        Actors[Num]=Actor;
        Events[Num++]=Event;
        HighWater=FMath::Max(Num,HighWater);
    }
    void Fill(int16* Out,int Count)
    {
        const double T=FPlatformTime::Seconds();
        if(Guard.TryLock())
        {
            Current=Pending;
            FPristonEvent Copy[Capacity];
            const int N=Num;
            FMemory::Memcpy(Copy,Events,N*sizeof(FPristonEvent));
            First=Num=0;
            Guard.Unlock();
            for(int I=0;I<N;++I) Renderer.Dispatch(Copy[I]);
            Read.Store(Read.Load()+N);
        }
        Renderer.Render(Current,Out,Count,bMenu);
        Frames.Store(Frames.Load()+Count);
        Peak.Store(Renderer.Foley.Peak);
        Stolen.Store(Renderer.Foley.Stolen);
        Missed.Store(Renderer.Foley.Dropped+Renderer.DroppedNotes);
        Grouped.Store(Renderer.Foley.Grouped);
        const int32 Cost=int32((FPlatformTime::Seconds()-T)*1.e6);
        Micros.Store(Micros.Load()+Cost);
        PeakTime.Store(FMath::Max(PeakTime.Load(),Cost));
        MaxBlock.Store(FMath::Max(MaxBlock.Load(),Count));
    }
};

// The legacy procedural request is 4,800 frames on Mac (200 ms at this rate).
// Render one 21.3 ms quantum directly through the mixer. No UObject access.
class FPristonGenerator final : public ISoundGenerator
{
    TSharedPtr<FPristonPipe,ESPMode::ThreadSafe> Pipe;
public:
    explicit FPristonGenerator(TSharedPtr<FPristonPipe,ESPMode::ThreadSafe> InPipe):Pipe(MoveTemp(InPipe)) {}
    virtual int32 GetNumChannels() const override { return 2; }
    virtual int32 GetDesiredNumSamplesToRenderPerCallback() const override { return 1024; }
    virtual int32 OnGenerateAudio(float* Out,int32 Samples) override
    {
        int16 Block[1024];
        int32 Done=0;
        while(Done+1<Samples)
        {
            const int32 N=FMath::Min(1024,Samples-Done)&~1;
            Pipe->Fill(Block,N/2);
            for(int32 I=0;I<N;++I) Out[Done+I]=Block[I]*(1.f/32768);
            Done+=N;
        }
        return Done;
    }
};

ISoundGeneratorPtr UPristonStream::CreateSoundGenerator(const FSoundGeneratorInitParams&)
{
    if(!Pipe.IsValid()) return nullptr;
    return MakeShared<FPristonGenerator,ESPMode::ThreadSafe>(Pipe);
}

int32 UPristonStream::GeneratePCMData(uint8* Data,const int32 Needed)
{
    PRISTON_PERF_SCOPE(GeneratePCMData);
    const int32 N=FMath::Min(1024,Needed)&~1;
    if(!Pipe.IsValid() || N<=0) return 0;
    Pipe->Fill(reinterpret_cast<int16*>(Data),N/2);
    return N*sizeof(int16);
}

void UPristonAudio::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    const bool Tour=FParse::Param(FCommandLine::Get(),TEXT("PristonTour")) || FParse::Param(FCommandLine::Get(),TEXT("MixExercise"));
    Trace=FParse::Param(FCommandLine::Get(),TEXT("AudioTrace"));
    File=FPaths::ProjectSavedDir()/(Tour?TEXT("Tests/PristonAudio.txt"):TEXT("Settings/PristonAudio.txt"));
    FString Text;
    if((!Tour || FParse::Param(FCommandLine::Get(),TEXT("AudioReload"))) && FFileHelper::LoadFileToString(Text,*File))
    {
        TArray<FString> Fields;
        Text.ParseIntoArrayWS(Fields);
        if(Fields.Num()==Count+1)
        {
            for(int I=0;I<Count;++I)
            {
                float Raw=0;
                if(Fields[I].IsNumeric() && LexTryParseString(Raw,*Fields[I]) && FMath::IsFinite(Raw))
                    Levels[I]=FMath::Clamp(Raw,0.f,1.f);
            }
            ReducedDynamics=Fields[Count]==TEXT("1");
        }
    }
}

void UPristonAudio::Apply()
{
    if(auto* Speech=CurrentVoice.Get()) Speech->SetVolumeMultiplier(VoiceBase*VoiceLevel());
    for(auto& Weak:{WorldPipe,MenuPipe}) if(auto Pipe=Weak.Pin())
    {
        FScopeLock Lock(&Pipe->Guard);
        FMemory::Memcpy(Pipe->Pending.Levels,Levels,sizeof(Levels));
        Pipe->Pending.Reduced=ReducedDynamics;
    }
    FString Text;
    for(float Level:Levels) Text+=FString::Printf(TEXT("%.5f "),Level);
    Text+=ReducedDynamics?TEXT("1"):TEXT("0");
    Saved=FFileHelper::SaveStringToFile(Text,*File);
}
void UPristonAudio::SetLevel(int32 Index,float Value)
{
    if(Index<0 || Index>=Count || !FMath::IsFinite(Value)) return;
    Levels[Index]=FMath::Clamp(Value,0.f,1.f);
    Apply();
}
void UPristonAudio::SetReducedDynamics(bool Value) { ReducedDynamics=Value; Apply(); }
void UPristonAudio::ResetLevels()
{
    for(float& Level:Levels) Level=1;
    ReducedDynamics=false;
    Apply();
}

void UPristonAudio::Attach(AActor& Owner,int32 Seed,float Volume)
{
    Indoor=false;
    CurrentVoice.Reset();
    constexpr float InterfaceVolume=.52f;
    InventoryScale=Volume/InterfaceVolume;
#if !UE_BUILD_SHIPPING
    ProofScene=Cast<AMarketSquare>(&Owner);
#endif
    for(bool IsMenu:{false,true})
    {
        auto Pipe=MakeShared<FPristonPipe,ESPMode::ThreadSafe>(Seed,IsMenu,!FParse::Param(FCommandLine::Get(),TEXT("NoSound")));
        if(IsMenu) MenuPipe=Pipe; else WorldPipe=Pipe;
        FMemory::Memcpy(Pipe->Pending.Levels,Levels,sizeof(Levels));
        Pipe->Pending.Reduced=ReducedDynamics;
        auto* Wave=NewObject<UPristonStream>(&Owner);
        Wave->Pipe=Pipe;
        Wave->SetSampleRate(FSunwellSound::Rate);
        Wave->NumChannels=2;
        Wave->Duration=INDEFINITELY_LOOPING_DURATION;
        Wave->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
        auto* Component=NewObject<UAudioComponent>(&Owner,NAME_None,RF_Transient);
        Component->SetupAttachment(Owner.GetRootComponent());
        Component->bAutoActivate=false;
        Component->bAllowSpatialization=false;
        Component->bIsUISound=IsMenu;
        Component->bStopWhenOwnerDestroyed=true;
        Component->SetSound(Wave);
        Component->SetVolumeMultiplier(IsMenu?InterfaceVolume:Volume);
        Component->RegisterComponent();
        Component->Play();
    }
    if(TitlePending) { TitlePending=false; UI(TEXT("Title")); }
}
void UPristonAudio::Update(const FSunwellMix& Target,FVector Position,float Heading)
{
    Here=Position;
    Right=FVector::RightVector.RotateAngleAxis(Heading,FVector::UpVector);
    Indoor=Target.Room!=0;
    if(auto Pipe=WorldPipe.Pin())
    {
        FScopeLock Lock(&Pipe->Guard);
        Pipe->Pending=Target;
        FMemory::Memcpy(Pipe->Pending.Levels,Levels,sizeof(Levels));
        Pipe->Pending.Reduced=ReducedDynamics;
    }
}
double UPristonAudio::Seconds() const
{
    if(auto Pipe=WorldPipe.Pin()) return double(Pipe->Frames.Load())/FSunwellSound::Rate;
    return 0;
}
float UPristonAudio::VoiceLevel() const { return Levels[Master]*Levels[Dialogue]*(ReducedDynamics?.87f:1.f); }
void UPristonAudio::BindSpeech(UAudioComponent* Voice,float Base)
{
    CurrentVoice=Voice;
    VoiceBase=Base;
}
void UPristonAudio::UI(const FName& Cue)
{
    using C=EPristonCue;
    struct FButton { FName Name; C Event; };
    static const FButton Keys[]={
        {TEXT("Focus"),C::Focus},{TEXT("Confirm"),C::Confirm},{TEXT("Back"),C::Back},
        {TEXT("Open"),C::Open},{TEXT("Close"),C::Close},{TEXT("Map"),C::Map},
        {TEXT("Zoom"),C::Zoom},{TEXT("Tab"),C::Tab},{TEXT("Reject"),C::Reject},
        {TEXT("Pause"),C::Pause},{TEXT("Resume"),C::Resume},{TEXT("Title"),C::Title},{TEXT("Bag"),C::Bag}
    };
    if(Cue==TEXT("Title") && !MenuPipe.IsValid()) { TitlePending=true; return; }
    if(auto Pipe=MenuPipe.Pin()) for(const auto& B:Keys) if(Cue==B.Name)
    {
        if(B.Event==C::Focus || B.Event==C::Zoom)
        {
            double& Last=B.Event==C::Focus?LastFocus:LastZoom;
            const double Now=FPlatformTime::Seconds();
            if(Now-Last<.084) { ++Pipe->Culled; return; }
            Last=Now;
        }
        Pipe->Push({B.Event});
        if(Trace) UE_LOG(LogTemp,Display,TEXT("MIX_UI %s"),*Cue.ToString());
        return;
    }
}
void UPristonAudio::Effect(EPristonCue Cue,int Kind) { Send({Cue,Kind}); }
void UPristonAudio::At(EPristonCue Cue,int Kind,FVector Point,float Radius,float Weight)
{
    const FVector Offset=Point-Here;
    const float Distance=Offset.Size2D();
    if(Indoor || Distance>=Radius) return;
    Send({Cue,Kind,.69f*float(Offset|Right)/FMath::Max(140.f,Distance),
        Weight*(1-FMath::SmoothStep(Radius*.14f,Radius,Distance))});
}
void UPristonAudio::Send(FPristonEvent Event,int Actor)
{
    // The bag pauses the world source. Route its feedback to the still
    // running component, preserving the Effects fader and authored gain.
    using C=EPristonCue;
    const bool Inventory=Event.Cue==C::Equip || Event.Cue==C::Remove ||
        Event.Cue==C::Drink || Event.Cue==C::Bread || Event.Cue==C::Buy ||
        Event.Cue==C::Sell || Event.Cue==C::Forge || Event.Cue==C::Review ||
        Event.Cue==C::Blocked || Event.Cue==C::Route || Event.Cue==C::Stop;
    const UWorld* Scene=Inventory?GetGameInstance()->GetWorld():nullptr;
    const bool Paused=Scene && Scene->IsPaused();
    if(auto Pipe=(Paused?MenuPipe:WorldPipe).Pin())
    {
        if(Paused) Event.Gain*=InventoryScale;
        int32 Stamp=-1;
#if !UE_BUILD_SHIPPING
        if(Trace && Inventory && ProofScene.IsValid()) Stamp=ProofScene->ProofFrame();
#endif
        Pipe->Push(Event,Actor);
        if(Trace) UE_LOG(LogTemp,Display,TEXT("MIX_EVENT id=%d actor=%d kind=%d side=%d floor=%d wet=%.2f boots=%d pan=%.2f weight=%.2f frame=%lld game=%llu menu=%d output=%d"),
            int(Event.Cue),Actor,Event.Kind,Event.Side,int(Event.Floor),Event.Wet,Event.Boots,Event.Pan,Event.Gain,
            (long long)Pipe->Frames.Load(),(unsigned long long)GFrameCounter,int(Paused),Stamp);
    }
}
void UPristonAudio::Report() const
{
    for(auto& Weak:{WorldPipe,MenuPipe}) if(auto P=Weak.Pin())
    {
        UE_LOG(LogTemp,Display,TEXT("MIX_STATS ui=%d seconds=%.3f frames_block_max=%d issued=%d read=%d grouped=%d culled=%d dropped=%d stolen=%d peak_modes=%d render_ms_per_s=%.3f max_us=%d queue_peak=%d pending=%d silent=%d combined=%d bypassed=%d queue_loss=%d synth_loss=%d"),
            P->bMenu,double(P->Frames.Load())/24000,P->MaxBlock.Load(),P->Issued,P->Read.Load(),P->Grouped.Load(),
            P->Culled,P->Dropped+P->Missed.Load(),P->Stolen.Load(),P->Peak.Load(),
            double(P->Micros.Load())*24/FMath::Max<int64>(1,P->Frames.Load()),P->PeakTime.Load(),P->HighWater,P->Issued-P->Dropped-P->Read.Load(),
            P->Silent,P->Combined,P->Bypassed,P->Dropped,P->Missed.Load());
    }
}

#if !UE_BUILD_SHIPPING
bool UPristonAudio::CheckBurst()
{
    using C=EPristonCue;
    // Reproduce the single-frame den workload directly at the mailbox.
    // Five different attackers must all survive, even at the same heading.
    auto Batch=MakeUnique<FPristonPipe>(14665,false,true);
    for(int I=0;I<18;++I) Batch->Push({C::Route});
    for(int I=0;I<71;++I) Batch->Push({C::Paw,7,0,0},81+I%5);
    Batch->Push({C::Pack,7,0,.58f},81);
    for(int I=0;I<4;++I)
    {
        for(int J=0;J<5;++J)
        {
            const float Pan=(J-2)*.045f;
            Batch->Push({C::Warning,7,Pan},81+J);
            Batch->Push({C::Incoming,7,Pan},81+J);
        }
        Batch->Push({C::Begin},81+I%2);
        Batch->Push({C::Cancel},81+I%2);
        Batch->Push({C::Retreat,7},2);
        if(!(I%2))
        {
            Batch->Push({C::Loot},81);
            Batch->Push({C::Fall,7,-.09f,.52f},81);
        }
    }
    for(int Actor=81;Actor<=85;++Actor) for(C Cue:{C::Warning,C::Incoming})
    {
        int Count=0;
        for(int I=0;I<Batch->Num;++I) Count+=Batch->Actors[I]==Actor && Batch->Events[I].Cue==Cue;
        if(Count!=1) return false;
    }
    TArray<int16> Printed;
    Printed.SetNumUninitialized(2*2*FSunwellSound::Rate);
    int Crest=0;
    for(int I=0;I<Printed.Num();I+=1024)
        Batch->Fill(Printed.GetData()+I,FMath::Min(1024,Printed.Num()-I)/2);
    for(int16 V:Printed) Crest=FMath::Max(Crest,FMath::Abs(int(V)));
    UE_LOG(LogTemp,Display,TEXT("MIX_BURST attempts=%d silent=%d combined=%d issued=%d read=%d modes=%d dropped=%d stolen=%d crest=%d"),
        Batch->Issued+Batch->Silent+Batch->Combined,Batch->Silent,Batch->Combined,Batch->Issued,Batch->Read.Load(),
        Batch->Peak.Load(),Batch->Dropped+Batch->Missed.Load(),Batch->Stolen.Load(),Crest);
    if(Batch->Silent!=71 || Batch->Combined!=56 || Batch->Issued!=19 || Batch->Read.Load()!=19 ||
       Batch->Dropped || Batch->Missed.Load() || Batch->Stolen.Load() || Crest<100 || Crest>=29239) return false;
    // Repeating a target on a real attack or consecutive foot plants must
    // not suppress distinct outcomes. A drained buffer may accept new cues.
    Batch->Push({C::Warning,7},81);
    for(int I=0;I<2;++I)
    {
        Batch->Push({C::Impact},81);
        Batch->Push({C::Release},81);
        Batch->Push({C::Step,1,0,1,I},I);
    }
    return Batch->Num==7 && FFileHelper::SaveArrayToFile(
        TArrayView<const uint8>(reinterpret_cast<const uint8*>(Printed.GetData()),Printed.Num()*sizeof(int16)),
        *(FPaths::ProjectSavedDir()/TEXT("Priston-Burst.pcm")));
}
#endif
