#include "MarketPortal.h"
#include "MarketBuilder.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace MarketArt;

void FMarketBuilder::Starwater()
{
    Flush();
    Frame(MarketPortal::Base,MarketPortal::Yaw);
    // The existing cobbles supply the floor collision and navmesh. All
    // detail lies flat, with a chamfer down to the road at the outer edge.
    const C Slate=Dye(0x303f49), Patina=Dye(0x294f50);
    FRandomStream Chisel(343);
    FFacets Inlays;
    Inlays.Frame=Town.Frame;
    const auto Dir=[](double A){return V::ForwardVector.RotateAngleAxis(A,V::UpVector);};
    auto Band=[&](double A,double B,double Inner,double Outer,double Z,double Edge,C Colour)
    {
        const V U=Dir(A), W=Dir(B);
        const V L=U*Inner+V(0,0,Z), R=U*Outer+V(0,0,Edge);
        const V H=W*Outer+V(0,0,Edge), G=W*Inner+V(0,0,Z);
        Town.Quad(L,R,H,G,Colour);
        Town.Quad(R,H,H-V(0,0,Edge),R-V(0,0,Edge),Colour*.64f);
    };
    Town.Ring(V(0,0,-1),262,262,2.2,48,Slate);
    for(int I=0;I<48;++I)
    {
        const double A=7.5*I;
        Band(A,A+7.5,169,179,3,4,Gold);
        Band(A,A+7.5,179,211,3,3,Patina);
        Band(A,A+7.5,211,216,4,4,Brass);
        Band(A+.12,A+7.38,216,254,3,3,(I%2 ? Light:Stone)*Chisel.FRandRange(.81,1.07));
        Band(A,A+7.5,254,259,3,3,Gold);
        Band(A,A+7.5,259,MarketPortal::Radius,3,0,Slate);
        const V N=Dir(A+3.75), Tangent=V::UpVector^N;
        const V P=N*195+V(0,0,3.6);
        if(I%3==0) Inlays.Gem(P,V(4.6,4.6,1.5),Linen,6);
        else
        {
            const V High=P+N*9,Low=P-N*9;
            Inlays.Beam(Low,High,2.2,Linen);
            Inlays.Beam(I%2?High:Low,P+Tangent*8,2.2,Linen);
            if(I%4!=1) Inlays.Beam(P,P-Tangent*6+N*6,2.2,Linen);
        }
        if(I%6) Town.Gem(N*235+V(0,0,3),V(4,4,2),Brass,6);
        else
        {
            const V Hub=Dir(A)*234+V(0,0,4.1);
            Band(A-4.4,A+4.4,213,258,4,4,Slate);
            for(int J=0;J<8;++J)
            {
                const V Apex=Hub+Dir(A+J*45)*(J%2?11:21);
                Town.Face(Hub+Dir(A+J*45-22.5)*6,Apex,Hub+Dir(A+J*45+22.5)*6,Gold);
            }
            Inlays.Gem(Hub,V(5,5,2),Linen,8);
        }
    }
    LightAt(V(0,0,98),Dye(0x64cfee),480,21300,EMarketGlow::Fountain);
    Flush();
    auto* Glow=UMaterialInstanceDynamic::Create(Owner.Paint,&Owner);
    Glow->SetVectorParameterValue(TEXT("Radiance"),C(16300,96000,132000));
    Town=MoveTemp(Inlays);
    Flush(Glow)->SetCastShadow(false);
    if(!Owner.PortalPaint) return;
    Frame(MarketPortal::Base,MarketPortal::Yaw);
    const V Heart(0,0,2.8);
    TArray<FVector2D> UV;
    for(int I=0;I<64;++I)
    {
        const V A=Dir(I*360./64.),B=Dir((I+1)*360./64.);
        Town.Face(Heart,Heart+A*171,Heart+B*171,C::White);
        UV.Emplace(0,0);
        UV.Emplace(A.Y,A.X);
        UV.Emplace(B.Y,B.X);
    }
    Flush(Owner.ClimateMaterial(Owner.PortalPaint),&UV)->SetCastShadow(false);
}
