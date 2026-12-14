#include "MarketSquare.h"
#include "Facets.h"
#include "PristonClimate.h"
#include "MarketRoutes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

UMaterialInstanceDynamic* AMarketSquare::ClimateMaterial(UMaterialInterface* Parent)
{
    for (const auto& Instance : Climate)
        if (Instance->Parent==Parent) return Instance;
    auto* Instance=UMaterialInstanceDynamic::Create(Parent,this);
    if (Parent==SnowPaint || Parent==RainPaint)
    {
        const FVector Shop=GetActorTransform().TransformPosition(PotteryOrigin());
        Instance->SetVectorParameterValue(TEXT("Shelter"),FLinearColor(Shop.X,Shop.Y,501.f));
    }
    Climate.Add(Instance);
    return Instance;
}

bool AMarketSquare::WeatherReady() const
{
    return Showers && Flurries && Calendar && Ripples && Jets && Hands && Climate.Num()>=9 &&
        Showers->IsVisible()==(Rain>.001f) && Flurries->IsVisible()==(Calendar->Snow>.001f);
}

void AMarketSquare::AdvanceWeather(float Dt)
{
    WeatherTime+=Dt;
    Rain=Calendar->Rain;
    Wet=Calendar->Wet;
    Wind=Calendar->Wind;
    for (const auto& Instance : Climate)
        Calendar->ApplyToMaterial(Instance,Instance->Parent==SkyPaint);
    if (Flurries && Flurries->IsVisible()!=(Calendar->Snow>.001f)) Flurries->SetVisibility(Calendar->Snow>.001f);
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
            return V(FMath::Cos(A),FMath::Sin(A),H)*76000.;
        };
        const double A=I*2*UE_DOUBLE_PI/52,B=(I+1)*2*UE_DOUBLE_PI/52;
        SkyDome.Quad(Point(A,-.42),Point(A,.7),Point(B,.7),Point(B,-.42),C::White);
        SkyDome.Face(Point(A,.7),V(0,0,76000),Point(B,.7),C::White);
    }
    Section(SkyDome,SkyPaint);

    // World-space drops keep falling past the camera during a turn. Each
    // triangle has a stable velocity/phase, so the GPU can move it independently.
    FRandomStream ShowerSeed(Seed+772);
    FFacets Drops;
    TArray<FVector2D> UVs;
    for(int I=0;I<42200;++I)
    {
        const V High(8*ShowerSeed.RandRange(-750,749),8*ShowerSeed.RandRange(-750,749),1780);
        const FVector2D Life(ShowerSeed.FRand(),ShowerSeed.FRand());
        const V Side=V::ForwardVector.RotateAngleAxis(I*137.51,V::UpVector)*ShowerSeed.FRandRange(.75,1.42);
        const V Low=High-V(0,0,ShowerSeed.FRandRange(29,52));
        const C Density(ShowerSeed.FRand(),.5,1);
        Drops.Face(High,Low-Side,Low+Side,Density);
        Drops.Colors[Drops.Colors.Num()-3].B=0;
        UVs.Append({Life,Life,Life});
    }
    Showers=Section(Drops,RainPaint,&UVs);
    Showers->SetBoundsScale(5.f);
    Showers->SetVisibility(false);

    // Each flake has a fixed world-space seed. The material turns its corners
    // toward the viewer and carries it down on the shared gusts, entirely on GPU.
    FFacets Flakes;
    UVs.Reset();
    for (int I=0; I<33500; ++I)
    {
        const V Center(ShowerSeed.FRandRange(-6000,6000),ShowerSeed.FRandRange(-6000,6000),2040);
        const FVector2D Life(ShowerSeed.FRand(),ShowerSeed.FRand());
        const float Size=ShowerSeed.FRand();
        const int Start=Flakes.Points.Num();
        for (int Corner : {0,1,3,2})
        {
            const float X=Corner%2,Y=Corner/2;
            Flakes.Vertex(Center+V(X-.5,Y-.5,0),V::UpVector,C(X,Y,Size));
            UVs.Add(Life);
        }
        Flakes.Indices.Append({Start,Start+2,Start+1,Start,Start+3,Start+2});
    }
    Flurries=Section(Flakes,SnowPaint,&UVs);
    Flurries->SetBoundsScale(5.f);
    Flurries->SetVisibility(false);
    UpdateDials();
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
    // Diagonally divided river colours. The sewn upper edge remains on
    // the brass arm while folds travel down to a weighted, pointed hem.
    for (int Bank : {-1,1})
    for (int Side : {-1,1})
    {
        const V Pole=MarketRoutes::Standard(Bank,Side);
        const V Bar=MarketRoutes::Crossbar(Bank,Side);
        auto Point=[&](double U,double T)
        {
            const double Phase=WeatherTime*3.2+Bank+Side*.7-5.*T;
            const double Wave=FMath::Sin(Phase+U*4);
            const double Length=144+30*(1-FMath::Abs(2*U-1));
            const double Lean=Wind*T*(.29+.11*Wave+.055*FMath::Sin(Phase*1.8));
            return Pole+Bar*(11+U*86)+V(1,.41,0)*(Length*FMath::Sin(Lean))+
                V(0,0,-Length*FMath::Cos(Lean)*T)+
                (Bar^V::UpVector)*(T*9*FMath::Sin(11*U+Phase*.53));
        };
        for (int J=0;J<12;++J)
        for (int I=0;I<12;++I)
        {
            const V A=Point(I/12.,J/12.), B=Point((I+1)/12.,J/12.);
            const V E=Point((I+1)/12.,(J+1)/12.), D=Point(I/12.,(J+1)/12.);
            const C Blue=Dye(0x175589), Ivory=Dye(0xfff2cf), Trim=Dye(0xf1b958);
            const C Upper=J==0 ? Trim : I>=J ? Ivory : Blue;
            const C Lower=J==11 ? Trim : I>J ? Ivory : Blue;
            Cloth.Face(A,B,E,Upper);
            Cloth.Face(A,E,B,Upper);
            Cloth.Face(A,E,D,Lower);
            Cloth.Face(A,D,E,Lower);
        }
    }
    // The two fixed edges sit on the Blender tower finials. A gust lifts
    // both tails while the wave crests travel away from each mast.
    for (int Side : {-1,1})
    {
        const V Mast(4068,Side*658,2167);
        const double Gust=FMath::Clamp(double(Wind),0.,1.35);
        const double Lift=FMath::Clamp(.46+Gust*.50,.46,.985);
        const double Phase=WeatherTime*4.6+Side*1.24;
        const V Along=V::ForwardVector.RotateAngleAxis(58+11*FMath::Sin(Phase*.19),V::UpVector);
        const V Cross=V::UpVector^Along;
        auto Fly=[&](double U,double T)
        {
            const double Notch=42*(1-FMath::Abs(T*2-1));
            const double S=U*(236-Notch);
            const double Wave=Phase-S*.057+.9*T;
            const double Fold=FMath::Sin(Wave)+.27*FMath::Sin(Wave*1.73+T);
            return Mast+Along*(S*Lift)+Cross*(Gust*U*25*Fold)-
                V(0,0,T*86+S*(1-Lift)*(.69+.31*U)+Gust*U*12*FMath::Cos(Wave*.76));
        };
        for (int J=0;J<10;++J)
        for (int I=0;I<20;++I)
        {
            const V A=Fly(I/20.,J/10.), B=Fly((I+1)/20.,J/10.);
            const V D=Fly((I+1)/20.,(J+1)/10.), E=Fly(I/20.,(J+1)/10.);
            const bool bCross=(I==5 || I==6 || J==4 || J==5);
            const C Tint=Dye(J==0 || J==9 || I==19 ? 0xffbf52 :
                bCross && I>=3 && I<=8 && J>=2 && J<=7 ? 0xfff2d0 : 0xe52c39);
            Cloth.Quad(A,B,D,E,Tint);
            Cloth.Quad(A,E,D,B,Tint);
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
