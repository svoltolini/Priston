#pragma once
#include "CoreMinimal.h"

// Negative distances are inside the public carriageway. Geometry, lights
// and the automated clearance check all use the same plan in centimetres.
namespace MarketRoutes
{
inline FVector Bunting(int Side, double T)
{
    return FVector(1236+420*T,Side*(1036+1090*T),429-82*FMath::Sin(T*UE_DOUBLE_PI));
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

inline double Verge(double X, double Y)
{
    const double Side=FMath::Abs(Y);
    const double Radial=FMath::Sqrt(X*X+Y*Y)-674.;
    const double Main=FMath::Max3(FMath::Abs(Y-Bend(X))-Width(X),-X-5320.,X-3950.);
    const double Lanes=FMath::Max(FMath::Abs(Side-3600.)-224.,FMath::Abs(X)-4830.);
    // The two towpaths run past the bridge mouths. Keep clear of the
    // row of trees and seats along the inland edges.
    const double Towpath=FMath::Abs(FMath::Abs(X-2450.)-546.)-87.;
    const double North=FMath::Max3(FMath::Abs(X-300.)-208.,-Y,Y-2120.);
    const double South=FMath::Max3(FMath::Abs(X+74.)-288.,Y,-Y-1380.);
    const double West=FMath::Max(FMath::Abs(X+4590.)-158.,Side-3600.);
    return FMath::Min(FMath::Min3(Radial,Main,Lanes),FMath::Min(FMath::Min3(Towpath,North,South),West));
}
}
