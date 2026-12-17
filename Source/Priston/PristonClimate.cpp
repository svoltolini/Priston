#include "PristonClimate.h"
#include "ResidentDay.h"
#include "Windbell.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
constexpr TCHAR ClimateSlot[] = TEXT("PristonSeasons1");
constexpr float WinterBase = .48f;
// Snow depth follows the game clock even when R previews the flakes quickly.
constexpr float PowderPerMinute = (1.f-WinterBase)/36.f;
constexpr float SettlingPerMinute = (1.f-WinterBase)/156.f;
FLinearColor SeasonColor(EPristonSeason Season)
{
    FLinearColor Color(0,0,0,0);
    Color.Component(int32(Season)) = 1;
    return Color;
}
}

void UPristonCalendar::Start(float InitialHour, int32 Seed, EPristonSeason InitialSeason, bool bStorm)
{
    Midnights=0;
    Day = 2*int32(InitialSeason);
    Hour = FMath::Fmod(FMath::Clamp(InitialHour,0.f,24.f),24.f);
    Forecast.Initialize(Seed);
    Weights = Previous = SeasonColor(InitialSeason);
    Schedule(bStorm);
    if (bStorm)
    {
        Cloud = Strength = 1;
        Snow = Weights.A;
        Rain = Wet = 1-Snow;
    }
    Cover = Weights.A*(bStorm ? 1.f : WinterBase);
}

void UPristonCalendar::Schedule(bool bStorm)
{
    bPrecipitating = bStorm;
    // Long fair intervals prevent two storms back to back. Summer is driest.
    Remaining = bStorm ? Forecast.FRandRange(36.f,78.f) :
        Forecast.FRandRange(300.f,720.f)*(Season()==EPristonSeason::Summer ? 1.32f : 1.f);
    Strength = bStorm ? Forecast.FRandRange(.68f,1.f) : 0.f;
    bQuickWeather = false;
}

void UPristonCalendar::ToggleShower()
{
    Schedule(!bPrecipitating);
    if (bPrecipitating) Strength = 1;
    bQuickWeather = true;
}

void UPristonCalendar::BeginSeason(bool bPreview)
{
    Previous = Weights;
    Transition = 0;
    bQuickSeason = bPreview;
    // Let precipitation taper out at a seasonal boundary before the next system.
    Schedule(false);
}

void UPristonCalendar::NextSeason()
{
    Day = (Day/2*2+2)%8;
    BeginSeason(true);
    bQuickWeather = true;
}

float UPristonCalendar::FreshSnow() const
{
    return FMath::SmoothStep(WinterBase,.91f,Cover);
}

float UPristonCalendar::SolarAltitude() const
{
    const double Cosine = FMath::Cos((Hour-12.)*UE_DOUBLE_PI/12.);
    // Lengthen summer evenings, shorten winter days, preserve midnight.
    return float(Cosine + Tilt()*(1.-Cosine*Cosine));
}

void UPristonCalendar::ApplyToMaterial(UMaterialInstanceDynamic* Material, bool bSky) const
{
    if (!Material) return;
    const float Alt = SolarAltitude();
    const float Daylight = FMath::SmoothStep(-.14f,.44f,Alt);
    const float Gold = FMath::SmoothStep(-.19f,.085f,Alt)*(1-FMath::SmoothStep(.18f,.52f,Alt));
    Material->SetVectorParameterValue(TEXT("Season"),FLinearColor(Weights.R,Weights.B,Weights.A));
    Material->SetVectorParameterValue(TEXT("WinterState"),FLinearColor(Snow,Cover,Cloud));
    Material->SetVectorParameterValue(TEXT("Weather"),FLinearColor(Rain,Wet,Wind));
    Material->SetVectorParameterValue(TEXT("LightState"),FLinearColor(Daylight,Gold,Alt));
    if (bSky)
    {
        const float Azimuth=FMath::DegreesToRadians(188.f+15.f*(Hour-12));
        Material->SetVectorParameterValue(TEXT("Bearing"),
            FLinearColor(FMath::Cos(Azimuth),FMath::Sin(Azimuth),FMath::DegreesToRadians(SolarArc())));
    }
}

