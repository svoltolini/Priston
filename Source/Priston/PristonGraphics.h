#pragma once

#include "CoreMinimal.h"
#include "Scalability.h"

namespace PristonGraphics
{
    struct FProfile
    {
        const TCHAR* Name;
        const TCHAR* Description;
        int32 Scale;
        int32 Shadows;
        int32 Reflections;
        int32 Effects;
    };

    inline constexpr FProfile Profiles[]={
        {TEXT("Low"),    TEXT("Simple lighting"),          55, 0, 0, 1},
        {TEXT("Medium"), TEXT("Nearby shadows"),          77, 1, 1, 2},
        {TEXT("High"),   TEXT("Full shadows and reflections"),100, 3, 3, 3}
    };
    inline constexpr int32 Count=UE_ARRAY_COUNT(Profiles);
    inline constexpr int32 Default=Count-1;

    int32 Index(const FString& Name);
    int32 Load(bool bTour);
    bool Save(int32 Choice, bool bTour);
    void Apply(int32 Choice);
    bool Matches(int32 Choice);
}
