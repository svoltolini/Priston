#include "MarketPlay.h"
#include "TownFigure.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"

// Development-only deterministic playthrough. Measure wall time, including hitches.
void AMarketController::AdvanceTour(float Dt)
{
#if !UE_BUILD_SHIPPING
    auto* Player = Cast<ATraveler>(GetPawn());
    if (!Player) return;
    const FVector Here = Player->GetActorLocation();
    const double Now = FPlatformTime::Seconds();
    if (Stage>0 && Stage<5 && LastFrame>0) FrameTimes.Add((Now-LastFrame)*1000);
    LastFrame = Now;
    Elapsed += Dt;
    auto Next = [&]() { ++Stage; Elapsed=0; };
    auto Fail = [&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("PristonTour FAIL stage=%d reason=%s position=%s"),Stage,Reason,*Here.ToString());
        bTour = false;
        FPlatformMisc::RequestExitWithStatus(false,1);
    };
    if (Elapsed>16) { Fail(TEXT("timeout")); return; }
    switch (Stage)
    {
        case 0:
            if (Elapsed < 4) break;
            if (!Guide()) { Fail(TEXT("missing guide")); return; }
            Origin = Here;
            GoTo(FVector(670,40,0),false);
            if (Path.Num() < 3) { Fail(TEXT("expected a detour around fountain")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour path has %d waypoints"),Path.Num());
            FScreenshotRequest::RequestScreenshot(TEXT("MarketStart.png"),true,false);
            Next();
            break;
        case 1:
            if (Here.Size2D()<210) { Fail(TEXT("intersected fountain")); return; }
            if (FVector::Dist2D(Here,FVector(670,40,0))>50) break;
            Player->Orbit(155,-5);
            Player->Zoom(3);
            if (!FMath::IsNearlyEqual(Player->Distance(),1015.f) ||
                !FMath::IsNearlyEqual(Player->Heading(),167.f,.15f))
                { Fail(TEXT("orbit or zoom")); return; }
            GoTo(Origin,false);
            if (Path.IsEmpty()) { Fail(TEXT("return path")); return; }
            Next();
            break;
        case 2:
            Walk(FVector2D(0,1));
            if (Elapsed>.65f) Next();
            break;
        case 3:
            if (!Path.IsEmpty() || Here.Y > -65) { Fail(TEXT("manual takeover")); return; }
            GoTo(Guide()->GetActorLocation(),true);
            Next();
            break;
        case 4:
            if (!InDialogue()) break;
            if (!Guide()->CanTalkTo(Player) || FrameTimes.IsEmpty()) { Fail(TEXT("interaction range")); return; }
            Next();
            break;
        case 5:
            if (Elapsed<.5f) break;
            FScreenshotRequest::RequestScreenshot(TEXT("MarketGuide.png"),true,false);
            Next();
            break;
        case 6:
            if (Elapsed<.6f) break;
            Cancel();
            if (InDialogue()) { Fail(TEXT("closing dialogue")); return; }
            FrameTimes.Sort();
            double Total=0;
            for (float Ms:FrameTimes) Total+=Ms;
            int32 W=0,H=0;
            GetViewportSize(W,H);
            UE_LOG(LogTemp,Display,TEXT("PristonTour PASS %dx%d frames=%d mean_ms=%.2f p95_ms=%.2f fps=%.1f"),
                W,H,FrameTimes.Num(),Total/FrameTimes.Num(),FrameTimes[FMath::FloorToInt(.95*FrameTimes.Num())],
                FrameTimes.Num()*1000./Total);
            bTour=false;
            FPlatformMisc::RequestExit(false);
            break;
    }
#endif
}
