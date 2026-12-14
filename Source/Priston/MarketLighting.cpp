#include "MarketSquare.h"
#include "Facets.h"
#include "PristonClimate.h"
#include "Engine/GameInstance.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace MarketArt;

namespace
{
float Fade(float From, float To, float Value)
{
    return FMath::SmoothStep(From, To, Value);
}

float Flutter(float T)
{
    return .052f*FMath::Sin(T*7.7f+1.2f*FMath::Sin(T*2.4f)) +
        .028f*FMath::Sin(13.4f*T+1.9f)+.018f*FMath::Sin(21.2f*T);
}
}

void AMarketSquare::CaptureDaylight()
{
    // Reuse the movable lights in the saved level. The second atmosphere light
    // follows the opposite arc, so direction never snaps at sunrise or sunset.
    TActorIterator<ADirectionalLight> MainSun(GetWorld());
    TActorIterator<ASkyLight> Ambient(GetWorld());
    if (MainSun) Sun = MainSun->FindComponentByClass<UDirectionalLightComponent>();
    if (Ambient) Sky = Ambient->FindComponentByClass<USkyLightComponent>();
    // Capture the level's authored afternoon once, before applying a start-hour
    // override. Tint the cached sky through the cycle instead of recapturing
    // every frame or baking the brightness of the first night into the next day.
    if (Sky.IsValid())
    {
        Sky->RecaptureSky();
        USkyLightComponent::UpdateSkyCaptureContents(GetWorld());
    }
}

void AMarketSquare::StartLighting()
{
    auto* Moonlight = NewObject<UDirectionalLightComponent>(this,NAME_None,RF_Transient);
    Moonlight->SetMobility(EComponentMobility::Movable);
    Moonlight->SetAtmosphereSunLight(true);
    Moonlight->SetAtmosphereSunLightIndex(1);
    Moonlight->SetLightColor(Dye(0x7aabff));
    Moonlight->SetLightSourceAngle(2.f);
    Moonlight->SetDynamicShadowDistanceMovableLight(4500);
    Moonlight->SetIntensity(0.f);
    Moonlight->RegisterComponent();
    Moon = Moonlight;

    auto* Airlight = NewObject<UExponentialHeightFogComponent>(this,NAME_None,RF_Transient);
    Airlight->SetupAttachment(GetRootComponent());
    Airlight->SetMobility(EComponentMobility::Movable);
    Airlight->SetStartDistance(1920);
    Airlight->SetFogDensity(.024f);
    Airlight->SetFogHeightFalloff(.05f);
    Airlight->RegisterComponent();
    Haze=Airlight;

    auto* Halo = NewObject<UPostProcessComponent>(this,NAME_None,RF_Transient);
    Halo->SetupAttachment(GetRootComponent());
    Halo->bUnbound = true;
    Halo->Settings.bOverride_BloomIntensity = true;
    Halo->Settings.BloomIntensity = 1.7f;
    Halo->BlendWeight = 0;
    Halo->RegisterComponent();
    Bloom = Halo;

    for (FMarketLight& Site : Lights)
    {
        auto* Point = NewObject<UPointLightComponent>(this,NAME_None,RF_Transient);
        Point->SetupAttachment(GetRootComponent());
        Point->SetMobility(EComponentMobility::Movable);
        Point->SetRelativeLocation(Site.Location);
        Point->SetCastShadows(false);
        Point->SetUseInverseSquaredFalloff(false);
        Point->SetLightFalloffExponent(3.f);
        Point->SetAttenuationRadius(Site.Reach);
        Point->SetSpecularScale(.18f);
        Point->SetLightColor(Site.Color);
        Point->SetIntensity(0.f);
        Point->RegisterComponent();
        Site.Component = Point;
    }

    auto* ClimateSystem = GetGameInstance()->GetSubsystem<UPristonClimate>();
    ClimateSystem->StartOnce(StartingHour,CycleMinutes,bAutomaticShowers);
    Calendar = ClimateSystem->GetCalendar();
    AdvanceLighting(0);
    UE_LOG(LogTemp,Display,TEXT("Sunwell lighting hour=%.2f cycle=%.1f min fixtures=%d sun=%d sky=%d"),
        LocalHour,CycleMinutes,Lights.Num(),int(Sun.IsValid()),int(Sky.IsValid()));
}

