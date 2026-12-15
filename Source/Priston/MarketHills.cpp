#include "MarketBuilder.h"

using namespace MarketArt;

namespace
{
double Mountain(V P)
{
    const FVector2D XY(P.X,P.Y);
    auto Stone=[&](double Width)
    {
        return FMath::PerlinNoise2D(XY/Width+FVector2D(2.17,4.51));
    };
    const double R=P.Size2D();
    // Separate wooded spurs below the scree from the crags at the snow line.
    const double Ridge=FMath::SmoothStep(27100.,43200.,R);
    const double Teeth=1-FMath::Abs(Stone(3180)+Stone(810)*.24);
    const double Summit=2620+Stone(5460)*2330+Teeth*Teeth*1010+Stone(1460)*526+
        Stone(570)*277+Stone(295)*106+Stone(110)*42;
    const double Spur=885+510*Stone(2670)+282*Stone(1260)+108*Stone(624)+57*Stone(251);
    // Irregular wooded shore beyond the outer two quays. Keep the ground
    // below water level until it has cleared all of the built land.
    const double Lateral=FMath::SmoothStep(18550.,21200.,FMath::Abs(P.X));
    const double Bank=Lateral*(560.+315.*Stone(1450)+92.*Stone(636));
    const double Cove=1.-FMath::SmoothStep(9750.,15100.,P.Y+1880.*Stone(1540));
    return -245+Bank*Cove+FMath::SmoothStep(23100.,26600.,R)*FMath::Lerp(Spur,Summit*1.79,Ridge);
}
}

void FMarketBuilder::Highlands()
{
    Frame();
    // One continuous 360 degree basin. Sample the same angular seam on
    // both sides and flush it in sectors so the far side can be culled.
    constexpr int Spokes=896, Steps=78;
    auto Point=[](int I,int J)
    {
        const double Angle=2*UE_DOUBLE_PI*(I%Spokes)/Spokes;
        const double R=6150+J*532.;
        V P(R*FMath::Cos(Angle),R*FMath::Sin(Angle),0);
        P.Z=Mountain(P);
        return P;
    };
    FRandomStream Ridge(529);
    for(int Sector=0;Sector<16;++Sector)
    {
        for (int I=Sector*56;I<=(Sector+1)*56;++I)
        {
            for(int J=0;J<=Steps;++J)
            {
                V P=Point(I,J);
                const V N=((Point(I,J+1)-Point(I,J-1))^(Point(I+1,J)-Point(I-1,J))).GetSafeNormal();
                const float Slope=FMath::Clamp(N.Z,0.,1.);
                const float Height=P.Z+Ridge.FRandRange(-96,96);
                const float Glade=FMath::SmoothStep(-.28f,.39f,FMath::PerlinNoise2D(FVector2D(P.X,P.Y)/1350.))*
                    FMath::SmoothStep(.67f,.98f,Slope)*(1-FMath::SmoothStep(510.f,1930.f,Height));
                const C Pine=FMath::Lerp(FMath::Lerp(Dye(0x203f35),Dye(0x556b49),Slope),Dye(0x809654),Glade);
                const C Shale=FMath::Lerp(Dye(0x283a4b),Dye(0x768596),Slope*Slope);
                const float Snow=FMath::SmoothStep(5820.f,7210.f,Height+940*(Slope-.65f));
                const C Rock=FMath::Lerp(Pine,Shale,FMath::SmoothStep(1800.f,3490.f,Height+560*(1-Slope)));
                const C Tint=FMath::Lerp(Rock,Dye(0xe6e7ec),Snow)*Ridge.FRandRange(.79f,1.11f);
                const int K=Town.Points.Num();
                Town.Vertex(P,N,Tint);
                if (J && I>Sector*56)
                    Town.Indices.Append({K-Steps-2,K,K-Steps-1,K-Steps-2,K-1,K});
            }
        }
        Flush();
    }

    // Broken whorls of branches keep the skyline irregular when looking
    // through the gaps between houses. Denser, shorter firs climb the slope.
    for(int I=0;I<2730;++I)
    {
        const double Azimuth=(I+Ridge.FRandRange(-4,4))*360./1450.;
        const V Out=V::ForwardVector.RotateAngleAxis(Azimuth,V::UpVector);
        const double Wall=24100.;
        const double Reach=I<1450 ? Ridge.FRandRange(Wall,29700) : Ridge.FRandRange(14100,23900);
        V Root=Out*Reach;
        if(I>=1450)
        {
            // The lake and the city lie inside this open arc. Scatter
            // closer groves in the meadows below the mountain forest.
            if(FMath::Abs(Root.X)<18900 && Root.Y>-15400) continue;
            if(Root.Y>6350 && Mountain(Root)<-118) continue;
        }
        Root.Z=Mountain(Root)-35;
        // Scatter scree, juniper and smaller firs along the broken tree line.
        // Keep the public streets and lake surface free of rock outcrops.
        if(I>=1450 && Root.Z>-176 && Ridge.FRand()<.61f)
        {
            for(int K=0;K<5;++K)
            {
                V P=Root+V(Ridge.FRandRange(-284,284),Ridge.FRandRange(-285,284),0);
                P.Z=Mountain(P)-16;
                if(P.Z<-173 || (FMath::Abs(P.X)<18840 && P.Y>-15340)) continue;
                const double W=Ridge.FRandRange(58,208);
                if(K%2) Town.Crown(P,V(W,W*.96,W*.68),K==1?Moss:Leaf);
                else Town.Gem(P,V(W,W*.69,W*.71),Dye(0x59605b)*Ridge.FRandRange(.6,1.4),5);
            }
        }
        const double H=Ridge.FRandRange(630,1580)*(1-.000022*(Reach-Wall))*(I>=1450?Ridge.FRandRange(.43,1.05):1.);
        const C Shade=FMath::Lerp(Dye(0x112d2b),Dye(0x456245),Ridge.FRand());
        const V Tip(Ridge.FRandRange(-39,45),Ridge.FRandRange(-41,34),H);
        Town.Beam(Root,Root+Tip*.58,19,Dark);
        for (int Layer=0;Layer<6;++Layer)
        {
            const V Apex=Root+Tip*(.58+.084*Layer);
            V Base=Root+Tip*(.16+.12*Layer);
            const double R=H*(.175-.021*Layer);
            const V A=V::ForwardVector.RotateAngleAxis(31.*Layer,V::UpVector)*R;
            V Last=Base+A;
            for (int J=1;J<=14;++J)
            {
                V Next=Base+A.RotateAngleAxis(360.*J/14.,V::UpVector)*(J%2 ? .63 : J==14 ? 1. : Ridge.FRandRange(.84,1.21));
                if (J!=14) Next.Z+=R*Ridge.FRandRange(-.25,.26);
                Town.Face(Last,Next,Apex,Shade*Ridge.FRandRange(.73f,1.26f));
                Last=Next;
            }
        }
        if (Town.Points.Num()>45000) Flush();
    }
    Flush();
}
