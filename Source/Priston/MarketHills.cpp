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
    const double Ridge=FMath::SmoothStep(12700.,25900.,R);
    const double Teeth=1-FMath::Abs(Stone(3180)+Stone(810)*.24);
    const double Summit=2620+Stone(5460)*2330+Teeth*Teeth*1010+Stone(1460)*526+
        Stone(570)*277+Stone(295)*106+Stone(110)*42;
    const double Spur=885+510*Stone(2670)+282*Stone(1260)+108*Stone(624)+57*Stone(251);
    return -162+FMath::SmoothStep(8100.,11900.,R)*FMath::Lerp(Spur,Summit,Ridge);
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
        const double R=7890+J*284.;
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
                const C Pine=FMath::Lerp(Dye(0x203f35),Dye(0x556b49),Slope);
                const C Shale=FMath::Lerp(Dye(0x283a4b),Dye(0x768596),Slope*Slope);
                const float Snow=FMath::SmoothStep(3410.f,4110.f,Height+940*(Slope-.65f));
                const C Rock=FMath::Lerp(Pine,Shale,FMath::SmoothStep(1200.f,2120.f,Height+560*(1-Slope)));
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
    for(int I=0;I<1450;++I)
    {
        const double Azimuth=(I+Ridge.FRandRange(-4,4))*360./1450.;
        const V Out=V::ForwardVector.RotateAngleAxis(Azimuth,V::UpVector);
        const double Wall=6210/FMath::Max(FMath::Abs(Out.X),FMath::Abs(Out.Y));
        const double Reach=Ridge.FRandRange(Wall,14300);
        V Root=Out*Reach;
        Root.Z=Mountain(Root)-35;
        const double H=Ridge.FRandRange(480,1150)*(1-.000022*(Reach-Wall));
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
                V Next=Base+A.RotateAngleAxis(360.*J/14.,V::UpVector)*(J%2 ? .63 : 1.);
                if (J!=14) Next.Z+=R*Ridge.FRandRange(-.25,.26);
                Town.Face(Last,Next,Apex,Shade*Ridge.FRandRange(.73f,1.26f));
                Last=Next;
            }
        }
        if (I%90==89) Flush();
    }
    Flush();
}
