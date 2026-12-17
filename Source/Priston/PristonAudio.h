#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Sound/SoundWaveProcedural.h"
#include "AudioEvents.h"
#include "PristonAudio.generated.h"

struct FPristonPipe;
struct FSunwellMix;
class UAudioComponent;

// The mixer requests frames on demand. No artificial queue in front of a contact.
UCLASS(Transient)
class UPristonStream final : public USoundWaveProcedural
{
    GENERATED_BODY()
public:
    TSharedPtr<FPristonPipe,ESPMode::ThreadSafe> Pipe;
    using USoundWaveProcedural::CreateSoundGenerator;
    virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& Params) override;
    virtual int32 GeneratePCMData(uint8* PCMData,const int32 SamplesNeeded) override;
};

UCLASS()
class PRISTON_API UPristonAudio final : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    enum { Master, Music, Environment, Effects, Footsteps, Dialogue, Interface, Count };
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    float GetLevel(int32 Index) const { return Index>=0 && Index<Count ? Levels[Index] : 0; }
    void SetLevel(int32 Index,float Value);
    void ResetLevels();
    bool ReducedDynamics=false, Saved=true;
    void SetReducedDynamics(bool Value);
    void UI(const FName& Cue);
    void Effect(EPristonCue Cue,int Kind=0);
    void At(EPristonCue Cue,int Kind,FVector Point,float Radius,float Weight=1.f);
    void Send(FPristonEvent Event,int Actor=-1);
    void Contact(const class ATraveler& Player,const class UMageMesh& Body,uint32 Previous);
    void Attach(AActor& Owner,int32 Seed,float Volume);
    void Update(const FSunwellMix& Target,FVector Position,float Heading);
    void BindSpeech(UAudioComponent* Voice,float Base);
    float VoiceLevel() const;
    double Seconds() const;
    bool TravelPending=false;
    void Report() const;
#if !UE_BUILD_SHIPPING
    static bool CheckBurst();
#endif
private:
    float Levels[Count]={1,1,1,1,1,1,1};
    void Apply();
    FString File;
    TWeakObjectPtr<UAudioComponent> CurrentVoice;
    float VoiceBase=.34f;
    float InventoryScale=1;
#if !UE_BUILD_SHIPPING
    TWeakObjectPtr<class AMarketSquare> ProofScene;
#endif
    TWeakPtr<FPristonPipe,ESPMode::ThreadSafe> WorldPipe,MenuPipe;
    FVector Here{},Right{};
    bool Indoor=false,Trace=false,TitlePending=false;
    double LastFocus=-1,LastZoom=-1;
};
