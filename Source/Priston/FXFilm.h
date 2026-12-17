#pragma once
#if !UE_BUILD_SHIPPING
#include "SunwellSound.h"
#include "PristonClimate.h"
#include "PristonRoofs.h"
#include "MarketSquare.h"
#include "MarketPlay.h"
#include "MarketRoutes.h"
#include "PristonEffects.h"
#include "Waylight.h"
EFooting PristonFloor(FVector P,bool Vale,int Room,bool Roof,float Snow);
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"
#include "Mage.h"
#include "Windbell.h"

// Development only. Offline stereo follows the same clock as the recorded
// viewport. The field study camera is the listener in environmental shots.
namespace PristonFilm
{
struct FRecorder
{
    TUniquePtr<FArchive> Video,Audio;
    int Width=0,Height=0,Requests=0,Frames=0;
    FSunwellSound Mix{1837};
    bool Bad=false;
    float LastTrout=-1;
    int LastPaddle=-1,LastRoom=-1;
    bool Trail=false,Seal=false;
    uint32 Steps=0;
    FString Last;
    void Receive(int W,int H,const TArray<FColor>& Pixels)
    {
        if(!Video || Frames>=Requests || W!=Width || H!=Height || Pixels.Num()!=W*H)
        { Bad=true; return; }
        Video->Serialize(const_cast<FColor*>(Pixels.GetData()),int64(Pixels.Num())*4);
        ++Frames;
    }
};
inline void Record(APlayerController& PC,float Dt,const FString& Name,FVector Listener,int Room,bool HUD=false)
{
    static FRecorder F;
    if(!FParse::Param(FCommandLine::Get(),TEXT("FXFilm"))) return;
    if(Name.IsEmpty())
    {
        if(F.Video && F.Frames==F.Requests)
        {
            UGameViewportClient::OnScreenshotCaptured().RemoveAll(&F);
            bool Ok=F.Video->Close();
            Ok=F.Audio->Close() && Ok && !F.Bad;
            F.Audio.Reset(); F.Video.Reset();
            UE_LOG(LogTemp,Display,TEXT("FX_FILM closed=%d frames=%d requested=%d"),Ok,F.Frames,F.Requests);
        }
        return;
    }
    const int FPS=FMath::RoundToInt(1.f/Dt);
    if(FPS!=30 && FPS!=60) return;
    if(!F.Video)
    {
        PC.GetViewportSize(F.Width,F.Height);
        const FString File=FPaths::ProjectSavedDir()/TEXT("PristonFX");
        F.Video.Reset(IFileManager::Get().CreateFileWriter(*(File+TEXT(".bgra"))));
        F.Audio.Reset(IFileManager::Get().CreateFileWriter(*(File+TEXT(".pcm"))));
        if(!F.Video || !F.Audio) { F.Bad=true; return; }
        UGameViewportClient::OnScreenshotCaptured().AddRaw(&F,&FRecorder::Receive);
    }
    if(F.Last!=Name)
    {
        UE_LOG(LogTemp,Display,TEXT("FX_CUT frame=%d scene=%s fps=%d t=%.4f"),F.Requests,*Name,FPS,PC.GetWorld()->GetTimeSeconds());
        F.Last=Name;
    }
    TActorIterator<AMarketSquare> Scene(PC.GetWorld());
    if(!Scene || F.Bad) return;
    const auto* State=PC.GetGameInstance()->GetSubsystem<UPristonClimate>()->GetCalendar();
    const float Yaw=PC.PlayerCameraManager->GetCameraRotation().Yaw;
    const float Heat=Scene->NightLevels().Fire;
    auto Target=Scene->IsVale()?FSunwellMix::Vale(Listener,Yaw,*State,.54f,Heat,0,0):
        FSunwellMix::At(Listener,Yaw,*State,.54f,Heat,Room,PristonRoofs::Covered(Listener,false));
    Target.SetMusicLevel(0);
    // Offline events are synchronous with the image. No audio-device
    // compensation and no send to the live game or the encounter journal.
    using Cue=EPristonCue;
    auto Sound=[&](FPristonEvent Event)
    {
        F.Mix.Dispatch(Event);
        UE_LOG(LogTemp,Display,TEXT("FX_SYNC frame=%d cue=%d kind=%d side=%d wet=%.2f"),
            F.Requests,int(Event.Cue),Event.Kind,Event.Side,Event.Wet);
    };
    if(Name==TEXT("Wheel"))
    {
        const int Paddle=FMath::FloorToInt((Scene->FilmClock()*MarketRoutes::WheelDegrees+
            PristonEffects::PaddleAngle())/15.);
        if(F.LastPaddle>=0 && Paddle!=F.LastPaddle)
            Sound({Cue::Wheel,Paddle%24,0.f,Paddle%2?.34f:Paddle%24?.62f:1.f});
        F.LastPaddle=Paddle;
    }
    if(Name==TEXT("Trout") && F.LastTrout>=0 && F.LastTrout<1 && Scene->TroutTime()>=1)
        Sound({Cue::Splash});
    F.LastTrout=Scene->TroutTime();
    if(HUD && PC.GetPawn())
    {
        if(F.LastRoom>=0 && Room!=F.LastRoom) Sound({Cue::Door,Room?Room:-F.LastRoom});
        F.LastRoom=Room;
        const bool Lit=Scene->SealProgress()>.08f;
        if(F.Requests && Lit!=F.Seal) Sound({Cue::Seal,int(Lit)});
        F.Seal=Lit;
        const auto* Local=Cast<AMarketController>(&PC);
        const bool Active=Local && !Local->LightTrail().IsEmpty();
        if(Active && !F.Trail) Sound({Cue::Waylight});
        F.Trail=Active;
        if(auto* Body=PC.GetPawn()->FindComponentByClass<UMageMesh>())
        {
            if(F.Requests>0 && F.Steps!=Body->Footfalls)
            {
                const bool Roof=PristonRoofs::Covered(Listener,Scene->IsVale());
                const EFooting Ground=PristonFloor(Listener,Scene->IsVale(),Room,Roof,State->Cover);
                const auto* Bag=PC.GetGameInstance()->GetSubsystem<UWaylightSession>();
                Sound({Cue::Step,Body->CurrentLook(),Body->ContactSide?.16f:-.16f,FMath::Sqrt(Body->ContactStrength),
                    Body->ContactSide,Ground,Roof || Room?0.f:State->Wet,Bag->Equipped(ETradeItem::Boots)});
            }
            F.Steps=Body->Footfalls;
        }
    }
    int16 Block[1600];
    const int Count=FSunwellSound::Rate/FPS;
    F.Mix.Render(Target,Block,Count);
    F.Audio->Serialize(Block,Count*4);
    ++F.Requests;
    FScreenshotRequest::RequestScreenshot(HUD);
}
}
#endif
