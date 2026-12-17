#include "PristonPerf.h"

#if UE_BUILD_DEVELOPMENT
#include "MarketPlay.h"
#include "MarketSquare.h"
#include "PristonClimate.h"
#include "NavigationSystem.h"
#include "ResidentDay.h"
#include "Windbell.h"
#include "Components/MeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "AudioDeviceHandle.h"
#include "GameFramework/HUD.h"
#include "Materials/MaterialInterface.h"
#include "FXRenderingUtils.h"
#include "Misc/CoreDelegates.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "RenderTimer.h"
#include "SceneViewExtension.h"
#include "UnrealClient.h"

CSV_DEFINE_CATEGORY(Priston,true);

namespace PristonPerf
{
namespace
{
class FViewProbe final : public FSceneViewExtensionBase
{
    FIntPoint LastTarget{}, LastScene{}, LastView{};
public:
    explicit FViewProbe(const FAutoRegister& Reg) : FSceneViewExtensionBase(Reg) {}
    virtual void PreRenderView_RenderThread(FRDGBuilder&, FSceneView& View) override
    {
        if(!View.bIsViewInfo || View.bIsReflectionCapture || View.bIsPlanarReflection || View.bIsSceneCapture || !View.Family || !View.Family->RenderTarget) return;
        const auto Target=View.Family->RenderTarget->GetSizeXY();
        const auto Pixels=UE::FXRenderingUtils::GetRawViewRectUnsafe(View).Size();
        const auto Viewport=View.UnscaledViewRect.Size();
        if(LastTarget==Target && LastScene==Pixels && LastView==Viewport) return;
        LastTarget=Target;
        LastScene=Pixels;
        LastView=Viewport;
        UE_LOG(LogTemp,Display,TEXT("PerfView frame=%llu target=%dx%d viewport=%dx%d scene=%dx%d"),
            GFrameCounterRenderThread,Target.X,Target.Y,Viewport.X,Viewport.Y,Pixels.X,Pixels.Y);
    }
};

struct FState
{
    int Map=0, Stage=0, Phase=0, Room=0, Page=0, Look=0, Preset=0, Travel=0, Scene=-1;
    bool operator==(const FState&) const = default;
};
struct FFrame
{
    FState State;
    uint64 Number, GC;
    double Time, Ms;
    float Game, Render, RHI;
    FVector Location;
    double Yaw, Hour;
    uint64 Used, Peak;
    int Pack, Stars, Target, HUD;
};
TSharedPtr<FViewProbe,ESPMode::ThreadSafe> Probe;
TArray<FFrame> Frames;
FFrame Current{};
double Last=0, NextMemory=0;
double ExitEnd=0;
bool Enabled=false;
int ActiveScene=INDEX_NONE;

void End()
{
    const double Now=FPlatformTime::Seconds();
    if(Now>=NextMemory)
    {
        const auto Stats=FPlatformMemory::GetStats();
        Current.Used=Stats.UsedPhysical;
        Current.Peak=Stats.PeakUsedPhysical;
        NextMemory=Now+1.;
    }
    Current.Number=GFrameCounter;
    Current.GC=GLastGCFrame;
    Current.Time=Now-GStartTime;
    Current.Ms=(Now-Last)*1000;
    Current.Game=FPlatformTime::ToMilliseconds(GGameThreadTime);
    Current.Render=FPlatformTime::ToMilliseconds(GRenderThreadTime);
    Current.RHI=FPlatformTime::ToMilliseconds(GRHIThreadTime);
    if(Current.State.Map==1 && Current.State.Stage==0 && Current.State.Phase%6==5 &&
       !Current.State.Room && (Frames.IsEmpty() || Frames.Last().State!=Current.State))
        ExitEnd=Now;
    if(Last>0) Frames.Add(Current);
    Last=Now;
}

void Write()
{
    // All formatting and disk IO happen once after the last measured frame.
    FString Text=TEXT("frame,time,ms,world,stage,phase,room,page,look,preset,travel,scene,x,y,z,yaw,hour,game,render,rhi,used,peak,gc,pack,stars,target,hud\n");
    for(const FFrame& Row:Frames)
    {
        const auto& S=Row.State;
        Text.Appendf(TEXT("%llu,%.6f,%.5f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.1f,%.1f,%.1f,%.3f,%.6f,%.4f,%.4f,%.4f,%llu,%llu,%llu,%d,%d,%d,%d\n"),
            Row.Number,Row.Time,Row.Ms,S.Map,S.Stage,S.Phase,S.Room,S.Page,S.Look,S.Preset,S.Travel,S.Scene,
            Row.Location.X,Row.Location.Y,Row.Location.Z,Row.Yaw,Row.Hour,Row.Game,Row.Render,Row.RHI,
            Row.Used,Row.Peak,Row.GC,Row.Pack,Row.Stars,Row.Target,Row.HUD);
    }
    const FString File=FPaths::ProjectSavedDir()/TEXT("PristonFrames.csv");
    if(!FFileHelper::SaveStringToFile(Text,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        UE_LOG(LogTemp,Error,TEXT("PerfFrames write failed %s"),*File);
    Frames.Empty();
    Probe.Reset();
}
}

void Start()
{
    if(Enabled || !FParse::Param(FCommandLine::Get(),TEXT("PristonPerf")) || GIsEditor || IsRunningCommandlet()) return;
    Enabled=true;
    Probe=FSceneViewExtensions::NewExtension<FViewProbe>();
    Frames.Reserve(65536);
    UE_LOG(LogTemp,Display,TEXT("PerfStreetMode recreate=%d"),int(FParse::Param(FCommandLine::Get(),TEXT("RecreateStreet"))));
    FCoreDelegates::OnEndFrame.AddStatic(End);
    FCoreDelegates::OnEnginePreExit.AddStatic(Write);
    UE_LOG(LogTemp,Display,TEXT("PerfStart saved=%s time=%.6f"),*FPaths::ProjectSavedDir(),FPlatformTime::Seconds()-GStartTime);
}

void Scene(int Index)
{
    if(Enabled) ActiveScene=Index;
}

bool HoldingExit(float Elapsed)
{
    // An expensive restoration can consume the entire game-time wait on the
    // very next tick. Give each street four full seconds after its exit frame.
    if(!Enabled || !ExitEnd || FApp::UseFixedTimeStep()) return Elapsed<4.f;
    return Last-ExitEnd<4.;
}

void Observe(AMarketController& C, int Stage, int Phase, int Page, bool Travelling)
{
    if(!Enabled || !C.GetPawn()) return;
    auto* Hunt=C.GetGameInstance()->GetSubsystem<UWindbellHunt>();
    auto* Clock=C.GetGameInstance()->GetSubsystem<UPristonClimate>()->GetCalendar();
    const int Map=C.InVale()?2:1;
    if(Map!=Current.State.Map) ActiveScene=INDEX_NONE;
    if(Stage==150 && !C.InVale())
        Phase=300+int(C.GetGameInstance()->GetSubsystem<UResidentDay>()->StageNow);
    const FState New{Map,Stage,Phase,C.Hall(),Page,C.PlayerLook(),C.GraphicsChoice(),
        Travelling?1:0,ActiveScene};
    static bool AwaitingNav=true;
    if(New.Map!=Current.State.Map)
    {
        AwaitingNav=true;
        auto& Console=IConsoleManager::Get();
        const auto* VSync=Console.FindConsoleVariable(TEXT("r.VSync"));
        const auto* Limit=Console.FindConsoleVariable(TEXT("t.MaxFPS"));
        UE_LOG(LogTemp,Display,TEXT("PerfMap world=%d frame=%llu time=%.6f vsync=%d maxfps=%.2f audioDevice=%d"),
            Map,GFrameCounter,FPlatformTime::Seconds()-GStartTime,VSync?VSync->GetInt():-1,
            Limit?Limit->GetFloat():-1.f,int(C.GetWorld()->GetAudioDevice().IsValid()));
    }
    if(AwaitingNav && !UNavigationSystemV1::IsNavigationBeingBuiltOrLocked(C.GetWorld()))
    {
        AwaitingNav=false;
        CSV_EVENT_GLOBAL(TEXT("NavigationReady_%d_F%llu"),New.Map,GFrameCounter);
        UE_LOG(LogTemp,Display,TEXT("PerfNav world=%d frame=%llu time=%.6f"),New.Map,GFrameCounter,FPlatformTime::Seconds()-GStartTime);
    }
    if(New!=Current.State)
    {
#if CSV_PROFILER
        // Close only an explicitly requested diagnostic after the return walk.
        // BankWalk keeps running while the CSV worker finishes the file.
        if(Map==1 && Stage==7 && Current.State.Stage==6 &&
           FParse::Param(FCommandLine::Get(),TEXT("PerfEndMarketCSV")) && FCsvProfiler::IsCapturing())
            FCsvProfiler::Get()->EndCapture();
#endif
        Current.State=New;
        CSV_EVENT_GLOBAL(TEXT("Priston_%d_%d_%d_%d_%d_%d_%d_F%llu"),New.Map,Stage,Phase,New.Room,Page,New.Travel,New.Scene,GFrameCounter);
    }
    Current.Location=C.GetPawn()->GetActorLocation();
    Current.Yaw=C.PlayerCameraManager?C.PlayerCameraManager->GetCameraRotation().Yaw:0;
    Current.Hour=Clock ? Clock->Hour:0;
    Current.Pack=Hunt && Hunt->Alert!=INDEX_NONE ? Hunt->Packs[Hunt->Alert].Alive:0;
    Current.Stars=Hunt && Hunt->ChargingStars() ? Hunt->Stars.Num():0;
    Current.Target=Hunt ? Hunt->Target:-1;
    Current.HUD=C.GetHUD() && C.GetHUD()->bShowHUD;
}

void Street(AMarketSquare& Town, int Room, bool Before)
{
    if(!Enabled) return;
    CSV_EVENT_GLOBAL(TEXT("Door_%d_before%d_F%llu"),Room,int(Before),GFrameCounter);
    if(!FParse::Param(FCommandLine::Get(),TEXT("CountStreet"))) return;
    TInlineComponentArray<UMeshComponent*> Parts(&Town);
    static bool Recorded=false;
    const bool Inventory=!Recorded && Room && Before;
    FString Bounds;
    if(Inventory) Bounds=TEXT("component,x,y,z,dx,dy,dz,vertices,triangles,shadow,material\n");
    int Registered=0,Visible=0,Casters=0,Batches=0;
    int64 Vertices=0,Triangles=0;
    for(auto* Part:Parts)
    {
        if(!Part->IsRegistered()) continue;
        ++Registered;
        if(!Part->IsVisible() || Part->bHiddenInGame) continue;
        auto* Mesh=Cast<UProceduralMeshComponent>(Part);
        if(Mesh && Mesh->GetNumSections()==1 && !Mesh->IsMeshSectionVisible(0)) continue;
        if(Mesh && Mesh->Mobility==EComponentMobility::Static && Mesh->GetNumSections()==1)
        {
            if(const auto* Section=Mesh->GetProcMeshSection(0))
            {
                ++Batches;
                Vertices+=Section->ProcVertexBuffer.Num();
                Triangles+=Section->ProcIndexBuffer.Num()/3;
                if(Inventory)
                {
                    const auto& P=Mesh->Bounds.Origin;
                    const auto& D=Mesh->Bounds.BoxExtent;
                    Bounds.Appendf(TEXT("%s,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%d,%d,%d,%s\n"),
                        *Mesh->GetName(),P.X,P.Y,P.Z,D.X,D.Y,D.Z,Section->ProcVertexBuffer.Num(),
                        Section->ProcIndexBuffer.Num()/3,int(Mesh->CastShadow),*GetNameSafe(Mesh->GetMaterial(0)));
                }
            }
        }
        ++Visible;
        if(Part->CastShadow) ++Casters;
    }
    if(Inventory)
        Recorded=FFileHelper::SaveStringToFile(Bounds,*(FPaths::ProjectSavedDir()/TEXT("StreetBounds.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    UE_LOG(LogTemp,Display,TEXT("PerfStreet frame=%llu room=%d before=%d registered=%d visible=%d casters=%d batches=%d vertices=%lld triangles=%lld"),
        GFrameCounter,Room,int(Before),Registered,Visible,Casters,Batches,Vertices,Triangles);
}
}
#endif
