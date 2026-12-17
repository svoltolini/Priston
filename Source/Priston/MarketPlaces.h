#pragma once
#include "CivicSquare.h"

namespace MarketPlaces
{
enum ERoom : uint8 { Outdoors, Bank, Library, Inn, Count };
inline const FVector Tavern(1260,-2680,0);
inline constexpr double InnYaw=-105.;
inline const FName InnTag(TEXT("Priston.SunBell"));
inline FVector Threshold(int Room)
{
    if(Room==Bank) return CivicSquare::Bank().Landing();
    if(Room==Library) return CivicSquare::University.Landing();
    return Tavern+FVector(-646,0,0).RotateAngleAxis(InnYaw,FVector::UpVector);
}
inline int Nearby(FVector P)
{
    for(int I=Bank;I<Count;++I)
        if(FVector::DistSquared2D(P,Threshold(I))<FMath::Square(330.)) return I;
    return Outdoors;
}
// Three isolated walkable floors in the unused southwest of the navigation
// bounds. No route connects a room to the street or to another room.
inline FVector Floor(int Room) { return FVector(-16600,-11100-(Room-1)*2100,0); }
inline FVector Entry(int Room) { return Floor(Room)+FVector(-412,0,0); }
inline const TCHAR* Name(int Room)
{
    switch(Room)
    {
        case Bank: return TEXT("BANKING HALL");
        case Library: return TEXT("GREAT LIBRARY");
        default: return TEXT("SUN & BELL");
    }
}
inline const TCHAR* Prompt(int Room)
{
    switch(Room)
    {
        case Bank: return TEXT("Enter bank");
        case Library: return TEXT("Enter library");
        default: return TEXT("Enter tavern");
    }
}
}
