#include "MarketSquare.h"
#include "PristonRoofs.h"
#include "PristonEffects.h"
#include "MarketPlay.h"
#include "PristonClimate.h"
#include "PristonAudio.h"
#include "SunwellSound.h"
#include "TownFigure.h"
#include "EngineUtils.h"
#include "Mage.h"
#include "Windbell.h"
#include "Waylight.h"
#include "MarketPlaces.h"
#include "MarketRoutes.h"
#include "MarketShore.h"
#include "Engine/GameInstance.h"
#include "ProceduralMeshComponent.h"
#include "Camera/PlayerCameraManager.h"

#if !UE_BUILD_SHIPPING
double AMarketSquare::StreamSeconds() const
{
    return GetGameInstance()->GetSubsystem<UPristonAudio>()->Seconds();
}
#endif

void AMarketSquare::StartAmbience()
{
    auto& Audio=*GetGameInstance()->GetSubsystem<UPristonAudio>();
    LastChime=FMath::FloorToInt(Calendar->Hour);
    SoundHead=GetGameInstance()->GetSubsystem<UWindbellHunt>()->Sounds.Written;
    if(GetWorld()->AllowAudioPlayback()) Audio.Attach(*this,Seed+FMath::FloorToInt(Calendar->Hour*3600),AmbienceVolume);
    MixAmbience();
    if(Audio.TravelPending)
    {
        Audio.TravelPending=false;
        Audio.Effect(EPristonCue::Travel,bVale);
    }
}

void AMarketSquare::MixAmbience()
{
    using C=EPristonCue;
#if !UE_BUILD_SHIPPING
    if(MixProof) CheckMix();
#endif
    auto& Audio=*GetGameInstance()->GetSubsystem<UPristonAudio>();
    // The clock is authoritative even with -NoSound, no device or a silent scene.
    const int Hour=FMath::FloorToInt(Calendar->Hour);
    if(!bVale && LastChime!=INDEX_NONE && Hour!=LastChime && Hour>=7 && Hour<=21 && WeatherTime-ChimeTime>38.f)
    {
        ChimeTime=WeatherTime;
        for(TActorIterator<ATownGuide> It(GetWorld());It;++It)
        {
            It->Chime();
#if !UE_BUILD_SHIPPING
            if(It->Routine.Chime>0 && FParse::Param(FCommandLine::Get(),TEXT("AudioTrace")))
                UE_LOG(LogTemp,Display,TEXT("MIX_REACTION hour=%d role=%d remaining=%.2f game=%llu"),
                    Hour,int(It->Role()),It->Routine.Chime,(unsigned long long)GFrameCounter);
#endif
        }
        Audio.Effect(C::Bell);
    }
    LastChime=Hour;
    const auto* PC=GetWorld()->GetFirstPlayerController();
    const auto* Local=Cast<AMarketController>(PC);
    const auto* Player=PC?Cast<ATraveler>(PC->GetPawn()):nullptr;
    const FVector Place=Player?Player->GetActorLocation():FVector::ZeroVector;
    const FVector P=GetActorTransform().InverseTransformPosition(Place);
    const float Yaw=PC && PC->PlayerCameraManager && GetWorld()->GetTimeSeconds()>.1f?
        PC->PlayerCameraManager->GetCameraRotation().Yaw:Player?Player->Heading():0;
    const auto& Hunt=*GetGameInstance()->GetSubsystem<UWindbellHunt>();
    auto Mix=bVale?FSunwellMix::Vale(P,Yaw,*Calendar,RainVolume,TwilightLights.Fire,Hunt.Danger,
        Player?Player->GetVelocity().Size2D():0):
        FSunwellMix::At(P,Yaw,*Calendar,RainVolume,TwilightLights.Fire,ActiveRoom,InsidePottery(Place) || PristonRoofs::Covered(P,false));
    Mix.Speaking=Local && Local->ReadingAloud() && Audio.VoiceLevel()>0;
    Mix.Pack=bVale && Hunt.Alert!=INDEX_NONE;
    float Music=bMusicEnabled?MusicVolume:0.f;
    if(Local && Local->ClassesOpen()) Music*=.62f;
    if(!bVale && (MarketPortal::InCourt(P) || FVector::Dist2D(P,CivicSquare::University.Landing())<1100 ||
        ActiveRoom==MarketPlaces::Library)) Music*=.51f;
    Mix.SetMusicLevel(Music);
    Audio.Update(Mix,Place,Yaw);
    if(bVale)
    {
        Hunt.Sounds.Read(SoundHead,Place,Yaw,[&](FPristonEvent E,int Actor){ Audio.Send(E,Actor); });
        const float Health=float(Hunt.HP)/Windbell::Life(Hunt.Level);
        if(Health>.42f) LowHealth=false;
        if(Health<.22f && !LowHealth) { Audio.Effect(C::Low); LowHealth=true; }
        const float Range=FVector::Dist2D(P,Windbell::Bell);
        if(Range>2450) OutsideBell=true;
        if(Range<1600 && OutsideBell) { Audio.At(C::East,0,Windbell::Bell,3500); OutsideBell=false; }
    }
    else
    {
        if(MillWheel && MillWheel->IsVisible() && !ActiveRoom)
        {
            // Twenty-four boards spaced at 15 degrees. The sound team
            // uses the same 50 ms output lead at the trout landing.
            const int Paddle=FMath::FloorToInt(((WeatherTime+.05)*MarketRoutes::WheelDegrees+
                PristonEffects::PaddleAngle())/15.);
            if(Paddle!=LastPaddle && LastPaddle>=0) Audio.At(C::Wheel,Paddle%24,MarketRoutes::WheelHub,1680,Paddle%2?.34f:Paddle%24?.62f:1.f);
            LastPaddle=Paddle;
        }
        else LastPaddle=-1;
        const int Direction=DoorTravel>LastDoor?1:DoorTravel<LastDoor?-1:0;
        const FVector Gate(MarketRoutes::GateX,0,0);
        if(Direction && DoorDirection!=Direction) Audio.At(C::GateStart,Direction>0,Gate,1540);
        if(Direction && (DoorTravel==1 || DoorTravel==0)) Audio.At(C::GateStop,Direction>0,Gate,1540);
        DoorDirection=Direction;
        LastDoor=DoorTravel;
        const bool Seal=SealProgress()>.08f;
        if(Seal!=SealRinging) Audio.At(C::Seal,Seal,MarketPortal::Base,1200);
        SealRinging=Seal;
    }
    const float Stamina=GetGameInstance()->GetSubsystem<UWaylightSession>()->Stamina();
    if(Stamina>31) Exhausted=false;
    if(Stamina<=0 && !Exhausted) { Audio.Effect(C::Tired); Exhausted=true; }
}

