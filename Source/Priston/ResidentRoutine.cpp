#include "TownFigure.h"
#include "PristonPerf.h"
#include "PristonAudio.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MarketPlaces.h"
#include "MarketRoutes.h"
#include "ResidentSpeech.inl"

namespace
{
using EPerson=SunwellCast::ERole;

ATownGuide* Neighbour(UWorld* World,EPerson Job)
{
    for(TActorIterator<ATownGuide> It(World);It;++It)
        if(It->Role()==Job) return *It;
    return nullptr;
}
}

void ATownGuide::StartReading(const FString& Key,float Duration)
{
    Mouth=MouthCues.FindRef(FString(SunwellCast::At(ResidentIndex).Id)+TEXT("_")+Key);
    SpeechAt=0;
    SpeechLeft=Duration;
}
void ATownGuide::StopReading()
{
    SpeechLeft=0;
    Mouth.Reset();
}
void ATownGuide::Chime()
{
    if(Trade==EPerson::Matthias || Trade==EPerson::Tobin) Routine.Chime=3.8f;
}
bool ATownGuide::HoldingBasket() const
{
    if(Trade!=EPerson::Rowan) return false;
    const auto Step=GetGameInstance()->GetSubsystem<UResidentDay>()->StageNow;
    const auto& Day=*GetGameInstance()->GetSubsystem<UResidentDay>();
    return Step==EErrand::Carry || Step==EErrand::Meet || Step==EErrand::Offer ||
        (Step==EErrand::Return && Day.Delivered!=Day.Attempt);
}
void ATownGuide::Halt()
{
    Routine.Path.Reset();
    Routine.Step=0;
    Routine.bMoving=false;
    Routine.Stalled=0;
    GetCharacterMovement()->StopMovementImmediately();
}
void ATownGuide::Face(double Yaw,float Dt)
{
    Routine.Facing=Yaw;
    const double Old=GetActorRotation().Yaw;
    const double NewYaw=FMath::FixedTurn(Old,Yaw,Dt*(HoldingBasket()?112.:163.));
    const double Delta=FMath::Abs(FRotator::NormalizeAxis(NewYaw-Old));
    if(Delta>.02)
    {
        Routine.FootTurn+=Delta;
        SetActorRotation(FRotator(0,NewYaw,0));
    }
}

bool ATownGuide::WalkTo(FVector Goal)
{
    auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    FNavLocation End;
    if(!Nav || !Nav->ProjectPointToNavigation(Goal,End,FVector(38,38,80)) ||
       FVector::Dist2D(End.Location,Goal)>25) return false;
    const FVector Start=GetNavAgentLocation();
    auto* Route=Nav->FindPathToLocationSynchronously(GetWorld(),Start,End.Location,this);
    if(!Route || !Route->IsValid() || Route->IsPartial() || Route->PathPoints.Num()<2 ||
       FVector::Dist2D(Route->PathPoints.Last(),Goal)>25 ||
       Route->GetPathLength()>FVector::Dist2D(Start,Goal)*3+450) return false;
    Routine.Path=Route->PathPoints;
    Routine.Goal=Goal;
    Routine.Step=1;
    Routine.bMoving=true;
    Routine.Progress=Start;
    Routine.Stalled=0;
    return true;
}

