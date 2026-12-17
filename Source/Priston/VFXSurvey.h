#pragma once
#if !UE_BUILD_SHIPPING
#include "SunwellSurvey.h"
#include "PristonGraphics.h"
#include "PristonClimate.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "MarketSquare.h"
#include "TownFigure.h"
#include "FXFilm.h"
#include "HAL/PlatformMemory.h"

// A private development tour. The cameras match Sunwell's district survey and
// the Vale art studies. Reuse one lens and wait for TAA before every sample.
namespace VFXSurvey
{
// Disposable development fixture only. Exercise the authoritative spell code
// on an installed pack at the exact range and time boundaries. Never run the
// encounter tick alongside this simulation or persist its synthetic positions.
inline bool CheckStars(UWindbellHunt& Hunt,ATraveler& Player)
{
    using namespace Windbell;
    if(Hunt.Packs.Num()<3 || Hunt.Packs[2].Size!=PackLimit) return false;
    const FVector P=Clearings[2].Centre();
    Player.SetActorLocation(FVector(P.X,P.Y,Height(P.X,P.Y)+99),false,nullptr,ETeleportType::TeleportPhysics);
    const FVector Here=Player.GetActorLocation();
    const auto Casts=Hunt.StarCasts;
    Hunt.Alert=INDEX_NONE;
    Hunt.CastStarfall(Player);
    if(Hunt.StarCasts!=Casts || !Hunt.Stars.IsEmpty() || Hunt.ChargingStars()) return false;
    auto& Pack=Hunt.Packs[2];
    Pack.Alert=true;
    Hunt.Alert=2;
    for(int Hz:{30,60})
    for(int N:{1,3,4,5,0,-1})
    {
        const int Locked=N>0?N:N==0?5:1;
        const int Remain=N>0?N:N==0?4:0;
        const int Power=Hunt.StarPower(Hunt.Level);
        auto Place=[&](int J,bool Near)
        {
            Hunt.Animals[Pack.First+J].Feet=Here+FVector(Hunt.StarRadius+(Near?0.:.1),0,0);
        };
        for(int J=0;J<PackLimit;++J)
        {
            Place(J,J<Locked);
            Hunt.Animals[Pack.First+J].HP=Power+10;
        }
        const auto Starts=Hunt.StarCasts;
        const auto Hits=Hunt.StarImpacts;
        Hunt.CastStarfall(Player);
        if(Hunt.Stars.Num()!=Locked || Hunt.StarWait!=Hunt.StarCooldown || (Hunt.NoticeLeft>0 && Starts==Casts)) return false;
        Hunt.CastStarfall(Player);
        if(Hunt.StarCasts!=Starts+1) return false;
        int Frame=0;
        while(Hunt.ChargingStars() && Frame<Hz)
        {
            ++Frame;
            if(Frame==Hz/3)
            {
                if(Locked>Remain) Place(Locked-1,false);
                if(Locked<PackLimit) Place(Locked,true);
            }
            Hunt.AdvanceStarfall(1.f/Hz,Here);
            if(Frame+1.e-5<Hz*Hunt.StarTime && Hunt.StarImpacts!=Hits) return false;
        }
        if(Hunt.Stars.Num()!=Remain || (Remain && Frame!=FMath::CeilToInt(Hz*Hunt.StarTime))) return false;
        Hunt.AdvanceStarfall(Hunt.StarCooldown,Here);
        if(Hunt.StarImpacts!=Hits+uint32(Remain>0)) return false;
        for(int J=0;J<PackLimit;++J)
            if(Hunt.Animals[Pack.First+J].HP!=(J<Remain?10:Power+10)) return false;
        UE_LOG(LogTemp,Display,TEXT("FX_LOCK fps=%d locked=%d remaining=%d frame=%d impacts=%u"),
            Hz,Locked,Remain,Frame,Hunt.StarImpacts-Hits);
    }
    return true;
}
struct FView { const TCHAR* Name; FVector Eye, At; float Fov; };
inline bool Visit(APlayerController& PC,float Dt,bool Vale)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("FXSurvey"))) return false;
    static const FView Town[]={
        {TEXT("SunBell"),{1789,-1229,511},{1260,-2590,601},90},
        {TEXT("InnDoor"),{1463,-1835,137},{1270,-2400,164},77},
        {TEXT("Wheel"),{1986,-10174,241},{2720,-9790,76},74},
        {TEXT("Fountain"),{-540,-395,333},{0,0,104},63},
        {TEXT("Bonfire"),{-6090,172,287},{-6810,0,168},75},
        {TEXT("Lake"),{-388,5907,633},{2038,10100,145},79},
        {TEXT("River"),{2430,-1810,110},{2470,51,-108},77},
        {TEXT("Smoke"),{-3016,371,1243},{-3770,2196,1190},77},
        {TEXT("Shops"),{270,1320,272},{300,2460,236},77},
        {TEXT("Portal"),{4490,6190,1090},{4400,8150,104},79},
        {TEXT("RiverMouth"),{2350,5244,923},{2460,7240,53},71},
        {TEXT("Workshops"),{-851,-1637,525},{-129,-2520,479},86},
        {TEXT("Skyline"),{4761,7880,481},{8500,21000,1890},62}
    };
    static const FView Field[]={
        {TEXT("Refuge"),{23580,160,365},{24400,740,188},58},
        {TEXT("EastFire"),{22800,-320,185},{23100,-685,53},53},
        {TEXT("Brook"),{-4900,1300,160},{-5700,6100,13},61},
        {TEXT("Canopy"),{15600,-7800,200},{20800,-6700,230},60},
        {TEXT("Arrival"),{24620,0,475},{22600,0,20},74},
        {TEXT("CartSide"),{-4200,1500,330},{-5000,0,10},63},
        {TEXT("NorthSide"),{-5900,-10800,270},{-6600,-9600,15},75},
        {TEXT("SouthSide"),{-8000,11100,250},{-7200,9800,35},74},
        {TEXT("Under"),{24130,660,150},{24580,700,337},85}
    };
    static TWeakObjectPtr<ACameraActor> Lens;
    static int Index=0, Frames=0;
    static double Clock=0,Last=0;
    static bool Taken=false;
    static TArray<double> Samples;
    static double Game=0,Render=0,Gpu=0,Calls=0,Primitives=0;
    const double Now=FPlatformTime::Seconds();
    const bool Bench=FParse::Param(FCommandLine::Get(),TEXT("FXBench"));
    const FView& View=(Vale?Field:Town)[Index];
    int W,H;
    PC.GetViewportSize(W,H);
    if(!Lens.IsValid())
    {
        Lens=PC.GetWorld()->SpawnActor<ACameraActor>();
        Lens->GetCameraComponent()->bConstrainAspectRatio=false;
        PC.GetHUD()->bShowHUD=false;
        PC.SetViewTarget(Lens.Get());
        const auto Levels=Scalability::GetQualityLevels();
        UE_LOG(LogTemp,Display,TEXT("FX_VIEW %dx%d scale=%.1f shadows=%d effects=%d ssr=%d"),W,H,
            IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))->GetFloat(),
            Levels.ShadowQuality,Levels.EffectsQuality,Levels.ReflectionQuality);
    }
    if(!Frames)
    {
        Lens->SetActorLocationAndRotation(View.Eye,(View.At-View.Eye).Rotation());
        Lens->GetCameraComponent()->SetFieldOfView(View.Fov);
        PC.PlayerCameraManager->SetGameCameraCutThisFrame();
        Clock=0;
    }
    ++Frames;
    Clock+=Dt;
    const auto* State=PC.GetGameInstance()->GetSubsystem<UPristonClimate>()->GetCalendar();
    if(Bench && Clock>1.25 && Frames>30)
    {
        Samples.Add((Now-Last)*1000);
        Game+=FPlatformTime::ToMilliseconds(GGameThreadTime);
        Render+=FPlatformTime::ToMilliseconds(GRenderThreadTime);
        Gpu+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
        Calls+=GNumDrawCallsRHI[0];
        Primitives+=GNumPrimitivesDrawnRHI[0];
    }
    Last=Now;
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("FXFilm"));
    if(Film)
    {
        if(Clock<.66) return true;
        if(Clock<2.8)
        {
            PristonFilm::Record(PC,Dt,View.Name,View.At,0);
            return true;
        }
        Taken=true;
    }
    if(Clock<(Bench?6.:.85) || Frames<12 || FScreenshotRequest::IsScreenshotRequested()) return true;
    if(!Taken)
    {
        UE_LOG(LogTemp,Display,TEXT("FX_SHOT %s t=%.3f h=%.3f rain=%.3f wet=%.3f snow=%.3f cover=%.3f wind=%.3f eye=%s"),
            View.Name,PC.GetWorld()->GetTimeSeconds(),State->Hour,State->Rain,State->Wet,State->Snow,State->Cover,State->Wind,*View.Eye.ToString());
        if(!Bench)
        {
            FScreenshotRequest::RequestScreenshot(FString(View.Name)+TEXT(".png"),false,false);
            Taken=true;
            return true;
        }
        if(Samples.IsEmpty()) return true;
        Samples.Sort();
        double Total=0;
        for(double Ms:Samples) Total+=Ms;
        UE_LOG(LogTemp,Display,TEXT("FX_TIME %s n=%d mean=%.3f p95=%.3f max=%.3f rssMB=%.1f game=%.3f render=%.3f gpu=%.3f draws=%.0f prims=%.0f"),View.Name,Samples.Num(),
            Total/Samples.Num(),Samples[FMath::FloorToInt(.95*Samples.Num())],Samples.Last(),FPlatformMemory::GetStats().UsedPhysical/1048576.,
            Game/Samples.Num(),Render/Samples.Num(),Gpu/Samples.Num(),Calls/Samples.Num(),Primitives/Samples.Num());
        Game=Render=Gpu=Calls=Primitives=0;
        Samples.Reset();
    }
    Frames=0;
    Taken=false;
    if(++Index==(Vale?UE_ARRAY_COUNT(Field):UE_ARRAY_COUNT(Town)))
    {
        if(Film) PristonFilm::Record(PC,Dt,FString(),View.At,0);
        UE_LOG(LogTemp,Display,TEXT("PristonTour PASS %dx%d FX views=%d timing=%d"),W,H,Index,Bench);
        Index=0;
        FPlatformMisc::RequestExit(false);
    }
    return true;
}
}
#endif
