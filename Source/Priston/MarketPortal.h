#pragma once
#include "CoreMinimal.h"

// Every waystone is a passable inlay in the existing street. No doorway,
// overlap trigger or destination is required until two cities are linked.
namespace MarketPortal
{
inline const FVector Base(-1840,945,0);
inline constexpr double Yaw=157.;
inline constexpr double Radius=266.;
inline FVector Local(double X,double Y,double Z)
{
    return Base+FVector(X,Y,Z).RotateAngleAxis(Yaw,FVector::UpVector);
}
inline FVector Landing() { return Base; }
inline bool OnSeal(FVector P) { return FMath::Abs(P.Z-Base.Z)<24 && FVector::DistSquared2D(P,Base)<=FMath::Square(Radius); }
inline bool Near(FVector P) { return FVector::DistSquared2D(P,Base)<FMath::Square(Radius+75.); }
}
