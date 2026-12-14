#include "MarketSquare.h"
#include "Facets.h"
#include "MarketRoutes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

UMaterialInstanceDynamic* AMarketSquare::ClimateMaterial(UMaterialInterface* Parent)
{
    for (const auto& Instance : Climate)
        if (Instance->Parent==Parent) return Instance;
    auto* Instance=UMaterialInstanceDynamic::Create(Parent,this);
    Climate.Add(Instance);
    return Instance;
}

void AMarketSquare::ToggleRain()
{
    RainGoal=1-RainGoal;
    NextChange=WeatherTime+(RainGoal>0 ? 84.f : 210.f);
}

bool AMarketSquare::WeatherReady() const
{
    return Showers && Ripples && Jets && Climate.Num()>=7 && Showers->IsVisible()==(Rain>.001f);
}

void AMarketSquare::AdvanceWeather(float Dt)
{
    WeatherTime+=Dt;
    if (bAutomaticShowers && WeatherTime>=NextChange) ToggleRain();
    Rain=FMath::FInterpConstantTo(Rain,RainGoal,Dt,.36f);
    Wet=FMath::FInterpConstantTo(Wet,Rain,Dt,Rain>Wet ? .29f : .052f);
    Wind=(.46f+Rain*.83f)*(.92f+.23f*FMath::Sin(.84f*WeatherTime)+.12f*FMath::Sin(1.71f*WeatherTime));
    const float Alt=FMath::Cos((LocalHour-12)*UE_DOUBLE_PI/12);
    const float Day=FMath::SmoothStep(-.14f,.44f,Alt);
    const float Gold=FMath::SmoothStep(-.19f,.085f,Alt)*(1-FMath::SmoothStep(.18f,.52f,Alt));
    const float Azimuth=FMath::DegreesToRadians(188.f+15.f*(LocalHour-12));
    for (const auto& Instance : Climate)
    {
        Instance->SetVectorParameterValue(TEXT("Weather"),FLinearColor(Rain,Wet,Wind));
        Instance->SetVectorParameterValue(TEXT("LightState"),FLinearColor(Day,Gold,Alt));
        if (Instance->Parent==SkyPaint)
            Instance->SetVectorParameterValue(TEXT("Bearing"),FLinearColor(FMath::Cos(Azimuth),FMath::Sin(Azimuth),0));
    }
    if (Showers && Showers->IsVisible()!=(Rain>.001f)) Showers->SetVisibility(Rain>.001f);
}

using namespace MarketArt;

void AMarketSquare::BuildWeather(FFacets& Waterways, bool bPlay)
{
    auto Section=[this](FFacets& Geometry, UMaterialInterface* Material,
                       const TArray<FVector2D>* UV=nullptr)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Part->SetupAttachment(GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        if (Material==SkyPaint)
        {
            // The visual dome is closer than UE's skylight capture threshold.
            // Keep the physical atmosphere visible to the indirect light pass.
            Part->bVisibleInReflectionCaptures=false;
            Part->bVisibleInRealTimeSkyCaptures=false;
        }
        Geometry.Upload(Part,ClimateMaterial(Material),false,!UV,UV);
        Part->RegisterComponent();
        return Part;
    };
    Ripples=Section(Waterways,RiverPaint);
    UpdateJets();
    UpdateBunting();
    if (!bPlay) return;

    FFacets SkyDome;
    for (int I=0;I<52;++I)
    {
        auto Point=[](double A,double H)
        {
            return V(FMath::Cos(A),FMath::Sin(A),H)*49000.;
        };
        const double A=I*2*UE_DOUBLE_PI/52,B=(I+1)*2*UE_DOUBLE_PI/52;
        SkyDome.Quad(Point(A,-.42),Point(A,.7),Point(B,.7),Point(B,-.42),C::White);
        SkyDome.Face(Point(A,.7),V(0,0,49000),Point(B,.7),C::White);
    }
    Section(SkyDome,SkyPaint);

    // World-space drops keep falling past the camera during a turn. Each
    // triangle has a stable velocity/phase, so the GPU can move it independently.
    FRandomStream ShowerSeed(Seed+772);
    FFacets Drops;
    TArray<FVector2D> UVs;
    for(int I=0;I<42200;++I)
    {
        const V High(ShowerSeed.FRandRange(-6040,6040),ShowerSeed.FRandRange(-6060,6060),1780);
        const FVector2D Life(ShowerSeed.FRand(),ShowerSeed.FRand());
        const V Side=V::ForwardVector.RotateAngleAxis(I*137.51,V::UpVector)*ShowerSeed.FRandRange(.75,1.42);
        const V Low=High-V(0,0,ShowerSeed.FRandRange(29,52));
        const C Density(ShowerSeed.FRand(),.5,1);
        Drops.Face(High,Low-Side,Low+Side,Density);
        Drops.Colors[Drops.Colors.Num()-3].B=0;
        UVs.Append({Life,Life,Life});
    }
    Showers=Section(Drops,RainPaint,&UVs);
    Showers->SetBoundsScale(1.7f);
    Showers->SetVisibility(false);
}