void UPristonCalendar::NextLight()
{
    if (PreviewLeft>0) return;
    const double Shift = FMath::Asin(double(Tilt()))*12./UE_DOUBLE_PI;
    for (double Target : {6.75-Shift,12.,17.25+Shift,22.,30.75-Shift})
    {
        if (Target<=Hour+.1) continue;
        PreviewHours = Target-Hour;
        PreviewLeft = 3;
        break;
    }
}

void UPristonCalendar::Advance(float Dt, float CycleMinutes, bool bAutomatic)
{
    if (Dt<=0) return;
    const float Minutes = Dt*24.f/FMath::Max(.5f,CycleMinutes);
    if (PreviewLeft>0)
    {
        const float Next = FMath::Max(0.f,PreviewLeft-Dt);
        Hour += PreviewHours*(FMath::SmoothStep(0.f,3.f,PreviewLeft)-FMath::SmoothStep(0.f,3.f,Next));
        PreviewLeft = Next;
    }
    else Hour += Minutes/60.;
    while (Hour>=24.)
    {
        Hour-=24.;
        ++Midnights;
        Day=(Day+1)%8;
        if (Day%2==0) BeginSeason(false);
    }
    Transition = FMath::Min(1.f,Transition + (bQuickSeason ? Dt/3.f : Minutes/60.f));
    Weights = FMath::Lerp(Previous,SeasonColor(Season()),FMath::SmoothStep(0.f,1.f,Transition));

    if (bAutomatic)
    {
        Remaining -= Minutes;
        if (Remaining<=0) Schedule(!bPrecipitating);
    }
    // Clouds gather before the first drops. R shortens only the preview fades.
    const float Front = !bPrecipitating && bAutomatic ? 1-FMath::SmoothStep(0.f,22.f,Remaining) : 0.f;
    const float CloudGoal = bPrecipitating ? .68f+.32f*Strength : .75f*Front;
    Cloud = FMath::FInterpConstantTo(Cloud,CloudGoal,bQuickWeather ? Dt : Minutes,bQuickWeather ? .39f : .048f);
    const bool bCold = Season()==EPristonSeason::Winter;
    const float RateOfFall = bQuickWeather ? .36f : .105f;
    const float Step = bQuickWeather ? Dt : Minutes;
    const float LastSnow = Snow;
    Snow = FMath::FInterpConstantTo(Snow,bCold ? Strength : 0.f,Step,RateOfFall);
    Rain = FMath::FInterpConstantTo(Rain,bCold ? 0.f : Strength,Step,RateOfFall);
    const float OldCover = Cover;
    const float Base = WinterBase*Weights.A;
    if (bCold)
    {
        // Integrate the actual flurry, so brief spells leave less behind.
        // The last few flakes ease the change from building up to settling.
        const float Fall = .5f*(LastSnow+Snow);
        const float Change = bPrecipitating ? Fall*PowderPerMinute : -(1.f-Fall)*SettlingPerMinute;
        Cover = FMath::Clamp(Cover + Change*Minutes,Base,1.f);
    }
    else
    {
        // A deliberate F preview follows the seasonal blend. Natural spring
        // thaw takes longer, with rainfall washing away the last patches.
        const bool bPreview = bQuickSeason && Transition<1.f;
        Cover = FMath::FInterpConstantTo(Cover,Base,bPreview ? Dt : Minutes,
            bPreview ? .48f : .009f+.035f*Rain);
    }
    const float Melt = !bCold && Cover<OldCover ? .66f : 0.f;
    const float Damp = FMath::Max(Rain,Melt);
    Wet = FMath::FInterpConstantTo(Wet,Damp,Dt,Damp>Wet ? .32f : .052f);
    WindPhase = FMath::Fmod(WindPhase+Dt,200.f*UE_PI);
    Wind = (.46f+.63f*Cloud+.2f*Rain+.12f*Weights.B)*
        (.92f+.23f*FMath::Sin(.84f*WindPhase)+.12f*FMath::Sin(1.71f*WindPhase));
}

