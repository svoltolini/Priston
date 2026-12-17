#include "MarketPlay.h"
#if !UE_BUILD_SHIPPING
#include "TownFigure.h"
#include "PristonClimate.h"
#include "ResidentDay.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "MarketPlaces.h"
#include "NavigationSystem.h"
#include "UnrealClient.h"
#include "Misc/App.h"
#include "GameFramework/WorldSettings.h"

namespace
{
// Use real calendar advancement at both fine and coarse intervals, with weather.
// Simulate only the arrival events here. PearWalk tests the actual path separately.
bool CheckRounds(UGameInstance* Game,int Step)
{
    auto* State=NewObject<UResidentDay>(Game);
    auto* Calendar=NewObject<UPristonCalendar>();
    Calendar->Start(12,4292,EPristonSeason::Spring,false);
    State->Observe(*Calendar,false,0);
    TSet<int64> Pies;
    bool Rain=false,Snow=false;
    for(int I=0;I<28800;I+=Step)
    {
        Calendar->Advance(Step,60,true);
        State->Observe(*Calendar,false,Step);
        Rain|=Calendar->Rain>.2f;
        Snow|=Calendar->Snow>.2f;
        if(State->Due())
        {
            State->StartLift();
            State->Change(EErrand::Carry);
            State->bRouteProved=true;
            if(State->Today%2) State->Observe(*Calendar,true,31);
            else
            {
                State->Change(EErrand::Meet);
                State->Change(EErrand::Offer);
                State->Transfer();
                State->Transfer();
                State->Change(EErrand::Stall);
            }
            if(State->Due() || State->Transfers!=State->Today+1) return false;
        }
        if(State->Pie()) Pies.Add(State->Today);
    }
    if(!Rain || !Snow || State->Today!=8 || State->Transfers!=8 || Pies.Num()!=8) return false;
    for(int I=0;I<4;++I)
    {
        Calendar->NextSeason();
        Calendar->Advance(3,60,false);
        State->Observe(*Calendar,false,3);
        if(State->Due() || State->Today!=8) return false;
    }
    auto* Late=NewObject<UResidentDay>(Game);
    Calendar->Start(22,99,EPristonSeason::Spring,false);
    Late->Observe(*Calendar,false,0);
    if(Late->Due() || Late->AtInn() || Late->Pie()) return false;
    // A brief absence cannot resolve a carry. A blocked path cannot transfer.
    Late->Attempt=Late->Today;
    Late->bRouteProved=true;
    Late->Change(EErrand::Carry);
    Late->Observe(*Calendar,true,4);
    if(Late->StageNow!=EErrand::Carry || Late->Transfers) return false;
    Late->bBlocked=true;
    Late->Observe(*Calendar,true,34);
    if(Late->Busy() || Late->Transfers || Late->Pie() || Late->Due()) return false;
    UE_LOG(LogTemp,Display,TEXT("Pear calendar step=%d eight midnights, transfers=8 pies=8 rain snow F and fresh night passed"),Step);
    return true;
}
}

struct FPearCheck
{
    TWeakObjectPtr<ACameraActor> Camera;
    FVector Last{},HeldAt{};
    FText Words;
    FString Key;
    float CheckTime=0,TrackTime=0;
    int32 Phase=0,Visits=0;
    double LastTick=0,PeakSpeed=0;
    int32 LongSteps=0;
    bool HitchOut=false,HitchBack=false,ResetStep=false;
    float UsualDilation=1;
    int32 Money=0,Completed=0;
    bool Blocking=false,Cleared=false,Overnight=false;
    bool Lift=false,Carried=false,Offered=false,Transferred=false,Returned=false;
    TArray<float> Samples;
};