void ATownGuide::FollowRoutine(float Dt,UResidentDay& Day,const APawn& Visitor)
{
    PRISTON_PERF_SCOPE(FollowRoutine);
    auto& R=Routine;
    const FVector Here=GetNavAgentLocation();
    const double Travel=FVector::Dist2D(GetActorLocation(),R.Last);
    R.Speed=Travel/FMath::Max(.0001f,Dt);
    R.Stride+=FMath::Min(Travel,23.)/(HoldingBasket()?91.:119.);
    R.Last=GetActorLocation();
    R.Time+=Dt;
    R.Chime=FMath::Max(0.f,R.Chime-Dt);
    R.Farewell=FMath::Max(0.f,R.Farewell-Dt);
    R.Retry-=Dt;
    const auto Towards=[&](FVector Point){return (Point-Here).Rotation().Yaw;};
    if(Trade==EPerson::Rowan && Day.Busy()) Day.RowanFeet=Here;
    if(R.bHeld || R.bTalking || R.Farewell>0)
    {
        GetCharacterMovement()->StopMovementImmediately();
        // Once the basket is shared across the board neither participant can
        // swing it through the other's body. Look up without turning the hips.
        if((Trade==EPerson::Rowan || Trade==EPerson::Elsbet) &&
            Day.StageNow==EErrand::Offer && Day.Phase>.28f) return;
        Face(Towards(Visitor.GetActorLocation()),Dt);
        return;
    }
    if(Day.Watch!=R.Watch)
    {
        R.Watch=Day.Watch;
        R.Delay=1.f+FMath::Frac(Beat)*3;
        R.bVisited=false;
        if(!Day.Busy() || Trade!=EPerson::Rowan) Halt();
    }
    const bool Evening=R.Watch==EWatch::Evening;
    const bool Early=R.Watch==EWatch::Morning;
    const bool Late=R.Watch==EWatch::Night;
    const bool Rowan=Trade==EPerson::Rowan;
    if(Rowan && Day.Due()) Day.StartLift();
    const bool Delivery=Rowan && Day.Busy();
    // Start or resume from physical position. Never infer arrival from the clock.
    FVector Destination=R.Home;
    if(Delivery)
    {
        auto* Inn=Neighbour(GetWorld(),EPerson::Elsbet);
        if(!Inn) { Day.bBlocked=true; return; }
        const FVector BoardSide=Inn->Routine.Home+FRotator(0,Inn->HomeYaw,0).Vector()*103.;
        const bool Visiting=Inn->Routine.bHeld || Inn->Routine.bTalking || Inn->Routine.Farewell>0;
        if(Day.StageNow==EErrand::Lift)
        {
            Face(HomeYaw+180,Dt);
            Day.Phase+=Dt;
            if(Day.Phase>=2.35f)
            {
                Day.Change(EErrand::Carry);
                GetGameInstance()->GetSubsystem<UPristonAudio>()->At(EPristonCue::Basket,0,GetActorLocation(),870);
            }
            return;
        }
        if(Day.Receiving())
        {
            Face(Towards(Inn->GetActorLocation()),Dt);
            if(Visiting || FVector::Dist2D(Here,BoardSide)>28 ||
               FMath::Abs(FRotator::NormalizeAxis(Inn->GetActorRotation().Yaw-Inn->HomeYaw))>6) return;
            Day.Phase+=Dt;
            if(Day.StageNow==EErrand::Meet && Day.Phase>1.65f) Day.Change(EErrand::Offer);
            if(Day.StageNow==EErrand::Offer && Day.Phase>1.8f)
            {
                const int Before=Day.Transfers;
                Day.Transfer();
                if(Day.Transfers!=Before)
                    GetGameInstance()->GetSubsystem<UPristonAudio>()->At(EPristonCue::Basket,1,GetActorLocation(),980);
            }
            return;
        }
        if(Day.StageNow==EErrand::Settle)
        {
            Face(HomeYaw,Dt);
            Day.Phase+=Dt;
            if(Day.Phase>1.7f) Day.Change(EErrand::Stall);
            return;
        }
        if(Day.StageNow==EErrand::Carry) Destination=BoardSide;
        if(Day.StageNow==EErrand::Return && Day.Phase<1)
        {
            Day.Phase+=Dt;
            return;
        }
    }
    else
    {
        // Short shifts near the post. During precipitation use the sheltered
        // endpoint instead. Traders and the innkeeper stay within easy reach.
        R.Delay-=Dt;
        if(!Day.bStorm && !R.bVisited && (R.Delay<=0 || R.bMoving || R.bAway))
        {
            switch(Trade)
            {
            case EPerson::Mira:
                if(Early || Evening) Destination+=FVector(-76,Evening?-72:48,0);
                break;
            case EPerson::Aldren:
                if(!Late) Destination+=FRotator(0,HomeYaw+82,0).Vector()*118.;
                break;
            case EPerson::Matthias:
                if(Evening || Early) Destination+=FVector(46,136,0);
                break;
            case EPerson::Ulrich:
                if(Evening) Destination=FVector(3470,MarketRoutes::MillBridge-392,0);
                break;
            case EPerson::Tobin:
                if(Early || Evening) Destination+=FVector(0,99,0);
                break;
            default: break;
            }
        }
        if(R.bAway && R.Delay<=0 && !R.bMoving)
        {
            R.bVisited=true;
            Destination=R.Home;
        }
    }
    if(R.bMoving && !R.Goal.Equals(Destination,1)) Halt();
    if(FVector::Dist2D(Destination,Here)<7 || (R.bMoving && FVector::Dist2D(R.Path.Last(),Here)<7))
    {
        if(R.bMoving) Halt();
        R.Failures=0;
        if(Delivery)
        {
            Day.bBlocked=false;
            Day.Change(Day.StageNow==EErrand::Carry?EErrand::Meet:EErrand::Settle);
            return;
        }
        if(!Destination.Equals(R.Home,1))
        {
            if(!R.bAway) R.Delay=Trade==EPerson::Ulrich?14.f:6.5f;
            R.bAway=true;
        }
        else R.bAway=false;
        double Yaw=HomeYaw;
        if(Trade==EPerson::Mira && R.bAway)
            Yaw=Towards(Evening?MarketPlaces::Threshold(MarketPlaces::Inn):FVector::ZeroVector);
        if(Trade==EPerson::Ulrich && R.bAway) Yaw=-90;
        if(R.Chime>0) Yaw=Towards(Trade==EPerson::Matthias?MarketRoutes::Landing:FVector(3940,0,0));
        if(Trade==EPerson::Elsbet && Day.Receiving()) Yaw=HomeYaw;
        Face(Yaw,Dt);
        return;
    }
    if(R.Retry>0) return;
    auto Blocked=[&]()
    {
        Halt();
        ++R.Failures;
        R.Retry=FMath::Min(6.f,.6f*R.Failures);
        if(Delivery) Day.bBlocked=true;
        if(R.Failures>=4)
        {
            if(Delivery && Day.StageNow==EErrand::Carry)
            {
                // Keep the basket in his hands on a failed round.
                Day.Change(EErrand::Return);
                R.Failures=0;
            }
            else R.bVisited=true;
        }
    };
    if(!R.bMoving)
    {
        if(!WalkTo(Destination)) { Blocked(); return; }
        if(Delivery)
        {
            Day.bRouteProved=true;
            UE_LOG(LogTemp,Display,TEXT("Rowan route %d corners goal %s"),R.Path.Num(),*Destination.ToString());
        }
    }
    while(R.Step+1<R.Path.Num() && FVector::Dist2D(Here,R.Path[R.Step])<14) ++R.Step;
    const FVector Delta=R.Path[R.Step]-Here;
    const FVector Dir=Delta.GetSafeNormal2D();
    const double Yaw=Dir.Rotation().Yaw;
    Face(Yaw,Dt);
    if(FMath::Abs(FRotator::NormalizeAxis(Yaw-GetActorRotation().Yaw))>38) return;
    const FVector Ahead=Here+Dir*48;
    bool Yield=FVector::Dist(Ahead,Visitor.GetNavAgentLocation())<75;
    for(TActorIterator<ATownGuide> It(GetWorld());It && !Yield;++It)
    {
        if(*It==this || (Delivery && It->Role()==EPerson::Elsbet)) continue;
        if(FVector::Dist(Ahead,It->GetNavAgentLocation())<69 &&
           (!It->Routine.bMoving || int(Trade)>int(It->Role()))) Yield=true;
    }
    if(FVector::Dist2D(Here,R.Progress)>10)
    {
        R.Progress=Here;
        R.Stalled=0;
        R.Failures=0;
        if(Delivery && Day.StageNow==EErrand::Carry) Day.bBlocked=false;
    }
    if((R.Stalled+=Dt)>2.3f) { Blocked(); return; }
    if(Yield) { GetCharacterMovement()->StopMovementImmediately(); return; }
    auto* Move=GetCharacterMovement();
    Move->MaxWalkSpeed=FMath::Min(HoldingBasket()?102.:118.+SunwellCast::At(ResidentIndex).Tempo*14.,
        FMath::Max(26.,Delta.Size2D()*5.2));
    AddMovementInput(Dir,1.f,true);
}