void UPristonClimate::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Calendar = NewObject<UPristonCalendar>(this);
    FWorldDelegates::OnWorldPreActorTick.AddUObject(this,&UPristonClimate::BeforeActors);
}

void UPristonClimate::StartOnce(float Hour, float Minutes, bool bAutomatic)
{
    if (bStarted) return;
    bStarted = true;
    bShowers = bAutomatic;
    DayMinutes = Minutes;
    bPersistent = GetWorld() && GetWorld()->WorldType==EWorldType::Game;
    EPristonSeason StartSeason = EPristonSeason::Spring;
    bool bStorm = false;
    int32 Seed = int32(FPlatformTime::Cycles());
#if !UE_BUILD_SHIPPING
    const TCHAR* Args = FCommandLine::Get();
    const bool bTour = FParse::Param(Args,TEXT("PristonTour"));
    const bool bSnow = FParse::Param(Args,TEXT("MarketSnow"));
    bStorm = bSnow || FParse::Param(Args,TEXT("MarketRain"));
    FString Name;
    if (FParse::Value(Args,TEXT("MarketSeason="),Name))
    {
        bPersistent=false;
        if (Name.Equals(TEXT("Summer"),ESearchCase::IgnoreCase)) StartSeason=EPristonSeason::Summer;
        if (Name.Equals(TEXT("Autumn"),ESearchCase::IgnoreCase)) StartSeason=EPristonSeason::Autumn;
        if (Name.Equals(TEXT("Winter"),ESearchCase::IgnoreCase)) StartSeason=EPristonSeason::Winter;
    }
    if (bSnow) StartSeason=EPristonSeason::Winter;
    float Override;
    if (FParse::Value(Args,TEXT("MarketHour="),Override) && FMath::IsFinite(Override))
    {
        Hour=Override;
        bPersistent=false;
    }
    if (FParse::Value(Args,TEXT("ClimateSeed="),Seed) || bStorm || bTour) bPersistent=false;
    if (bTour) { bShowers=false; Seed=8271; }
#endif
    if (bPersistent && UGameplayStatics::DoesSaveGameExist(ClimateSlot,0))
    {
        if (auto* Saved=Cast<UPristonCalendar>(UGameplayStatics::LoadGameFromSlot(ClimateSlot,0)))
        {
            Calendar=Saved;
            return;
        }
    }
    Calendar->Start(Hour,Seed,StartSeason,bStorm);
}

void UPristonClimate::BeforeActors(UWorld* World, ELevelTick TickType, float Dt)
{
    if (World!=GetGameInstance()->GetWorld() || !World->HasBegunPlay() ||
        TickType==LEVELTICK_PauseTick || TickType==LEVELTICK_ViewportsOnly || Dt<=0) return;
    StartOnce(15.f,60.f,true);
    Calendar->Advance(Dt,DayMinutes,bShowers);
    GetGameInstance()->GetSubsystem<UResidentDay>()->Observe(*Calendar,Windbell::InVale(World),Dt);
    SinceSave+=Dt;
    if (SinceSave>=60) Save();
}

void UPristonClimate::Save()
{
    SinceSave=0;
    if (bPersistent && !UGameplayStatics::SaveGameToSlot(Calendar,ClimateSlot,0))
        UE_LOG(LogTemp,Warning,TEXT("Could not save the Priston calendar"));
}

void UPristonClimate::Deinitialize()
{
    FWorldDelegates::OnWorldPreActorTick.RemoveAll(this);
    if (bStarted) Save();
    Super::Deinitialize();
}
