#pragma once

#include "CoreMinimal.h"

namespace PristonClasses
{
struct FLook
{
    const TCHAR* Asset;
    const TCHAR* Title;
    const TCHAR* Order;
    uint32 Colour;
};

// One row per class. The court robes are an alternate form of the Mage.
inline constexpr FLook Looks[]={
    {TEXT("SunwellMage"), TEXT("Mage"),      TEXT("Sunwell astronomer"), 0x67d5e2},
    {TEXT("Knight"),      TEXT("Knight"),    TEXT("Guard of the West Gate"), 0x8ab3e0},
    {TEXT("Archer"),      TEXT("Archer"),    TEXT("Keeper of the pinewood"), 0xa4c584},
    {TEXT("Cleric"),      TEXT("Cleric"),    TEXT("Votary of the Sun Bell"), 0xd4a0c6},
    {TEXT("Orc"),         TEXT("Orc"),       TEXT("Warden of the high pass"), 0xe5bc73},
    {TEXT("Berserker"),   TEXT("Berserker"), TEXT("Exile of the red hills"), 0xe38a6b},
    {TEXT("CourtMage"),   TEXT("Mage"),      TEXT("Court astronomer"), 0x51c7ae}
};
inline constexpr int Count=6, Court=Count;
inline int ClassOf(int Look) { return Look==Court ? 0 : Look; }
}
