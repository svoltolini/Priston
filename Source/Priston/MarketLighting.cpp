#include "MarketSquare.h"
#include "Facets.h"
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
    return .09f*FMath::Sin(8.1f*T) + .05f*FMath::Sin(12.4f*T+1.9f) + .035f*FMath::Sin(23.f*T);
}
}

void AMarketSquare::StartLighting()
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
    if (Sky.IsValid()) USkyLightComponent::UpdateSkyCaptureContents(GetWorld());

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

    LocalHour = StartingHour;
#if !UE_BUILD_SHIPPING
    float OverrideHour;
    if (FParse::Param(FCommandLine::Get(),TEXT("MarketCycle")))
    {
        LocalHour = 15;
        CycleMinutes = 24;
    }
    else if (FParse::Value(FCommandLine::Get(),TEXT("MarketHour="),OverrideHour) && FMath::IsFinite(OverrideHour))
        LocalHour = FMath::Clamp(OverrideHour,0.f,24.f);
#endif
    AdvanceLighting(0);
    UE_LOG(LogTemp,Display,TEXT("Sunwell lighting hour=%.2f cycle=%.1f min fixtures=%d sun=%d sky=%d"),
        LocalHour,CycleMinutes,Lights.Num(),int(Sun.IsValid()),int(Sky.IsValid()));
}

void AMarketSquare::PreviewNextLight()
{
    if (PreviewSpan > 0) return;
    PreviewStart = LocalHour;
    PreviewElapsed = 0;
    for (double Target : {6.75,12.,17.25,22.,30.75})
    {
        if (Target > LocalHour + .1)
        {
            PreviewSpan = Target - LocalHour;
            break;
        }
    }
}

void AMarketSquare::AdvanceLighting(float Dt)
{
    if (PreviewSpan > 0)
    {
        PreviewElapsed += Dt;
        const float Blend = Fade(0,3,PreviewElapsed);
        LocalHour = PreviewStart + PreviewSpan * Blend;
        if (Blend >= 1) PreviewSpan = 0;
    }
    else LocalHour += 24. * Dt / (60. * FMath::Max(.5f,CycleMinutes));
    LocalHour = FMath::Fmod(LocalHour,24.);

    // Positive over the horizon from 06:00 to 18:00. The remaining blue
    // ambient light keeps paths and characters readable in deep shadow.
    const float Altitude = FMath::Cos((LocalHour-12.) * UE_DOUBLE_PI / 12.);
    const float Day = Fade(-.14f,.44f,Altitude);
    const float Dusk = 1-Fade(-.06f,.4f,Altitude);
    const float Azimuth = 8.f + 15.f*(LocalHour-12.);
    if (Sun.IsValid())
    {
        Sun->SetWorldRotation(FRotator(-65*Altitude,Azimuth,0));
        Sun->SetIntensity(85000 * Fade(-.02f,.38f,Altitude));
        Sun->SetLightColor(FMath::Lerp(Dye(0xffb475),Dye(0xffeed7),Fade(.03f,.68f,Altitude)));
    }
    if (Moon.IsValid())
    {
        Moon->SetWorldRotation(FRotator(58*Altitude,Azimuth+180,0));
        Moon->SetIntensity(14600*(1-Fade(-.32f,.08f,Altitude)));
    }
    if (Sky.IsValid())
    {
        // When the sun drops behind the roofs the whole plaza is in shadow.
        // Fill that interval with peach evening light or a pale lavender dawn.
        const float Twilight = Fade(-.16f,.14f,Altitude)*(1-Fade(.22f,.55f,Altitude));
        const bool Morning = LocalHour < 12;
        const C Horizon = Morning ? Dye(0xebdcff) : Dye(0xffbb90);
        const C Ambient = FMath::Lerp(Dye(0x98baff),C::White,Day);
        Sky->SetIntensity(FMath::Lerp(1.18f,1.45f,Day) + Twilight*(Morning ? 1.1f : 2.1f));
        Sky->SetLightColor(FMath::Lerp(Ambient,Horizon,Twilight));
    }
    if (Haze.IsValid())
    {
        const float Sunset=Fade(-.18f,.08f,Altitude)*(1-Fade(.14f,.45f,Altitude));
        const C Airlight=FMath::Lerp(C(114,240,530),C(5810,7230,8250),Day);
        Haze->SetFogInscatteringColor(FMath::Lerp(Airlight,C(4050,2010,1260),Sunset));
    }
    if (Bloom.IsValid()) Bloom->BlendWeight = Dusk;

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
    Illuminate(EMarketGlow::Lantern,C(290000,102000,17500)*Dusk);
    Illuminate(EMarketGlow::Fountain,C(72000,122000,165000)*Dusk);
    Illuminate(EMarketGlow::Fire,C(185000,76000,30000)*Dusk);

    FireTime += Dt;
    for (const FMarketLight& Site : Lights)
    {
        if (!Site.Component.IsValid()) continue;
        const float Flicker = Site.Group == EMarketGlow::Fire ? Flutter(FireTime+Site.Location.Y*.043f) : 0;
        const float FadeIn=Site.Group==EMarketGlow::Interior ? 1.f : Dusk;
        Site.Component->SetIntensity(Site.Brightness*FadeIn*(1+Flicker));
    }
    FireInterval += Dt;
    if (Dusk > .001f && FireInterval >= 1.f/30.f)
    {
        UpdateFires(Dusk);
        FireInterval = FMath::Fmod(FireInterval,1.f/30.f);
    }
    if (Flames) Flames->SetVisibility(Dusk > .001f);
}

void AMarketSquare::UpdateFires(float Strength)
{
    // One small, fixed-topology mesh for all the fires. Each tongue bends as
    // it rises. Sparks drift upwards from the coals, shrinking to a point.
    FFacets Fire;
    for (const FMarketLight& Site : Lights)
    {
        if (Site.Group != EMarketGlow::Fire) continue;
        const V Base = Site.Location - V(0,0,46);
        const float Time = FireTime + Site.Location.Y*.043f;
        Fire.Ring(Base,43,38,4,10,Dye(0xff4819));
        for (int J=0; J<6; ++J)
        {
            const float Phase = Time + J*1.3f;
            const V Origin = Base + V(J ? 28 : 0,0,0).RotateAngleAxis(72*J,V::UpVector);
            const float Height = (J ? 67 : 115) * Strength * (1+Flutter(Phase));
            const double Width = J ? 17 : 26;
            auto Vertex = [&](int Side, double T)
            {
                const V Wind(13+17*FMath::Sin(Phase*5+T),11*FMath::Sin(Phase*6.1+2*T),0);
                const V Radius = V::ForwardVector.RotateAngleAxis(Side*60,V::UpVector);
                return Origin + Wind*T*T + Radius*Width*(1-T*T) + V(0,0,Height*T);
            };
            for (int K=0; K<6; ++K)
            {
                const V A = Vertex(K,.43), B = Vertex(K+1,.43);
                Fire.Quad(Vertex(K,0),Vertex(K+1,0),B,A,Dye(0xffbf3d));
                Fire.Face(A,B,Vertex(K,1),Dye(J ? 0xff4813 : 0xff7420));
            }
            const double Age = FMath::Frac(FireTime*(.7+.055*J)+J*.371);
            const V Drift(29*FMath::Sin(Phase*3)+Age*24,15*FMath::Cos(Phase*4),Age*155*Strength);
            Fire.Gem(Origin+Drift,V(2.7,2.7,6)*(1-Age),Dye(0xffac37),4);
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
