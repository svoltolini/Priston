#include "MarketSquare.h"
#include "PristonPerf.h"
#include "Facets.h"
#include "PristonClimate.h"
#include "MarketRoutes.h"
#include "PristonEffects.h"
#include "CivicSquare.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

UMaterialInstanceDynamic* AMarketSquare::ClimateMaterial(UMaterialInterface* Parent)
{
    for (const auto& Instance : Climate)
        if (Instance->Parent==Parent) return Instance;
    auto* Instance=UMaterialInstanceDynamic::Create(Parent,this);
    if (!bVale && (Parent==SnowPaint || Parent==RainPaint))
    {
        const FVector Shop=GetActorTransform().TransformPosition(PotteryOrigin());
        Instance->SetVectorParameterValue(TEXT("Shelter"),FLinearColor(Shop.X,Shop.Y,501.f));
    }
    Climate.Add(Instance);
    return Instance;
}

bool AMarketSquare::WeatherReady() const
{
    return Smoke && Chimneys.Num()>=3 && Showers && Flurries && Snowbanks && Calendar && Ripples && Jets && Hands && Climate.Num()>=9 &&
        Snowbanks->IsVisible()==(!ActiveRoom && Calendar->FreshSnow()>.01f) &&
        Showers->IsVisible()==(!ActiveRoom && Rain>.001f) && Flurries->IsVisible()==(!ActiveRoom && Calendar->Snow>.001f);
}

void AMarketSquare::AdvanceWeather(float Dt)
{
    PRISTON_PERF_SCOPE(AdvanceWeather);
    WeatherTime+=Dt;
    Rain=Calendar->Rain;
    Wet=Calendar->Wet;
    Wind=Calendar->Wind;
    const bool Quiet=PristonEffects::Reduced(GetWorld());
    for (const auto& Instance : Climate)
    {
        Calendar->ApplyToMaterial(Instance,Instance->Parent==SkyPaint);
        if(Instance->Parent==RainPaint || Instance->Parent==SnowPaint || Instance->Parent==PortalPaint)
            Instance->SetVectorParameterValue(TEXT("FXState"),FLinearColor(Quiet?1.f:0.f,SealTime/1.3f,0));
    }
    // Pine sprays share the leaf wind, but retain their colour in autumn
    // and their needles in winter. The solid boughs collect the snowfall.
    if(Needles) Needles->SetVectorParameterValue(TEXT("Weather"),FLinearColor(Rain,Wet,Wind));
    const float Depth = Calendar->FreshSnow();
    auto Outside=[this](UProceduralMeshComponent* Part,bool Present)
    {
        const bool Visible=!ActiveRoom && Present;
        if(Part && Part->IsVisible()!=Visible) Part->SetVisibility(Visible);
    };
    Outside(Snowbanks,Depth>.01f);
    Outside(Flurries,Calendar->Snow>.001f);
    Outside(Showers,Rain>.001f);
    if(!ActiveRoom && Depth>.01f) Snowbanks->SetRelativeScale3D(FVector(1,1,Depth));
}

using namespace MarketArt;

void AMarketSquare::BuildWeather(FFacets& Waterways, FFacets& Drifts, bool bPlay)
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
    if(!bVale) { UpdateJets(); UpdateBunting(); }
    if (!bPlay) return;

    Snowbanks=Section(Drifts,Paint);
    Snowbanks->SetRelativeLocation(V(0,0,-2.5));
    Snowbanks->SetVisibility(false);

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
    Showers->SetBoundsScale(7.f);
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
    Flurries->SetBoundsScale(7.f);
    Flurries->SetVisibility(false);
    if(!bVale) UpdateDials();
}

