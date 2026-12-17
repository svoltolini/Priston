#include "PristonGraphics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace PristonGraphics
{
    static FString File(bool bTour)
    {
        // The automated menu walk must never change a player's preference.
        return FPaths::ProjectSavedDir() / (bTour ? TEXT("Tests/Graphics.txt") : TEXT("Settings/Graphics.txt"));
    }

    int32 Index(const FString& Name)
    {
        for(int32 I=0;I<Count;++I)
            if(Name.Equals(Profiles[I].Name,ESearchCase::IgnoreCase)) return I;
        return Default;
    }

    int32 Load(bool bTour)
    {
        FString Name;
        if(!FFileHelper::LoadFileToString(Name,*File(bTour))) return Default;
        return Index(Name.TrimStartAndEnd());
    }

    bool Save(int32 Choice,bool bTour)
    {
        return FFileHelper::SaveStringToFile(Profiles[Choice].Name,*File(bTour));
    }

    void Apply(int32 Choice)
    {
        const FProfile& P=Profiles[Choice];
        // ResolutionQuality scales only the 3D view. Keep canvas coordinates,
        // the OS pointer, geometry visibility and the window size untouched.
        auto Levels=Scalability::GetQualityLevels();
        Levels.ResolutionQuality=P.Scale;
        Levels.ShadowQuality=P.Shadows;
        Levels.ReflectionQuality=P.Reflections;
        Levels.PostProcessQuality=P.Effects;
        Levels.EffectsQuality=P.Effects;
        Scalability::SetQualityLevels(Levels);
        UE_LOG(LogTemp,Display,TEXT("Priston graphics %s scale=%d shadows=%d reflections=%d effects=%d"),
            P.Name,P.Scale,P.Shadows,P.Reflections,P.Effects);
    }

    bool Matches(int32 Choice)
    {
        const auto Actual=Scalability::GetQualityLevels();
        const FProfile& P=Profiles[Choice];
        const auto* Scale=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
        return Scale && FMath::IsNearlyEqual(Scale->GetFloat(),float(P.Scale)) &&
            Actual.ShadowQuality==P.Shadows && Actual.ReflectionQuality==P.Reflections &&
            Actual.EffectsQuality==P.Effects && Actual.PostProcessQuality==P.Effects;
    }
}
