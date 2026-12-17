#include "ResidentDay.h"
#include "PristonClimate.h"

void UResidentDay::Change(EErrand Next)
{
    StageNow=Next;
    Phase=AwayTime=0;
    if(Next==EErrand::Stall)
    {
        RowanFeet.Reset();
        bBlocked=false;
        bRouteProved=false;
    }
    UE_LOG(LogTemp,Display,TEXT("Pear round day=%lld hour=%.3f stage=%d transfers=%d"),
        (long long)Today,Hour,int(Next),Transfers);
}

void UResidentDay::StartLift()
{
    if(!Due()) return;
    Attempt=Today;
    Change(EErrand::Lift);
}

void UResidentDay::Transfer()
{
    if(StageNow!=EErrand::Offer || Delivered>=Attempt) return;
    // The owner changes here alone. Animation, replay and spawning never grant fruit.
    Delivered=Attempt;
    BakeDay=FMath::Max(Attempt+1,Today+(Hour>=12?1:0));
    ++Transfers;
    Change(EErrand::Return);
}

void UResidentDay::Observe(const UPristonCalendar& Clock,bool bAway,float Dt)
{
    const double Alt=Clock.SolarAltitude();
    const int64 Day=Clock.SunwellDay();
    // Crossing the descending horizon, including N. A fresh late entry cannot
    // manufacture a visit. F blends the sun but never increments SunwellDay.
    if(Hour>=0 && Clock.Hour>12 && Alt<=.04 &&
        (Day>Today || (LastAltitude>.04 && Clock.Hour>=Hour) || Hour<12) && Attempt<Day)
        Pending=Day;
    Today=Day;
    Hour=Clock.Hour;
    LastAltitude=Alt;
    Watch=Hour<12 ? (Alt>.04 ? EWatch::Morning:EWatch::Night) :
        (Alt>.18 ? EWatch::Day : Hour<21.5 ? EWatch::Evening:EWatch::Night);
    bStorm=Clock.Rain>.13f || Clock.Snow>.13f;
    if(!bAway || !Busy()) return;
    AwayTime+=Dt;
    // A short excursion resumes on the street. Enough time out of sight
    // completes only an already validated, unobstructed round. No backlog.
    if(AwayTime<28 && Today==Attempt) return;
    if(bRouteProved && !bBlocked && StageNow>=EErrand::Carry && StageNow<=EErrand::Offer)
    {
        Change(EErrand::Offer);
        Transfer();
    }
    Change(EErrand::Stall);
}
