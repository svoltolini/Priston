#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SunwellCast.h"
#include "ResidentDay.generated.h"

class UPristonCalendar;
enum class EWatch : uint8 { Morning, Day, Evening, Night };
enum class EErrand : uint8 { Stall, Lift, Carry, Meet, Offer, Return, Settle };

// Session memory, never part of the climate save and never holding a level object.
UCLASS()
class PRISTON_API UResidentDay : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    void Observe(const UPristonCalendar& Clock,bool bAway,float Dt);
    void StartLift();
    void Transfer();
    void Change(EErrand Stage);
    bool Pie() const { return BakeDay==Today && Watch==EWatch::Morning; }
    bool AtInn() const { return Delivered>=0 && (Delivered==Today || (Delivered+1==Today && Watch==EWatch::Night && Hour<12)); }
    bool Due() const { return Pending==Today && Pending>Attempt && StageNow==EErrand::Stall; }
    bool Busy() const { return StageNow!=EErrand::Stall; }
    bool Receiving() const { return StageNow==EErrand::Offer || StageNow==EErrand::Meet; }
    EWatch Watch=EWatch::Day;
    EErrand StageNow=EErrand::Stall;
    int64 Today=0,Attempt=-1,Pending=-1,Delivered=-1,BakeDay=-1;
    double Hour=-1, LastAltitude=0;
    float Phase=0, AwayTime=0;
    int32 Transfers=0;
    bool bStorm=false,bRouteProved=false,bBlocked=false;
    TOptional<FVector> RowanFeet;
    TSet<SunwellCast::ERole> Met;
};

// Only one owner of locomotion. Presentation consumes actual distance and turn.
struct FResidentRoutine
{
    FVector Home{},Goal{},Last{},Progress{};
    double Facing=0,Speed=0,Stride=0,FootTurn=0;
    float Delay=0,Retry=0,Stalled=0,Time=0,Farewell=0,Attention=0,Chime=0;
    int32 Failures=0,Step=0;
    bool bMoving=false,bAway=false,bWaiting=false,bHeld=false,bTalking=false,bVisited=false;
    TArray<FVector> Path;
    EWatch Watch=EWatch::Day;
};
