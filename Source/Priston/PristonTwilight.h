#pragma once
#include "CoreMinimal.h"

// Fractions of night output. Use solar altitude so the transition follows
// the seasonal horizon, even on maps with a different lighting palette.
struct FPristonTwilight
{
    float Street=0, Fire=0, Supper=0, Evening=0, Late=0;
    bool bReady=false;

    void Advance(float Altitude,float Cloud,float Winter,float Dt)
    {
        // At the normal clock rate the sun drives these curves directly.
        // Limit the rate only during fast previews. A newly loaded map
        // starts at its saved light levels, without a flash of daylight.
        auto Blend=[&](float& Current,float Start,float End,float Storm)
        {
            const float Dark=1.f-FMath::SmoothStep(End,Start,Altitude);
            const float Target=Dark+(1.f-Dark)*Storm*FMath::SmoothStep(0.f,1.f,Cloud);
            Current=bReady ? FMath::FInterpConstantTo(Current,Target,Dt,.84f) : Target;
        };
        Blend(Supper, .42f,-.02f,.24f);
        Blend(Street, .36f,-.14f,.33f+.25f*Winter);
        Blend(Fire,   .31f,-.17f,.23f+.18f*Winter);
        Blend(Evening,.27f,-.16f,.11f);
        Blend(Late,   .12f,-.28f,.02f);
        bReady=true;
    }
};