void AMarketSquare::AdvanceLighting(float Dt)
{
    LocalHour = Calendar->Hour;
    const float Overcast = Calendar->Cloud;
    const float Winter = Calendar->Weights.A;
    const float Harvest = Calendar->Weights.B;
    AdvanceWeather(Dt);
    JetInterval+=Dt;
    if (JetInterval>=1.f/45.f)
    {
        UpdateDials();
        UpdateJets();
        UpdateBunting();
        JetInterval=FMath::Fmod(JetInterval,1.f/45.f);
    }
    const float Altitude = Calendar->SolarAltitude();
    const float Arc = Calendar->SolarArc();
    const float Day = Fade(-.14f,.44f,Altitude);
    const float Dusk = 1-Fade(-.06f,.4f,Altitude);
    const float Azimuth = 8.f + 15.f*(LocalHour-12.);
    if (Sun.IsValid())
    {
        Sun->SetWorldRotation(FRotator(-Arc*Altitude,Azimuth,0));
        Sun->SetIntensity(85000 * (1-.91f*Overcast) * (1-.23f*Winter) * Fade(-.02f,.38f,Altitude));
        const C Noon = FMath::Lerp(FMath::Lerp(Dye(0xffeed7),Dye(0xffd4a1),Harvest),Dye(0xfff3e7),Winter);
        Sun->SetLightColor(FMath::Lerp(FMath::Lerp(Dye(0xffa359),Noon,Fade(.03f,.68f,Altitude)),Dye(0xa2c0dc),Overcast));
    }
    if (Moon.IsValid())
    {
        Moon->SetWorldRotation(FRotator(58*Altitude,Azimuth+180,0));
        Moon->SetIntensity(12300*(1-.61f*Overcast)*(1-Fade(-.32f,.08f,Altitude)));
    }
    if (Sky.IsValid())
    {
        // When the sun drops behind the roofs the whole plaza is in shadow.
        // Fill that interval with peach evening light or a pale lavender dawn.
        const float Twilight = Fade(-.16f,.14f,Altitude)*(1-Fade(.22f,.55f,Altitude));
        const bool Morning = LocalHour < 12;
        const C Horizon = Morning ? Dye(0xebdcff) : Dye(0xffbb90);
        const C Ambient = FMath::Lerp(Dye(0x98baff),FMath::Lerp(C::White,Dye(0xc0d6ff),Winter),Day);
        Sky->SetIntensity(FMath::Lerp(.94f,1.56f,Day) + Overcast*Day*.37f + Twilight*(Morning ? 1.1f : 2.1f));
        Sky->SetLightColor(FMath::Lerp(FMath::Lerp(Ambient,Horizon,Twilight),Dye(0xb5cae2),Overcast));
    }
    if (Haze.IsValid())
    {
        const float Sunset=Fade(-.18f,.08f,Altitude)*(1-Fade(.14f,.45f,Altitude));
        const C Airlight=FMath::Lerp(C(114,240,530),C(5810,7230,8250),Day);
        Haze->SetFogInscatteringColor(FMath::Lerp(FMath::Lerp(Airlight,C(6230,2430,1270),Sunset),
            FMath::Lerp(C(82,139,230),C(3110,4200,5600),Day),Overcast));
        Haze->SetFogDensity(.029f+Overcast*(.062f+.034f*Winter));
        Haze->SetStartDistance(1920-1180*Overcast);
    }
    const float Lit=FMath::Max(Dusk,Overcast*(.33f+.25f*Winter));
    if (Bloom.IsValid()) Bloom->BlendWeight = Lit;

    // Fixed exposure in the market. Radiance multiplies the linear vertex tint.
    const float Supper = 1-Fade(.07f,.37f,Altitude);
    const float Evening = 1-Fade(-.07f,.19f,Altitude);
    const float Late = 1-Fade(-.22f,.08f,Altitude);
    auto Illuminate = [this](EMarketGlow Group, C Color)
    {
        Glow[int32(Group)]->SetVectorParameterValue(TEXT("Radiance"),Color);
    };
    Illuminate(EMarketGlow::Supper,C(360000,49000,7000)*Supper);
    Illuminate(EMarketGlow::Evening,C(520000,82000,16000)*Evening);
    Illuminate(EMarketGlow::Late,C(250000,23000,3500)*Late);
    Illuminate(EMarketGlow::Lantern,C(290000,102000,17500)*Lit);
    Illuminate(EMarketGlow::Fountain,C(72000,122000,165000)*Lit);
    Illuminate(EMarketGlow::Fire,C(216000,83000,32600)*Lit);

    FireTime += Dt;
    for (const FMarketLight& Site : Lights)
    {
        if (!Site.Component.IsValid()) continue;
        const float Fuel=Site.Group==EMarketGlow::Fire ? 1.f : Site.Group==EMarketGlow::Lantern ? .24f : 0.f;
        const float Flicker=Fuel*Flutter(FireTime+Site.Location.Y*.043f+Site.Location.X*.012f);
        const float FadeIn=Site.Group==EMarketGlow::Interior ? 1.f : Lit;
        Site.Component->SetIntensity(Site.Brightness*FadeIn*(1+Flicker));
    }
    FireInterval += Dt;
    if (Lit > .001f && FireInterval >= 1.f/30.f)
    {
        UpdateFires(FMath::Min(1.f,Lit*3));
        FireInterval = FMath::Fmod(FireInterval,1.f/30.f);
    }
    if (Flames) Flames->SetVisibility(Lit > .001f);
}