void AMarketSquare::UpdateJets()
{
    // Eight free-falling streams. The parabolic centreline leaves the spout
    // horizontally, with stream radius falling as velocity increases.
    FFacets Flow;
    TArray<FVector2D> UV;
    for (int I=0;I<8;++I)
    {
        const V Out=V::ForwardVector.RotateAngleAxis(I*45,V::UpVector);
        const V Side=V::UpVector^Out;
        const double Time=WeatherTime+I*3.1;
        auto Path=[&](double T)
        {
            return Out*(101+52*T)+V(0,0,211+23*T-158*T*T)
                + Side*(1.35*T*FMath::Sin(Time*12-T*6))+V(1,.41,0)*(Wind*T*T*2.4);
        };
        constexpr int Sides=9;
        for(int J=0;J<=25;++J)
        {
            const double T=J/25.;
            const V N=((Path(T+.02)-Path(T-.02))^Side).GetSafeNormal();
            for(int K=0;K<=Sides;++K)
            {
                const double A=K*2.*UE_DOUBLE_PI/Sides;
                const V Radial=Side*FMath::Cos(A)+N*FMath::Sin(A);
                const double Width=7.8/(1+T*1.57)+.67*FMath::Cos(T*24-Time*19+A*3);
                const int P=Flow.Points.Num();
                const float Fresnel=.52f+.44f*FMath::Square(FMath::Sin(A+T*4+Time*3));
                Flow.Vertex(Path(T)+Radial*Width,Radial,C(.55,.89,1)*Fresnel);
                UV.Emplace(K/double(Sides),T);
                if (K && J) Flow.Indices.Append({P-11,P-10,P,P-11,P,P-1});
            }
        }
        const V Splash=Path(1)+V(0,0,3);
        for (int K=0;K<18;++K)
        {
            const double T=FMath::Frac(WeatherTime*(1.87+.061*K)+K*.465+I*.34);
            const V Drift=Out.RotateAngleAxis(137.5*K,V::UpVector);
            const double Height=(40+K%5*17)*T*(1-T);
            const V Drop=Splash+Drift*((12+K%7*3)*T)+V(0,0,Height);
            const V L=Drift*1.6*(1-T*.53);
            Flow.Face(Drop-L, Drop+L, Drop+V(0,0,3.9),C::White);
            for (int Q=0;Q<3;++Q) UV.Emplace(I*.17,T);
        }
        for (int K=0;K<3;++K)
        {
            const double Age=FMath::Frac(WeatherTime*.86+K/3.+I*.31);
            for(int Q=0;Q<27;++Q)
            {
                const V A=Out.RotateAngleAxis(Q*360./27,V::UpVector);
                const V B=Out.RotateAngleAxis((Q+.97)*360./27,V::UpVector);
                const double R=5+Age*36,W=(1-Age)*2.1;
                Flow.Quad(Splash+A*R,Splash+A*(R+W),Splash+B*(R+W),Splash+B*R,C(.64,.95,1));
                for(int J=0;J<4;++J) UV.Emplace(Q/27.,Age);
            }
        }
    }
    if (!Jets)
    {
        Jets=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Jets->SetupAttachment(GetRootComponent());
        Jets->SetMobility(EComponentMobility::Movable);
        Flow.Upload(Jets,ClimateMaterial(SprayPaint),false,false,&UV);
        Jets->RegisterComponent();
    }
    else Jets->UpdateMeshSection_LinearColor(0,Flow.Points,Flow.Normals,UV,Flow.Colors,{},false);
}

// The rope stays taut. Wind travels along it with a phase delay, and only
// the free edge of each pennant lifts. Both faces use the same curved strip.
void AMarketSquare::UpdateBunting()
{
    FFacets Cloth;
    for (int Side : {-1,1})
    {
        for (int I=0;I<14;++I)
        {
            const V A=MarketRoutes::Bunting(Side,I/14.);
            const V B=MarketRoutes::Bunting(Side,(I+1)/14.);
            const C DyeColor=Dye(I%3==0 ? 0xd0ad7a : I%2 ? 0x266c66 : 0x9d3d33);
            auto Point=[&](double T,int End)
            {
                const double Sway=Wind*T*(.49+.22*FMath::Sin(4.3*WeatherTime-.67*I-2*T+Side)
                    +.12*FMath::Sin(6.9*WeatherTime+T*4+End));
                const double L=T*(I%3 ? 64 : 83);
                const V Root=FMath::Lerp(End ? B:A,(A+B)*.5,T*.998);
                return Root+V(FMath::Sin(Sway)*L,0,-FMath::Cos(Sway)*L);
            };
            for(int K=0;K<6;++K)
            {
                const V P=Point(K/6.,0),Q=Point(K/6.,1);
                const V R=Point((K+1)/6.,1),S=Point((K+1)/6.,0);
                Cloth.Quad(P,Q,R,S,DyeColor);
                Cloth.Quad(P,S,R,Q,DyeColor);
            }
        }
    }
    if (!Bunting)
    {
        Bunting=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Bunting->SetupAttachment(GetRootComponent());
        Bunting->SetMobility(EComponentMobility::Movable);
        Cloth.Upload(Bunting,Paint);
        Bunting->RegisterComponent();
    }
    else Bunting->UpdateMeshSection_LinearColor(0,Cloth.Points,Cloth.Normals,{},Cloth.Colors,{},false);
}
