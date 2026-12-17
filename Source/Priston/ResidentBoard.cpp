#include "TownFigure.h"
#include "Facets.h"
#include "Engine/GameInstance.h"

using namespace MarketArt;

namespace
{
using EWorker=SunwellCast::ERole;
const SunwellCast::FResident& Post(EWorker Role)
{
    for(const auto& Resident:SunwellCast::All()) if(Resident.Role==Role) return Resident;
    checkNoEntry();
    return SunwellCast::At(0);
}
V Station(EWorker Role)
{
    const auto& Place=Post(Role);
    return Place.Feet+FRotator(0,Place.Yaw,0).Vector()*(Role==EWorker::Rowan?-46.:51.);
}
}

void ATownGuide::PrepareBoard()
{
    if(Trade!=EWorker::Elsbet && Trade!=EWorker::Rowan) return;
    const V At=Station(Trade);
    const double Yaw=HomeYaw;
    const C Oak=Dye(0x76402a),Edge=Dye(0xb97237),Wheat=Dye(0xe3a14f);
    auto Make=[&](FFacets& Art,V P)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
        Part->SetupAttachment(GetRootComponent());
        Part->SetAbsolute(true,true,true);
        Part->SetWorldLocationAndRotation(P,FRotator(0,Yaw,0));
        Part->SetLightingChannels(true,false,false);
        Part->SetCullDistance(4200);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Art.Upload(Part,Paint);
        Part->RegisterComponent();
        return Part;
    };
    FFacets Bench;
    const double Span=Trade==EWorker::Elsbet?98.:66.;
    for(int S:{-1,1})
    {
        Bench.RoundedBox(V(0,S*Span*.41,42),V(24,8,84),Oak,1.2);
        Bench.RoundedBox(V(0,S*Span*.41,11),V(40,11,8),Edge,1.5);
        Bench.RoundedBox(V(S*11,0,84),V(21.8,Span,6),Edge,1.2);
    }
    Bench.RoundedBox(V(0,0,31),V(6,Span*.86,6),Oak,1.1);
    Bench.RoundedBox(V(0,0,87.3),V(41,Span*.8,1),Dye(0xf4dcc2),.44);
    for(int S:{-1,1})
        Bench.RoundedBox(V(0,S*Span*.34,87.95),V(41,1.8,.23),Dye(0xbc4e32),.1);
    Make(Bench,At);
    FFacets Art;
    if(Trade==EWorker::Rowan)
    {
        for(int I=0;I<10;++I)
            Art.Ring(V(0,0,I*1.7),16+I*.67,16.9+I*.67,1.75,32,I%2?Edge:Wheat,.79);
        for(int I=0;I<28;++I)
        {
            const double A=I*2.*UE_DOUBLE_PI/28;
            Art.Beam(V(12.8*FMath::Cos(A),16*FMath::Sin(A),0),
                     V(18.45*FMath::Cos(A),23*FMath::Sin(A),17),1.4,Oak);
        }
        Art.Ring(V(0,0,16),23,23.6,2.4,36,Oak,.79);
        Art.Ring(V(0,0,17),22,22,.7,32,Dye(0x67462b),.79);
        for(int S:{-1,1})
        {
            for(int T:{-1,1}) Art.Beam(V(T*6,S*21,14),V(T*6,S*24,22),2,Edge);
            Art.Beam(V(-7,S*24,22),V(7,S*24,22),2.5,Oak);
        }
        for(int I=-1;I<=1;++I) for(int J=-1;J<=1;++J)
        {
            const V P(I*9,J*11,18+2*(I==0));
            Art.Gem(P,V(5,5.6,5),Dye(I==J?0xe8a43c:0xbec64c),14);
            Art.Gem(P+V(1,1,4),V(3.9,3.9,4.6),Dye(0xe0b038),12);
            Art.Beam(P+V(1,1,7),P+V(2,1,11),.74,Oak);
            Art.Gem(P+V(3,1,9),V(3,1.6,.76),Dye(0x65843b),8);
        }
        Basket=Make(Art,At+V(0,0,88));
    }
    else
    {
        Art.Ring(V(0,0,0),17,19,3,48,Dye(0x366875));
        Art.Ring(V(0,0,3),16,17,4,48,Dye(0x994326));
        Art.Gem(V(0,0,7),V(16.6,16.6,2.4),Dye(0xaf5127),30);
        for(int I=0;I<36;++I)
            Art.Gem(V(16,0,7.5).RotateAngleAxis(10.*I,V::UpVector),V(1.8,1.8,1.6),Wheat,10);
        for(int K=-2;K<=2;++K)
        {
            const double A=K*5.6,B=FMath::Sqrt(250.-A*A);
            for(int S:{-1,1})
                Art.RoundedBox(V(A,0,9+S*.38).RotateAngleAxis(S*42.,V::UpVector),V(2,B*2,1.2),Wheat,.49,FRotator(0,S*42,0));
        }
        Pie=Make(Art,At+V(0,0,88));
        Pie->SetVisibility(false);
    }
}

void ATownGuide::UpdateBoard(UResidentDay& Day)
{
    if(Pie) Pie->SetVisibility(Day.Pie());
    if(!Basket) return;
    const auto Phase=Day.StageNow;
    const bool Done=Day.AtInn() || (Day.Delivered>=Day.Attempt && Day.Busy());
    const V Home=Station(EWorker::Rowan)+V(0,0,88);
    const V Inn=Station(EWorker::Elsbet)+V(0,0,88);
    const double Facing=GetActorRotation().Yaw;
    const V Grip=GetActorLocation()+FRotator(0,Facing,0).Vector()*42.+V(0,0,-1.7);
    V Point=Done?Inn:Home;
    double Yaw=Done?Post(EWorker::Elsbet).Yaw:HomeYaw;
    if(Phase==EErrand::Lift)
    {
        const float Amount=FMath::SmoothStep(1.4f,2.3f,Day.Phase);
        Point=FMath::Lerp(Home,Grip,Amount);
        Point.Z+=5*FMath::Sin(UE_PI*Amount);
    }
    if(HoldingBasket() || (Phase==EErrand::Return && !Done))
    {
        const float Amount=Phase==EErrand::Offer?FMath::SmoothStep(.38f,1.65f,Day.Phase):0.f;
        Point=FMath::Lerp(Grip,Inn,Amount);
        Point.Z+=5*FMath::Sin(UE_PI*Amount);
        Yaw=Facing;
    }
    Basket->SetVisibility(!Day.Pie() || !Done);
    Basket->SetWorldLocationAndRotation(Point,FRotator(0,Yaw,0));
}

bool ATownGuide::PieVisible() const { return Pie && Pie->IsVisible(); }
bool ATownGuide::BasketVisible() const { return Basket && Basket->IsVisible(); }
