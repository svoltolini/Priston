#pragma once
#include "CoreMinimal.h"
#include "MarketPortal.h"

namespace MarketShore
{
struct FBank
{
    int Left, Right, Inland, Shore;
    int Jetty;
};
// Shared by the terrain, wildlife and sound. The civic peninsula extends
// from the original western quay and leaves the central pier unobstructed.
inline constexpr FBank Banks[]={
    {-18500,-14800,-9900,9600,0}, {-14800,-10600,-13500,12650,-12500},
    {-10600,-5950,-14800,9150,-7970}, {-5950,2050,-13000,6900,830},
    {2850,5950,-13000,MarketPortal::QuayEnd,0}, {5950,10100,-13300,8700,8000},
    {10100,14500,-15000,12050,0}, {14500,18100,-15000,13900,16150}
};
inline constexpr double WaterZ=-168.;
inline double Shoreline(double X)
{
    if(X>=-5950 && X< -250) return 13150;
    for(const auto& B:Banks) if(X>=B.Left && X<B.Right) return B.Shore;
    return 6900;
}

inline FVector NearestLake(FVector P)
{
    FVector Best(P.X,FMath::Max(P.Y,Shoreline(P.X)),WaterZ);
    // Also hear the water around the sides of headlands.
    auto Check=[&](double X)
    {
        const FVector Q(X,FMath::Max(P.Y,Shoreline(X)),WaterZ);
        if(FVector::DistSquared2D(P,Q)<FVector::DistSquared2D(P,Best)) Best=Q;
    };
    for(const auto& B:Banks) { Check(B.Left+1); Check(B.Right-1); }
    Check(-249);
    return Best;
}
inline bool OpenWater(FVector P)
{
    if(P.Y<Shoreline(P.X)+150) return false;
    for(const auto& B:Banks)
        if(B.Jetty && FMath::Abs(P.X-B.Jetty)<775 && P.Y<B.Shore+1670) return false;
    return true;
}
}
