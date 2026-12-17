#pragma once
#include "CoreMinimal.h"

class ATownGuide;
class UMaterialInterface;
class USoundWave;

// Sunwell's speaking roles. The existing map actor is the guide. The others
// are instantiated on entry, so the map has no dependency on the local kit.
namespace SunwellCast
{
enum class EService : uint8 { None, Lesson, Potions, Outfitter, Smith };
enum class ERole : uint8 { Mira, Rowan, Oswin, Aldren, Tobin, Anselm, Silvan, Reto, Lukas, Ulrich, Matthias, Elsbet };
struct FResident
{
    const TCHAR* Id;
    ERole Role;
    uint32 Dye;
    float Tempo;
    int32 Preset;
    FVector Feet;
    double Yaw;
    FText Name, Trade, Day, Night;
    EService Service=EService::None;
};
TConstArrayView<FResident> All();
void Populate(UWorld* World, UMaterialInterface* Paint);
const FResident& At(int32 Index);
FText Context(ERole Role,bool bDelivered=false);
USoundWave* Voice(const FResident& Who,const FString& Key);
inline USoundWave* Voice(const FResident& Who,bool Night)
{
    return Voice(Who,FString(Night?TEXT("Night"):TEXT("Day")));
}
}
