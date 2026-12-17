#pragma once
#include "CoreMinimal.h"
#include "MarketPortal.h"

// Negative distances are inside the public carriageway. Geometry, lights
// and the automated clearance check all use the same plan in centimetres.
namespace MarketRoutes
{
inline const FVector Landing(830,8110,0);
inline const FVector Market(-555,-136,0);
inline constexpr double GateX=-5550.;
inline constexpr int WallEnd=2480;
inline const FVector Hearth(-6750,0,0);
inline constexpr int MillBridge=-10800;
inline const FVector Mill(3250,MillBridge,0);
inline const FVector WheelHub(2703,MillBridge+1000,37);
inline constexpr float WheelDegrees=11.5f;
inline double Crown(double X)
{
    return FMath::Max(0.,92.*(1.-FMath::Square((X-2450.)/400.)));
}
inline constexpr int CrossStreets[]={MillBridge,-7200,-3600,3600,6230};
inline const FName GateDoor(TEXT("SunGateDoor"));

inline FVector Bunting(int Side, double T)
{
    // The western line follows the edge of the red awning and leaves
    // the tavern sign, door and landing visible from the square.
    return FVector(1236+(Side<0 ? -271 : 420)*T,Side*(1036+1090*T),429-82*FMath::Sin(T*UE_DOUBLE_PI));
}

// The four projecting arms are fixed to the piers, clear of the bridge deck.
inline FVector Standard(int Bank, int Side)
{
    return FVector(2450+Bank*200,Side*416,357);
}

inline FVector Crossbar(int Bank, int Side)
{
    return FVector(-Bank*.82,Side*.572,0);
}

inline double Bend(double X)
{
    return 116.*FMath::Square(FMath::Sin(UE_DOUBLE_PI*FMath::Clamp((-X-1100.)/4120.,0.,1.)));
}

inline double Width(double X)
{
    return 334.-151.*(1.-FMath::SmoothStep(-5250.,-4320.,X))+
        16.*FMath::SmoothStep(960.,1710.,X)-104.*FMath::SmoothStep(3100.,3910.,X);
}

// Three winding streets climb each bank. Paving, façades and lampposts
// all use the same centreline so the verges follow the bends.
inline double LakeLane(int Street, double Y)
{
    const double Offset=Street==0 ? 7950. : Street==1 ? 12550. : 16200.;
    return Offset+351.*FMath::Sin(Y*.00042+Street*1.76)+149.*FMath::Sin(Y*.00083);
}

inline double LakeVerge(double X, double Y)
{
    const double Run=FMath::Abs(X);
    double Edge=1.e6;
    for(int Crossroad : CrossStreets)
        Edge=FMath::Min(Edge,FMath::Abs(Y-Crossroad)-224.);
    if (X>=-5950 && X<=-250 && Y>5950)
    {
        const double Axis=FMath::Abs(X+3100.);
        const double Avenue=Axis-338.;
        const double Plaza=FMath::Max(Axis-1250.,FMath::Abs(Y-10350.)-1910.);
        const double Quay=FMath::Abs(Y-12540.)-254.;
        const double Approach=FMath::Max(FMath::Abs(Y-8120.)-192.,Axis-1890.);
        Edge=FMath::Min(Edge,FMath::Min(FMath::Min(Avenue,Plaza),FMath::Min(Quay,Approach)));
    }
    if(X>=2850 && X<=5950 && Y>6200)
    {
        const double Axis=FMath::Abs(X-MarketPortal::Base.X);
        const double Court=FMath::Max(Axis-816.,FMath::Abs(Y-MarketPortal::Base.Y)-940.);
        Edge=FMath::Min3(Edge,Court,Axis-261.);
    }
    if(Run>5950)
    {
        // Align with the narrow arch and fan out onto the orchard road.
        const double GateWidth=150.+101.*FMath::SmoothStep(160.,730.,FMath::Abs(X-GateX));
        Edge=FMath::Min(Edge,FMath::Abs(Y)-GateWidth);
        const double Radius=FVector::Dist2D(FVector(X,Y,0),Hearth);
        Edge=FMath::Max(FMath::Min(Edge,Radius-568.),253.-Radius);
        for(int Lane=0;Lane<3;++Lane)
            Edge=FMath::Min(Edge,FMath::Abs(Run-LakeLane(Lane,Y))-249.);
    }
    else if(Y<-5950)
    {
        for(int Lane : {-4520,-1580,0,5160})
            Edge=FMath::Min(Edge,FMath::Abs(X-Lane)-186.);
    }
    if (X>10100 && Y<-10500)
    {
        // The college sits at the head of the last cross street. End the
        // two winding lanes at its entrance and leave the reading court open.
        const double Axis=FMath::Abs(X-14100.);
        if(Y<-11100) Edge=FMath::Max(Edge,-Y-11100.);
        const double Court=FMath::Max(Axis-1020.,FMath::Abs(Y+12000.)-1020.);
        const double Boulevard=FMath::Max(Axis-257.,Y+9730.);
        Edge=FMath::Min3(Edge,Court,Boulevard);
    }
    return Edge;
}

inline double Verge(double X, double Y)
{
    if (FMath::Abs(X)>5950 || FMath::Abs(Y)>5950)
        return FMath::Min(LakeVerge(X,Y),FMath::Abs(FMath::Abs(X-2450.)-546.)-87.);
    const double Side=FMath::Abs(Y);
    const double Radial=FMath::Sqrt(X*X+Y*Y)-674.;
    const double Throat=FMath::Lerp(150.,Width(X),FMath::SmoothStep(-5380.,-5080.,X));
    const double Main=FMath::Max(FMath::Abs(Y-Bend(X))-Throat,X-3950.);
    const double Lanes=FMath::Abs(Side-3600.)-224.;
    // The two towpaths run past the bridge mouths. Keep clear of the
    // row of trees and seats along the inland edges.
    const double Towpath=FMath::Abs(FMath::Abs(X-2450.)-546.)-87.;
    const double North=FMath::Max3(FMath::Abs(X-300.)-208.,-Y,Y-2120.);
    const double South=FMath::Max3(FMath::Abs(X+74.)-288.,Y,-Y-1380.);
    const double West=FMath::Max(FMath::Abs(X+4590.)-158.,Side-3600.);
    const double Inner=FMath::Min(FMath::Min3(Radial,Main,Lanes),FMath::Min(FMath::Min3(Towpath,North,South),West));
    // Continue the upper river lanes into the old yards and the rear
    // cathedral street into the east bank, without abrupt changes of colour.
    const double Rear=FMath::Max(5620.-X,Side-251.);
    double Feed=1.e6;
    for(int X0 : {-4520,-1580,0,5160})
        Feed=FMath::Min(Feed,FMath::Max(FMath::Abs(X-X0)-186.,Y+5060.));
    return FMath::Min3(Inner,Rear,Feed);
}
}
