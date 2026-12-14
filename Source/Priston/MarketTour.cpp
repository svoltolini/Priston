#include "MarketPlay.h"
#include "MarketSquare.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "TownFigure.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

// Exercise the controller through real key events, without moving the user's OS cursor.
void AMarketController::AdvanceTour(float Dt)
{
#if !UE_BUILD_SHIPPING
    auto* Player = Cast<ATraveler>(GetPawn());
    if (!Player) return;
    const FVector Here = Player->GetActorLocation();
    const double Now = FPlatformTime::Seconds();
    if (Stage>0 && Stage<6 && LastFrame>0) FrameTimes.Add((Now-LastFrame)*1000);
    LastFrame = Now;
    Elapsed += Dt;
    auto Next = [&]() { ++Stage; Elapsed=0; };
    auto Fail = [&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("PristonTour FAIL stage=%d reason=%s position=%s"),Stage,Reason,*Here.ToString());
        bTour = false;
        FPlatformMisc::RequestExitWithStatus(false,1);
    };
    FViewport* Viewport = GetWorld()->GetGameViewport()->Viewport;
    const auto Device = FInputDeviceId::CreateFromInternalId(0);
    auto Key = [&](FKey K, EInputEvent Event)
    {
        Super::InputKey(FInputKeyEventArgs(Viewport,Device,K,Event,Event==IE_Released ? 0.f : 1.f,
            false,FPlatformTime::Cycles64()));
    };
    auto MoveMouse = [&](FKey K, float Value)
    {
        Super::InputKey(FInputKeyEventArgs(Viewport,Device,K,Value,Dt,1,FPlatformTime::Cycles64()));
    };
    auto ClickWorld = [&](FVector WorldPoint)
    {
        FVector2D Screen;
        if (!ProjectWorldLocationToScreen(WorldPoint,Screen)) { Fail(TEXT("projection")); return; }
        TestCursor=Screen;
        Key(EKeys::LeftMouseButton,IE_Pressed);
    };
    if (Elapsed>16) { Fail(TEXT("timeout")); return; }
    if (LightingStage != INDEX_NONE)
    {
        // Keep the starting camera still. Exercise the preview key, including midnight.
        if (IsInputKeyDown(EKeys::N)) Key(EKeys::N,IE_Released);
        if (Elapsed < 4) return;
        TActorIterator<AMarketSquare> Square(GetWorld());
        if (!Square) { Fail(TEXT("missing market")); return; }
        const double Times[] = {15.,17.25,22.,6.75,12.};
        const TCHAR* Views[] = {TEXT("Afternoon"),TEXT("Sunset"),TEXT("Night"),TEXT("Dawn"),TEXT("Noon")};
        const double Hour = Square->Hour();
        if (Hour <= Times[LightingStage] || Hour > Times[LightingStage]+.2)
            { Fail(TEXT("clock or preview input")); return; }
        TInlineComponentArray<UPointLightComponent*> Points(*Square);
        int32 Lit = 0;
        for (const auto* Point : Points) if (Point->Intensity > 0) ++Lit;
        if (Points.IsEmpty() || Lit != ((LightingStage==0 || LightingStage==4) ? 0 : Points.Num()))
            { Fail(TEXT("lamp fade")); return; }
        UE_LOG(LogTemp,Display,TEXT("PristonTour %s hour=%.3f lit=%d/%d"),Views[LightingStage],Hour,Lit,Points.Num());
        if (bCapture) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Market%s.png"),Views[LightingStage]),true,false);
        if (++LightingStage == UE_ARRAY_COUNT(Times)) LightingStage = INDEX_NONE;
        else Key(EKeys::N,IE_Pressed);
        Elapsed = 0;
        return;
    }
    if (TownView != INDEX_NONE)
    {
        // Let exposure, TAA and shadow cascades settle at each inspection point.
        struct FView { const TCHAR* Name; FVector Eye, Focus; float FOV; };
        const FView Views[] = {
            {TEXT("District"),{-4070,-2310,4700},{0,0,240},74},
            {TEXT("SunGate"),{35,-95,481},{1770,0,622},72},
            {TEXT("Shops"),{-195,340,303},{655,1520,343},78},
            {TEXT("Belfry"),{-375,63,554},{-3180,0,822},69},
            {TEXT("CartLane"),{-2550,1203,344},{-2650,-914,244},75}
        };
        if (TownView > 0 && Elapsed < 1.2f) return;
        if (TownView > 0 && Elapsed-Dt < 1.2f)
        {
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Market%s.png"),Views[TownView-1].Name),false,false);
            return;
        }
        if (TownView > 0 && Elapsed < 1.6f) return;
        if (TownView == UE_ARRAY_COUNT(Views))
        {
            SetViewTarget(Player);
            GetHUD()->bShowHUD=true;
            TownView=INDEX_NONE;
        }
        else
        {
            GetHUD()->bShowHUD=false;
            const FView& View=Views[TownView++];
            auto* Camera=GetWorld()->SpawnActor<ACameraActor>(View.Eye,(View.Focus-View.Eye).Rotation());
            Camera->GetCameraComponent()->SetFieldOfView(View.FOV);
            SetViewTarget(Camera);
        }
        Elapsed=0;
        return;
    }
    switch (Stage)
    {
        case 0:
        {
            if (Elapsed < 4) break;
            if (!Guide()) { Fail(TEXT("missing guide")); return; }
            TActorIterator<AMarketSquare> Square(GetWorld());
            if (!Square || !Square->SunGate || Square->SunGate->GetBounds().BoxExtent.Z < 600)
                { Fail(TEXT("Sun Gate mesh or scale")); return; }
            for (const FVector& Goal : {FVector(-80,2450,0),FVector(-80,-2450,0),
                FVector(-2500,60,0),FVector(2500,0,0)})
            {
                const auto* LanePath = UNavigationSystemV1::FindPathToLocationSynchronously(
                    GetWorld(),Player->GetNavAgentLocation(),Goal,Player);
                if (!LanePath || LanePath->IsPartial() || LanePath->PathPoints.Num()<2)
                    { Fail(TEXT("outer lane navigation")); return; }
            }
            UE_LOG(LogTemp,Display,TEXT("PristonTour Sun Gate and four outer lanes passed"));
            // The east stall divides two walkable lanes. The house beyond blocks both movement and camera.
            const auto* Detour = UNavigationSystemV1::FindPathToLocationSynchronously(
                GetWorld(),FVector(250,752,0),FVector(250,1300,0),Player);
            if (!Detour || Detour->IsPartial() || Detour->PathPoints.Num()<3)
                { Fail(TEXT("market stall navigation")); return; }
            const FVector Lane(1050,900,130), Wall(1740,900,130);
            if (!GetWorld()->LineTraceTestByChannel(Lane,Wall,ECC_Camera) ||
                !GetWorld()->LineTraceTestByChannel(Lane,Wall,ECC_Pawn))
                { Fail(TEXT("building collision")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour market stall detour and building collision passed"));
            Origin = Here;
            if (bCapture) FScreenshotRequest::RequestScreenshot(TEXT("MarketStart.png"),true,false);
            ClickWorld(FVector(670,40,0));
            Next();
            break;
        }
        case 1:
            Key(EKeys::LeftMouseButton,IE_Released);
            if (Path.Num() < 3) { Fail(TEXT("expected a detour around fountain")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour path has %d waypoints"),Path.Num());
            Next();
            break;
        case 2:
            if (Here.Size2D()<210) { Fail(TEXT("intersected fountain")); return; }
            if (FVector::Dist2D(Here,FVector(670,40,0))>50)
            {
                if (Path.IsEmpty()) { Fail(TEXT("route interrupted")); return; }
                break;
            }
            Key(EKeys::RightMouseButton,IE_Pressed);
            MoveMouse(EKeys::MouseX,155.f/.32f);
            MoveMouse(EKeys::MouseWheelAxis,8);
            Next();
            break;
        case 3:
            // Travel applies the Enhanced Input deltas after this tick's assertions.
            if (IsInputKeyDown(EKeys::RightMouseButton))
            {
                UE_LOG(LogTemp,Display,TEXT("PristonTour orbit active=%d delta=%.2f"),int(bOrbit),OrbitDelta.X);
                Key(EKeys::RightMouseButton,IE_Released);
                break;
            }
            UE_LOG(LogTemp,Display,TEXT("PristonTour heading=%.1f distance=%.1f"),Player->Heading(),Player->Distance());
            if (!FMath::IsNearlyEqual(Player->Distance(),1090.f) ||
                !FMath::IsNearlyEqual(Player->Heading(),167.f,.3f))
                { Fail(TEXT("orbit or zoom")); return; }
            GoTo(Origin,false);
            if (Path.IsEmpty()) { Fail(TEXT("return path")); return; }
            Key(EKeys::D,IE_Pressed);
            Next();
            break;
        case 4:
            if (Elapsed<.65f) break;
            Key(EKeys::D,IE_Released);
            if (!Path.IsEmpty() || Here.Y > -65) { Fail(TEXT("manual takeover")); return; }
            ClickWorld(Guide()->GetActorLocation());
            Next();
            break;
        case 5:
            if (IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            if (!InDialogue()) break;
            if (!Guide()->CanTalkTo(Player) || FrameTimes.IsEmpty()) { Fail(TEXT("interaction range")); return; }
            Next();
            break;
        case 6:
            if (Elapsed<.5f) break;
            if (bCapture) FScreenshotRequest::RequestScreenshot(TEXT("MarketGuide.png"),true,false);
            Next();
            break;
        case 7:
            if (Elapsed<.6f) break;
            TestCursor=CastChecked<AMarketHUD>(GetHUD())->CloseCenter();
            Key(EKeys::LeftMouseButton,IE_Pressed);
            Next();
            break;
        case 8:
            Key(EKeys::LeftMouseButton,IE_Released);
            if (InDialogue()) { Fail(TEXT("closing dialogue")); return; }
            FrameTimes.Sort();
            double Total=0;
            for (float Ms:FrameTimes) Total+=Ms;
            int32 W=0,H=0;
            GetViewportSize(W,H);
            UE_LOG(LogTemp,Display,TEXT("PristonTour PASS %dx%d frames=%d mean_ms=%.2f p95_ms=%.2f fps=%.1f captures=%d"),
                W,H,FrameTimes.Num(),Total/FrameTimes.Num(),FrameTimes[FMath::FloorToInt(.95*FrameTimes.Num())],
                FrameTimes.Num()*1000./Total,bCapture?1:0);
            bTour=false;
            FPlatformMisc::RequestExit(false);
            break;
    }
#endif
}
