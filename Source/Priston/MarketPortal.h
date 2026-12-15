#pragma once
#include "CoreMinimal.h"

// One sealed destination in Sunwell. The arrival point is on the market
// side, clear of the steps. There is no destination map or travel trigger.
namespace MarketPortal
{
inline const FName Tag(TEXT("Priston.Starwater"));
inline const FVector Base(-1900,1010,0);
inline constexpr double Yaw=157.;
inline FVector Local(double X,double Y,double Z)
{
    return Base+FVector(X,Y,Z).RotateAngleAxis(Yaw,FVector::UpVector);
}
inline FVector Landing() { return Local(-386,0,0); }
inline bool Near(FVector P) { return FVector::DistSquared2D(P,Base)<FMath::Square(524.); }
}
