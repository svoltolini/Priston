#include "MarketBuilder.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace MarketArt;

// Each tuft has its own height, root and blade directions. Store height along
// the blade in V so the wind cannot move the roots. UV ranges in weather_art.py
// distinguish blades, flower heads and the little snow caps above the lamps.
void FMarketBuilder::Tuft(V P, double Size, FRandomStream& Field, bool Reeds)
{
    const C Green=FMath::Lerp(Dye(0x28482e),Dye(0x83a54d),Field.FRand());
    const int Blades=Reeds ? 9 : 8;
    const float Patch=Owner.IsVale()?0.f:FMath::PerlinNoise2D(FVector2D(P.X,P.Y)/215.);
    auto Point=[&](V Pos,V Normal,C Shade,double Band,double Height)
    {
        Sward.Vertex(Pos,Normal,Shade);
        BladeUV.Emplace(Band,Height);
    };
    for(int J=0;J<Blades;++J)
    {
        const double Angle=Field.FRandRange(0,360);
        const V D=V::ForwardVector.RotateAngleAxis(Angle,V::UpVector);
        const V Side=(V::UpVector^D)*(Reeds ? Field.FRandRange(1.6f,3.1f) : Field.FRandRange(.65f,1.89f));
        const V Root=P+D*Field.FRandRange(1,23);
        const double H=Size*Field.FRandRange(11,33)*(1.+Patch*.46);
        const V Mid=Root+V(0,0,H*.59)+D*H*Field.FRandRange(.09,.28);
        const V End=Root+V(0,0,H)+D*H*(Reeds?.27:Field.FRandRange(.39,.91))+V(3,1,0);
        const V N=(V::UpVector-D*.57).GetSafeNormal();
        const C Grass=FMath::Lerp(Green,Dye(0x87973d),FMath::Max(0.f,Patch))*Field.FRandRange(.72f,1.18f);
        const int I=Sward.Points.Num();
        Point(Root-Side,N,Grass*.31f,4,1);
        Point(Root+Side,N,Grass*.44f,4,1);
        Point(Mid-Side*.66,N,Grass*.76f,4,.4);
        Point(Mid+Side*.66,N,Grass,4,.4);
        Point(End,V::UpVector,Grass*1.19f,4,0);
        Sward.Indices.Append({I,I+1,I+2,I+2,I+1,I+3,I+2,I+3,I+4});
        if(Reeds && J<2)
        {
            Sward.Beam(End,End+V(0,0,17),5,Dye(0x895238));
            while(BladeUV.Num()<Sward.Points.Num()) BladeUV.Emplace(4,0);
        }
        else if(!Reeds && J==0 && Field.FRand()<.18f)
        {
            const C Petal=Field.FRand()<.54f ? Linen : Field.FRand()<.65f ? Gold : Dye(0x9a83de);
            for(int K=0;K<5;++K)
            {
                const V Axis=D.RotateAngleAxis(K*72,V::UpVector);
                const V A=End+Axis*4.3+V(0,0,1.7), B=(Axis^V::UpVector)*2.4;
                Sward.Face(End,A+B,A-B,Petal);
            }
            Sward.Face(End+V(0,2,1),End+V(-2,-1,1),End+V(2,-1,1),Gold);
            while(BladeUV.Num()<Sward.Points.Num()) BladeUV.Emplace(6,0);
        }
    }
    if(Sward.Points.Num()>=28000) FlushMeadow();
}

void FMarketBuilder::FlushMeadow()
{
    if(Sward.Points.IsEmpty()) return;
    auto* Grass=NewObject<UProceduralMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    Grass->SetupAttachment(Owner.GetRootComponent());
    Grass->SetMobility(EComponentMobility::Static);
    Sward.Upload(Grass,Owner.ClimateMaterial(Owner.LeafPaint),false,false,&BladeUV);
    Grass->SetCullDistance(6100.f);
    Grass->RegisterComponent();
    Sward=FFacets();
    BladeUV.Reset();
}

void FMarketBuilder::SnowCap(V P,double Scale)
{
    const int Start=Sward.Points.Num();
    Sward.Frame=Town.Frame;
    // A scalloped edge below the finial and a thicker shoulder along the brim.
    for(int I=0;I<6;++I)
    {
        auto Edge=[&](int J,double R,double H)
        {
            return P+(V::ForwardVector.RotateAngleAxis(60.*J,V::UpVector)*R+V(0,0,H))*Scale;
        };
        auto Strip=[&](double R0,double Z0,double R1,double Z1)
        {
            Sward.Quad(Edge(I,R0,Z0),Edge(I+1,R0,Z0),Edge(I+1,R1,Z1),Edge(I,R1,Z1),
                Dye(0xe6f0ff)*(I%2 ? .96f:1.f));
        };
        Strip(45,33,47,40);
        Strip(47,40,24,63);
        Strip(24,63,7,81);
        Strip(7,81,1,85);
    }
    for(int I=Start;I<Sward.Points.Num();++I) BladeUV.Emplace(8,14*Scale);
    Sward.Frame=FTransform::Identity;
}
