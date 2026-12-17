#pragma once
#include "CoreMinimal.h"

namespace PlayerClips
{
struct FInterval
{
    int First,Last;
    float Time(float Fraction) const { return (First+(Last-First)*Fraction)/30.f; }
};
#define PLAYER_CLIP(Name, First, Last) inline constexpr FInterval Name{First,Last};
#include "PlayerClips.inl"
#undef PLAYER_CLIP

inline bool Current(float Seconds) { return FMath::IsNearlyEqual(Seconds,Recover.Time(1),.01f); }
inline bool Supported(float Seconds) { return Current(Seconds) || FMath::IsNearlyEqual(Seconds,Cast.Time(1),.01f); }
}
