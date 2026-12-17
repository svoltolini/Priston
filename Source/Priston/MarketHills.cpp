#include "PristonPerf.h"
#include "MarketBuilder.h"
#include "Materials/MaterialInstanceDynamic.h"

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
    // A low forested shelf, a broken near ridge and a taller, offset
    // watershed. Vary the passes by bearing rather than enclosing the
    // town in a level ring of mountains.
    const double Angle=FMath::Atan2(P.Y,P.X);
    const double Crest=46500.+4200.*FMath::Sin(Angle*5.)+Stone(5100)*1570.;
    const double Crown=FMath::Max(0.,1.-FMath::Abs(R-Crest)/13300.);
    const double Range=FMath::SmoothStep(25600.,42300.,R);
    const double Pass=.52+.27*FMath::Cos(Angle*3.-2.8)+.18*FMath::Sin(Angle*7.+1.7);
    const double Teeth=1.-FMath::Abs(Stone(3950)+.22*Stone(1320)+.11*Stone(548));
    // Folded ridges and glacial saddles behind the inhabited shore.
    const double Fold=FMath::Pow(1.-FMath::Abs(Stone(2430)+.15*Stone(570)),3.);
    const double Saddle=FMath::Cos(Angle*13+.3)*FMath::Cos(Angle*4.1);
    const double Summit=2250.+Crown*(Fold*1720.+Saddle*1420.)+Pass*(5410.+Crown*6420.)+Stone(9800)*3760.+
        Teeth*Teeth*1390.+Stone(1220)*644+Stone(416)*310+Stone(182)*148;
    const double Spur=1080+965*Stone(3280)+612*Stone(1360)+199*Stone(660)+84*Stone(264);
    const double Foreland=FMath::SmoothStep(24200.,27500.,R)*(1.-FMath::SmoothStep(29200.,34000.,R))*
        FMath::Max(0.,690.+797.*FMath::Cos(Angle*8.+.46)+423.*Stone(2300));
    // Irregular wooded shore beyond the outer two quays. Keep the ground
    // below water level until it has cleared all of the built land.
    const double Lateral=FMath::SmoothStep(18550.,21200.,FMath::Abs(P.X));
    const double Bank=Lateral*(560.+315.*Stone(1450)+92.*Stone(636));
    const double Cove=1.-FMath::SmoothStep(9750.,15100.,P.Y+1880.*Stone(1540));
    return -245+Bank*Cove+Foreland+FMath::SmoothStep(23100.,26600.,R)*FMath::Lerp(Spur,Summit,Range);
}
}

