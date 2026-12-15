#include "MarketPortal.h"
#include "MarketBuilder.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace MarketArt;

void FMarketBuilder::Starwater()
{
    Flush();
    Frame(MarketPortal::Base,MarketPortal::Yaw);
    const V Heart(0,0,276);
    const C Slate=Dye(0x34404a), Copper=Dye(0x446b66), Cream=Dye(0xe7d7ab);
    FRandomStream Chisel(343);
    FFacets Inlays;
    Inlays.Frame=Town.Frame;
    // The core is sealed. One tagged volume catches a click on either face.
    Solid(V(0,0,279),V(180,682,558),true,false,MarketPortal::Tag);
    Solid(V(0,0,21),V(313,737,42),false,false,MarketPortal::Tag);
    for(int I=0;I<3;++I)
    {
        Town.Box(V(0,0,7+14*I),V(318-45*I,734-39*I,14),I==1?Slate:Stone);
        for(int S:{-1,1}) Town.Box(V(S*(159-22.5*I),0,12+14*I),V(3,727-39*I,4),Brass);
    }
    // Wedge-shaped voussoirs and overlapping metal bands. All radii use
    // the same axis as the UVs of the water in the aperture.
    auto Dir=[](double A) { return V::RightVector.RotateAngleAxis(A,V::ForwardVector); };
    auto Arc=[&](double A,double B,double Inner,double Outer,double Depth,C Colour)
    {
        const V X(Depth,0,0), U=Dir(A), W=Dir(B);
        const V L=Heart+U*Inner,R=Heart+U*Outer,H=Heart+W*Outer,G=Heart+W*Inner;
        Town.Quad(L+X,R+X,H+X,G+X,Colour);
        Town.Quad(L-X,G-X,H-X,R-X,Colour);
        Town.Quad(L-X,R-X,R+X,L+X,Colour*.75f);
        Town.Quad(H-X,G-X,G+X,H+X,Colour*.75f);
        Town.Quad(R-X,H-X,H+X,R+X,Colour);
        Town.Quad(G-X,L-X,L+X,G+X,Colour*.64f);
    };
    for(int I=0;I<48;++I)
    {
        const double A=7.5*I;
        Arc(A,A+7.5,183,250,46,Slate);
        Arc(A+.12,A+7.38,193,218,56,Copper);
        Arc(A,A+7.5,187,193,59,Gold);
        Arc(A,A+7.5,218,225,58,Brass);
        Arc(A+.09,A+7.41,225,269,52,(I%2 ? Light:Stone)*Chisel.FRandRange(.86,1.09));
        Arc(A,A+7.5,269,276,54,Slate);
        const V N=Dir(A+3.75), Tangent=V::ForwardVector^N;
        for(int S:{-1,1})
        {
            const V Front=Heart+V(57*S,0,0);
            const V P=Front+N*205;
            if(I%3==0) Inlays.Gem(P,V(5),Linen,6);
            else
            {
                const V High=P+N*9,Low=P-N*9;
                Inlays.Beam(Low,High,2.2,Linen);
                Inlays.Beam(I%2?High:Low,P+Tangent*8,2.2,Linen);
                if(I%4!=1) Inlays.Beam(P,P-Tangent*6+N*6,2.2,Linen);
            }
            Town.Gem(Front+N*247,V(6),I%6?Brass:Gold,6);
        }
        if(I%6==0 && I!=36)
        {
            Arc(A-4.5,A+4.5,222,283,64,Slate);
            for(int S:{-1,1})
            {
                const V Front=Heart+V(S*69,0,0);
                for(int K:{-1,1})
                {
                    Town.Beam(Front+Dir(A)*226,Front+Dir(A+K*4)*251,6,Gold);
                    Town.Beam(Front+Dir(A)*279,Front+Dir(A+K*4)*251,6,Gold);
                }
                Inlays.Gem(Front+Dir(A)*251,V(7,10,10),Linen,6);
            }
        }
    }
    // Paired buttresses, fluted pillars and small beacon spires.
    for(int S:{-1,1})
    {
        const V Foot(0,S*299,42);
        for(int K=0;K<5;++K)
            Town.Box(Foot+V(0,0,13+26*K),V(151-K*10,111-K*6,25),K%2?Stone:Light);
        Town.Ring(Foot+V(0,0,126),78,66,21,8,Slate);
        Town.Ring(Foot+V(0,0,147),49,42,212,12,Copper);
        for(int J=0;J<8;++J)
        {
            const V D=V::ForwardVector.RotateAngleAxis(45*J,V::UpVector);
            Town.Beam(Foot+D*49+V(0,0,152),Foot+D*42+V(0,0,353),6,Brass);
        }
        for(int H:{149,169,331,349}) Town.Ring(Foot+V(0,0,H),56,56,8,12,Gold);
        Town.Ring(Foot+V(0,0,357),50,71,25,8,Stone);
        Town.Ring(Foot+V(0,0,382),71,55,14,8,Light);
        Town.Ring(Foot+V(0,0,396),52,24,58,8,Slate);
        Town.Ring(Foot+V(0,0,454),25,21,8,8,Gold);
        Inlays.Gem(Foot+V(0,0,487),V(17,17,32),Linen,8);
        Town.Ring(Foot+V(0,0,513),11,0,32,8,Brass);
        Town.Rafter(Foot+V(0,0,73),V(0,S*157,62),45,Slate);
        LightAt(V(S*129,0,229),Dye(0x57d9ff),575,38600,EMarketGlow::Fountain);
    }
    // Raised eight-pointed sun and brass crown above the centre stone.
    for(int S:{-1,1})
    {
        const V Hub(S*79,0,552);
        for(int J=0;J<8;++J)
        {
            const double A=45*J;
            const V Apex=Hub+Dir(A)*(J%2 ? 45:72);
            Town.Beam(Apex,Hub+Dir(A-22.5)*23,6,Gold);
            Town.Beam(Apex,Hub+Dir(A+22.5)*23,6,Gold);
        }
        Town.Gem(Hub,V(18,30,30),Brass,9);
        Inlays.Gem(Hub+V(13*S,0,0),V(12,20,20),Cream,9);
    }
    Flush();
    auto* Lapis=UMaterialInstanceDynamic::Create(Owner.Paint,&Owner);
    Lapis->SetVectorParameterValue(TEXT("Radiance"),C(16300,96000,132000));
    Town=MoveTemp(Inlays);
    Flush(Lapis)->SetCastShadow(false);
    if(!Owner.PortalPaint) return;
    Frame(MarketPortal::Base,MarketPortal::Yaw);
    TArray<FVector2D> UV;
    for(int I=0;I<64;++I)
    {
        const V A=Dir(I*360./64.),B=Dir((I+1)*360./64.);
        Town.Face(Heart,Heart+A*186,Heart+B*186,C::White);
        UV.Emplace(0,0);
        UV.Emplace(A.Y,A.Z);
        UV.Emplace(B.Y,B.Z);
    }
    Flush(Owner.ClimateMaterial(Owner.PortalPaint),&UV)->SetCastShadow(false);
}