EFooting PristonFloor(FVector P,bool Vale,int Room,bool Roof,float Snow)
{
    using F=EFooting;
    if(Room) return Room==MarketPlaces::Inn?F::Wood:F::Hall;
    if(Roof) return Vale?F::Trail:F::Wood;
    if(Snow>.52f) return F::Snow;
    if(Vale)
    {
        for(int Y:{-9600,0,9800})
            if(FMath::Abs(P.Y-Y)<(Y?240:348) && FMath::Abs(P.X-Windbell::Brook(Y))<=720) return F::Wood;
        if(FMath::Abs(P.X-Windbell::Brook(P.Y))<895) return F::Bank;
        return Windbell::OnTrack(P)?F::Trail:F::Grass;
    }
    for(const auto& B:MarketShore::Banks)
        if(B.Jetty && FMath::Abs(P.X-B.Jetty)<256 && P.Y>=B.Shore && P.Y<B.Shore+1470) return F::Wood;
    if(FMath::Abs(P.X-2450)<460 || P.Size2D()<750 || MarketPortal::InCourt(P)) return F::Stone;
    return MarketRoutes::Verge(P.X,P.Y)>0?F::Grass:F::Stone;
}

void UPristonAudio::Contact(const ATraveler& Player,const UMageMesh& Body,uint32 Previous)
{
    const auto* PC=Cast<AMarketController>(Player.GetController());
    if(!PC || PC->ClassesOpen()) return;
    const FVector P=Player.GetActorLocation();
    const bool Vale=Windbell::InVale(Player.GetWorld());
    const auto* Hunt=GetGameInstance()->GetSubsystem<UWindbellHunt>();
#if !UE_BUILD_SHIPPING
    if(Trace) UE_LOG(LogTemp,Display,TEXT("MIX_CONTACT vale=%d dressed=%d muted=%d look=%d previous=%u serial=%u last_side=%d speed=%.2f game=%llu"),
        int(Vale),int(Body.IsDressed()),int(Vale && !Hunt->Footsteps),Body.CurrentLook(),
        Previous,Body.Footfalls,Body.ContactSide,Player.GetVelocity().Size2D(),(unsigned long long)GFrameCounter);
#endif
    if(Vale && !Hunt->Footsteps) return;
    const auto* Season=GetGameInstance()->GetSubsystem<UPristonClimate>()->GetCalendar();
    const auto* Bag=GetGameInstance()->GetSubsystem<UWaylightSession>();
    const FVector Shop=P-AMarketSquare::PotteryOrigin();
    const bool Roof=PristonRoofs::Covered(P,Vale) ||
        (!Vale && FMath::Abs(Shop.X)<476 && Shop.Y>-642 && Shop.Y<348);
    const auto Ground=PristonFloor(P,Vale,PC->Hall(),Roof,Season->Cover);
    for(uint32 I=FMath::Min(Body.Footfalls-Previous,2u);I>0;--I)
    {
        const int Side=Body.ContactSide^int(I-1);
        Send({EPristonCue::Step,Body.CurrentLook(),Side?.16f:-.16f,FMath::Sqrt(Body.ContactStrength),Side,Ground,
            Roof || PC->Hall()?0.f:FMath::Max(Ground==EFooting::Bank?.46f:0.f,Season->Wet),Bag->Equipped(ETradeItem::Boots)},
            int(Body.Footfalls-I+1));
    }
}