void AMarketController::CheckPearWalk(float Dt,double Ms)
{
    ATownGuide *Rowan=nullptr,*Elsbet=nullptr;
    for(TActorIterator<ATownGuide> It(GetWorld());It;++It)
    {
        if(It->Role()==SunwellCast::ERole::Rowan) Rowan=*It;
        if(It->Role()==SunwellCast::ERole::Elsbet) Elsbet=*It;
    }
    auto* Player=CastChecked<ATraveler>(GetPawn());
    auto& State=*GetGameInstance()->GetSubsystem<UResidentDay>();
    auto& Clock=*GetGameInstance()->GetSubsystem<UPristonClimate>()->GetCalendar();
    const auto& Bag=*GetGameInstance()->GetSubsystem<UWaylightSession>();
    const bool Stop=FParse::Param(FCommandLine::Get(),TEXT("InterruptRound"));
    const bool Block=FParse::Param(FCommandLine::Get(),TEXT("BlockRound"));
    const bool Repeat=FParse::Param(FCommandLine::Get(),TEXT("RepeatRound"));
    auto Fail=[&](const TCHAR* Why)
    {
        UE_LOG(LogTemp,Error,TEXT("PristonTour FAIL pear %s step=%d phase=%.2f at %s player %s hour %.3f"),
            Why,int(State.StageNow),State.Phase,Rowan?*Rowan->GetActorLocation().ToString():TEXT("missing"),
            *Player->GetActorLocation().ToString(),State.Hour);
        bTour=false;
        FPlatformMisc::RequestExitWithStatus(false,1);
    };
    if(!Rowan || !Elsbet || Elapsed>110.f) { Fail(TEXT("timeout or missing actor")); return; }
    // Independent developer probe. Stage only the visitor and keep every
    // resident at the location picked by the live scheduler.
    if(FParse::Param(FCommandLine::Get(),TEXT("ResidentAccess")))
    {
        using Job=SunwellCast::ERole;
        using Item=ETradeItem;
        using Action=ETradeAction;
        auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
        auto Find=[&](Job Role)->ATownGuide*
        {
            for(TActorIterator<ATownGuide> It(GetWorld());It;++It)
                if(It->Role()==Role) return *It;
            return nullptr;
        };
        auto* Shop=Find(Job::Silvan);
        auto* Teacher=Find(Job::Anselm);
        if(GetWorld()->GetRealTimeSeconds()<NextServiceClick) return;
        if(!Nav || !Shop || !Teacher)
            { Fail(TEXT("access preconditions")); return; }
        auto Stand=[&](ATownGuide* Speaker,double Angle)
        {
            const FVector Feet=Speaker->GetNavAgentLocation();
            const FVector Target=Feet+FRotator(0,SunwellCast::At(Speaker->ResidentIndex).Yaw+Angle,0).Vector()*142;
            FNavLocation StopAt;
            TArray<FVector> Route;
            if(!Nav->ProjectPointToNavigation(Target,StopAt,FVector(25,25,60)) ||
               !PlanRoute(StopAt.Location,Route) || !Speaker->ClearApproach(StopAt.Location,Player))
                return false;
            const FVector Offset=Player->GetActorLocation()-Player->GetNavAgentLocation();
            Player->SetActorLocation(StopAt.Location+Offset,false,nullptr,ETeleportType::TeleportPhysics);
            return Speaker->CanTalkTo(Player);
        };
        if(PearCheck)
        {
            // Repeat only after the real controller cooldown expires. Reject
            // unaffordable work even with a valid equipped clasp and stone.
            const auto Open=[&](Job AtPost)
            {
                auto* Provider=Find(AtPost);
                if(!Provider) return false;
                if(!Provider->CanTalkTo(Player) && !Stand(Provider,0) && !Stand(Provider,35) && !Stand(Provider,-35))
                    return false;
                Meet(Provider);
                return InDialogue() && Guide()==Provider;
            };
            if(!Open(Job::Silvan)) { Fail(TEXT("out of coins at Silvan")); return; }
            Trade(Action::Buy,Item::Mana);
            if(Bag.Bottles() || Bag.Coins()) { Fail(TEXT("unaffordable draught")); return; }
            Back();
            if(!Open(Job::Reto) || ReadingKey!=TEXT("Context")) { Fail(TEXT("belt response")); return; }
            Trade(Action::Buy,Item::Boots);
            Trade(Action::Sell,Item::Clasp);
            if(Bag.Quantity(Item::Boots) || !Bag.Equipped(Item::Clasp) || Bag.Coins())
                { Fail(TEXT("sale of equipped clasp or free equipment")); return; }
            Back();
            if(!Open(Job::Lukas)) { Fail(TEXT("forge approach")); return; }
            Trade(Action::Preview,Item::Clasp);
            Trade(Action::Forge,Item::Clasp);
            ReadLine();
            if(bForgePreview || !Bag.Equipped(Item::Clasp) || Bag.Quantity(Item::SunClasp) ||
               Bag.Quantity(Item::Sunstone)!=1 || Bag.Coins()) { Fail(TEXT("unpaid craft")); return; }
            Back();
            if(!Bag.CanRest() || !Open(Job::Anselm) || ReadingKey!=TEXT("Context"))
                { Fail(TEXT("eligible lesson")); return; }
            UseWaylight(EWaylightAction::Teach);
            UseWaylight(EWaylightAction::Teach);
            ReadLine();
            Back();
            if(Bag.ManaNow()!=1 || Bag.CanRest() || Bag.Coins() || Bag.Bottles() || State.Transfers)
                { Fail(TEXT("restoration or replay altered the wrong state")); return; }
            UE_LOG(LogTemp,Display,TEXT("PristonTour zero funds at four posts, equipped sale, unpaid forge, eligible restoration and repeat passed"));
            Stage=15;
            Elapsed=0;
            return;
        }
        Meet(Rowan);
        if(!bApproaching || !Rowan->Routine.bHeld) { Fail(TEXT("hold on click")); return; }
        Meet(Elsbet);
        if(!bApproaching || Rowan->Routine.bHeld || !Elsbet->Routine.bHeld || Guide()!=Elsbet)
            { Fail(TEXT("switch visitor target")); return; }
        Back();
        if(Elsbet->Routine.bHeld || bApproaching || !Path.IsEmpty())
            { Fail(TEXT("release approach")); return; }
        if(!Stand(Rowan,-39)) { Fail(TEXT("first side of stall")); return; }
        // A short lived query-only wall has no effect on the navmesh, pawn
        // collision or the saved level. Test obstruction separately from range.
        auto* Obstacle=GetWorld()->SpawnActor<AActor>();
        auto* Screen=NewObject<UBoxComponent>(Obstacle);
        Obstacle->SetRootComponent(Screen);
        Screen->SetCanEverAffectNavigation(false);
        Screen->SetGenerateOverlapEvents(false);
        Screen->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Screen->SetCollisionResponseToAllChannels(ECR_Ignore);
        Screen->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
        Screen->SetBoxExtent(FVector(45,45,81));
        Screen->SetWorldLocation(FMath::Lerp(Rowan->GetActorLocation(),Player->GetActorLocation(),.5)+FVector(0,0,55));
        Screen->RegisterComponent();
        Meet(Rowan);
        if(!InDialogue() || HiddenActors.Contains(Player) || GetViewTarget()!=Player)
            { Fail(TEXT("occluded portrait did not keep street camera")); return; }
        Trade(Action::Buy,Item::Mana);
        UseWaylight(EWaylightAction::Teach);
        if(Bag.Learned() || Bag.Coins()!=12 || Bag.Bottles()) { Fail(TEXT("wrong service provider")); return; }
        Screen->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        if(Rowan->CanTalkTo(Player)) { Fail(TEXT("talk through wall")); return; }
        Back();
        Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Obstacle->Destroy();
        if(!Stand(Rowan,39) || Rowan->ClearApproach(Player->GetNavAgentLocation()+FVector(0,0,82),Player))
            { Fail(TEXT("second side of stall or wrong floor")); return; }
        for(auto* Provider:{Teacher,Shop})
        {
            if(!Stand(Provider,0) && !Stand(Provider,35) && !Stand(Provider,-35))
                { Fail(TEXT("service station")); return; }
            Meet(Provider);
            if(!InDialogue() || Guide()!=Provider) { Fail(TEXT("provider on arrival")); return; }
            if(!Stand(Rowan,-39) || Provider->CanTalkTo(Player)) { Fail(TEXT("range loss")); return; }
            UseWaylight(EWaylightAction::Teach);
            Trade(Action::Buy,Item::Mana);
            Back();
            if(Bag.Learned() || Bag.Coins()!=12 || Bag.Bottles() || IsValid(Speech))
                { Fail(TEXT("remote service")); return; }
        }
        // Use the same controller and fresh inventory as a normal run.
        if(!Stand(Shop,0) && !Stand(Shop,35) && !Stand(Shop,-35)) { Fail(TEXT("revisit shop")); return; }
        Meet(Shop);
        Trade(Action::Buy,Item::Mana);
        Trade(Action::Buy,Item::Mana);
        ReadLine();
        if(Bag.Coins()!=11 || Bag.Bottles()!=1) { Fail(TEXT("duplicate purchase on repeat")); return; }
        Back();
        Meet(Shop);
        if(ReadingKey!=TEXT("Context") || Line().IsEmpty()) { Fail(TEXT("stock context")); return; }
        Back();
        for(Job Role:{Job::Mira,Job::Oswin,Job::Oswin,Job::Tobin,Job::Matthias,Job::Matthias})
        {
            auto* Speaker=Find(Role);
            if(!Speaker || (!Stand(Speaker,0) && !Stand(Speaker,-32) && !Stand(Speaker,32)))
                { Fail(TEXT("social approach")); return; }
            const bool Again=State.Met.Contains(Role);
            Meet(Speaker);
            if(!InDialogue() || Guide()!=Speaker || Line().IsEmpty() || (Again && ReadingKey!=TEXT("Context")))
                { Fail(TEXT("social context")); return; }
            Back();
        }
        if(Bag.Coins()!=11 || Bag.Bottles()!=1 || State.Transfers!=0 || IsValid(Speech))
            { Fail(TEXT("replay side effects")); return; }
        UE_LOG(LogTemp,Display,TEXT("PristonTour both sides, switch, cancel, blocked portrait, wall, floor, wrong and remote services, rapid buy and social responses passed"));
        // Start with one life potion, one tonic and the single mana draught
        // just purchased. Fill all three rows using real controller actions.
        if(!Stand(Shop,0) && !Stand(Shop,35) && !Stand(Shop,-35))
            { Fail(TEXT("stock check")); return; }
        Meet(Shop);
        for(auto Potion:{Item::Life,Item::Endurance,Item::Mana}) Trade(Action::Buy,Potion);
        ReadLine();
        Back();
        auto& VisitorBag=*GetGameInstance()->GetSubsystem<UWaylightSession>();
        for(auto Potion:{Item::Life,Item::Mana,Item::Endurance})
            if(Bag.Quantity(Potion)!=2 || !Bag.PurchaseBlock(Potion))
                { Fail(TEXT("potion row capacity")); return; }
        if(Bag.Coins()!=8) { Fail(TEXT("potion prices")); return; }
        // Set up a learnt but exhausted pupil. A remaining draught prevents
        // a free refill, even when the player has spent the last coin.
        VisitorBag.Teach();
        if(!VisitorBag.SpendMana() || Bag.CanRest() || !VisitorBag.Purchase(Item::Belt) ||
           !VisitorBag.Apply(Item::Belt) || !VisitorBag.Purchase(Item::Clasp) || !VisitorBag.Apply(Item::Clasp))
            { Fail(TEXT("supplies for empty purse")); return; }
        for(int Count=0;Count<4;++Count)
            if(!VisitorBag.Purchase(Item::Bread)) { Fail(TEXT("buy bread")); return; }
        if(Bag.Coins() || Bag.CanRest() || !VisitorBag.Drink() || !VisitorBag.SpendMana() || Bag.CanRest() ||
            !VisitorBag.Drink() || !VisitorBag.SpendMana() || !Bag.CanRest())
            { Fail(TEXT("restoration requires empty purse and no draughts")); return; }
        PearCheck=MakeShared<FPearCheck>();
        return;
    }
    const FVector At=Rowan->GetActorLocation();
    const FVector Hearth=Elsbet->Routine.Home;
    const auto Step=State.StageNow;
    if(!PearCheck)
    {
        if(!CheckRounds(GetGameInstance(),1) || !CheckRounds(GetGameInstance(),37))
            { Fail(TEXT("calendar invariants")); return; }
        PearCheck=MakeShared<FPearCheck>();
        PearCheck->Last=At;
        PearCheck->LastTick=Rowan->Routine.Time;
        PearCheck->Money=Bag.Coins();
        GoTo(Rowan->Routine.Home+FVector(-96,198,0),false);
        Player->Zoom((Player->Distance()-980)/95.f);
        if(Path.IsEmpty()) { Fail(TEXT("stall approach")); return; }
        return;
    }
    auto& Check=*PearCheck;
    // Controller ticks sample the last completed movement. A long frame
    // followed by a short frame must use the elapsed time on the actor.
    const double Interval=Rowan->Routine.Time-Check.LastTick;
    Check.LastTick=Rowan->Routine.Time;
    const double Centimetres=FVector::Dist2D(Check.Last,At);
    if(Interval>0) Check.PeakSpeed=FMath::Max(Check.PeakSpeed,Centimetres/Interval);
    if(Centimetres>12) ++Check.LongSteps;
    // Loaded speed is 102 cm/s, unloaded speed is below 145. Permit one
    // centimetre for numerical error and check changes of floor separately.
    if(Interval<0 || Centimetres>1+150*Interval || FMath::Abs(Check.Last.Z-At.Z)>12)
    {
        UE_LOG(LogTemp,Error,TEXT("Pear movement delta=%.2f cm elapsed=%.4f s current=%.4f s from %s"),
            Centimetres,Interval,Dt,*Check.Last.ToString());
        Fail(TEXT("position jump"));
        return;
    }
    // Inject a single long simulation frame each way to exercise the
    // movement guard even when the host machine is running smoothly.
    const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("IntervalProbe"));
    if(Probe)
    {
        if(!FApp::UseFixedTimeStep() || !FMath::IsNearlyEqual(FApp::GetFixedDeltaTime(),1./30,.0001) ||
            FParse::Param(FCommandLine::Get(),TEXT("ResidentFilm")))
            { Fail(TEXT("interval probe requires fixed-step non-recording tour")); return; }
        if(Check.ResetStep)
        {
            GetWorld()->GetWorldSettings()->SetTimeDilation(Check.UsualDilation);
            Check.ResetStep=false;
        }
        else if(Centimetres>2 && Rowan->Routine.Speed>85 &&
               ((Step==EErrand::Carry && !Check.HitchOut) || (Step==EErrand::Return && !Check.HitchBack)))
        {
            Check.HitchOut|=Step==EErrand::Carry;
            Check.HitchBack|=Step==EErrand::Return;
            Check.UsualDilation=GetWorld()->GetWorldSettings()->TimeDilation;
            Check.ResetStep=true;
            const float Scale=GetWorld()->GetWorldSettings()->SetTimeDilation(Check.UsualDilation*6.75f);
            UE_LOG(LogTemp,Display,TEXT("Pear test one frame at %.2fx, step=%d"),Scale,int(Step));
        }
        if(Centimetres>12)
            UE_LOG(LogTemp,Display,TEXT("Pear measured step=%d delta=%.2f cm interval=%.4f controller=%.4f"),int(Step),Centimetres,Interval,Dt);
    }
    Check.Last=At;
    if(State.Transfers>Check.Completed+1 || Bag.Coins()!=Check.Money || !Rowan->BasketVisible())
        { Fail(TEXT("basket count or transaction")); return; }
    if(State.Busy() && Ms>0) Check.Samples.Add(Ms);
    if(Step==EErrand::Lift) Check.Lift=true;
    if(Step==EErrand::Carry && Rowan->Routine.Speed>55 && Rowan->HoldingBasket()) Check.Carried=true;
    if(Step==EErrand::Offer) Check.Offered=true;
    if(Step==EErrand::Return && !Rowan->HoldingBasket() && State.Transfers==Check.Completed+1) Check.Transferred=true;
    auto CloseShot=[&](FVector Focus)
    {
        if(!Check.Camera.IsValid())
        {
            auto* Camera=GetWorld()->SpawnActor<ACameraActor>();
            Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
            Camera->GetCameraComponent()->SetFieldOfView(53);
            Check.Camera=Camera;
        }
        auto* Camera=Check.Camera.Get();
        // The quay side clears both the fruit awning and the waiting visitor.
        const FVector Eye=Focus+(Check.Returned?FVector(152,162,97):FVector(309,162,83));
        Camera->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
        if(GetViewTarget()!=Camera) SetViewTarget(Camera);
    };
    auto Shot=[&](const TCHAR* Name)
    {
        if(bCapture) FScreenshotRequest::RequestScreenshot(FString(Name),true,false);
    };
    // Approach using the player's regular routes. Only the observation camera
    // tracks the delivery. The traveller stays on the public walkable surface.
    if(InDialogue())
    {
        if(Check.Key.IsEmpty()) { Check.Words=Line(); Check.Key=ReadingKey; }
        Check.CheckTime+=Dt;
        if(!Guide()->CanTalkTo(Player) || !Guide()->GetActorLocation().Equals(Check.HeldAt,3) ||
           !Check.Words.EqualTo(Line()) || Check.Key!=ReadingKey || !Guide()->Routine.bTalking)
            { Fail(TEXT("lost interrupted pose or subtitle")); return; }
        if(Check.CheckTime>=1 && Check.CheckTime-Dt<1)
        {
            if(Check.Visits==1 && FParse::Param(FCommandLine::Get(),TEXT("MidnightRound")))
            {
                const int64 DayBefore=State.Today;
                while(Clock.SunwellDay()==DayBefore) Clock.Advance(2,60,false);
                Check.Overnight=true;
            }
            ReadLine();
            Shot(TEXT("PearConversation.png"));
        }
        if(Check.CheckTime<5.6f) return;
        Back();
        if(InDialogue() || IsValid(Speech)) { Fail(TEXT("speech cleanup")); return; }
        UE_LOG(LogTemp,Display,TEXT("Pear visit %d step=%d key=%s resume"),Check.Visits,int(Step),*Check.Key);
        ++Check.Visits;
        Check.CheckTime=0;
        Check.Phase=0;
        return;
    }
    if(Check.Phase==1)
    {
        if(!bApproaching || !Guide()) { Fail(TEXT("approach cancelled")); return; }
        return;
    }
    auto Interrupt=[&](ATownGuide* Person)
    {
        SetViewTarget(Player);
        Meet(Person);
        Check.Phase=1;
        Check.HeldAt=Person->GetActorLocation();
        Check.Key.Reset();
        return bApproaching || InDialogue();
    };
    if(Step==EErrand::Stall && !Check.Lift)
    {
        if(Stop && Check.Visits==0 && Path.IsEmpty())
        {
            if(!Interrupt(Rowan)) Fail(TEXT("before lift"));
        }
        return;
    }
    const float Distance=FVector::Dist2D(At,Rowan->Routine.Home);
    if(!Check.Returned)
    {
        if(Block && Step==EErrand::Carry && !Check.Cleared)
        {
            if(!Check.Blocking && Rowan->Routine.bMoving)
            {
                const auto& Points=Rowan->Routine.Path;
                // Stand in the middle of an actual navmesh segment, then step aside.
                for(int I=1;I<Points.Num();++I)
                {
                    const FVector Middle=(Points[I]+Points[I-1])*.5;
                    if(FVector::Dist2D(Middle,At)<335) continue;
                    GoTo(Middle,false);
                    Check.Blocking=!Path.IsEmpty();
                    if(Check.Blocking) break;
                }
            }
            if(Check.Blocking && State.bBlocked)
            {
                if(State.Transfers!=Check.Completed || !Rowan->HoldingBasket())
                    { Fail(TEXT("transfer during route block")); return; }
                GoTo(Rowan->Routine.Home+FVector(-96,198,0),false);
                Check.Cleared=true;
                UE_LOG(LogTemp,Display,TEXT("Pear path blocked, no transfer, walking aside for retry"));
            }
        }
        const bool MeetNow=Step==EErrand::Meet || Step==EErrand::Offer;
        CloseShot(MeetNow?(At+Elsbet->GetActorLocation())*.5:At);
        if(Stop)
        {
            ATownGuide* Target=nullptr;
            if(Check.Visits==1 && Step==EErrand::Carry && Distance>430) Target=Rowan;
            if(Check.Visits==2 && Step==EErrand::Meet) Target=Elsbet;
            if(Check.Visits==3 && Step==EErrand::Offer && State.Phase>.35f) Target=Rowan;
            if(Check.Visits==4 && Step==EErrand::Return && State.Phase>.15f) Target=Rowan;
            if(Target)
            {
                if(!Interrupt(Target)) Fail(TEXT("live resident route"));
                return;
            }
        }
        if(Step==EErrand::Carry && Distance>240 && Distance<248) Shot(TEXT("PearCarry.png"));
        if(Step==EErrand::Offer && State.Phase>=1 && State.Phase-Dt<1) Shot(TEXT("PearOffer.png"));
        if(Step!=EErrand::Stall) return;
        if(!Check.Carried || !Check.Offered || !Check.Transferred || Distance>10 ||
            State.Transfers!=Check.Completed+1 || (Stop && Check.Visits!=5) || (Block && !Check.Cleared))
            { Fail(TEXT("incomplete round")); return; }
        Check.Returned=true;
        Check.CheckTime=0;
        if(!Check.Samples.IsEmpty())
        {
            auto& Times=Check.Samples;
            Times.Sort();
            double Sum=0;
            for(auto V:Times) Sum+=V;
            UE_LOG(LogTemp,Display,TEXT("Pear frames=%d fps=%.2f median=%.2f p95=%.2f p99=%.2f max=%.2f"),
                Times.Num(),Times.Num()*1000./Sum,Times[Times.Num()/2],Times[int(Times.Num()*.95)],Times[int(Times.Num()*.99)],Times.Last());
        }
        return;
    }
    Check.CheckTime+=Dt;
    if(Check.CheckTime<1) return;
    if(Check.CheckTime-Dt<1)
    {
        // Jump to the next baking window, including the midnight-interrupt case.
        for(int I=0;I<3600 && (Clock.Hour>10 || Clock.Hour<8);++I) Clock.Advance(1,60,false);
        return;
    }
    if(Check.CheckTime<2.5f) return;
    CloseShot(Hearth+FVector(-15,50,106));
    if(Check.CheckTime<5.4f) return;
    if(!State.Pie() || !Elsbet->PieVisible() || State.Transfers!=Check.Completed+1)
        { Fail(TEXT("morning pie")); return; }
    if(Repeat && Check.Completed==0)
    {
        ++Check.Completed;
        Check.Returned=Check.Lift=Check.Carried=Check.Offered=Check.Transferred=false;
        Check.Cleared=Check.Blocking=false;
        Check.Visits=0;
        SetViewTarget(Player);
        GoTo(Rowan->Routine.Home+FVector(-96,198,0),false);
        for(int I=0;I<1800 && Clock.Hour<17.69;++I) Clock.Advance(1,60,false);
        Elapsed=0;
        UE_LOG(LogTemp,Display,TEXT("Pear first pie verified, starting second evening"));
        return;
    }
    if(Check.CheckTime-Dt<5.4f) Shot(TEXT("PearMorning.png"));
    if(Check.CheckTime<6.2f) return;
    if(Probe && (!Check.HitchOut || !Check.HitchBack || Check.LongSteps<2 || Check.ResetStep))
        { Fail(TEXT("interval probe did not exercise both speeds")); return; }
    UE_LOG(LogTemp,Display,TEXT("Pear peak speed=%.2f cm/s intervals over 12 cm=%d"),Check.PeakSpeed,Check.LongSteps);
    UE_LOG(LogTemp,Display,TEXT("Pear rounds verified=%d overnight=%d blocked=%d"),State.Transfers,Check.Overnight,Check.Cleared);
    UE_LOG(LogTemp,Display,TEXT("PristonTour pears one delivery resumed visits=%d one transfer home and morning pie passed"),Check.Visits);
    SetViewTarget(Player);
    Stage=15;
    Elapsed=0;
}
#endif
