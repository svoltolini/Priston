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
struct FResident
{
    const TCHAR* Id;
    int32 Preset;
    FVector Feet;
    double Yaw;
    FText Name, Trade, Day, Night;
    EService Service=EService::None;
};
TConstArrayView<FResident> All();
void Populate(UWorld* World, UMaterialInterface* Paint);
USoundWave* Voice(const FResident& Who,bool Night);
}
