#pragma once
#if !UE_BUILD_SHIPPING
#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "RenderTimer.h"
#include "RHIStats.h"
#include "DynamicRHI.h"
#include "UnrealClient.h"

// Standalone development tours only. Positions are recorded by the real lot
// builders, after lot selection, so the survey never consumes a layout seed.
namespace SunwellSurvey
{
struct FShot { FString Label; FVector Eye,Target; float Fov; };
inline TArray<FShot>& Lots() { static TArray<FShot> List; return List; }
inline bool Timing()
{
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("SunwellBench"));
    return Enabled;
}
inline void Register(FVector P,double Bearing,int Family,int Variant)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("DistrictSurvey"))) return;
    auto& List=Lots();
    const int Id=List.Num()/2;
    UE_LOG(LogTemp,Display,TEXT("SunwellLot %03d %d %d %.1f %.1f %.2f"),Id,Family,Variant,P.X,P.Y,Bearing);
    for(int Side : {1,-1})
    {
        const auto At=P+FVector(0,0,475);
        const auto Eye=P+FRotator(0,Bearing,0).RotateVector(FVector(-1050*Side,475*Side,Side>0?1040:1570));
        List.Add({FString::Printf(TEXT("Lot%03d%c"),Id,Side>0?'A':'B'),Eye,At,81});
    }
}
struct FSample { double Ms,Game,Render,Gpu; int Draws,Prims; };
inline TMap<FString,TArray<FSample>>& Sections() { static TMap<FString,TArray<FSample>> Data; return Data; }
inline void Sample(double Ms,int Stage,int Room,int Phase)
{
    const TCHAR* Part=Room?(Room==1?TEXT("BankingHall"):Room==2?TEXT("Library"):TEXT("Taproom")):
        (Stage==25 || Stage==26)?TEXT("QuayToCivic"):Stage==29?TEXT("DenseToCollege"):
        (Stage>=49 && Stage<=51)?TEXT("MillRoute"):Stage==16||Stage==18?TEXT("PierRoute"):
        Stage==0 && Phase==13?TEXT("BellLane"):Stage>0&&Stage<7?TEXT("Market"):nullptr;
    if(Part) Sections().FindOrAdd(Part).Add({Ms,FPlatformTime::ToMilliseconds(GGameThreadTime),
        FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),GNumDrawCallsRHI[0],GNumPrimitivesDrawnRHI[0]});
}
inline void Report()
{
    for(auto& Pair:Sections())
    {
        auto& Data=Pair.Value;
        Data.Sort([](const FSample& A,const FSample& B){return A.Ms<B.Ms;});
        double Sum=0,Game=0,Render=0,Gpu=0,Draws=0,Prims=0;
        for(const auto& A:Data)
        {
            Sum+=A.Ms; Game+=A.Game; Render+=A.Render; Gpu+=A.Gpu; Draws+=A.Draws; Prims+=A.Prims;
        }
        const int N=Data.Num();
        UE_LOG(LogTemp,Display,TEXT("SunwellTime %s n=%d fps=%.2f ms=%.3f p95=%.3f max=%.3f game=%.2f render=%.2f draws=%.0f prims=%.0f gpu=%.3f"),
            *Pair.Key,N,1000.*N/Sum,Sum/N,Data[FMath::FloorToInt(.95*N)].Ms,Data.Last().Ms,Game/N,Render/N,Draws/N,Prims/N,Gpu/N);
    }
}
// Use a single camera across all shots. Captures never contribute to timings.
template<typename T,size_t Count>
bool Next(APlayerController& Player,const T (&Views)[Count],float& Elapsed,int32& Index)
{
    static TArray<FShot> Shots;
    static TWeakObjectPtr<ACameraActor> Lens;
    static bool Taken=false;
    const bool Plots=FParse::Param(FCommandLine::Get(),TEXT("PlotSurvey"));
    if(Index==0)
    {
        if(Elapsed<2) return true;
        if(FParse::Param(FCommandLine::Get(),TEXT("ApproachSurvey")))
        {
            for(int Y:{-10800,-7200,-3600,0,3600,6230})
                for(int S:{-1,1})
                    for(int Step:{-1,0,1})
                    {
                        const FVector Eye(2450+S*(Step*565-320),Y+93,254);
                        Shots.Add({FString::Printf(TEXT("Span%d_%d_%d"),Y,S,Step),Eye,Eye+FVector(S*570,-71,-154),76});
                    }
            Shots.Append({
                {TEXT("OrchardWalk"),{-12600,1440,1075},{-12300,5052,275},79},
                {TEXT("MillLane"),{-4200,5100,1500},{-3000,9710,366},79},
                {TEXT("ClothWalk"),{120,3700,365},{-1400,3450,265},77},
                {TEXT("EastClerestory"),{6380,-2350,1120},{4860,0,570},75},
                {TEXT("CollegeGable"),{17350,-14280,1190},{14100,-13600,776},76}
            });
            for(const FShot& Lot:Lots())
            {
                const FVector Out=(Lot.Eye-Lot.Target).GetSafeNormal2D();
                Shots.Add({TEXT("Yard")+Lot.Label,Lot.Target+Out*683+FVector(0,0,202),Lot.Target-FVector(0,0,159),95});
            }
        }
        else if(Plots) Shots=Lots();
        else
        {
            for(const auto& V:Views) Shots.Add({V.Name,V.Eye,V.Focus,V.FOV});
            Shots.Append({
                {TEXT("BellRear"),{1030,-3630,730},{1270,-2750,460},76},
                {TEXT("HearthYard"),{-7310,891,487},{-6600,20,142},75},
                {TEXT("WestCart"),{-16600,-260,370},{-17500,550,150},70},
                {TEXT("LowerOrchard"),{-8930,4300,694},{-8140,1600,247},78},
                {TEXT("OrchardRoad"),{-13620,1290,763},{-12600,4507,280},79},
                {TEXT("CollegeBack"),{17400,-16000,1650},{13320,-12740,515},75},
                {TEXT("WaterLane"),{-2120,4800,603},{-3000,9710,366},79},
                {TEXT("ClothRow"),{563,4784,174},{-950,3600,254},77},
                {TEXT("Smith"),{-4320,0,352},{-4720,1070,164},72},
                {TEXT("Counter"),{370,-375,260},{797,-1250,120},80},
                {TEXT("Choir"),{5690,-1640,1290},{4460,45,820},75},
                {TEXT("GateRear"),{-7440,-362,390},{-5550,0,515},74},
                {TEXT("CivicBack"),{-6470,13310,2400},{-3160,9910,552},75},
                {TEXT("Yards"),{11160,30,1260},{11500,-4910,324},81},
                {TEXT("QuayWall"),{2380,1550,14},{2080,2930,-72},75},
                {TEXT("PierEnds"),{10650,13370,970},{4840,7740,214},76},
                {TEXT("OuterLanes"),{-18540,8200,2470},{-11510,1150,456},75},
                {TEXT("RiverRoad"),{2800,-14110,1180},{2850,-10000,350},74},
                {TEXT("Watch"),{10500,13310,1240},{1040,8160,544},77}
            });
        }
        check(!Shots.IsEmpty());
        Lens=Player.GetWorld()->SpawnActor<ACameraActor>();
        Player.GetHUD()->bShowHUD=false;
        Player.SetViewTarget(Lens.Get());
        UE_LOG(LogTemp,Display,TEXT("SunwellSurvey %d shots"),Shots.Num());
    }
    else if(!Taken)
    {
        if(Elapsed<(Plots?.26f:.75f)) return true;
        FScreenshotRequest::RequestScreenshot(TEXT("Survey")+FString::Printf(TEXT("%03d_"),Index-1)+Shots[Index-1].Label+TEXT(".png"),false,false);
        Taken=true;
        return true;
    }
    else if(FScreenshotRequest::IsScreenshotRequested() || Elapsed<(Plots?.36f:.95f)) return true;
    Elapsed=0;
    Taken=false;
    if(Index>=Shots.Num()) { Lens->Destroy(); Shots.Reset(); return false; }
    const auto& F=Shots[Index++];
    Lens->SetActorLocationAndRotation(F.Eye,(F.Target-F.Eye).Rotation());
    Lens->GetCameraComponent()->SetFieldOfView(F.Fov);
    Player.PlayerCameraManager->SetGameCameraCutThisFrame();
    return true;
}
}
#endif