void AMarketSquare::UpdateJets()
{
    PRISTON_PERF_SCOPE(UpdateJets);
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
            return Out*(101+52*T)+V(0,0,211+23*T-157*T*T)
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
        const V Splash=Path(1)+V(0,0,1.8);
        for (int K=0;K<18;++K)
        {
            const double T=FMath::Frac(WeatherTime*(1.87+.061*K)+K*.465+I*.34);
            const V Drift=Out.RotateAngleAxis(137.5*K,V::UpVector);
            const double Height=(40+K%5*17)*T*(1-T);
            const V Drop=Splash+Drift*((12+K%7*3)*T)+V(0,0,Height)+V(1,.41,0)*(Wind*6*T*T);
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
                const double R=5+Age*34,W=(1-Age)*2.05;
                Flow.Quad(Splash+A*R,Splash+A*(R+W),Splash+B*(R+W),Splash+B*R,C(.64,.95,1)*float(1-Age*Age));
                for(int J=0;J<4;++J) UV.Emplace(Q/27.,Age);
            }
        }
    }
    // The hub is 205 cm above the surface. Sample the same 24 paddles
    // as MillWheel, with a stagger across each blade as its wet edge rises.
    const double ExitAngle=PristonEffects::PaddleAngle();
    const double Sweep=WeatherTime*MarketRoutes::WheelDegrees;
    for(int K=0;K<68;++K)
    {
        const double X=78.*FMath::Sin(K*23.6);
        const double Delay=K%17*.31;
        const double Age=FMath::Fmod(360.+Sweep-ExitAngle-Delay,15.)/MarketRoutes::WheelDegrees;
        const double Angle=FMath::DegreesToRadians(ExitAngle+Delay);
        const double Speed=217.*FMath::DegreesToRadians(double(MarketRoutes::WheelDegrees));
        const V Origin=MarketRoutes::WheelHub+V(X,-217.*FMath::Sin(Angle),-217.*FMath::Cos(Angle));
        const V Drop=Origin+V(7*FMath::Cos(double(K)),-Speed*FMath::Cos(Angle),Speed*FMath::Sin(Angle)+21+K%8*6)*Age-V(0,0,490.*Age*Age);
        const double Visible=Drop.Z>-167.5 ? 1. : 0.;
        const V Side(1.78*Visible,0,0);
        const V Tip(Drop.X,Drop.Y,FMath::Max(-166.,Drop.Z));
        Flow.Face(Tip-Side,Tip+Side,Tip+V(0,-1.3,4.1)*Visible,C::White);
        for(int J=0;J<3;++J) UV.Emplace(K/68.,Age*.7);
        const double T=FMath::Fmod(Sweep+K*.63,15.)/15.;
        // Displaced water clears the width of the paddle before it thins
        // downstream. Keep the foam off the stone at the eastern bank.
        const double Wing=K%2?-1.:1.;
        const double Lateral=Wing*(49+K%7*6+T*(41+K%4*6));
        const V P=MarketRoutes::WheelHub+V(Lateral,-73+T*251,-202.6);
        const V A(2+4*T,0,0),B(0,5+12*T,0);
        Flow.Quad(P-A,P-B,P+A,P+B,C(.6,.93,1)*float(1-T*T));
        for(int J=0;J<4;++J) UV.Emplace(K/68.,T);
    }
    // The lip parts at either end as a board enters the water. A fixed
    // set of triangles collapses below the water line between entries.
    for(int K=0;K<24;++K)
    {
        const double Age=FMath::Fmod(Sweep+ExitAngle+360.-(K%12)*.24,15.)/MarketRoutes::WheelDegrees;
        const double Side=K%2?-1.:1.;
        const double H=Age*(91+K%5*18-490*Age);
        const double Width=H>0 ? (1.85+.28*(K%5))*FMath::Clamp(1.-2.*Age,0.,1.) : 0.;
        const V P=MarketRoutes::WheelHub+V(Side*(83+Age*(104+K%4*22)),73-23*Age+K%3*3,-205+FMath::Max(0.,H));
        const V Across=V(.31,1,0)*Width;
        Flow.Face(P-Across,P+Across,P+V(Side,0,2.8)*Width,C(.84,.98,1));
        for(int J=0;J<3;++J) UV.Emplace(K/24.,Age);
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
    PRISTON_PERF_SCOPE(UpdateBunting);
    FFacets Cloth;
    // Each grid has an identical seam and colour layout on every tick.
    // Only position and normal change. Empty colour input retains the original
    // per-vertex colours in the procedural mesh section.
    if(Bunting)
    {
        const int Count=Bunting->GetProcMeshSection(0)->ProcVertexBuffer.Num();
        Cloth.Points.Reserve(Count);
        Cloth.Normals.Reserve(Count);
    }
    auto Vertex=[&](V Position,V Normal,C Colour)
    {
        Cloth.Points.Add(Position);
        Cloth.Normals.Add(Normal);
        if(!Bunting) Cloth.Colors.Add(Colour);
    };
    // Zürich's diagonal runs from the upper hoist to the lower fly.
    // Split each cell on that line, so the seam is exact as the cloth bends.
    const C Blue=Dye(0x117ac1), White=Dye(0xffffff);
    auto Standard=[&](int N,auto Point)
    {
        // A continuous normal field across the weave and the diagonal.
        // Duplicate only the colour seam and the reverse of the cloth.
        const int Stride=N+1;
        TArray<V,TInlineAllocator<1024>> Grid;
        for(int J=0;J<=N;++J)
            for(int I=0;I<=N;++I) Grid.Add(Point(I/double(N),J/double(N)));
        const int Origin=Cloth.Points.Num();
        for(int J=0;J<=N;++J)
        for(int I=0;I<=N;++I)
        {
            const int K=J*Stride+I;
            const V U=Grid[K+(I<N)]-Grid[K-(I>0)];
            const V T=Grid[K+Stride*(J<N)]-Grid[K-Stride*(J>0)];
            const V Normal=(U^T).GetSafeNormal();
            Vertex(Grid[K],Normal,I>=J?White:Blue);
            Vertex(Grid[K],-Normal,I>=J?White:Blue);
        }
        const int Seam=Cloth.Points.Num();
        for(int I=0;I<=N;++I)
        {
            const int K=I*(Stride+1);
            const V Normal=Cloth.Normals[Origin+2*K];
            Vertex(Grid[K],Normal,Blue);
            Vertex(Grid[K],-Normal,Blue);
        }
        if(Bunting) return; // Topology stays constant after the first upload.
        auto Corner=[&](int X,int Y,bool Lower)
        {
            return Lower && X==Y ? Seam+X*2 : Origin+(Y*Stride+X)*2;
        };
        auto Tri=[&](int A,int B,int D)
        {
            Cloth.Indices.Append({A,D,B,A+1,B+1,D+1});
        };
        for(int J=0;J<N;++J)
        for(int I=0;I<N;++I)
        {
            Tri(Corner(I,J,I<J),Corner(I+1,J,I<J),Corner(I+1,J+1,I<J));
            Tri(Corner(I,J,I<=J),Corner(I+1,J+1,I<=J),Corner(I,J+1,I<=J));
        }
    };
    for(int Side : {-1,1})
    {
        for(int I=0;I<14;++I)
        {
            const V A=MarketRoutes::Bunting(Side,I/14.);
            const V B=MarketRoutes::Bunting(Side,(I+1)/14.);
            Standard(10,[&](double U,double T)
            {
                const double Sway=Wind*T*(.49+.22*FMath::Sin(4.3*WeatherTime-.67*I-2*T+Side)
                    +.12*FMath::Sin(6.9*WeatherTime+T*4+U));
                return FMath::Lerp(A,B,.13+.74*U)+V(FMath::Sin(Sway),.41*FMath::Sin(Sway),-FMath::Cos(Sway))*(T*(60+10*FMath::Sin(U*UE_DOUBLE_PI)))+V(2*T*FMath::Sin(U*12+I+WeatherTime*3)*Wind,0,0);
            });
        }
        for(int Bank : {-1,1})
        {
            const V Pole=MarketRoutes::Standard(Bank,Side);
            const V Bar=MarketRoutes::Crossbar(Bank,Side);
            Standard(19,[&](double U,double T)
            {
                const double Phase=WeatherTime*3.2+Bank+Side*.7-5.*T;
                const double Lean=Wind*T*(.29+.11*FMath::Sin(Phase+U*4)+.055*FMath::Sin(Phase*1.8));
                return Pole+Bar*(8+U*95)+V(1,.41,0)*(95*FMath::Sin(Lean))+
                    V(0,0,-95*FMath::Cos(Lean)*T)+(Bar^V::UpVector)*(T*9*FMath::Sin(11*U+Phase*.53));
            });
        }
        // The cathedral spires are the only flagged towers.
        const V Mast=V(4068,Side*658,2223);
        constexpr double Span=149;
        const double Gust=FMath::Clamp(double(Wind),0.,1.35);
        const double Lift=FMath::Clamp(.68+Gust*.29,.68,.99);
        const double Phase=WeatherTime*4.6+Side*1.24;
        const V Along=V::ForwardVector.RotateAngleAxis(66+10*FMath::Sin(Phase*.19),V::UpVector);
        const V Cross=V::UpVector^Along;
        Standard(24,[&](double U,double T)
        {
            const double S=U*Span;
            const double Wave=Phase-S*.057+.9*T;
            const double Fold=FMath::Sin(Wave)+.27*FMath::Sin(Wave*1.73+T);
            return Mast+Along*(S*Lift)+Cross*(Gust*U*22*Fold)-
                V(0,0,T*Span+S*(1-Lift)*(.69+.31*U)+Gust*U*12*FMath::Cos(Wave*.76));
        });
    }
    // One city standard at the bank. The two gate roofs are left clear.
    const V Peak=CivicSquare::Bank().Centre+V(0,0,CivicSquare::Bank().Height+724);
    Standard(28,[&](double U,double T)
    {
        const double Phase=WeatherTime*4.2-6*U+T;
        const V Along=V(.5,1,0).GetSafeNormal();
        const double Lift=FMath::Clamp(.70+.25*Wind,.70,.98);
        return Peak+Along*(224*U*Lift)+(V::UpVector^Along)*(Wind*U*27*FMath::Sin(Phase))
            -V(0,0,T*224+U*(163*(1-Lift)+Wind*16*FMath::Sin(Phase*.85)));
    });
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

// One translucent section for all occupied houses. Wisps start at the pot,
// accelerate upward and drift with the same breeze as the flags and rain.
void AMarketSquare::UpdateSmoke()
{
    PRISTON_PERF_SCOPE(UpdateSmoke);
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!PC || !PC->PlayerCameraManager || Chimneys.IsEmpty()) return;
    const FVector Eye=GetActorTransform().InverseTransformPosition(PC->PlayerCameraManager->GetCameraLocation());
    FFacets Mist;
    TArray<FVector2D> UV;
    constexpr int Puffs=18;
    for(int I=0;I<Chimneys.Num();++I)
    {
        const V Root=Chimneys[I];
        const V Normal=(Eye-Root).GetSafeNormal();
        V Right=V::UpVector^Normal;
        if(!Right.Normalize()) Right=V::RightVector;
        const V Up=Normal^Right;
        const double Phase=I*4.31+WeatherTime*(.88+.037*(I%5));
        for(int J=0;J<Puffs;++J)
        {
            const double Age=FMath::Frac(Phase*.195+double(J)/Puffs);
            const double Wave=Phase-5*Age;
            const double Radius=(19+128*Age)*(1+.16*FMath::Cos(Wave*3));
            const V Lift(19*FMath::Sin(Wave),32*FMath::Cos(1.7*Wave),404+26*FMath::Sin(Wave*1.4));
            const V P=Root+Lift*Age+V(1,.41,0)*(Age*Age*(311+67*FMath::Sin(Phase*.71))*Wind);
            const V A=Right*Radius,B=Up*(Radius*1.29);
            const float Density=(.73f+.27f*Calendar->Weights.A)*(.81+.19*FMath::Cos(Wave*2.1))*(1-Age*Age)*FMath::SmoothStep(0.,.09,Age);
            const C Colour(Density,.5+.43*FMath::Sin(1.8*Wave),0);
            Mist.Quad(P-A-B,P+A-B,P+A+B,P-A+B,Colour);
            UV.Append({FVector2D(2,0),FVector2D(3,0),FVector2D(3,1),FVector2D(2,1)});
        }
    }
    if(!Smoke)
    {
        Smoke=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Smoke->SetupAttachment(GetRootComponent());
        Smoke->SetMobility(EComponentMobility::Movable);
        Mist.Upload(Smoke,ClimateMaterial(SprayPaint),false,false,&UV);
        Smoke->RegisterComponent();
    }
    else Smoke->UpdateMeshSection_LinearColor(0,Mist.Points,Mist.Normals,UV,Mist.Colors,{},false);
}