void AMarketSquare::UpdateFires(float Strength)
{
    // One small, fixed-topology mesh for all the fires. Each tongue bends as
    // it rises. Sparks drift upwards from the coals, shrinking to a point.
    FFacets Fire;
    for (const FMarketLight& Site : Lights)
    {
        if (Site.Group != EMarketGlow::Fire) continue;
        const V Base = Site.Location - V(0,0,38);
        const float Time=FireTime+Site.Location.Y*.043f+Site.Location.X*.012f;
        Fire.Ring(Base,17,15,4,12,Dye(0xff5319));
        for (int J=0;J<8;++J)
        {
            const float Phase=Time+J*1.73f;
            const V Origin=Base+V(J ? 10 : 0,0,1).RotateAngleAxis(360*J/7.,V::UpVector);
            const double Height=(J ? 37+9*(J%4) : 86)*Strength*(1+Flutter(Phase)*2.1);
            const double Width=J ? 7.2 : 13.1;
            const int Start=Fire.Points.Num();
            for (int L=0;L<=7;++L)
            {
                double T=L/7.;
                const V Sway(9*FMath::Sin(Phase*6-5*T),6*FMath::Sin(Phase*8.1-5*T),0);
                const V P=Origin+(V(16,6,0)*Wind+Sway)*T*T+V(0,0,Height*T);
                const double R=Width*(.83+.36*FMath::Sin(4.8*T))*(1-T*T*.99);
                const C Ember=FMath::Lerp(Dye(0xffdc68),Dye(0xff3c09),float(T));
                for(int K=0;K<7;++K)
                {
                    const V N=V::ForwardVector.RotateAngleAxis(K*360./7,V::UpVector);
                    Fire.Vertex(P+N*R,N,Ember*float(1-.78*T*T));
                    if (!L) continue;
                    const int A=Start+7*L+K,B=Start+7*L+(K+1)%7;
                    Fire.Indices.Append({A-7,B,A,B-7,B,A-7});
                }
            }
            const double Age=FMath::Frac(FireTime*(.62+.066*J)+J*.371);
            const V Drift=(V(39,18,0)*Wind+V(13*FMath::Cos(Phase*4),10*FMath::Sin(Phase*3),132))*Age;
            Fire.Gem(Origin+Drift,V(1.25,1.25,3.2)*(1-Age),Dye(0xffad37),4);
        }
    }
    if (!Flames)
    {
        Flames = NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
        Flames->SetupAttachment(GetRootComponent());
        Flames->SetMobility(EComponentMobility::Movable);
        Fire.Upload(Flames,Glow[int32(EMarketGlow::Fire)],false);
        Flames->RegisterComponent();
    }
    else
        Flames->UpdateMeshSection_LinearColor(0,Fire.Points,Fire.Normals,{},Fire.Colors,{},false);
}

void AMarketSquare::AddDial(FTransform Origin)
{
    Dials.Add(Origin);
}

void AMarketSquare::UpdateDials()
{
    if (Dials.IsEmpty()) return;
    FFacets Motion;
    for (const auto& Dial : Dials)
    {
        Motion.Frame=Dial;
        for (bool bMinute : {false,true})
        {
            const V Center(bMinute ? -17 : -12,0,0);
            const V Axis=V::UpVector.RotateAngleAxis(-LocalHour*(bMinute ? 360. : 30.),V::ForwardVector);
            const C Enamel=Dye(bMinute ? 0xffedc4 : 0xffb843);
            const V Tip=Center+Axis*(bMinute ? 105 : 72);
            Motion.Beam(Center-Axis*17,Tip,bMinute ? 5 : 9,Enamel);
            Motion.Gem(Tip-Axis*10,V(5,8,8),Enamel,6);
        }
        Motion.Gem(V(-21,0,0),V(8,12,12),Dye(0xeeb053),8);
    }
    if (!Hands)
    {
        Hands=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Hands->SetupAttachment(GetRootComponent());
        Hands->SetMobility(EComponentMobility::Movable);
        auto* Gilt=UMaterialInstanceDynamic::Create(Paint,this);
        Gilt->SetVectorParameterValue(TEXT("Radiance"),C(8400,5500,1800));
        Motion.Upload(Hands,Gilt,false);
        Hands->RegisterComponent();
    }
    else Hands->UpdateMeshSection_LinearColor(0,Motion.Points,Motion.Normals,{},Motion.Colors,{},false);
}
