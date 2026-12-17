#pragma once
#include "CoreMinimal.h"

// Presentation only. Read on the game thread. Low always keeps the primary cue.
namespace PristonEffects
{
// The bottom paddle clears the water 205 cm below the wheel hub.
inline double PaddleAngle() { return FMath::RadiansToDegrees(FMath::Acos(205./217.)); }
bool Quiet();
bool Reduced(const UWorld* World);
}
