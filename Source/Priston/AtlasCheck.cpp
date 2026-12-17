#include "MarketPlay.h"
#include "PristonPerf.h"
#include "Windbell.h"
#include "PristonClimate.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "AtlasFilm.h"
#include "NavigationSystem.h"

#if !UE_BUILD_SHIPPING
#include "Slate/SceneViewport.h"
// The normal controller receives these events, including while gameplay is paused.
// This test intentionally does not use -PristonTour or a world timer.
void AMarketController::CheckAtlas(AMarketHUD& UI)
{
    using O=EAtlasOp;
    using Page=EAtlasPage;
    using I=ETradeItem;
    auto& U=Atlas;
    auto* Window=GetWorld()->GetGameViewport()->Viewport;
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    static const bool ThroughViewport=FParse::Param(FCommandLine::Get(),TEXT("AtlasViewport"));
    auto Dispatch=[&](FVector2D Pixel,EInputEvent Event,float Wheel=0)
    {
        // Use the live Slate geometry and the viewport's platform-independent
        // button / wheel entry points. No desktop pointer warps. Clear the
        // controller override so Pointer() sees only SceneViewport's position.
        FSceneViewport* Scene=GetWorld()->GetGameViewport()->GetGameViewport();
        if(!Scene) return;
        const FGeometry Geometry=Scene->GetCachedGeometry();
        const FVector2D Logical=Pixel/FVector2D(Scene->GetSizeXY())*FVector2D(Geometry.GetLocalSize());
        const FVector2D Absolute=Geometry.LocalToAbsolute(Logical);
        TSet<FKey> Held;
        if(Event==IE_Pressed && !Wheel) Held.Add(EKeys::LeftMouseButton);
        const FPointerEvent PointerEvent(0,Absolute,Absolute,Held,Wheel?EKeys::Invalid:EKeys::LeftMouseButton,
            Wheel,FModifierKeysState());
        TGuardValue<bool> NormalInput(U.Check,false);
        if(Wheel) Scene->OnMouseWheel(Geometry,PointerEvent);
        else if(Event==IE_Pressed) Scene->OnMouseButtonDown(Geometry,PointerEvent);
        else if(Event==IE_DoubleClick) Scene->OnMouseButtonDoubleClick(Geometry,PointerEvent);
        else Scene->OnMouseButtonUp(Geometry,PointerEvent);
        if(Event==IE_Pressed)
        {
            FIntPoint Observed;
            Scene->GetMousePos(Observed);
            UE_LOG(LogTemp,Display,TEXT("AtlasViewport expected=%.1f,%.1f observed=%d,%d wheel=%.0f"),
                Pixel.X,Pixel.Y,Observed.X,Observed.Y,Wheel);
        }
    };
    auto Send=[&](FKey Key,EInputEvent Event)
    {
        if(ThroughViewport && Key==EKeys::LeftMouseButton && TestCursor.IsSet())
        {
            Dispatch(TestCursor.GetValue(),Event);
            return;
        }
        InputKey(FInputKeyEventArgs(Window,Device,Key,Event,Event==IE_Released?0.f:1.f,false,FPlatformTime::Cycles64()));
    };
    if(U.Release.IsValid())
    {
        Send(U.Release,IE_Released);
        U.Release=EKeys::Invalid;
        TestCursor.Reset();
    }
    if(Stage<0 || !GetPawn()) return;
#if UE_BUILD_DEVELOPMENT
    PristonPerf::Observe(*this,Stage,RoomPhase,int(Atlas.Page),bChangingMap);
#endif
    const double At=FPlatformTime::Seconds();
    static const bool Journey=FParse::Param(FCommandLine::Get(),TEXT("AtlasJourney"));
    static const bool FieldTest=FParse::Param(FCommandLine::Get(),TEXT("AtlasFieldCheck"));
    static const bool Filming=FParse::Param(FCommandLine::Get(),TEXT("AtlasFilm"));
    static TSharedPtr<FAtlasFilm> Film;
    if(Filming && !Film)
    {
        Film=MakeShared<FAtlasFilm>();
        Film->Start(GetWorld());
    }
    if(Film) Film->Tick(At);
    if(LastFrame==0) { LastFrame=At; return; }
    static const bool Profile=FParse::Param(FCommandLine::Get(),TEXT("AtlasStats"));
    static const bool Malformed=FParse::Param(FCommandLine::Get(),TEXT("AtlasMalformed"));
    static const bool Unwritable=FParse::Param(FCommandLine::Get(),TEXT("AtlasUnwritable"));
    static const bool Cycles=FParse::Param(FCommandLine::Get(),TEXT("AtlasCycles"));
    if(At-LastFrame<(FieldTest && Stage==97?.04:Stage>=100?.06:Profile && (Stage==0 || Stage==12 || Stage==16 || Stage==22)?6.:Stage==0?1.3:Journey?(Filming?1.18:.58):.40)) return;
    if((Stage==12 && !Journey) || (Journey && (Stage==1 || Stage==60 || (Stage==0 && U.Page==Page::World))))
    {
        if(At-LastFrame<35 && UNavigationSystemV1::IsNavigationBeingBuiltOrLocked(GetWorld())) return;
    }
    auto Fail=[&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Error,TEXT("AtlasCheck FAIL stage=%d reason=%s"),Stage,Reason);
        if(Film) { Film->Finish(GetWorld()); Film.Reset(); }
        Stage=-1;
        FPlatformMisc::RequestExitWithStatus(false,1);
    };
    auto Next=[&] { ++Stage; LastFrame=At; };
    auto Press=[&](FKey Key)
    {
        Send(Key,IE_Pressed);
        U.Release=Key;
        Next();
    };
    auto ClickAt=[&](FVector2D Point)
    {
        TestCursor=Point-UI.LocalPixel(FVector2D::ZeroVector);
        Press(EKeys::LeftMouseButton);
    };
    auto Button=[&](O Op,int Value=0)
    {
        auto* Hit=U.Hits.FindByPredicate([&](const FAtlasHit& B){ return B.Op==Op && B.Value==Value; });
        if(!Hit) Fail(TEXT("missing control"));
        else ClickAt(Hit->Box.GetCenter());
    };
    auto Shot=[&](const TCHAR* Name)
    {
        if(bCapture && !Filming) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Atlas%s.png"),Name),false,false);
    };
    auto& Bag=*GetGameInstance()->GetSubsystem<UWaylightSession>();
    const auto& Hunt=*GetGameInstance()->GetSubsystem<UWindbellHunt>();
    for(const auto& Hit:U.Hits)
    {
        if(Hit.Box.Min.X<0 || Hit.Box.Min.Y<0 || Hit.Box.Max.X>U.Size.X+1 || Hit.Box.Max.Y>U.Size.Y+1)
        { Fail(TEXT("control outside canvas")); return; }
    }
    static int LastLogged=-1;
    if(LastLogged!=Stage && Stage<100) UE_LOG(LogTemp,Display,TEXT("AtlasCheck step=%d page=%d paused=%d viewport=%dx%d text=%d"),
        Stage,int(U.Page),int(IsPaused()),U.Size.X,U.Size.Y,U.Options.Text);
    LastLogged=Stage;
    // A continuous, unattended first visit, including real level loads. This
    // player walks each leg. No teleport, forced class, free items or simulation edits.
    if(Journey)
    {
        using A=ETradeAction;
        using E=EWaylightAction;
        auto Pick=[&](TOptional<FVector2D> Pixel)
        {
            if(!Pixel.IsSet()) { Fail(TEXT("missing journey control")); return; }
            TestCursor=Pixel.GetValue();
            Press(EKeys::LeftMouseButton);
        };
        auto Buy=[&](A Action,I Item=I::Count) { Pick(UI.TradeButton(Action,Item)); };
        auto Wait=[&](bool Ready)
        {
            if(!Ready && At-LastFrame>110) Fail(TEXT("arrival timeout"));
            return !Ready;
        };
        const auto Here=GetPawn()->GetActorLocation();
        if(bChangingMap) return;
        const bool QuietField=FParse::Param(FCommandLine::Get(),TEXT("AtlasMinimal"));
        if(Stage==0 && bInVale) Stage=60;
        if(Stage==0 && !bInVale && (Hunt.Wins || (QuietField && Bag.Equipped(I::SunClasp)))) Stage=80;
        const bool Quick=FParse::Param(FCommandLine::Get(),TEXT("QuickPlay"));
        if(Stage==0 && Quick && U.Page==Page::World) Stage=50;
        // Deliberately staged edge cases, separate from the unassisted journey.
        // Only the optional field test changes position or sets up a low-HP hit.
        if(Stage>=90 && Stage<100 && FieldTest)
        {
            using namespace Windbell;
            auto& CheckHunt=*GetGameInstance()->GetSubsystem<UWindbellHunt>();
            auto Place=[&](FVector Ground)
            {
                Cancel();
                Ground.Z=Windbell::Height(Ground.X,Ground.Y)+100;
                GetPawn()->SetActorLocation(Ground,false,nullptr,ETeleportType::TeleportPhysics);
            };
            auto Visit=[&](int Kind)
            {
                const int J=Sites().IndexOfByPredicate([Kind](const FSite& Site){ return Site.Kind==Kind && Site.Pack==INDEX_NONE; });
                if(!Hunt.Available(J)) { Fail(TEXT("missing field site")); return; }
                Place(Hunt.Position(J)+FVector(120,0,0));
                ChooseSite(J);
                Next();
            };
            switch(Stage)
            {
            case 90: Press(EKeys::Q); break;
            case 91:
                if(Hunt.StarCasts || Hunt.StarWait>0) { Fail(TEXT("empty cast spent")); break; }
                Shot(TEXT("NoTargets")); Visit(Windbell::Rare); break;
            case 92:
                if(Hunt.Target<0) { Fail(TEXT("solo approach")); break; }
                Shot(TEXT("Retreat")); Press(EKeys::Escape); break;
            case 93:
                if(Hunt.Target>=0 || Hunt.EnemyHP || IsPaused()) { Fail(TEXT("solo retreat")); break; }
                Visit(Sweetleaf); break;
            case 94:
                if(!Wait(Hunt.Bag[Sweetleaf]==1)) { Shot(TEXT("Sweetleaf")); Visit(Rush); }
                break;
            case 95:
                if(Wait(Hunt.Bag[Rush]==1)) break;
                Shot(TEXT("Rush")); Place(Clearings[2].Centre()); Next(); break;
            case 96:
                if(Wait(Hunt.NearbyEnemies(Here)>0)) break;
                Press(EKeys::Q); break;
            case 97:
                if(Hunt.StarCasts!=1 || Hunt.StarWait<=0 || !Hunt.ChargingStars()) { Fail(TEXT("charge")); break; }
                Shot(TEXT("Charge")); Place(Bell); Next(); break;
            case 98:
                if(Hunt.StarImpacts || Hunt.ChargingStars() || Hunt.Alert!=-1) { Fail(TEXT("stale cast")); break; }
                Shot(TEXT("Miss")); Place(Clearings[2].Centre());
                CheckHunt.HP=1; CheckHunt.Recovery=12; Next(); break;
            case 99:
                if(Wait(FVector::Dist2D(Here,Bell)<300)) break;
                if(Hunt.HP!=Windbell::Life(1) || Hunt.XP!=Reward(1) || Hunt.Wins!=1 || Hunt.Bag[1]!=1 ||
                   Hunt.Bag[Sweetleaf]!=1 || Hunt.Bag[Rush]!=1 || Bag.Coins()!=12+Hunt.GoldEarned)
                { Fail(TEXT("East Bell recovery")); break; }
                UE_LOG(LogTemp,Display,TEXT("AtlasFieldCheck solo retreat, both herbs, empty Q, charge, miss and recovery HP=%d"),Hunt.HP);
                Shot(TEXT("Recovered")); Press(EKeys::I); Stage=87; break;
            }
            return;
        }
        switch(Stage)
        {
        case 0: Shot(TEXT("Start")); Press(EKeys::Enter); break;
        case 1: Press(EKeys::I); break;
        case 2: Shot(TEXT("Bag")); Buy(A::FindReto); break;
        case 3: if(!Wait(InDialogue())) Next(); break;
        case 4:
            if(QuietField && (ReadingAloud() || Line().IsEmpty() || PlayerLook()>=0)) { Fail(TEXT("cast fallback")); break; }
            Shot(TEXT("Reto")); Buy(A::Buy,I::Boots); break;
        case 5: Buy(A::Buy,I::Belt); break;
        case 6: Buy(A::Buy,I::Clasp); break;
        case 7:
            Buy(A::Buy,I::Bread);
            Send(EKeys::LeftMouseButton,IE_DoubleClick);
            Send(EKeys::Enter,IE_Repeat);
            break;
        case 8:
            if(Bag.Coins()!=4 || Bag.Quantity(I::Bread)!=1) { Fail(TEXT("purchases")); break; }
            Shot(TEXT("Purchased"));
            ClickAt(UI.ReplayCenter()); break;
        case 9: Press(EKeys::Escape); break;
        case 10: Press(EKeys::V); break;
        case 11: Button(O::Tab,1); break;
        case 12: Buy(A::Select,I::Boots); break;
        case 13: Buy(A::Apply,I::Boots); break;
        case 14: Buy(A::Select,I::Belt); break;
        case 15: Buy(A::Apply,I::Belt); break;
        case 16: Buy(A::Select,I::Clasp); break;
        case 17: Buy(A::Apply,I::Clasp); break;
        case 18: Shot(TEXT("Worn")); Buy(A::FindLukas); break;
        case 19: if(!Wait(InDialogue())) Next(); break;
        case 20: Buy(A::Preview); break;
        case 21: Shot(TEXT("Forge")); Press(EKeys::Escape); break;
        case 22:
            if(Bag.Coins()!=4 || bForgePreview || !Bag.Quantity(I::Sunstone)) { Fail(TEXT("cancelled forge")); break; }
            Buy(A::Preview); break;
        case 23:
            Buy(A::Forge);
            Send(EKeys::LeftMouseButton,IE_DoubleClick);
            break;
        case 24:
            if(!Bag.Equipped(I::SunClasp) || Bag.Coins()!=2 || Bag.Limit()!=6 || !Bag.Equipped(I::Boots))
            { Fail(TEXT("forge")); break; }
            Shot(TEXT("Forged")); Press(EKeys::Escape); break;
        case 25: Press(EKeys::Q); break;
        case 26: if(!Wait(InDialogue())) Next(); break;
        case 27: Shot(TEXT("Anselm")); Pick(UI.LessonButton(E::Teach)); break;
        case 28: Pick(UI.LessonButton(E::Practise)); break;
        case 29: Shot(TEXT("Waylight")); Pick(UI.LessonButton(E::Fountain)); break;
        case 30:
            if(!Bag.Learned() || Bag.ManaNow()!=0 || !Sparks.Num()) { Fail(TEXT("Waylight")); break; }
            Shot(TEXT("Trail")); Press(EKeys::I); break;
        case 31: Buy(A::FindSilvan); break;
        case 32: if(!Wait(InDialogue())) Next(); break;
        case 33: Shot(TEXT("Silvan")); Buy(A::Buy,I::Mana); break;
        case 34: Buy(A::Buy,I::Life); break;
        case 35:
            if(Bag.Coins() || Bag.Quantity(I::Life)!=2 || Bag.Quantity(I::Mana)!=1) { Fail(TEXT("potion stock")); break; }
            Shot(TEXT("Spent")); Press(EKeys::Escape); break;
        case 36: Stage=50; break;
        case 50: Press(EKeys::J); break;
        case 51: Button(O::Filter,4); break;
        case 52: Shot(TEXT("CartRoute")); Button(O::Walk); break;
        case 53: if(!Wait(Path.IsEmpty() && FVector::Dist2D(Here,Windbell::Cart)<500)) Next(); break;
        case 54: Shot(TEXT("Cart")); Pick(UI.TravelCenter()); break;
        case 60: Shot(TEXT("Bell")); Press(EKeys::J); break;
        case 61:
            Shot(TEXT("ValeMap"));
            if(QuietField)
            {
                if(Windbell::InRoster(1) || Windbell::HasPacks() || Windbell::HasBellThief())
                { Fail(TEXT("expected no optional enemies")); break; }
                Press(EKeys::Escape); Stage=66;
            }
            else Button(O::Filter,1);
            break;
        case 62: Shot(TEXT("PearRows")); Button(O::Walk); break;
        case 63:
            if(!Wait(FVector::Dist2D(Here,Hunt.Position(0))<740)) Press(EKeys::Escape);
            break;
        case 64:
        {
            FVector2D Pixel;
            if(!ProjectWorldLocationToScreen(Hunt.Position(0)+FVector(0,0,44),Pixel)) { Fail(TEXT("project first foe")); break; }
            Shot(TEXT("Hunting")); Pick(Pixel); break;
        }
        case 65:
            if(Hunt.Target!=0 && !Hunt.Wins) { Fail(TEXT("targeting")); break; }
            if(!Wait(Hunt.Wins==1)) Next();
            break;
        case 66: Shot(TEXT("Reward")); Press(EKeys::B); break;
        case 67: Shot(TEXT("Guide")); Press(EKeys::One); break;
        case 68:
            if(Bag.Quantity(I::Life)!=(Quick?1:2) || !bBook) { Fail(TEXT("guide potion")); break; }
            Press(EKeys::B); break;
        case 69:
            if(QuietField) { Stage=73; break; }
            if(FieldTest) { Stage=90; break; }
            Press(EKeys::J); break;
        case 87: Button(O::Tab,2); break;
        case 88: Shot(TEXT("Herbs")); Press(EKeys::Escape); break;
        case 89: Stage=73; break;
        case 70: Button(O::Filter,4); break;
        case 71: Shot(TEXT("Homeward")); Button(O::Walk); break;
        case 72: if(!Wait(Path.IsEmpty() && FVector::Dist2D(Here,Windbell::Bell)<500)) Next(); break;
        case 73: Shot(TEXT("EastBell")); Pick(UI.TravelCenter()); break;
        case 80: Shot(TEXT("Home")); Press(EKeys::I); break;
        case 81: Button(O::Tab,2); break;
        case 82:
            if(Hunt.Bag[1]!=(QuietField?0:1) || Hunt.XP!=(QuietField?0:Windbell::Reward(1)) || Bag.Coins()!=(Quick?12:0)+Hunt.GoldEarned ||
               (!Quick && !Bag.Equipped(I::SunClasp)) || FVector::Dist2D(Here,Windbell::Cart)>500)
            { Fail(TEXT("rewards and equipment after travel")); break; }
            Shot(TEXT("Retained")); Press(EKeys::Escape); break;
        case 83: Press(EKeys::P); break;
        case 84: Button(O::Quit); break;
        case 85:
            if(Film) { Film->Finish(GetWorld()); Film.Reset(); }
            UE_LOG(LogTemp,Display,TEXT("AtlasCheck PASS %dx%d journey quick=%d wins=%d xp=%d coins=%d hunt=%d"),
                U.Size.X,U.Size.Y,int(Quick),Hunt.Wins,Hunt.XP,Bag.Coins(),Hunt.GoldEarned);
            Button(O::Exit); break;
        default: Fail(TEXT("journey transition"));
        }
        return;
    }
    switch(Stage)
    {
    case 0:
        if(U.Page!=Page::Title || !IsPaused() || U.Focus!=0) { Fail(TEXT("title or pause")); break; }
        if(Malformed && (U.Options.Text!=100 || U.Options.Captions!=100 || U.Options.Scale!=100 ||
            U.Options.Contrast || U.Options.Still || !U.Options.Tips || U.Options.Routes))
        { Fail(TEXT("unsafe preferences")); break; }
        Shot(TEXT("Welcome")); Press(EKeys::Tab); break;
    case 1:
        if(U.Focus!=1) { Fail(TEXT("focus order")); break; }
        Press(EKeys::Enter); break;
    case 2:
        if(!GraphicsOpen()) { Fail(TEXT("settings")); break; }
        Shot(TEXT("Settings")); Button(O::Section,1); break;
    case 3: Shot(TEXT("Sound")); Button(O::Section,2); break;
    case 4: Shot(TEXT("Interface")); Button(O::Section,3); break;
    case 5: Shot(TEXT("Access")); Button(O::Option,7); break;
    case 6:
        if(!U.Options.Contrast) { Fail(TEXT("option")); break; }
        if(Unwritable)
        {
            if(U.Options.Saved) { Fail(TEXT("false save success")); break; }
            Shot(TEXT("SaveWarning"));
        }
        Button(O::Option,7); break;
    case 7: Press(EKeys::Escape); break;
    case 8: Button(O::Help); break;
    case 9: Shot(TEXT("Help")); Button(O::Section,2); break;
    case 10: Shot(TEXT("HuntHelp")); Press(EKeys::Escape); break;
    case 11: Button(O::Play); break;
    case 12:
        if(IsPaused() || U.Page!=Page::World || bRoutes) { Fail(TEXT("play")); break; }
        Shot(TEXT("Street")); Press(EKeys::Escape); break;
    case 13:
        if(!IsPaused() || U.Page!=Page::Pause) { Fail(TEXT("idle Escape")); break; }
        Origin=GetPawn()->GetActorLocation(); Elapsed=GetWorld()->TimeSeconds;
        Shot(TEXT("Pause")); Button(O::Quit); break;
    case 14:
        if(U.Page!=Page::Quit || FMath::Abs(GetWorld()->TimeSeconds-Elapsed)>.0001 || !Origin.Equals(GetPawn()->GetActorLocation(),.01))
        { Fail(TEXT("simulation behind quit")); break; }
        Shot(TEXT("Quit")); Press(EKeys::Escape); break;
    case 15: Button(O::Bag); break;
    case 16:
        if(!bBag || !IsPaused()) { Fail(TEXT("pause bag")); break; }
        Shot(TEXT("Supplies")); Press(EKeys::Three); break;
    case 17:
        if(Bag.Quantity(I::Endurance)!=1) { Fail(TEXT("quick use behind bag")); break; }
        Button(O::Tab,2); break;
    case 18: Shot(TEXT("Materials")); Button(O::Tab,3); break;
    case 19: Shot(TEXT("Traveller")); Press(EKeys::Escape); break;
    case 20:
        if(U.Page!=Page::Pause) { Fail(TEXT("return to pause")); break; }
        Press(EKeys::P); break;
    case 21: Press(EKeys::J); break;
    case 22:
        if(U.Page!=Page::Chart || !IsPaused()) { Fail(TEXT("map key")); break; }
        Shot(TEXT("Map")); Button(O::Filter,3); break;
    case 23:
        if(U.Metres==-2 && At-LastFrame<25) return;
        UE_LOG(LogTemp,Display,TEXT("AtlasCheck map filter=%d places=%d preview=%d distance=%.1f busy=%d"),U.Filter,U.Places.Num(),U.Preview.Num(),U.Metres,int(UNavigationSystemV1::IsNavigationBeingBuiltOrLocked(GetWorld())));
        if(U.Places.IsEmpty() || U.Preview.Num()<2) { Fail(TEXT("service route")); break; }
        Shot(TEXT("Services")); Button(O::Zoom,1); break;
    case 24:
        if(U.Zoom<=1) { Fail(TEXT("zoom")); break; }
        Press(EKeys::D); break;
    case 25:
        if(U.Pan.X<=0) { Fail(TEXT("pan")); break; }
        Shot(TEXT("Zoom")); Button(O::Centre); break;
    case 26: Button(O::Back); break;
    case 27:
        if(Path.Num() || !Origin.Equals(GetPawn()->GetActorLocation(),1)) { Fail(TEXT("map click leaked")); break; }
        Press(EKeys::J); break;
    case 28: Button(O::Filter,4); break;
    case 29: Button(O::Walk); break;
    case 30:
        if(Path.IsEmpty() || IsPaused()) { Fail(TEXT("walk")); break; }
        Press(EKeys::Escape); break;
    case 31:
        if(!Path.IsEmpty() || IsPaused()) { Fail(TEXT("cancel route")); break; }
        Press(EKeys::I); break;
    case 32:
        if(!bBag) { Fail(TEXT("I key")); break; }
        ClickAt({2,2}); break;
    case 33:
        if(!bBag || bGroundDown) { Fail(TEXT("gap click")); break; }
        Press(EKeys::Escape); break;
    case 34:
        if(bBag || IsPaused()) { Fail(TEXT("bag close")); break; }
        Press(EKeys::G); break;
    case 35:
        if(!bGraphicsOpen || !IsPaused()) { Fail(TEXT("G")); break; }
        Press(EKeys::Escape); break;
    case 36:
        if(Cycles) { Stage=100; break; }
        if(ThroughViewport)
        {
            Press(EKeys::J);
            Stage=39;
            break;
        }
        Stage=46; break;
    case 39:
        // Travel has only three rows. Return to all places to force overflow.
        Button(O::Filter,0); break;
    case 40:
        if(U.Page!=Page::Chart || !U.Map.bIsValid || U.MaxScroll<1) { Fail(TEXT("scroll setup")); break; }
        Dispatch(FVector2D(U.Size.X*.77,U.Size.Y*.38),IE_Pressed,-1);
        Next(); break;
    case 41:
        if(!U.Scroll) { Fail(TEXT("list wheel")); break; }
        Dispatch(U.Map.GetCenter(),IE_Pressed,1); Next(); break;
    case 42:
        if(U.Zoom<=1) { Fail(TEXT("chart wheel")); break; }
        if(const auto* Mark=U.Hits.FindByPredicate([&](const FAtlasHit& Hit)
            {return Hit.Op==O::Marker && Hit.Value!=U.Pin;}))
            ClickAt(Mark->Box.GetCenter());
        else Fail(TEXT("no second visible marker"));
        break;
    case 43:
        if(!U.Pin || !Path.IsEmpty() || !U.Hits.IsValidIndex(U.Focus) ||
            U.Hits[U.Focus].Op!=O::Pin || U.Hits[U.Focus].Value!=U.Pin)
        { Fail(TEXT("pin selection or row focus")); break; }
        Shot(TEXT("Marker")); Press(EKeys::Home); break;
    case 44:
    {
        FVector2D Start=U.Map.Min+FVector2D(22,60);
        while(U.Index(Start)!=INDEX_NONE && Start.Y<U.Map.Max.Y-30) Start.Y+=24;
        Dispatch(Start,IE_Pressed);
        if(!U.Dragging) { Fail(TEXT("drag press")); break; }
        // Keep the button down over another location until a full HUD tick.
        TestCursor=Start+FVector2D(80,50);
        Next(); break;
    }
    case 45:
        if(!U.Dragging || U.Pan.Equals(U.Anchor,1.)) { Fail(TEXT("drag movement")); break; }
        Dispatch(U.Map.Max+FVector2D(30,20),IE_Released);
        TestCursor.Reset();
        if(U.Dragging || U.Captured || bGroundDown || !Path.IsEmpty()) { Fail(TEXT("drag release")); break; }
        Send(EKeys::LeftShift,IE_Pressed);
        FlushPressedKeys();
        if(U.Shift || bOrbit || U.Captured || bGroundDown) { Fail(TEXT("focus reset")); break; }
        UE_LOG(LogTemp,Display,TEXT("AtlasViewport verified marker, focus, drag over edge, release, flush"));
        Button(O::Back); break;
    case 46:
    {
        if(IsPaused() || Hunt.Wins || Bag.Coins()!=12 || Bag.Forge() || Bag.Apply(I::Life)) { Fail(TEXT("untouched session")); break; }
        if(!Bag.Purchase(I::Boots) || !Bag.Purchase(I::Belt) || !Bag.Purchase(I::Clasp) || !Bag.Purchase(I::Bread) ||
            Bag.Coins()!=4 || !Bag.Apply(I::Boots) || !Bag.Apply(I::Belt) || !Bag.Apply(I::Clasp) || Bag.Sell(I::Belt) ||
            !Bag.Forge() || Bag.Forge() || Bag.Coins()!=2 || !Bag.Equipped(I::SunClasp) || !Bag.Purchase(I::Life) ||
            !Bag.Purchase(I::Endurance) || Bag.Coins() || Bag.Purchase(I::Mana) || Bag.CanRest())
        { Fail(TEXT("ledger")); break; }
        Bag.Teach();
        if(!Bag.SpendMana() || !Bag.CanRest()) { Fail(TEXT("recovery condition")); break; }
        Bag.Teach();
        if(Bag.ManaNow()!=1 || Bag.CanRest()) { Fail(TEXT("recovery")); break; }
        if(!Bag.Sell(I::Bread) || Bag.Sell(I::Bread) || Bag.Sell(I::Life) || !Bag.Purchase(I::Mana) ||
           !Bag.Drink() || Bag.Apply(I::SunClasp) || Bag.Apply(I::Endurance) || Bag.Quantity(I::Endurance)!=2)
        { Fail(TEXT("resale, full stamina or mana guard")); break; }
        Bag.CollectGold(5);
        for(int J=0;J<4;++J) if(!Bag.Purchase(I::Life)) { Fail(TEXT("potion stock")); return; }
        if(Bag.Quantity(I::Life)!=6 || Bag.Apply(I::Belt) || Bag.Purchase(I::Life) || Bag.Coins()!=1)
        { Fail(TEXT("overflow guard")); break; }
        FAtlasOptions Reload;
        Reload.Load(false);
        if(Unwritable?U.Options.Saved:(!U.Options.Saved || Reload.Text!=U.Options.Text || Reload.Contrast!=U.Options.Contrast))
        { Fail(TEXT("preference round trip")); break; }
        UE_LOG(LogTemp,Display,TEXT("AtlasCoverage viewport=%d cycles=%d malformed=%d failedWrite=%d"),
            int(ThroughViewport),int(Cycles),int(Malformed),int(Unwritable));
        UE_LOG(LogTemp,Display,TEXT("AtlasCheck PASS %dx%d paused clock, focus, menus, map preview, walk, cancellation, bag, ledger, recovery"),U.Size.X,U.Size.Y);
        if(Film) { Film->Finish(GetWorld()); Film.Reset(); }
        Stage=-1;
        FPlatformMisc::RequestExit(false); break;
    }
    default:
        if(Cycles && Stage>=100 && Stage<500)
        {
            switch(Stage%10)
            {
            case 0: Press(EKeys::P); break;
            case 1: Button(O::Bag); break;
            case 2: Button(O::Tab,3); break;
            case 3: Press(EKeys::Escape); break;
            case 4: Button(O::Options); break;
            case 5: Press(EKeys::Escape); break;
            case 6: Button(O::Chart); break;
            case 7: Button(O::Filter,4); break;
            case 8: Press(EKeys::Escape); break;
            case 9:
                if(!IsPaused() || U.Page!=Page::Pause || Path.Num()) { Fail(TEXT("stack cycle")); return; }
                Press(EKeys::P);
                if(Stage==500)
                {
                    UE_LOG(LogTemp,Display,TEXT("AtlasCycles completed 40 cycles"));
                    Stage=46;
                }
                break;
            }
        }
        else Fail(TEXT("unknown step"));
    }
}
#endif
