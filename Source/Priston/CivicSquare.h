#pragma once
#include "CoreMinimal.h"

// Common placement data for construction, click targets and future services.
// The building faces local −X. Keep the landing outside the entrance steps.
namespace CivicSquare
{
enum class EOffice : uint8 { Bank, Assembly, Registry, Treasury };
struct FOffice
{
    EOffice Kind;
    FName Id;
    const TCHAR* Name;
    FVector Centre;
    double Yaw, Depth, HalfWidth, Height;
    FVector Landing() const
    {
        return Centre+FRotator(0,Yaw,0).RotateVector(FVector(-Depth-365,0,0));
    }
};
inline const FOffice Offices[]={
    {EOffice::Bank,TEXT("Priston.Bank"),TEXT("Priston National Bank"),{-4930,10350,0},180,650,1500,1240},
    {EOffice::Assembly,TEXT("Priston.Assembly"),TEXT("Priston Assembly"),{-1260,10350,0},0,650,1340,945},
    {EOffice::Registry,TEXT("Priston.Registry"),TEXT("City Registry"),{-4610,7400,0},-90,355,925,696},
    {EOffice::Treasury,TEXT("Priston.Treasury"),TEXT("Priston Treasury"),{-1570,7400,0},-90,355,895,750}
};
inline const FOffice& Bank() { return Offices[0]; }
inline bool Contains(FVector P) { return P.X>=-5950 && P.X<=-250 && P.Y>6900 && P.Y<=13150; }
}
