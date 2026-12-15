#include "MarketPlay.h"
#include "Apothecary.h"
#include "SunwellSound.h"
#include "SunwellCast.h"
#include "Sound/SoundWave.h"
#include "Components/AudioComponent.h"
#include "MarketSquare.h"
#include "MarketPlaces.h"
#include "PristonClimate.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameInstance.h"
#include "MarketRoutes.h"
#include "MarketPortal.h"
#include "CivicSquare.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraActor.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "TownFigure.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

#if !UE_BUILD_SHIPPING
#include "Facets.h"
#include "NavMesh/RecastNavMesh.h"

namespace
{
bool CheckRoundOvers()
{
    for(double Radius : {1.,4.})
    {
        const FVector Size(28,87,17);
        const FRotator Rotation(11,81,26);
        MarketArt::FFacets Part;
        Part.RoundedBox(FVector::ZeroVector,Size,FLinearColor::White,Radius,Rotation);
        const int Count=Part.Points.Num();
        if(Count!=(Radius==1. ? 24 : 48) || Part.Indices.Num()!=(2*Count-4)*3) return false;
        FBox Bounds(ForceInit);
        for(int K=0;K<Count;++K)
        {
            if(!Part.Normals[K].IsUnit()) return false;
            Bounds+=Rotation.UnrotateVector(Part.Points[K]);
        }
        if(!Bounds.GetSize().Equals(Size,.001)) return false;
        // The exterior must be front-facing, including all mirrored corners.
        for(int I=0;I<Part.Indices.Num();I+=3)
        {
            const int A=Part.Indices[I], B=Part.Indices[I+1], D=Part.Indices[I+2];
            const FVector Cross=(Part.Points[B]-Part.Points[A])^(Part.Points[D]-Part.Points[A]);
            if((Cross|Part.Points[A])>=0. || (Cross|Part.Normals[A])>=0.) return false;
        }
    }
    return true;
}

// Flood only traversable polygons connected to the actual player start.
// Area is in cm². The old 119 m square included water and buildings, so
// four times its entire footprint gives a conservative walkable target.
double ReachableSquareMetres(UWorld* World, FVector Origin)
{
    const auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
    if(!Nav) return 0;
    const auto* Mesh=Cast<ARecastNavMesh>(Nav->GetDefaultNavDataInstance());
    FNavLocation Start;
    if(!Mesh || !Nav->ProjectPointToNavigation(Origin,Start,FVector(50,50,80),Mesh)) return 0;
    TArray<NavNodeRef> Queue{Start.NodeRef}, Adjacent;
    TSet<NavNodeRef> Visited;
    Visited.Add(Start.NodeRef);
    TArray<FVector> Vertices;
    double Area=0;
    for(int I=0;I<Queue.Num();++I)
    {
        // Detour's dtTriArea2D is a signed double area in UE 5.9.
        // Sum the XY triangles explicitly, independent of winding.
        Vertices.Reset();
        if(!Mesh->GetPolyVerts(Queue[I],Vertices)) return 0;
        for(int K=2;K<Vertices.Num();++K)
            Area+=.5*FMath::Abs(((Vertices[K-1]-Vertices[0])^(Vertices[K]-Vertices[0])).Z);
        Adjacent.Reset();
        Mesh->GetPolyNeighbors(Queue[I],Adjacent);
        for(NavNodeRef Neighbor : Adjacent)
        {
            if(!Neighbor || Visited.Contains(Neighbor)) continue;
            Visited.Add(Neighbor);
            Queue.Add(Neighbor);
        }
    }
    return Area/10000.;
}

// Sample clear skies at the normal play rate. Verify that both ramps last
// minutes, the changes are monotone and the windows follow distinct curves.
bool CheckTwilight()
{
    for(const auto Season:{EPristonSeason::Spring,EPristonSeason::Summer,EPristonSeason::Autumn,EPristonSeason::Winter})
    {
        auto* Clock=NewObject<UPristonCalendar>();
        Clock->Start(0,4292,Season,false);
        FPristonTwilight Light;
        int Dawn=0,Dusk=0;
        for(int S=0;S<3600;++S)
        {
            const auto Before=Light;
            Light.Advance(Clock->SolarAltitude(),0,Clock->Weights.A,1.f);
            if(S>0)
            {
                auto Smooth=[&](float Past,float Current)
                {
                    const float Delta=(Current-Past)*(S<=1800?-1.f:1.f);
                    return Delta>=-.0001f && Delta<.012f;
                };
                if(!Smooth(Before.Street,Light.Street) || !Smooth(Before.Fire,Light.Fire) ||
                   !Smooth(Before.Supper,Light.Supper) || !Smooth(Before.Evening,Light.Evening) ||
                   !Smooth(Before.Late,Light.Late)) return false;
            }
            if(Light.Fire>.01f && Light.Fire<.99f)
            {
                if(S<1800) ++Dawn;
                else ++Dusk;
            }
            Clock->Advance(1.f,60.f,false);
        }
        if(Dawn<160 || Dusk<160 || Light.Late<.999f) return false;
        UE_LOG(LogTemp,Display,TEXT("PristonTour season=%d fire fade dawn=%ds dusk=%ds"),int32(Season),Dawn,Dusk);
    }
    return true;
}

// A brief flurry, a pause and a second shower must carry the same snowpack
// between them, independently of the frame rate or the preview key.
bool CheckSnowpack()
{
    for (int Hz : {1,60})
    {
        auto* State=NewObject<UPristonCalendar>();
        State->Start(10,4292,EPristonSeason::Winter,false);
        const float Base=State->Cover;
        auto Run=[&](int Seconds,bool bBuilding)
        {
            for(int Frame=0;Frame<Seconds*Hz;++Frame)
            {
                const float Old=State->Cover;
                State->Advance(1.f/Hz,60.f,false);
                const float Change=(State->Cover-Old)*Hz;
                if (State->Cover<Base || State->Cover>1.f ||
                    (bBuilding ? Change<0 || Change>.006f : Change>0 || Change<-.0015f)) return false;
            }
            return true;
        };
        State->ToggleShower();
        if(!Run(30,true) || State->Cover<.62f || State->Cover>.67f) return false;
        State->ToggleShower();
        if(!Run(45,false) || State->Cover<.56f || State->Cover>.61f) return false;
        State->ToggleShower();
        if(!Run(90,true) || State->FreshSnow()<.999f) return false;
        State->ToggleShower();
        if(!Run(195,false) || FMath::Abs(State->Cover-.74f)>.01f) return false;
        if(!Run(200,false) || State->Cover!=Base || State->FreshSnow()!=0) return false;
    }
    return true;
}

// Simulate an entire eight-day year with the same runtime solver. Serialize
// mid-year and compare every subsequent tick without touching the player save.
bool CheckCalendar()
{
    auto* A=NewObject<UPristonCalendar>();
    A->Start(0,4292,EPristonSeason::Spring,false);
    UPristonCalendar* B=nullptr;
    int RainSeconds=0, SnowSeconds=0, Storms=0, LastEnd=0;
    bool bStorm=false;
    for (int I=1;I<=28801;++I)
    {
        const float OldCloud=A->Cloud;
        A->Advance(1.f,60.f,true);
        if (FMath::Abs(A->Cloud-OldCloud)>.021f || A->Hour<0 || A->Hour>=24.) return false;
        if (I%3600==1)
        {
            if (FMath::Abs(A->Hour-1./150.)>.001 || A->DayOfSeason()!=1+(I/3600)%2 ||
                int32(A->Season())!=(I/7200)%4) return false;
        }
        if (A->Rain>0) ++RainSeconds;
        if (A->Snow>0) ++SnowSeconds;
        const bool bNow=A->Rain>0 || A->Snow>0;
        if (bNow && !bStorm)
        {
            if (A->Cloud<.68f || I-LastEnd<705 || (A->Snow>0)!=(A->Season()==EPristonSeason::Winter))
                return false;
            ++Storms;
        }
        if (!bNow && bStorm) LastEnd=I;
        bStorm=bNow;
        if (B)
        {
            B->Advance(1.f,60.f,true);
            if (A->Hour!=B->Hour || A->Rain!=B->Rain || A->Snow!=B->Snow ||
                A->Cover!=B->Cover || A->Wind!=B->Wind || A->Weights!=B->Weights) return false;
        }
        if (I==7250)
        {
            TArray<uint8> Bytes;
            if (!UGameplayStatics::SaveGameToMemory(A,Bytes)) return false;
            B=Cast<UPristonCalendar>(UGameplayStatics::LoadGameFromMemory(Bytes));
            if (!B) return false;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("PristonTour calendar 3600s/day 8 days, %d storms, rain %ds, snow %ds, save/load matched"),
        Storms,RainSeconds,SnowSeconds);
    return RainSeconds>0 && SnowSeconds>0 && RainSeconds+SnowSeconds<5760;
}
}
#endif

// Exercise the controller through real key events, without moving the user's OS cursor.
void AMarketController::AdvanceTour(float Dt)
{
#if !UE_BUILD_SHIPPING
    auto* Player = Cast<ATraveler>(GetPawn());
    if (!Player) return;
    const FVector Here = Player->GetActorLocation();
    const double Now = FPlatformTime::Seconds();
    if (Stage>0 && Stage<7 && LastFrame>0) FrameTimes.Add((Now-LastFrame)*1000);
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
        if(K==EKeys::LeftMouseButton) CapturePointerInput(Event);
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
    const bool CheckPlayback=GetWorld()->AllowAudioPlayback() &&
        !FParse::Param(FCommandLine::Get(),TEXT("NoSound"));
    if (Elapsed>(Stage==16 || Stage==18 || Stage==25 || Stage==29 || Stage==31 || Stage==49 || Stage==79 || Stage==102 || Stage==115 ? 95 : 20)) { Fail(TEXT("timeout")); return; }
    if(Stage>=130 && Stage<150)
    {
        const auto* UI=CastChecked<AMarketHUD>(GetHUD());
        for(FKey K:{EKeys::LeftMouseButton,EKeys::Tab,EKeys::E,EKeys::Q,EKeys::L,EKeys::Escape})
            if(IsInputKeyDown(K)) Key(K,IE_Released);
        if(Elapsed<.68f) return;
        auto Press=[&](FKey K) { Key(K,IE_Pressed); Next(); };
        auto ClickAt=[&](FVector2D At) { TestCursor=At; Press(EKeys::LeftMouseButton); };
        auto Shot=[&](const TCHAR* Name)
        {
            if(bCapture) FScreenshotRequest::RequestScreenshot(FString(Name),true,false);
        };
        switch(Stage)
        {
        case 130:
            if(!UI->HasHudArt() || WideMap() || !RoutesOpen()) { Fail(TEXT("HUD startup")); return; }
            ClickAt(UI->MinimapCentre());
            break;
        case 131:
            if(!WideMap() || !Path.IsEmpty()) { Fail(TEXT("map click leaked")); return; }
            TestCursor.Reset();
            Press(EKeys::L);
            break;
        case 132:
            if(RoutesOpen() || UI->OverRoute(UI->RouteCenter())) { Fail(TEXT("route collapse")); return; }
            Shot(TEXT("MarketHudWide.png"));
            ClickAt(UI->SprintCentre());
            break;
        case 133:
            if(!Sprinting() || !Path.IsEmpty()) { Fail(TEXT("sprint control")); return; }
            Press(EKeys::E);
            break;
        case 134:
            if(Sprinting()) { Fail(TEXT("sprint key")); return; }
            TestCursor.Reset();
            Press(EKeys::Tab);
            break;
        case 135:
            if(WideMap() || !UI->LessonButton(EWaylightAction::FindTeacher).IsSet())
                { Fail(TEXT("map zoom or teacher")); return; }
            GetGameInstance()->GetSubsystem<UWaylightSession>()->Teach();
            Press(EKeys::Q);
            break;
        case 136:
            if(!ChoosingWaylight() || !UI->LessonButton(EWaylightAction::Fountain).IsSet() ||
                !UI->LessonButton(EWaylightAction::Gate).IsSet()) { Fail(TEXT("skill chooser")); return; }
            Shot(TEXT("MarketHudSkill.png"));
            Press(EKeys::Q);
            break;
        case 137:
            if(ChoosingWaylight() || !UI->TradeButton(ETradeAction::Bag).IsSet())
                { Fail(TEXT("skill close or inventory")); return; }
            Shot(TEXT("MarketHud.png"));
            ClickAt(*UI->TradeButton(ETradeAction::Bag));
            break;
        case 138:
            if(!BagOpen() || UI->OverMap(UI->LocalPixel(UI->MinimapCentre())))
                { Fail(TEXT("bag focus")); return; }
            Press(EKeys::Escape);
            break;
        case 139:
            if(BagOpen()) { Fail(TEXT("close inventory")); return; }
            ClickAt(UI->GraphicsCenter());
            break;
        case 140:
            if(!GraphicsOpen()) { Fail(TEXT("graphics slot")); return; }
            Press(EKeys::Escape);
            break;
        case 141:
            if(GraphicsOpen()) { Fail(TEXT("close graphics")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour HUD passed map, route collapse, sprint, skill, bag and graphics"));
            Stage=15;
            Elapsed=0;
            break;
        default: Fail(TEXT("unknown HUD stage"));
        }
        return;
    }
    if(Stage>=100 && Stage<130)
    {
        using A=ETradeAction;
        using I=ETradeItem;
        const auto* UI=CastChecked<AMarketHUD>(GetHUD());
        auto& Bag=*GetGameInstance()->GetSubsystem<UWaylightSession>();
        for(FKey K:{EKeys::LeftMouseButton,EKeys::V,EKeys::Escape,EKeys::I,EKeys::One,EKeys::Two,EKeys::Three})
            if(IsInputKeyDown(K)) Key(K,IE_Released);
        // The screenshot writer can delay input dispatch on the next frame.
        if(Elapsed<.58f || GetWorld()->GetRealTimeSeconds()<NextServiceClick) return;
        auto Press=[&](FKey K) { Key(K,IE_Pressed); Next(); };
        auto Select=[&](A Action,I Item=I::Count)
        {
            TestCursor=UI->TradeButton(Action,Item);
            if(!TestCursor.IsSet()) { Fail(TEXT("missing trade button")); return; }
            const auto* Hit=UI->TradeAt(UI->LocalPixel(*TestCursor));
            if(!Hit || Hit->Action!=Action || Hit->Item!=Item) { Fail(TEXT("trade hit box")); return; }
            Press(EKeys::LeftMouseButton);
        };
        auto Shot=[&](const TCHAR* Name)
        {
            if(bCapture) FScreenshotRequest::RequestScreenshot(FString(Name),true,false);
        };
        switch(Stage)
        {
        case 100: Press(EKeys::V); break;
        case 101: Select(A::FindReto); break;
        case 102:
            if(!InDialogue() || (Portrait && GetViewTarget()!=Portrait)) return;
            Shot(TEXT("MarketOutfit.png"));
            Select(A::Buy,I::Boots);
            break;
        case 103: Select(A::Buy,I::Belt); break;
        case 104: Select(A::Buy,I::Clasp); break;
        case 105:
            if(Bag.Coins()!=5 || Bag.Purchase(I::Clasp)) { Fail(TEXT("purchase guard")); return; }
            Press(EKeys::Escape); break;
        case 106: Press(EKeys::I); break;
        case 107: Select(A::Select,I::Boots); break;
        case 108: Select(A::Apply,I::Boots); break;
        case 109: Select(A::Select,I::Belt); break;
        case 110: Select(A::Apply,I::Belt); break;
        case 111: Select(A::Select,I::Clasp); break;
        case 112: Select(A::Apply,I::Clasp); break;
        case 113:
            if(Bag.Limit()!=6 || !Bag.Equipped(I::Boots) || Bag.ManaLimit()!=2 ||
               Bag.Sell(I::Boots) || Bag.UpdatePace(0,false,true)<1.09f) { Fail(TEXT("gear bonuses")); return; }
            Shot(TEXT("MarketBag.png"));
            Next();
            break;
        case 114: Select(A::FindLukas); break;
        case 115:
            if(!InDialogue() || (Portrait && GetViewTarget()!=Portrait)) return;
            Select(A::Preview);
            break;
        case 116:
            Shot(TEXT("MarketForge.png"));
            Select(A::CancelForge);
            break;
        case 117:
            if(Bag.Coins()!=5 || Bag.Quantity(I::Sunstone)!=1 || !Bag.Equipped(I::Clasp))
                { Fail(TEXT("cancelled forge spent items")); return; }
            Select(A::Preview);
            break;
        case 118: Select(A::Forge); break;
        case 119:
            if(Bag.Coins()!=3 || Bag.Quantity(I::Sunstone) || Bag.Quantity(I::Clasp) ||
               Bag.ManaLimit()!=3 || !Bag.Equipped(I::SunClasp) || Bag.Forge() || Bag.Purchase(I::Clasp))
                { Fail(TEXT("forge transaction")); return; }
            Shot(TEXT("MarketForged.png"));
            Press(EKeys::Escape);
            break;
        case 120:
            if(!Bag.Apply(I::Boots) || !Bag.Sell(I::Boots) || Bag.Quantity(I::Boots) ||
                Bag.UpdatePace(0,false,true)!=1 || !Bag.Buy() || !Bag.Buy() || !Bag.Buy() || Bag.Apply(I::Belt))
                { Fail(TEXT("unequip and capacity")); return; }
            Bag.Teach();
            Press(EKeys::Two);
            break;
        case 121:
            if(Bag.ManaNow()!=2 || Bag.Bottles()!=2 || Bag.Apply(I::SunClasp))
                { Fail(TEXT("mana slot or clasp removal")); return; }
            Press(EKeys::One);
            break;
        case 122:
            if(Bag.Quantity(I::Life)!=1) { Fail(TEXT("wasted life potion")); return; }
            Bag.UpdatePace(4,true,true);
            Press(EKeys::Three);
            break;
        case 123:
            if(Bag.Quantity(I::Endurance) || Bag.Stamina()!=100)
                { Fail(TEXT("stamina potion")); return; }
            Shot(TEXT("MarketOutfitBelt.png"));
            UE_LOG(LogTemp,Display,TEXT("PristonTour Outfit passed purchases, equipment, forge, cancellation, quick slots"));
            Stage=15;
            Elapsed=0;
            break;
        default: Fail(TEXT("unknown outfit stage"));
        }
        return;
    }
    if(Stage>=70 && Stage<=90)
    {
        // Exercise the real HUD rectangles through the same input path as a traveller.
        using E=EWaylightAction;
        const auto* UI=CastChecked<AMarketHUD>(GetHUD());
        auto& Lesson=*GetGameInstance()->GetSubsystem<UWaylightSession>();
        for(FKey K:{EKeys::LeftMouseButton,EKeys::Escape})
            if(IsInputKeyDown(K)) Key(K,IE_Released);
        if(Elapsed<.55f || GetWorld()->GetRealTimeSeconds()<NextServiceClick) return;
        auto BuyMana=[&]()
        {
            TestCursor=UI->TradeButton(ETradeAction::Buy,ETradeItem::Mana);
            if(!TestCursor.IsSet()) { Fail(TEXT("missing mana purchase")); return; }
            Key(EKeys::LeftMouseButton,IE_Pressed);
            Next();
        };
        auto Select=[&](E Action)
        {
            TestCursor=UI->LessonButton(Action);
            if(!TestCursor.IsSet() || UI->LessonAt(UI->LocalPixel(*TestCursor))!=Action)
            {
                Fail(TEXT("missing or overlapping Waylight button"));
                return;
            }
            Key(EKeys::LeftMouseButton,IE_Pressed);
            Next();
        };
        auto Shot=[&](const TCHAR* Name)
        {
            if(bCapture) FScreenshotRequest::RequestScreenshot(FString(Name),true,false);
        };
        switch(Stage)
        {
        case 70:
            for(TActorIterator<ATownGuide> It(GetWorld());It;++It)
            {
                if(SunwellCast::All()[It->ResidentIndex].Service!=SunwellCast::EService::Lesson) continue;
                ClickWorld(It->GetActorLocation());
                Next();
                return;
            }
            Fail(TEXT("missing teacher"));
            break;
        case 71:
            if(!InDialogue()) break;
            if(Lesson.Learned() || Lesson.Coins()!=12) { Fail(TEXT("initial lesson")); break; }
            Select(E::Teach);
            break;
        case 72:
            if(!Lesson.Learned() || !Lesson.Charged()) { Fail(TEXT("learning Waylight")); break; }
            Shot(TEXT("MarketLesson.png"));
            Select(E::Practise);
            break;
        case 73:
            if(InDialogue() || !bPickingLight) { Fail(TEXT("practice menu")); break; }
            Key(EKeys::Escape,IE_Pressed);
            Next();
            break;
        case 74:
            if(bPickingLight || !Lesson.Charged()) { Fail(TEXT("cancel practice")); break; }
            Select(E::Choose);
            break;
        case 75: Select(E::Fountain); break;
        case 76:
            if(Lesson.Charged() || Sparks.Num()<100 || !Path.IsEmpty() ||
                FVector::Dist2D(Sparks.Last(),MarketRoutes::Market)>120)
                { Fail(TEXT("fountain trail without movement")); break; }
            Shot(TEXT("MarketWaylight.png"));
            Select(E::Choose);
            break;
        case 77: Select(E::Gate); break;
        case 78:
            if(Sparks.IsEmpty() || FVector::Dist2D(Sparks.Last(),MarketRoutes::Market)>120 || NoticeText.IsEmpty())
                { Fail(TEXT("empty mana guard")); break; }
            Select(E::FindMerchant);
            break;
        case 79:
            if(!InDialogue()) break;
            if(SunwellCast::All()[Guide()->ResidentIndex].Service!=SunwellCast::EService::Potions)
                { Fail(TEXT("find Silvan")); break; }
            if(Portrait && GetViewTarget()!=Portrait) break;
            Shot(TEXT("MarketShop.png"));
            BuyMana();
            break;
        case 80:
            if(Lesson.Bottles()!=1 || Lesson.Coins()!=11) { Fail(TEXT("first draught")); break; }
            Shot(TEXT("MarketPurchase.png"));
            BuyMana();
            break;
        case 81:
            if(Lesson.Bottles()!=2 || Lesson.Coins()!=10 || Lesson.Buy() || UI->TradeButton(ETradeAction::Buy,ETradeItem::Mana).IsSet())
                { Fail(TEXT("potion capacity")); break; }
            Key(EKeys::Escape,IE_Pressed);
            Next();
            break;
        case 82: Select(E::Drink); break;
        case 83:
            if(!Lesson.Charged() || Lesson.Bottles()!=1) { Fail(TEXT("restore mana")); break; }
            Select(E::Drink);
            break;
        case 84:
            if(!Lesson.Charged() || Lesson.Bottles()!=1) { Fail(TEXT("full mana guard")); break; }
            Select(E::Choose);
            break;
        case 85: Select(E::Gate); break;
        case 86:
            if(FVector::Dist(Here,PlayerCameraManager->GetCameraLocation())<360)
                { Fail(TEXT("camera blocked after leaving Silvan")); break; }
            if(Lesson.Charged() || Sparks.IsEmpty() || !Path.IsEmpty() ||
                FMath::Abs(Sparks.Last().X-(MarketRoutes::GateX+440))>120)
                { Fail(TEXT("gate trail from market")); break; }
            Shot(TEXT("MarketGateTrail.png"));
            UE_LOG(LogTemp,Display,TEXT("PristonTour Waylight passed lesson, practice, cancel, two casts, merchant, coins and full mana"));
            Stage=15;
            Elapsed=0;
            break;
        default: Fail(TEXT("unknown lesson stage"));
        }
        return;
    }
    if (LightingStage != INDEX_NONE)
    {
        // Keep the starting camera still. Exercise the preview key, including midnight.
        if (IsInputKeyDown(EKeys::N)) Key(EKeys::N,IE_Released);
        if (IsInputKeyDown(EKeys::R)) Key(EKeys::R,IE_Released);
        TActorIterator<AMarketSquare> Square(GetWorld());
        if (!Square) { Fail(TEXT("missing market")); return; }
        GustLow=FMath::Min(GustLow,Square->WindStrength());
        GustHigh=FMath::Max(GustHigh,Square->WindStrength());
        if (LightingStage==4 && Elapsed>3.1f)
        {
            TInlineComponentArray<UPointLightComponent*> Torches(*Square);
            for (auto* Point : Torches)
            {
                if (Point->AttenuationRadius!=581) continue;
                FlameLow=FMath::Min(FlameLow,Point->Intensity);
                FlameHigh=FMath::Max(FlameHigh,Point->Intensity);
                break;
            }
        }
        if (Elapsed < 4) return;
        if (LightingStage==0 && !CheckTwilight()) { Fail(TEXT("natural light transitions")); return; }
        if (LightingStage==4)
        {
            const float Swing=FlameHigh/FMath::Max(FlameLow,1.f);
            if (Swing<1.025f || Swing>1.225f || GustHigh-GustLow<.35f)
                { Fail(TEXT("torch flicker or changing wind")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour flame min=%.0f max=%.0f wind=%.2f..%.2f"),
                FlameLow,FlameHigh,GustLow,GustHigh);
        }
        const double Times[] = {15.,15.,15.,17.25,22.,6.75,12.};
        const TCHAR* Views[] = {TEXT("Afternoon"),TEXT("Rain"),TEXT("Clearing"),TEXT("Sunset"),TEXT("Night"),TEXT("Dawn"),TEXT("Noon")};
        const double Hour = Square->Hour();
        if (Hour <= Times[LightingStage] || Hour > Times[LightingStage]+.32)
            { Fail(TEXT("clock or preview input")); return; }
        TInlineComponentArray<UPointLightComponent*> Points(*Square);
        Points.RemoveAll([](const UPointLightComponent* Point){ return !Point->IsVisible(); });
        int32 Lit = 0;
        for (const auto* Point : Points) if (Point->Intensity > 0) ++Lit;
        const bool bClear=LightingStage==0 || LightingStage==2 || LightingStage==6;
        if (!Square->WeatherReady() || FMath::Abs(Square->RainAmount()-(LightingStage==1?1.f:0.f))>.01 ||
            (LightingStage==1 && Square->Wetness()<.95f) || (LightingStage==2 && Square->Wetness()<.55f) ||
            (LightingStage==6 && Square->Wetness()>.08f))
            { Fail(TEXT("rain, drying or wind")); return; }
        const auto& Light=Square->NightLevels();
        UE_LOG(LogTemp,Display,TEXT("PristonTour %s street=%.3f fire=%.3f windows=%.3f/%.3f/%.3f"),
            Views[LightingStage],Light.Street,Light.Fire,Light.Supper,Light.Evening,Light.Late);
        if ((LightingStage==3 || LightingStage==5) &&
            !(Light.Supper>Light.Street && Light.Street>Light.Fire && Light.Fire>Light.Evening &&
              Light.Evening>Light.Late && Light.Supper<1 && Light.Late<.01f))
            { Fail(TEXT("staggered dawn or dusk")); return; }
        if ((bClear && Light.Supper>0) || (LightingStage==4 && Light.Late<.999f))
            { Fail(TEXT("window end levels")); return; }
        if (Points.IsEmpty() || Lit != (bClear ? 1 : Points.Num()))
            { Fail(TEXT("lamp fade")); return; }
        UE_LOG(LogTemp,Display,TEXT("PristonTour %s hour=%.3f lit=%d/%d rain=%.2f wet=%.2f wind=%.2f"),
            Views[LightingStage],Hour,Lit,Points.Num(),Square->RainAmount(),Square->Wetness(),Square->WindStrength());
        if (bCapture) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Market%s.png"),Views[LightingStage]),true,false);
        if (++LightingStage == UE_ARRAY_COUNT(Times)) LightingStage = INDEX_NONE;
        else Key(LightingStage<=2?EKeys::R:EKeys::N,IE_Pressed);
        Elapsed = 0;
        return;
    }
    if (SeasonStage != INDEX_NONE)
    {
        for (FKey K : {EKeys::F,EKeys::R,EKeys::N})
            if (IsInputKeyDown(K)) Key(K,IE_Released);
        auto* State=GetGameInstance()->GetSubsystem<UPristonClimate>()->GetCalendar();
        TActorIterator<AMarketSquare> Town(GetWorld());
        if (!Town) { Fail(TEXT("missing market")); return; }
        if (SeasonStage==1 && Elapsed>=1.45f && Elapsed-Dt<1.45f &&
            (State->Weights.G<.24f || State->Weights.G>.71f))
            { Fail(TEXT("season did not blend")); return; }
        struct FSeasonView
        {
            const TCHAR* Name;
            int Index;
            bool bSnow;
            FKey NextKey;
            float ExpectedCover=0;
            int ExtraSeconds=0;
        };
        const FSeasonView Views[]={
            {TEXT("Spring"),0,false,EKeys::F},
            {TEXT("Summer"),1,false,EKeys::F},
            {TEXT("Autumn"),2,false,EKeys::F},
            {TEXT("Winter"),3,false,EKeys::R,.48f},
            {TEXT("SnowStart"),3,true,EKeys::Invalid,.495f},
            {TEXT("SnowBuilding"),3,true,EKeys::Invalid,.74f,38},
            {TEXT("Snow"),3,true,EKeys::N,1.f,45},
            {TEXT("SnowDusk"),3,true,EKeys::N,1.f},
            {TEXT("SnowNight"),3,true,EKeys::R,1.f},
            {TEXT("AfterSnow"),3,false,EKeys::Invalid,.997f},
            {TEXT("Settling"),3,false,EKeys::Invalid,.74f,188},
            {TEXT("WinterRest"),3,false,EKeys::F,.48f,198},
            {TEXT("Thaw"),0,false,EKeys::Invalid}
        };
        const auto& View=Views[SeasonStage];
        // Simulate the long waits in the isolated tour calendar, then give
        // the materials and camera three seconds to settle before capture.
        if (Elapsed>=1 && Elapsed-Dt<1)
            for(int I=0;I<View.ExtraSeconds;++I) State->Advance(1.f,Town->CycleMinutes,false);
        if (Elapsed<4) return;
        if (SeasonStage==0 && (!FMath::IsNearlyEqual(Town->CycleMinutes,60.f) || !CheckCalendar()))
            { Fail(TEXT("60-minute day, natural year or save/load")); return; }
        if (SeasonStage==0 && !CheckSnowpack()) { Fail(TEXT("snow depth over repeated flurries")); return; }
        UE_LOG(LogTemp,Display,TEXT("PristonTour %s season=%d hour=%.3f snow=%.3f cover=%.3f wet=%.3f"),
            View.Name,int32(State->Season()),State->Hour,State->Snow,State->Cover,State->Wet);
        if (!Town->WeatherReady() || int32(State->Season())!=View.Index || State->Weights.Component(View.Index)<.999f ||
            FMath::Abs(State->Snow-(View.bSnow?1.f:0.f))>.01f || State->Rain>.001f ||
            FMath::Abs(State->Cover-View.ExpectedCover)>.012f ||
            (View.bSnow && View.NextKey==EKeys::R && State->Hour<22) ||
            (SeasonStage==UE_ARRAY_COUNT(Views)-1 && State->Wet<.35f))
            { Fail(TEXT("season, flurry, settling or thaw")); return; }
        if (bCapture) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Market%s.png"),View.Name),true,false);
        if (++SeasonStage==UE_ARRAY_COUNT(Views)) SeasonStage=INDEX_NONE;
        else if (View.NextKey.IsValid()) Key(View.NextKey,IE_Pressed);
        Elapsed=0;
        return;
    }
    if (TownView != INDEX_NONE)
    {
        // Let exposure, TAA and shadow cascades settle at each inspection point.
        struct FView { const TCHAR* Name; FVector Eye, Focus; float FOV; };
        const FView Views[] = {
            {TEXT("Fountain"),{-540,-395,333},{0,0,104},63},
            {TEXT("River"),{2430,-1810,110},{2470,51,-108},77},
            {TEXT("Flame"),{-1230,-234,317},{-757,-426,246},61},
            {TEXT("Avenue"),{-1970,34,486},{635,-1,117},81},
            {TEXT("Gables"),{2520,1146,629},{4060,2083,668},77},
            {TEXT("District"),{-7010,-3730,8550},{200,0,190},80},
            {TEXT("SunGate"),{-3550,150,484},{-5550,0,622},72},
            {TEXT("Shops"),{270,1320,272},{300,2460,236},77},
            {TEXT("Belfry"),{-1225,394,517},{-3780,-615,1042},74},
            {TEXT("Dial"),{-2950,-460,1055},{-3780,-615,1127},52},
            {TEXT("CartLane"),{-1387,2065,407},{-2790,1060,265},79},
            {TEXT("Cathedral"),{976,-408,437},{3950,0,834},76},
            {TEXT("Canal"),{2261,-2314,312},{2540,0,162},75},
            {TEXT("Pottery"),{270,2031,167},{331,2675,135},92},
            {TEXT("Guildhall"),{-1044,479,462},{-2460,1760,467},72},
            {TEXT("Timber"),{1350,2020,242},{1332,2408,199},79},
            {TEXT("Workshop"),{367,-423,929},{367,2590,452},70},
            {TEXT("Roofline"),{2735,-3538,1280},{4330,-2552,651},77},
            {TEXT("Lake"),{-388,5907,633},{2038,10100,145},79},
            {TEXT("Promenade"),{2515,6250,301},{8630,6720,327},81},
            {TEXT("Flags"),{2750,0,2100},{4068,0,2070},74},
            {TEXT("FlagsLater"),{2750,0,2100},{4068,0,2070},74},
            {TEXT("Orchard"),{-9720,-235,617},{-10412,2390,281},80},
            {TEXT("Linden"),{9790,11970,691},{10885,9090,807},80},
            {TEXT("Quay"),{-13120,13690,430},{-12500,11020,475},73},
            {TEXT("Basin"),{1900,24000,17050},{0,0,0},81},
            {TEXT("Cherry"),{358,410,352},{1368,987,392},67},
            {TEXT("Harbour"),{6780,10900,605},{8530,7840,368},74},
            {TEXT("GateFront"),{-4040,504,398},{-5550,0,531},83},
            {TEXT("Door"),{-4900,-56,222},{-5550,0,231},67},
            {TEXT("Hearth"),{-7650,-790,478},{-6290,120,340},81},
            {TEXT("Bonfire"),{-6090,172,287},{-6810,0,168},75},
            {TEXT("Curtain"),{-4270,-2430,1341},{-5550,-1440,312},86},
            {TEXT("CrossStreet"),{4830,3600,347},{7760,3600,134},77},
            {TEXT("Towpath"),{2290,6740,482},{1904,4995,59},80},
            {TEXT("Court"),{-8020,2530,3750},{-5920,0,153},77},
            {TEXT("Bank"),{-1990,10380,684},{-4500,10350,877},82},
            {TEXT("Inscription"),{-3130,10335,241},{-4250,10350,321},68},
            {TEXT("Assembly"),{-4070,10414,492},{-1520,10350,975},82},
            {TEXT("Institutions"),{-3025,10453,481},{-3100,7810,464},105},
            {TEXT("Registry"),{-4520,8730,281},{-4610,7560,487},97},
            {TEXT("Treasury"),{-1670,8950,301},{-1570,7570,534},93},
            {TEXT("BankFlag"),{-3580,9410,1496},{-4770,10279,1571},73},
            {TEXT("Square"),{-2210,14610,4130},{-3150,9810,65},73},
            {TEXT("Smoke"),{-3016,371,1243},{-3770,2196,1190},77},
            {TEXT("SmokeLater"),{-3016,371,1243},{-3770,2196,1190},77},
            {TEXT("Lakeside"),{255,16048,1516},{-3080,9920,829},73},
            {TEXT("University"),{14050,-9950,781},{14100,-13350,861},78},
            {TEXT("Reading"),{13990,-11190,238},{13485,-11940,168},74},
            {TEXT("Book"),{14739,-11720,224},{14712,-11940,119},77},
            {TEXT("Colonnade"),{14340,-11330,237},{15429,-12120,207},84},
            {TEXT("Campus"),{16036,-8834,4235},{14000,-12200,447},74},
            {TEXT("Ramparts"),{-1922,326,3860},{-5450,-87,158},81},
            {TEXT("Turret"),{-4760,3520,667},{-5550,2290,495},84},
            {TEXT("SunBell"),{1789,-1229,511},{1260,-2590,601},90},
            {TEXT("Skiff"),{-25,8090,325},{545,7500,-92},73},
            {TEXT("Reeds"),{2124,7318,15},{1570,7000,-49},72},
            {TEXT("Meadow"),{10160,-1923,64},{9660,-1524,101},76},
            {TEXT("Verge"),{9910,-1771,368},{10505,-2304,104},83},
            {TEXT("Gallery"),{-705,-10860,282},{-2450,-9660,459},64},
            {TEXT("Lantern"),{421,-993,417},{771,-427,283},58},
            {TEXT("Rooftops"),{-1032,826,1450},{-1900,2630,578},76},
            {TEXT("StarwaterCourt"),{4490,6190,1090},{4400,8150,104},79},
            {TEXT("Arcade"),{3620,6520,282},{4310,8180,169},77},
            {TEXT("Pines"),{4420,7810,439},{3510,9090,362},67},
            {TEXT("Lindens"),{2370,1450,536},{1703,2760,447},78},
            {TEXT("Weave"),{1940,-621,305},{2190,-439,314},48},
            {TEXT("Standard"),{-4410,10140,1839},{-4885,10439,1842},55},
            {TEXT("Arch"),{2300,-11980,32},{2450,-10780,86},69},
            {TEXT("Mill"),{1150,-10800,581},{3150,-10717,253},79},
            {TEXT("Wheel"),{1986,-10174,241},{2720,-9790,76},74},
            {TEXT("Cellar"),{1405,-1940,108},{1192,-2324,109},55},
            {TEXT("Cooper"),{1080,-1855,135},{1165,-2325,102},56},
            {TEXT("TavernFront"),{1438,-1809,223},{1270,-2370,230},81},
            {TEXT("Summits"),{4761,7880,481},{8500,21000,1890},62},
            {TEXT("Shore"),{-334,5840,530},{2160,11900,620},65},
            {TEXT("Grain"),{3012,-10449,110},{3420,-10153,66},52},
            {TEXT("Landing"),{6130,13500,910},{8785,8312,430},65},
            {TEXT("BellLane"),{1848,-1378,417},{667,-2410,476},83},
            {TEXT("InnDoor"),{1463,-1835,137},{1270,-2400,164},77},
            {TEXT("Carving"),{1486,-2038,132},{1331,-2400,138},55},
            {TEXT("Casks"),{1080,-1855,135},{1165,-2325,102},56},
            {TEXT("BellGable"),{1789,-1229,511},{1260,-2590,601},90},
            {TEXT("Workshops"),{-851,-1637,525},{-129,-2520,479},86},
            {TEXT("LaneWalk"),{-1212,-1996,163},{228,-2110,166},74},
            {TEXT("Jetty"),{555,-1987,145},{267,-2342,276},80},
            {TEXT("AtTheCut"),{1830,-1940,167},{1102,-2450,260},79},
            {TEXT("FromTheQuay"),{2487,-1491,582},{1043,-2390,485},77},
            {TEXT("BellRoofs"),{1072,-760,1751},{545,-2425,234},76},
            {TEXT("AlongTheStalls"),{1517,-2026,163},{275,-2028,209},75},
            {TEXT("Coping"),{335,-181,147},{143,16,86},66},
            {TEXT("Parapet"),{2255,-152,126},{2599,-227,92},68},
            {TEXT("Awning"),{544,-1123,161},{224,-1760,163},64},
            {TEXT("Traveller"),{-320,44,106},{-555,-136,95},70},
            {TEXT("Satchel"),{-845,-309,122},{-555,-136,101},68},
            {TEXT("MillDeck"),{3240,-10956,645},{2385,-10800,119},74},
            {TEXT("MillLanding"),{1412,-10700,450},{2850,-10800,145},75},
            {TEXT("Towpath"),{2090,-9445,870},{2480,-10980,110},75},
            {TEXT("RiverCrossing"),{1410,-3760,560},{2500,-3600,80},73},
            {TEXT("MarketCrossing"),{3477,44,565},{2450,0,100},78},
            {TEXT("RiverMouth"),{2350,5244,923},{2460,7240,53},71},
            {TEXT("LakeShore"),{-388,5907,633},{2038,10100,145},79},
            {TEXT("LakePier"),{6780,10900,605},{8530,7840,368},74}
        };
        const bool bRiver=FParse::Param(FCommandLine::Get(),TEXT("RiverViews"));
        const bool bLane=FParse::Param(FCommandLine::Get(),TEXT("LaneViews"));
        const bool bAlpine=FParse::Param(FCommandLine::Get(),TEXT("AlpineViews"));
        const bool bCourt=FParse::Param(FCommandLine::Get(),TEXT("CourtViews"));
        const bool bDetail=FParse::Param(FCommandLine::Get(),TEXT("DetailViews"));
        const bool bCollege=FParse::Param(FCommandLine::Get(),TEXT("CollegeViews"));
        const bool bCivic=FParse::Param(FCommandLine::Get(),TEXT("CivicViews"));
        const bool bGate=FParse::Param(FCommandLine::Get(),TEXT("GateViews"));
        const bool bLake=FParse::Param(FCommandLine::Get(),TEXT("LakeViews"));
        if (TownView==0 && (bRiver || bLane || bAlpine || bCourt || bDetail || bCollege || bCivic || bGate || bLake))
        {
            const TCHAR* First=bRiver ? TEXT("MillDeck") : bLane ? TEXT("BellLane") : bAlpine ? TEXT("Cellar") : bCourt ? TEXT("StarwaterCourt") : bDetail ? TEXT("SunBell") : bCollege ? TEXT("University") : bCivic ? TEXT("Bank") : bGate ? TEXT("GateFront"):TEXT("Lake");
            while(TownView<UE_ARRAY_COUNT(Views) && FCString::Strcmp(Views[TownView].Name,First)!=0)
                ++TownView;
        }
        else if (TownView > 0 && Elapsed < 1.2f) return;
        else if (TownView > 0 && Elapsed-Dt < 1.2f)
        {
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Market%s.png"),Views[TownView-1].Name),false,false);
            return;
        }
        else if (TownView > 0 && Elapsed < 1.6f) return;
        if (TownView == UE_ARRAY_COUNT(Views) ||
                 (!bRiver && FCString::Strcmp(Views[TownView].Name,TEXT("MillDeck"))==0) ||
                 (!bLane && FCString::Strcmp(Views[TownView].Name,TEXT("BellLane"))==0) ||
                 (!bAlpine && FCString::Strcmp(Views[TownView].Name,TEXT("Cellar"))==0) ||
                 (bDetail && !bCourt && FCString::Strcmp(Views[TownView].Name,TEXT("StarwaterCourt"))==0) ||
                 (bLake && !bGate && !bCivic && FCString::Strcmp(Views[TownView].Name,TEXT("GateFront"))==0) ||
                 (bGate && !bCivic && !bCollege && FCString::Strcmp(Views[TownView].Name,TEXT("Bank"))==0) ||
                 (bCollege && !bDetail && FCString::Strcmp(Views[TownView].Name,TEXT("SunBell"))==0) ||
                 (bCivic && !bCollege && FCString::Strcmp(Views[TownView].Name,TEXT("University"))==0))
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
    // Use the real HUD and input bindings on both sides of each doorway.
    // Skip the long inter-district walks already covered by BankWalk /
    // CollegeWalk, and verify the new tavern path from the player start.
    if(Stage==0 && FParse::Param(FCommandLine::Get(),TEXT("RoomWalk")) && RoomPhase<18)
    {
        if(IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
        if(Elapsed<.48f) return;
        const int Door=1+RoomPhase/6;
        const auto* UI=CastChecked<AMarketHUD>(GetHUD());
        TActorIterator<AMarketSquare> Town(GetWorld());
        const FVector Landing=MarketPlaces::Threshold(Door);
        const FVector Aisle=MarketPlaces::Floor(Door)+FVector(140,0,0);
        if(!Town) { Fail(TEXT("missing room owner")); return; }
        switch(RoomPhase%6)
        {
            case 0:
                if(RoomPhase==0)
                {
                    if(Elapsed<4 || UNavigationSystemV1::IsNavigationBeingBuiltOrLocked(GetWorld())) return;
                    Origin=Here;
                    const auto* ToInn=UNavigationSystemV1::FindPathToLocationSynchronously(
                        GetWorld(),Player->GetNavAgentLocation(),MarketPlaces::Threshold(MarketPlaces::Inn),Player);
                    if(!ToInn || ToInn->IsPartial() || ToInn->PathPoints.Num()<2)
                        { Fail(TEXT("tavern threshold")); return; }
                }
                if(Door==MarketPlaces::Inn)
                {
                    if(!UI->OverHall(UI->HallCenter())) { Fail(TEXT("missing tavern route")); return; }
                    TestCursor=UI->HallCenter();
                    Key(EKeys::LeftMouseButton,IE_Pressed);
                }
                else Player->SetActorLocation(Landing+FVector(0,0,100),false,nullptr,ETeleportType::TeleportPhysics);
                break;
            case 1:
                if(Door==MarketPlaces::Inn)
                {
                    if(!Path.IsEmpty() || Player->GetVelocity().Size2D()>2) return;
                    if(FVector::Dist2D(Here,Landing)>65) { Fail(TEXT("tavern arrival")); return; }
                    UE_LOG(LogTemp,Display,TEXT("PristonTour walked from the market to the inn in %.1fs"),Elapsed);
                }
                if(MarketPlaces::Nearby(Here)!=Door || !UI->OverHall(UI->HallCenter()))
                    { Fail(TEXT("entry prompt")); return; }
                TestCursor=UI->HallCenter();
                Key(EKeys::LeftMouseButton,IE_Pressed);
                break;
            case 2:
                if(Room!=Door || FVector::Dist2D(Here,MarketPlaces::Entry(Door))>25 || !Town->WeatherReady())
                    { Fail(TEXT("room entry or precipitation")); return; }
                ClickWorld(Aisle);
                break;
            case 3:
                if(!Path.IsEmpty() || Elapsed<1.65f) return;
                if(FVector::Dist2D(Here,Aisle)>49 || FMath::Abs(Here.Z-90)>29)
                    { Fail(TEXT("walk inside room")); return; }
                if(bCapture)
                {
                    const TCHAR* Views[]={TEXT("MarketTill.png"),TEXT("MarketStacks.png"),TEXT("MarketTaproom.png")};
                    FScreenshotRequest::RequestScreenshot(Views[Door-1],true,false);
                }
                break;
            case 4:
                TestCursor=UI->HallCenter();
                Key(EKeys::LeftMouseButton,IE_Pressed);
                break;
            case 5:
                if(Room || FVector::Dist2D(Here,Landing)>35 || !Town->WeatherReady() ||
                   FMath::Abs(Player->Heading()-6)>1 || FMath::Abs(Player->Distance()-2180)>1)
                    { Fail(TEXT("return to street")); return; }
                UE_LOG(LogTemp,Display,TEXT("PristonTour visited %s and restored street view"),MarketPlaces::Name(Door));
                if(Door==MarketPlaces::Library || Door==MarketPlaces::Inn)
                    Player->SetActorLocation(Origin,false,nullptr,ETeleportType::TeleportPhysics);
                break;
        }
        ++RoomPhase;
        Elapsed=0;
        return;
    }
    switch (Stage)
    {
        case 0:
        {
            // Runtime-generated tiles can outlast warm-up on a busy machine.
            // Measure the complete connected surface, never a partial build.
            if (Elapsed < 4 || UNavigationSystemV1::IsNavigationBeingBuiltOrLocked(GetWorld())) break;
            if(!PristonGraphics::Matches(Graphics)) { Fail(TEXT("initial graphics preset")); return; }
            if(!CheckRoundOvers()) { Fail(TEXT("rounded edges, normals or bounds")); return; }
            if (!Guide()) { Fail(TEXT("missing guide")); return; }
            if(FParse::Param(FCommandLine::Get(),TEXT("SoundCheck")) && !FSunwellSound::Check())
                { Fail(TEXT("sound zones or waveform levels")); return; }
            if (FParse::Param(FCommandLine::Get(),TEXT("ClimateTravel")))
            {
                // The standalone test visits the same map twice. Keep only a
                // weak witness across the teardown of the entire first world.
                static TWeakObjectPtr<UPristonCalendar> BeforeTravel;
                static double Departure = 0;
                auto* State = GetGameInstance()->GetSubsystem<UPristonClimate>()->GetCalendar();
                if (BeforeTravel.IsExplicitlyNull())
                {
                    BeforeTravel = State;
                    Departure = State->Hour;
                    while (State->Season()!=EPristonSeason::Winter) State->NextSeason();
                    State->ToggleShower();
                    UGameplayStatics::OpenLevel(this,GetWorld()->GetOutermost()->GetFName());
                    return;
                }
                // Recast can take longer than the four-second warm-up.
                // Measure the expected clock delta from the new controller's
                // accumulated game ticks, including the wait for navigation.
                const double Delta=FMath::Fmod(State->Hour-Departure+24.,24.);
                const double Expected=Elapsed*24./3600.;
                UE_LOG(LogTemp,Display,TEXT("PristonTour travel ticks=%.3fs delta=%.6fh expected=%.6fh"),Elapsed,Delta,Expected);
                if (BeforeTravel.Get()!=State || State->Season()!=EPristonSeason::Winter ||
                    State->Snow<.99f || FMath::Abs(Delta-Expected)>.001)
                    { Fail(TEXT("calendar reset or advanced at the wrong rate on travel")); return; }
                UE_LOG(LogTemp,Display,TEXT("PristonTour map travel retained the calendar %.3f to %.3f snow=%.2f"),
                    Departure,State->Hour,State->Snow);
            }
            TActorIterator<AMarketSquare> Square(GetWorld());
            if (!Square || !Square->SunGate || Square->SunGate->GetBounds().BoxExtent.Z < 600)
                { Fail(TEXT("Sun Gate mesh or scale")); return; }
            if (!Square->Cathedral || Square->Cathedral->GetBounds().BoxExtent.Z < 1000 || !Square->ShopRoof)
                { Fail(TEXT("cathedral or shop")); return; }
            if (!Square->CraftPaint || !Square->LeafPaint || !Square->KilnRoof)
                { Fail(TEXT("missing workshop art")); return; }
            if (!Square->WeatherReady() || Square->WindStrength()<=0)
                { Fail(TEXT("weather materials or wind")); return; }
            TInlineComponentArray<UPointLightComponent*> Fixtures(*Square);
            int PoleCount=0, TorchCount=0, HearthCount=0;
            for (auto* Point:Fixtures)
            {
                if (Point->AttenuationRadius==1040)
                {
                    if ((Point->Intensity>0)!=(Square->NightLevels().Fire>0))
                        { Fail(TEXT("court fire and daylight disagree")); return; }
                    ++HearthCount;
                }
                if (Point->AttenuationRadius==581) ++TorchCount;
                if (Point->AttenuationRadius!=675 && Point->AttenuationRadius!=581) continue;
                const FVector P=Point->GetRelativeLocation();
                if (MarketRoutes::Verge(P.X,P.Y)<40)
                {
                    UE_LOG(LogTemp,Error,TEXT("Blocked street at %s"),*P.ToString());
                    Fail(TEXT("light in carriageway")); return;
                }
                ++PoleCount;
            }
            if (PoleCount<40 || PoleCount>=216 || TorchCount<=8 || HearthCount!=1)
                { Fail(TEXT("street fixtures and fire court")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour %d post lamps, %d torches, %d hearth"),PoleCount-TorchCount,TorchCount,HearthCount);
            auto CrossWall=[&](double Y)
            {
                const FVector A(MarketRoutes::GateX-494,Y,0),B(MarketRoutes::GateX+494,Y,0);
                const auto* Pass=UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(),A,B,Player);
                return Pass && !Pass->IsPartial() && Pass->PathPoints.Num()>=2 && Pass->GetPathLength()<1030;
            };
            if(!CrossWall(0)) { Fail(TEXT("gate threshold")); return; }
            for(int Passage : MarketRoutes::CrossStreets)
                if(!CrossWall(Passage)) { Fail(TEXT("open cross street")); return; }
            for(int S : {-1,1})
            {
                const double Y=S*MarketRoutes::WallEnd;
                if(!GetWorld()->LineTraceTestByChannel(FVector(-5900,Y,149),FVector(-5240,Y,149),ECC_Pawn) ||
                    !CrossWall(Y+S*555)) { Fail(TEXT("gatehouse end or bypass")); return; }
            }
            const auto& College=CivicSquare::University;
            for(const FVector& P : {College.Landing(), FVector(13600,-11560,0),FVector(14600,-11560,0)})
            {
                const auto* Walk=UNavigationSystemV1::FindPathToLocationSynchronously(
                    GetWorld(),Player->GetNavAgentLocation(),P,Player);
                if(!Walk || Walk->IsPartial() || Walk->PathPoints.Num()<2)
                    { Fail(TEXT("university reading court")); return; }
            }
            UE_LOG(LogTemp,Display,TEXT("PristonTour both wall ends, five clear streets and university passed"));
            if(!GetWorld()->LineTraceTestByChannel(FVector(-5920,608,130),FVector(-5250,608,130),ECC_Pawn) ||
               !GetWorld()->LineTraceTestByChannel(FVector(-5920,-608,130),FVector(-5250,-608,130),ECC_Pawn))
                { Fail(TEXT("gate wall connection")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour %d posts clear rain=%.2f wet=%.2f wind=%.2f"),
                PoleCount,Square->RainAmount(),Square->Wetness(),Square->WindStrength());
            TInlineComponentArray<UStaticMeshComponent*> Buildings(*Square);
            int32 Homes=0;
            for (UStaticMesh* Model : {Square->Guildhall.Get(),Square->Weaver.Get(),Square->Malthouse.Get(),
                Square->SunBell.Get(),Square->FishingSkiff.Get(),Square->CountingHouse.Get(),Square->Dyers.Get(),Square->KilnRoof.Get()})
            {
                if (!Model || Model->GetNumLODs()!=3) { Fail(TEXT("market model LODs")); return; }
                int32 Count=0;
                for (const auto* Mesh : Buildings)
                {
                    if (Mesh->GetStaticMesh()!=Model) continue;
                    if (Mesh->GetMaterial(0)!=Square->ClimateMaterial(Square->CraftPaint)) { Fail(TEXT("building material")); return; }
                    ++Count;
                }
                if (!Count) { Fail(TEXT("unused building model")); return; }
                if (Model==Square->FishingSkiff && Count!=5) { Fail(TEXT("fishing boats")); return; }
                if (Model!=Square->KilnRoof && Model!=Square->FishingSkiff) Homes+=Count;
            }
            UE_LOG(LogTemp,Display,TEXT("PristonTour %d craft houses and pottery roof, three LODs each"),Homes);
            for (int Y : {MarketRoutes::MillBridge,-7200,-3600,0,3600,6230})
            {
                // Check the physical layout even during daylight. Sun Mill
                // has bare parapets, the other bridges have diagonal posts.
                const int ExpectedPerRail=Y==MarketRoutes::MillBridge ? 0 : 1;
                int RailLights[2]={};
                for(const auto* Point:Fixtures)
                {
                    const FVector Offset=Point->GetRelativeLocation()-FVector(2450,Y,0);
                    if(FMath::Abs(Offset.X)>430 || FMath::Abs(Offset.Y)>440) continue;
                    const int Side=Offset.Y<0 ? -1 : 1;
                    if(FMath::Abs(Offset.X-400.*Side)>1. || FMath::Abs(Offset.Y)<290)
                        { Fail(TEXT("unexpected light on bridge deck or landing")); return; }
                    ++RailLights[Side>0 ? 1 : 0];
                }
                if(RailLights[0]!=ExpectedPerRail || RailLights[1]!=ExpectedPerRail)
                    { Fail(TEXT("bridge lantern spacing")); return; }
                const auto* Crossing = UNavigationSystemV1::FindPathToLocationSynchronously(
                    GetWorld(),FVector(1660,Y,0),FVector(3380,Y,0),Player);
                if (!Crossing || Crossing->IsPartial() || Crossing->PathPoints.Num()<2 || Crossing->GetPathLength()>1790)
                    { Fail(TEXT("bridge crossing")); return; }
            }
            for (const FVector& Goal : {AMarketSquare::PotteryOrigin(),MarketPortal::Landing(),FVector(0,-3550,0),
                FVector(-5030,0,0),FVector(3500,0,0),FVector(3250,-3600,0),FVector(3250,3600,0)})
            {
                const auto* LanePath = UNavigationSystemV1::FindPathToLocationSynchronously(
                    GetWorld(),Player->GetNavAgentLocation(),Goal,Player);
                if (!LanePath || LanePath->IsPartial() || LanePath->PathPoints.Num()<2)
                    { Fail(TEXT("outer lane navigation")); return; }
            }
            for(const auto& Site:CivicSquare::Offices)
            {
                const auto* Walk=UNavigationSystemV1::FindPathToLocationSynchronously(
                    GetWorld(),Player->GetNavAgentLocation(),Site.Landing(),Player);
                FHitResult Face;
                const FVector Height(0,0,150);
                if(!Walk || Walk->IsPartial() || Walk->PathPoints.Num()<2 ||
                    !GetWorld()->LineTraceSingleByChannel(Face,Site.Landing()+Height,Site.Centre+Height,ECC_Visibility) ||
                    !Face.GetComponent() || !Face.GetComponent()->ComponentHasTag(Site.Id))
                    { Fail(Site.Name); return; }
            }
            UE_LOG(LogTemp,Display,TEXT("PristonTour four civic entrances, %d active chimneys"),Square->ActiveFlues());
            const double Area=ReachableSquareMetres(GetWorld(),Player->GetNavAgentLocation());
            UE_LOG(LogTemp,Display,TEXT("PristonTour reachable %.1f m2, %.2fx original total footprint"),Area,Area/(119.*119.));
            if (Area<4*119*119) { Fail(TEXT("insufficient connected land")); return; }
            for (const FVector& Goal : {FVector(830,8110,0),FVector(-7970,10360,0),FVector(-12500,13860,0),
                FVector(8000,9910,0),FVector(16150,15110,0),FVector(-17200,-7200,0),FVector(17300,-7200,0),
                FVector(-7750,-14100,0),FVector(3450,-10800,0)})
            {
                const auto* RouteToLake=UNavigationSystemV1::FindPathToLocationSynchronously(
                    GetWorld(),Player->GetNavAgentLocation(),Goal,Player);
                if (!RouteToLake || RouteToLake->IsPartial() || RouteToLake->PathPoints.Num()<2)
                {
                    UE_LOG(LogTemp,Error,TEXT("Unreachable goal %s"),*Goal.ToString());
                    Fail(TEXT("lake ward navigation")); return;
                }
            }
            UE_LOG(LogTemp,Display,TEXT("PristonTour cathedral, shop, six bridges, outer wards and five piers passed"));
            // The east stall divides two walkable lanes. The house beyond blocks both movement and camera.
            const auto* Detour = UNavigationSystemV1::FindPathToLocationSynchronously(
                GetWorld(),FVector(250,-1420,0),FVector(250,-2130,0),Player);
            if (!Detour || Detour->IsPartial() || Detour->PathPoints.Num()<3)
                { Fail(TEXT("market stall navigation")); return; }
            const FVector Lane(150,-2130,130), Wall(150,-2630,130);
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
            if (!Path.IsEmpty() || Player->GetVelocity().Size2D()>2) break;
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
                Elapsed=0;
                break;
            }
            // Count completed camera ticks after dispatch, even at low frame rates.
            if(Elapsed-Dt<.38f) break;
            if(FMath::Abs(Player->ActualZoom()-Player->Distance())>3.f) { Fail(TEXT("zoom settling")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour heading=%.1f distance=%.1f"),Player->Heading(),Player->Distance());
            if (!FMath::IsNearlyEqual(Player->Distance(),1420.f) ||
                !FMath::IsNearlyEqual(Player->Heading(),161.f,.3f))
                { Fail(TEXT("orbit or zoom")); return; }
            Key(EKeys::D,IE_Pressed);
            Key(EKeys::W,IE_Pressed);
            Origin = Here;
            Next();
            break;
        case 4:
            if (Elapsed-Dt<.44f) break;
            Key(EKeys::D,IE_Released);
            Key(EKeys::W,IE_Released);
            if (FVector::Dist2D(Here,Origin)>12 || Player->Tilt()>-46 ||
                FRotator::NormalizeAxis(Player->Heading()-161.f)<23)
                { Fail(TEXT("W/D orbit while stationary")); return; }
            // New click. A and S must not interrupt a long route.
            ClickWorld(FVector(-120,-750,0));
            Key(EKeys::A,IE_Pressed);
            Key(EKeys::S,IE_Pressed);
            Next();
            break;
        case 5:
            if (IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            // Release on the return heading. Under load the two key holds
            // can have different numbers of completed controller ticks.
            if(Elapsed<1.f && (FRotator::NormalizeAxis(Player->Heading()-161.f)>5.f ||
                FVector::Dist2D(Here,Origin)<90)) break;
            Key(EKeys::A,IE_Released);
            Key(EKeys::S,IE_Released);
            if (Path.IsEmpty() || FVector::Dist2D(Here,Origin)<90 || Player->Tilt()<-43 ||
                FMath::Abs(FRotator::NormalizeAxis(Player->Heading()-161.f))>12)
                { Fail(TEXT("A/S camera or interrupted click")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour WASD camera and uninterrupted click passed"));
            ClickWorld(Guide()->GetActorLocation());
            Next();
            break;
        case 6:
            if (IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            if (!InDialogue()) break;
            if (!Guide()->CanTalkTo(Player) || FrameTimes.IsEmpty()) { Fail(TEXT("interaction range")); return; }
            Next();
            break;
        case 7:
            if (Elapsed<.5f) break;
            if (bCapture) FScreenshotRequest::RequestScreenshot(TEXT("MarketGuide.png"),true,false);
            Next();
            break;
        case 8:
            if (Elapsed<.6f) break;
            {
                // Compute an inset edge from the actual viewport rather
                // than asking the button for its own centre.
                const FIntPoint Size=Viewport->GetSizeXY();
                const double S=FMath::Max(.45,FMath::Min(Size.X/1360.,Size.Y/765.));
                const FVector2D Edge(Size.X*.5+160*S,Size.Y-65*S);
                auto* UI=CastChecked<AMarketHUD>(GetHUD());
                if(!UI->LocalPixel(Edge).Equals(Edge,.5) || !UI->OverClose(Edge.X,Edge.Y) ||
                    UI->OverClose(Edge.X+12*S,Edge.Y))
                    { Fail(TEXT("viewport and dialogue hit boxes")); return; }
                TestCursor=Edge;
                UE_LOG(LogTemp,Display,TEXT("PristonTour button edge and outside passed %dx%d"),Size.X,Size.Y);
            }
            Key(EKeys::LeftMouseButton,IE_Pressed);
            Next();
            break;
        case 9:
            if (IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            if (InDialogue()) { Fail(TEXT("closing dialogue")); return; }
            if(FParse::Param(FCommandLine::Get(),TEXT("GraphicsWalk")))
            {
                if(Elapsed<.45f) break;
                Origin=Here;
                TestCursor=CastChecked<AMarketHUD>(GetHUD())->GraphicsCenter();
                Key(EKeys::LeftMouseButton,IE_Pressed);
                Stage=54;
                Elapsed=0;
                break;
            }
            if (bCapture && FParse::Param(FCommandLine::Get(),TEXT("TownViews")))
            {
                Player->Orbit(90-Player->Heading(),-52-Player->Tilt());
                Player->Zoom(4);
                Next();
                break;
            }
            if(FParse::Param(FCommandLine::Get(),TEXT("PointerWalk")))
            {
                if(Elapsed<.4f) break;
                Player->SetActorLocation(FVector(-1550,-125,94),false,nullptr,ETeleportType::TeleportPhysics);
                Player->Orbit(-Player->Heading(),-52-Player->Tilt());
                Stage=44;
                Elapsed=0;
                break;
            }
            if(FParse::Param(FCommandLine::Get(),TEXT("MillWalk")))
            {
                if(Elapsed<.45f) break;
                Player->Orbit(-Player->Heading(),-42-Player->Tilt());
                TestCursor=CastChecked<AMarketHUD>(GetHUD())->MillCenter();
                Key(EKeys::LeftMouseButton,IE_Pressed);
                Stage=49;
                Elapsed=0;
                break;
            }
            if(FParse::Param(FCommandLine::Get(),TEXT("HudWalk")))
            {
                Stage=130;
                Elapsed=0;
                break;
            }
            if(FParse::Param(FCommandLine::Get(),TEXT("OutfitWalk")))
            {
                Stage=100;
                Elapsed=0;
                break;
            }
            if(FParse::Param(FCommandLine::Get(),TEXT("ResidentsWalk")))
            {
                Stage=37;
                Elapsed=0;
                break;
            }
            if(FParse::Param(FCommandLine::Get(),TEXT("PortalWalk")))
            {
                if(Elapsed<.4f) break;
                const auto* UI=CastChecked<AMarketHUD>(GetHUD());
                if(!UI->OverPortal(UI->PortalCenter())) { Fail(TEXT("portal link")); return; }
                // Reproduce the default heading, facing away from the seal.
                Player->Orbit(6-Player->Heading(),-37-Player->Tilt());
                TestCursor=UI->PortalCenter();
                Key(EKeys::LeftMouseButton,IE_Pressed);
                Key(EKeys::M,IE_Pressed);
                Stage=30;
                Elapsed=0;
                break;
            }
            if (FParse::Param(FCommandLine::Get(),TEXT("CollegeWalk")) || FParse::Param(FCommandLine::Get(),TEXT("WaylightWalk")))
            {
                if(Elapsed<.35f) break;
                Player->Orbit(-90-Player->Heading(),-33-Player->Tilt());
                TestCursor=CastChecked<AMarketHUD>(GetHUD())->CollegeCenter();
                Key(EKeys::LeftMouseButton,IE_Pressed);
                Stage=29;
                Elapsed=0;
                break;
            }
            if (FParse::Param(FCommandLine::Get(),TEXT("BankWalk")))
            {
                if(Elapsed<.35f) break;
                Player->Orbit(180-Player->Heading(),-34-Player->Tilt());
                TestCursor=CastChecked<AMarketHUD>(GetHUD())->BankCenter();
                Key(EKeys::LeftMouseButton,IE_Pressed);
                Stage=25;
                Elapsed=0;
                break;
            }
            if (FParse::Param(FCommandLine::Get(),TEXT("GateWalk")))
            {
                if (Elapsed<.35f) break;
                Player->Orbit(180-Player->Heading(),-37-Player->Tilt());
                GoTo(FVector(-4490,0,0),false);
                Stage=19;
                Elapsed=0;
                break;
            }
            if (FParse::Param(FCommandLine::Get(),TEXT("LakeWalk")))
            {
                // Let Enhanced Input process the release of Close and draw
                // the restored route button before pressing it.
                if (Elapsed<.35f) break;
                Player->Orbit(90-Player->Heading(),-42-Player->Tilt());
                TestCursor=CastChecked<AMarketHUD>(GetHUD())->RouteCenter();
                Key(EKeys::LeftMouseButton,IE_Pressed);
                Stage=16;
                Elapsed=0;
            }
            else Stage=15;
            break;
        case 10:
            if (Elapsed<.35f) break;
            ClickWorld(AMarketSquare::PotteryOrigin());
            Next();
            break;
        case 11:
        {
            if (IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            if (!Path.IsEmpty() || Elapsed<.5f) break;
            TActorIterator<AMarketSquare> Square(GetWorld());
            if (!Square || Square->ShopRoof->IsVisible() || FVector::Dist2D(Here,AMarketSquare::PotteryOrigin())>65)
                { Fail(TEXT("enter pottery and uncover roof")); return; }
            const auto& RoofParts=Square->ShopRoof->GetAttachChildren();
            if (RoofParts.Num()!=1 || RoofParts[0]->IsVisible())
                { Fail(TEXT("pottery tiles must lift with sign")); return; }
            FScreenshotRequest::RequestScreenshot(TEXT("MarketInside.png"),true,false);
            Next();
            break;
        }
        case 12:
            if(Elapsed<.8f) break;
            Player->Orbit(180,0);
            Next();
            break;
        case 13:
            if (Elapsed<.4f) break;
            ClickWorld(FVector(300,1530,0));
            Next();
            break;
        case 14:
        {
            if (IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            if (!Path.IsEmpty() || Elapsed<.5f) break;
            TActorIterator<AMarketSquare> Square(GetWorld());
            if (!Square || !Square->ShopRoof->IsVisible() || Square->ShopRoof->GetAttachChildren().Num()!=1 ||
                !Square->ShopRoof->GetAttachChildren()[0]->IsVisible())
                { Fail(TEXT("pottery roof did not return")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour entered and exited pottery, both roof checks passed"));
            Next();
            break;
        }
        case 16:
        case 18:
        {
            if (IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            if (Elapsed<.5f || !Path.IsEmpty()) break;
            const bool bLake=Stage==16;
            const FVector Target=bLake ? MarketRoutes::Landing : MarketRoutes::Market;
            if(FVector::Dist2D(Here,Target)>65) { Fail(TEXT("walk between market and lake")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour arrived at %s in %.1f seconds"),bLake?TEXT("pier"):TEXT("market"),Elapsed);
            if(bCapture && bLake) FScreenshotRequest::RequestScreenshot(TEXT("MarketLanding.png"),true,false);
            if (bLake) Next();
            else
            {
                Stage=15;
                Elapsed=0;
            }
            break;
        }
        case 17:
            if (Elapsed<1.f) break;
            if(FParse::Param(FCommandLine::Get(),TEXT("FishWatch")))
            {
                TActorIterator<AMarketSquare> Town(GetWorld());
                if(!Town || Elapsed>6.f) { Fail(TEXT("lake trout timing")); return; }
                const float Time=Town->TroutTime();
                if(FishPhase==0)
                {
                    const FVector Eye(830,8510,48);
                    auto* Camera=GetWorld()->SpawnActor<ACameraActor>(Eye,(FVector(830,8930,-94)-Eye).Rotation());
                    Camera->GetCameraComponent()->SetFieldOfView(49);
                    SetViewTarget(Camera);
                    GetHUD()->bShowHUD=false;
                    Town->WatchTrout();
                    ++FishPhase;
                }
                else if(FishPhase==1 && Time>.42)
                {
                    if(bCapture) FScreenshotRequest::RequestScreenshot(TEXT("MarketLeap.png"),true,false);
                    ++FishPhase;
                }
                else if(FishPhase==2 && Time>1.18)
                {
                    if(bCapture) FScreenshotRequest::RequestScreenshot(TEXT("MarketSplash.png"),true,false);
                    ++FishPhase;
                }
                else if(FishPhase==3 && Time<0)
                {
                    GetHUD()->bShowHUD=true;
                    SetViewTarget(Player);
                    ++FishPhase;
                }
                if(FishPhase<4) break;
            }
            Player->Orbit(180,0);
            TestCursor=CastChecked<AMarketHUD>(GetHUD())->RouteCenter();
            Key(EKeys::LeftMouseButton,IE_Pressed);
            Next();
            break;
        case 44:
            if(Elapsed<.55f) break;
            Origin=Here;
            ClickWorld(FVector(-1040,206,0));
            Next();
            break;
        case 45:
            // Input is dispatched after AdvanceTour. Measure from the first
            // held sample rather than including the previous frame's delta.
            if(!SteerFrames)
            {
                if(!bSteering)
                {
                    if(Elapsed>.65f) { Fail(TEXT("held input did not start")); return; }
                    break;
                }
                Elapsed=0;
            }
            if(Elapsed<.33f)
            {
                // Sweep the OS-independent test cursor continuously over
                // an open lane. Count distinct simulated steering samples.
                if(Path.IsEmpty() || !bSteering) { Fail(TEXT("lost held route")); return; }
                if(!LastSteerAim.Equals(Path.Last(),.1)) ++SteerUpdates;
                LastSteerAim=Path.Last();
                ++SteerFrames;
                FVector2D Point;
                if(!ProjectWorldLocationToScreen(FVector(-1040,206-260*(Elapsed-.28),0),Point))
                    { Fail(TEXT("pointer sweep")); return; }
                TestCursor=Point;
                break;
            }
            if(!SteerFrames || SteerUpdates*5<SteerFrames*4) { Fail(TEXT("stale steering samples")); return; }
            if(!bSteering || Path.IsEmpty() || Here.Y<Origin.Y+32) { Fail(TEXT("hold ground")); return; }
            if(bCapture && Elapsed-Dt<.33f)
            {
                FScreenshotRequest::RequestScreenshot(TEXT("MarketSteer.png"),true,false);
                break;
            }
            {
                FVector2D NextPixel;
                if(!ProjectWorldLocationToScreen(FVector(-1120,-435,0),NextPixel)) { Fail(TEXT("steer projection")); return; }
                TestCursor=NextPixel;
            }
            Origin=Here;
            Next();
            break;
        case 46:
            if(Elapsed<.43f) break;
            if(!bSteering || Path.IsEmpty() || Here.Y>Origin.Y-50) { Fail(TEXT("change direction")); return; }
            TestCursor=CastChecked<AMarketHUD>(GetHUD())->MillCenter();
            Next();
            break;
        case 47:
            if(Elapsed<.21f) break;
            if(!Path.IsEmpty() || InDialogue() || !bSteering) { Fail(TEXT("steer over UI")); return; }
            {
                // Centre-screen can point at the fountain after a long sweep.
                // Resume on a known clear part of the road behind us.
                FVector2D Ground;
                if(!ProjectWorldLocationToScreen(FVector(-1540,-180,0),Ground))
                    { Fail(TEXT("resume projection")); return; }
                TestCursor=Ground;
            }
            Next();
            break;
        case 48:
            if(Elapsed<.28f) break;
            if(IsInputKeyDown(EKeys::LeftMouseButton))
            {
                if(!bSteering || Path.IsEmpty()) { Fail(TEXT("resume steering")); return; }
                Key(EKeys::LeftMouseButton,IE_Released);
                Origin=Here;
                break;
            }
            if(Elapsed<.6f) break;
            if(!Path.IsEmpty() || bSteering || FVector::Dist2D(Origin,Here)>20)
                { Fail(TEXT("release steering")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour steering targets=%d frames=%d release_cm=%.1f"),
                SteerUpdates,SteerFrames,FVector::Dist2D(Origin,Here));
            UE_LOG(LogTemp,Display,TEXT("PristonTour held ground, turn, UI exclusion, resume and release passed"));
            Stage=15;
            break;
        case 49:
        case 50:
        case 51:
        {
            if(IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            if(Elapsed<.5f || !Path.IsEmpty() || Player->GetVelocity().Size2D()>2) break;
            const FVector West(1650,MarketRoutes::MillBridge,0);
            const FVector Goal=Stage==50 ? West:MarketRoutes::Mill;
            TActorIterator<AMarketSquare> Town(GetWorld());
            if(!Town || !Town->MillWheel || FVector::Dist2D(Goal,Here)>55)
                { Fail(TEXT("mill arrival")); return; }
            if(Stage==51)
            {
                UE_LOG(LogTemp,Display,TEXT("PristonTour mill route and both directions over the arch passed"));
                Stage=15;
                break;
            }
            GoTo(Stage==49?West:MarketRoutes::Mill,false);
            if(Path.IsEmpty() || Path.Num()>12) { Fail(TEXT("mill bridge detour")); return; }
            Next();
            break;
        }
        case 37:
        {
            // Start on the public approach, then simulate clicks to travel
            // the last few metres, talk, replay and leave.
            if(Elapsed<.45f) break;
            auto People=SunwellCast::All();
            if(Visiting>=People.Num())
            {
                Player->SetActorLocation(MarketRoutes::Market+FVector(0,0,94),false,nullptr,ETeleportType::TeleportPhysics);
                Stage=43;
                Elapsed=0;
                break;
            }
            const auto& Person=People[Visiting];
            FVector Start=Person.Feet+FVector(535,0,0).RotateAngleAxis(Person.Yaw,FVector::UpVector);
            if(Visiting==4) Start=FVector(830,7240,0);
            const double Yaw=(Person.Feet-Start).Rotation().Yaw;
            Player->SetActorLocation(Start+FVector(0,0,94),false,nullptr,ETeleportType::TeleportPhysics);
            Player->Orbit(Yaw-Player->Heading(),-42-Player->Tilt());
            Player->Zoom((Player->Distance()-1230)/95.f);
            if(bCapture)
            {
                const FVector Focus=Person.Feet+FVector(0,0,123);
                const FVector Eye=Focus+FVector(245,0,23).RotateAngleAxis(Person.Yaw+16,FVector::UpVector);
                auto* Camera=GetWorld()->SpawnActor<ACameraActor>(Eye,(Focus-Eye).Rotation());
                Camera->GetCameraComponent()->SetFieldOfView(51);
                SetViewTarget(Camera);
                GetHUD()->bShowHUD=false;
                Stage=52;
                Elapsed=0;
                break;
            }
            Next();
            break;
        }
        case 52:
            if(Elapsed<.68f) break;
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Market%sWork.png"),SunwellCast::All()[Visiting].Id),true,false);
            Next();
            break;
        case 53:
            if(Elapsed<.42f) break;
            SetViewTarget(Player);
            GetHUD()->bShowHUD=true;
            Stage=38;
            Elapsed=0;
            break;
        case 38:
        {
            if(Elapsed<1.2f) break;
            ATownGuide* Person=nullptr;
            for(TActorIterator<ATownGuide> It(GetWorld());It;++It)
                if(It->ResidentIndex==Visiting) Person=*It;
            if(!Person) { Fail(TEXT("missing town resident")); return; }
            const auto& Who=SunwellCast::All()[Visiting];
            if(FParse::Param(FCommandLine::Get(),TEXT("RequireWardrobe")) && !Person->HasOutfit())
                { Fail(TEXT("local outfit or idle missing")); return; }
            if(FParse::Param(FCommandLine::Get(),TEXT("BaseCast")) && Person->HasOutfit())
                { Fail(TEXT("unexpected local outfit in base package")); return; }
            const auto* Body=Cast<UResidentMesh>(Person->GetMesh());
            if(Person->HasOutfit() && (!Body || Body->Poses<3 || Body->Weight<.9f))
                { Fail(TEXT("working pose")); return; }
            if(bCapture) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Market%sStreet.png"),Who.Id),true,false);
            if(Visiting%2)
            {
                FVector2D Pixel;
                const double Top=Person->HasOutfit()?124.:153.;
                const auto* UI=CastChecked<AMarketHUD>(GetHUD());
                if(!ProjectWorldLocationToScreen(Person->GetActorLocation()+FVector(0,0,Top),Pixel) ||
                    UI->PersonAt(Pixel)!=Person) { Fail(TEXT("resident name tag")); return; }
                TestCursor=Pixel;
                Key(EKeys::LeftMouseButton,IE_Pressed);
            }
            else if(Who.Service==SunwellCast::EService::Potions)
                ClickWorld(MarketArt::Apothecary::SignPose().GetLocation());
            else ClickWorld(Person->GetActorLocation());
            Next();
            break;
        }
        case 39:
        {
            if(IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            if(!InDialogue())
            {
                if(Elapsed>4) { Fail(TEXT("resident approach")); return; }
                break;
            }
            const auto& Who=SunwellCast::All()[Visiting];
            if(Guide()->ResidentIndex!=Visiting || !Guide()->CanTalkTo(Player) ||
               !Line().EqualTo(bNightLine ? Who.Night:Who.Day) || !SunwellCast::Voice(Who,bNightLine))
                { Fail(TEXT("resident line or voice")); return; }
            if(CheckPlayback && !IsValid(Speech))
                { Fail(TEXT("resident voice playback")); return; }
            Next();
            break;
        }
        case 40:
        {
            if(Elapsed<.84f) break;
            const auto& Who=SunwellCast::All()[Visiting];
            if(Guide()->HasOutfit() && CastChecked<UResidentMesh>(Guide()->GetMesh())->Weight>.02f)
                { Fail(TEXT("work during conversation")); return; }
            if(bCapture) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Market%s.png"),Who.Id),true,false);
            TestCursor=CastChecked<AMarketHUD>(GetHUD())->ReplayCenter();
            Key(EKeys::LeftMouseButton,IE_Pressed);
            Next();
            break;
        }
        case 41:
            if(IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            if(Elapsed<.35f) break;
            if(!InDialogue() || (CheckPlayback && !ReadingAloud()))
                { Fail(TEXT("resident replay")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour resident=%s outfit=%d night=%d replay passed"),
                SunwellCast::All()[Visiting].Id,Guide()->HasOutfit(),bNightLine);
            Key(EKeys::Escape,IE_Pressed);
            Next();
            break;
        case 42:
            if(IsInputKeyDown(EKeys::Escape)) Key(EKeys::Escape,IE_Released);
            if(Elapsed<.4f) break;
            if(InDialogue() || Speech || GetViewTarget()!=Player)
                { Fail(TEXT("conversation cleanup")); return; }
            ++Visiting;
            Stage=37;
            Elapsed=0;
            break;
        case 43:
            if(Elapsed<2.6f) break;
            for(TActorIterator<ATownGuide> It(GetWorld());It;++It)
            {
                if(!It->ResidentIndex) continue;
                const auto& Who=SunwellCast::All()[It->ResidentIndex];
                if(FMath::Abs(FRotator::NormalizeAxis(It->GetActorRotation().Yaw-Who.Yaw))>1)
                    { Fail(TEXT("resident did not turn back")); return; }
            }
            UE_LOG(LogTemp,Display,TEXT("PristonTour residents turned back to their posts"));
            Stage=15;
            Elapsed=0;
            break;
        case 30:
        {
            if(IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            if(IsInputKeyDown(EKeys::M)) Key(EKeys::M,IE_Released);
            if(Elapsed<.45f) break;
            TActorIterator<AMarketSquare> Town(GetWorld());
            if(!Town || !Town->PortalPaint || Town->MusicEnabled() || Path.IsEmpty())
                { Fail(TEXT("music mute, portal material or route")); return; }
            Key(EKeys::M,IE_Pressed);
            Next();
            break;
        }
        case 31:
        {
            if(IsInputKeyDown(EKeys::M)) Key(EKeys::M,IE_Released);
            if(!Path.IsEmpty() || Elapsed<1.f || Player->GetVelocity().Size2D()>2) break;
            TActorIterator<AMarketSquare> Town(GetWorld());
            if(!Town || !Town->MusicEnabled() || !MarketPortal::Near(Here) || Room ||
               FMath::Abs(Player->Heading()-MarketPortal::Yaw)>3 ||
               FVector::Dist2D(Here,MarketPortal::Landing())>58)
                { Fail(TEXT("music or portal landing")); return; }
            if(bCapture) FScreenshotRequest::RequestScreenshot(TEXT("MarketPortalApproach.png"),true,false);
            UE_LOG(LogTemp,Display,TEXT("PristonTour portal reached and music off/on passed"));
            Next();
            break;
        }
        case 32:
        {
            if(Elapsed<.55f) break;
            const FVector Eye=MarketPortal::Local(-517,-200,721);
            const FVector Focus=MarketPortal::Local(0,0,3);
            auto* Camera=GetWorld()->SpawnActor<ACameraActor>(Eye,(Focus-Eye).Rotation());
            Camera->GetCameraComponent()->SetFieldOfView(61);
            GetHUD()->bShowHUD=false;
            SetViewTarget(Camera);
            Next();
            break;
        }
        case 33:
            if(Elapsed<1.1f) break;
            if(TActorIterator<AMarketSquare>(GetWorld())->SealProgress()<1.25f)
                { Fail(TEXT("seal illumination")); return; }
            if(bCapture) FScreenshotRequest::RequestScreenshot(TEXT("MarketStarwater.png"),true,false);
            Next();
            break;
        case 34:
        {
            if(Elapsed<1.6f) break;
            if(bCapture) FScreenshotRequest::RequestScreenshot(TEXT("MarketStarwaterLater.png"),true,false);
            FHitResult Floor;
            const FVector A=MarketPortal::Local(-325,0,92),B=MarketPortal::Local(325,0,92);
            if(!GetWorld()->LineTraceSingleByChannel(Floor,Here,Here-FVector(0,0,162),ECC_Visibility) ||
               !MarketPortal::OnSeal(Floor.ImpactPoint) ||
               GetWorld()->LineTraceTestByChannel(A,B,ECC_Pawn,FCollisionQueryParams(NAME_None,false,Player)))
                { Fail(TEXT("portal floor or passage")); return; }
            GoTo(MarketPortal::Local(-712,0,0),false);
            Next();
            break;
        }
        case 35:
            if(Elapsed<1.2f || !Path.IsEmpty()) break;
            if(MarketPortal::Near(Here) || TActorIterator<AMarketSquare>(GetWorld())->SealProgress()>.01f)
                { Fail(TEXT("leave portal or fade")); return; }
            if(bCapture) FScreenshotRequest::RequestScreenshot(TEXT("MarketResting.png"),true,false);
            ClickWorld(MarketPortal::Local(32,-33,0));
            Next();
            break;
        case 36:
            if(IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            {
                const float Progress=TActorIterator<AMarketSquare>(GetWorld())->SealProgress();
                if(bCapture && Progress>=.45f && Progress-Dt<.45f)
                    FScreenshotRequest::RequestScreenshot(TEXT("MarketIgnition.png"),true,false);
                if(Elapsed<1.1f || !Path.IsEmpty()) break;
                if(Progress<.15f) { Fail(TEXT("seal retrigger")); return; }
            }
            if(Room || FVector::Dist2D(Here,MarketPortal::Landing())>58)
                { Fail(TEXT("click on portal")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour floor portal click returned to centre"));
            GetHUD()->bShowHUD=true;
            SetViewTarget(Player);
            Stage=15;
            Elapsed=0;
            break;
        case 29:
            if(IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            if(Elapsed<.5f || !Path.IsEmpty()) break;
            if(FVector::Dist2D(Here,CivicSquare::University.Landing())>61)
                { Fail(TEXT("campus walk")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour arrived at university in %.1f seconds"),Elapsed);
            if(bCapture) FScreenshotRequest::RequestScreenshot(TEXT("MarketScholar.png"),true,false);
            Stage=FParse::Param(FCommandLine::Get(),TEXT("WaylightWalk")) ? 70 : 15;
            if(Stage==70) Player->Orbit(63-Player->Heading(),-49-Player->Tilt());
            Elapsed=0;
            break;
        case 25:
        case 26:
        {
            if(IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            if(Elapsed<.5f || !Path.IsEmpty()) break;
            const bool bBank=Stage==25;
            const auto& Site=CivicSquare::Offices[bBank?0:1];
            if(FVector::Dist2D(Here,Site.Landing())>61) { Fail(Site.Name); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour arrived at %s in %.1f seconds"),Site.Name,Elapsed);
            if(bCapture) FScreenshotRequest::RequestScreenshot(bBank ? TEXT("MarketArrival.png"):TEXT("MarketChamber.png"),true,false);
            if(bBank) { Stage=27; Elapsed=0; }
            else { Stage=15; Elapsed=0; }
            break;
        }
        case 27:
            if(Elapsed<.6f) break;
            Player->Orbit(180,0);
            Next();
            break;
        case 28:
            if(Elapsed<.8f) break;
            ClickWorld(CivicSquare::Offices[1].Landing()+FVector(224,0,143));
            Stage=26;
            Elapsed=0;
            break;
        case 19:
        case 22:
        {
            if (!Path.IsEmpty() || Elapsed<.75f) break;
            TActorIterator<AMarketSquare> Town(GetWorld());
            const double X=MarketRoutes::GateX;
            if(!Town || Town->GatePosition()>.01f ||
                !GetWorld()->LineTraceTestByChannel(FVector(X-190,41,105),FVector(X+190,41,105),ECC_Pawn))
                { Fail(TEXT("closed gate collision")); return; }
            ClickWorld(FVector(X,46,83));
            Next();
            break;
        }
        case 20:
        case 23:
        {
            if (IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            TActorIterator<AMarketSquare> Town(GetWorld());
            const double X=MarketRoutes::GateX;
            if(Elapsed>.24f && Path.IsEmpty()) { Fail(TEXT("gate click")); return; }
            if(FMath::Abs(Here.X-X)>235) break;
            if(!Town || Town->GatePosition()<.99f ||
                GetWorld()->LineTraceTestByChannel(FVector(X-190,61,105),FVector(X+190,61,105),ECC_Pawn))
                { Fail(TEXT("door did not clear passage")); return; }
            if(bCapture) FScreenshotRequest::RequestScreenshot(Stage==20 ? TEXT("MarketOpen.png"):TEXT("MarketReturn.png"),true,false);
            Next();
            break;
        }
        case 21:
        case 24:
        {
            if(!Path.IsEmpty()) break;
            const bool bOut=Stage==21;
            if (FMath::Abs(Here.X-MarketRoutes::GateX-(bOut?-758:758))>61)
                { Fail(TEXT("incomplete gate crossing")); return; }
            TActorIterator<AMarketSquare> Town(GetWorld());
            if (!Town || Town->GatePosition()>.01f) break;
            UE_LOG(LogTemp,Display,TEXT("PristonTour gate crossed and reclosed on %s side at %.1f"),bOut?TEXT("orchard"):TEXT("market"),Here.X);
            if(bOut)
            {
                Player->Orbit(180,0);
                Next();
            }
            else { Stage=15; Elapsed=0; }
            break;
        }
        case 54:
        case 55:
        case 56:
        case 57:
        {
            if(IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            // Let temporal AA accumulate a fresh history after changing scale.
            if(++GraphicsFrames<14 || Elapsed-Dt<.65f) break;
            if(!GraphicsOpen() || bGroundDown || !Path.IsEmpty()) { Fail(TEXT("graphics click leaked")); return; }
            const int32 Choice=Stage-55;
            if(Choice>=0)
            {
                if(Graphics!=Choice || !PristonGraphics::Matches(Choice) || !bGraphicsSaved ||
                    PristonGraphics::Load(true)!=Choice) { Fail(TEXT("graphics apply or reload")); return; }
                if(bCapture && TestCursor.IsSet())
                {
                    TestCursor.Reset();
                    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("MarketGraphics%s.png"),
                        PristonGraphics::Profiles[Choice].Name),true,false);
                    break;
                }
            }
            if(Stage<57)
            {
                TestCursor=CastChecked<AMarketHUD>(GetHUD())->ProfileCenter(Choice+1);
                Key(EKeys::LeftMouseButton,IE_Pressed);
            }
            else Key(EKeys::Escape,IE_Pressed);
            GraphicsFrames=0;
            Next();
            break;
        }
        case 58:
            if(IsInputKeyDown(EKeys::Escape)) Key(EKeys::Escape,IE_Released);
            if(Elapsed<.25f) break;
            if(GraphicsOpen()) { Fail(TEXT("graphics Escape")); return; }
            Key(EKeys::G,IE_Pressed);
            Next();
            break;
        case 59:
            if(IsInputKeyDown(EKeys::G)) Key(EKeys::G,IE_Released);
            if(Elapsed<.25f) break;
            if(!GraphicsOpen()) { Fail(TEXT("graphics shortcut")); return; }
            TestCursor=FVector2D(Viewport->GetSizeXY())*.5;
            Key(EKeys::LeftMouseButton,IE_Pressed);
            Next();
            break;
        case 60:
            if(IsInputKeyDown(EKeys::LeftMouseButton)) Key(EKeys::LeftMouseButton,IE_Released);
            if(Elapsed<.3f) break;
            if(GraphicsOpen() || bGroundDown || !Path.IsEmpty() || FVector::Dist2D(Here,Origin)>2)
                { Fail(TEXT("graphics dismissal moved player")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour Low Medium High apply, reload, shortcut and dismissal passed"));
            Stage=15;
            break;
        case 15:
            if(FParse::Param(FCommandLine::Get(),TEXT("SoundCheck")) &&
               !FParse::Param(FCommandLine::Get(),TEXT("NoSound")))
            {
                TActorIterator<AMarketSquare> Town(GetWorld());
                if(!Town || Town->StreamSeconds()<2.) { Fail(TEXT("mixer did not consume sound")); return; }
                UE_LOG(LogTemp,Display,TEXT("PristonTour stereo stream consumed %.3f seconds"),Town->StreamSeconds());
            }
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