void FMarketBuilder::Highlands()
{
    PRISTON_PERF_SCOPE(Highlands);
    Frame();
    // One continuous 360 degree basin. Sample the same angular seam on
    // both sides and flush it in sectors so the far side can be culled.
    constexpr int Spokes=1280, Steps=181;
    const bool Vale=Owner.IsVale();
    auto Point=[Vale](int I,int J)
    {
        const double Angle=2*UE_DOUBLE_PI*(I%Spokes)/Spokes;
        const double R=6150+J*289.;
        V P(R*FMath::Cos(Angle),R*FMath::Sin(Angle),0);
        P.Z=Mountain(P);
        if(Vale)
        {
            P.Z=FMath::Lerp(-1300.,P.Z,FMath::SmoothStep(21400.,25100.,R));
            P.X*=1.56;
            P.Y*=1.26;
        }
        return P;
    };
    // At each spoke the normal uses the previous and next spoke. Reuse the
    // same samples and keep the extra radial points for the boundary normals.
    constexpr int Stride=Steps+3;
    TArray<V> Cache;
    Cache.SetNumUninitialized(3*Stride);
    auto Row=[&](int I){ return Cache.GetData()+((I+1)%3)*Stride+1; };
    auto Fill=[&](int I)
    {
        V* Values=Row(I);
        for(int J=-1;J<=Steps+1;++J) Values[J]=Point(I,J);
    };
    Fill(-1);
    Fill(0);
    FRandomStream Ridge(529);
    for(int Sector=0;Sector<16;++Sector)
    {
        for (int I=Sector*(Spokes/16);I<=(Sector+1)*(Spokes/16);++I)
        {
            Fill(I+1);
            const V *Previous=Row(I-1), *Current=Row(I), *Next=Row(I+1);
            for(int J=0;J<=Steps;++J)
            {
                const V P=Current[J];
                const V N=((Current[J+1]-Current[J-1])^(Next[J]-Previous[J])).GetSafeNormal();
                const float Slope=FMath::Clamp(N.Z,0.,1.);
                const float Height=P.Z+Ridge.FRandRange(-96,96);
                const float Glade=FMath::SmoothStep(-.28f,.39f,FMath::PerlinNoise2D(FVector2D(P.X,P.Y)/1350.))*
                    FMath::SmoothStep(.67f,.98f,Slope)*(1-FMath::SmoothStep(510.f,1930.f,Height));
                const C Pine=FMath::Lerp(FMath::Lerp(Dye(0x1e302e),Dye(0x414d38),Slope),Dye(0x758348),Glade);
                const float Strata=.66f*Slope+.34f*FMath::Abs(FMath::PerlinNoise2D(FVector2D(P.X+P.Z*.55,P.Y)/1238.));
                const C Shale=FMath::Lerp(Dye(0x18222c),Dye(0x82888b),Strata);
                const float Line=FMath::SmoothStep(1640.f,3650.f,Height+925*(1-Slope));
                const float Seam=FMath::PerlinNoise2D(FVector2D(P.Z+P.X*.3,P.Y*.3)/613.);
                const C Scree=FMath::Lerp(Shale,Dye(0x617080),FMath::Clamp(.33f+Seam*.41f,0.f,.75f));
                const C Tint=FMath::Lerp(Pine,Scree,Line)*Ridge.FRandRange(.74f,1.13f);
                const int K=Town.Points.Num();
                Town.Vertex(P,N,Tint);
                if (J && I>Sector*(Spokes/16))
                    Town.Indices.Append({K-Steps-2,K,K-Steps-1,K-Steps-2,K-1,K});
            }
        }
        Town.FinishSince(0,FFacets::EFinish::Cliffs);
        Flush();
    }

    // Three crossed sprays per distant tree. Batch by bearing, so a camera
    // facing the lake never submits the woodland behind the orchard.
    auto* Needles=Owner.ClimateMaterial(Owner.LeafPaint);
    FRandomStream Forest(3984);
    for(int Sector=0;Sector<24;++Sector)
    {
        TArray<FVector2D> UV;
        for(int I=0;I<1170;++I)
        {
            const double Azimuth=(Sector+Forest.FRand())*15.;
            const V Out=V::ForwardVector.RotateAngleAxis(Azimuth,V::UpVector);
            V Root=Out*Forest.FRandRange(14900.f,36700.f);
            if(FMath::Abs(Root.X)<18870 && Root.Y>-15400 && Root.Y<21600) continue;
            Root.Z=Mountain(Root);
            if(Vale)
            {
                const double R=Root.Size2D();
                if(R<23200) continue;
                Root.Z=FMath::Lerp(-1300.,Root.Z,FMath::SmoothStep(21400.,25100.,R));
                Root.X*=1.56;
                Root.Y*=1.26;
            }
            if(Root.Z<-133 || Root.Z>3950) continue;
            float Thicket=FMath::PerlinNoise2D(FVector2D(Root.X,Root.Y)/1100.);
            if(Thicket<-.21f && Forest.FRand()>.26f) continue;
            const float Scrub=FMath::SmoothStep(1540.f,4010.f,float(Root.Z));
            if(Forest.FRand()<.83f*Scrub) continue;
            const double H=Forest.FRandRange(420.f,1250.f)*(1.-.63*Scrub)*(1.04+.33*Thicket);
            Root.Z-=H*.063;
            V Tip=Root+V(Forest.FRandRange(-28,31),Forest.FRandRange(-27,27),H);
            const C Tint=FMath::Lerp(Dye(0x0d221d),I%5?Dye(0x535f37):Dye(0x366065),Forest.FRand());
            const double Spin=Forest.FRandRange(0,180);
            const double U=I%2 ? 10.5 : 10.;
            for(int J=0;J<3;++J)
            {
                const V Axis=V::ForwardVector.RotateAngleAxis(Spin+60.*J,V::UpVector);
                const V Arm=Axis*(H*Forest.FRandRange(.19f,.29f));
                const V Left=(V::UpVector-Axis*.71).GetSafeNormal();
                const V Right=(V::UpVector+Axis*.71).GetSafeNormal();
                Town.RoundQuad(Root-Arm,Root+Arm,Tip+Arm,Tip-Arm,Tint,Left,Right);
                UV.Append({FVector2D(U+.001,.998),FVector2D(U+.499,.998),
                           FVector2D(U+.499,.002),FVector2D(U+.001,.002)});
            }
        }
        Flush(Needles,&UV,false);
    }
}
