#pragma once
#include "CoreMinimal.h"

class UProceduralMeshComponent;
class APawn;
class UWorld;
class AMarketSquare;

enum class EPristonVisualCue : uint8 { Dust, Rain, Powder, Grass, Forge, Herb, Level, Recover, Mana, Life, Vigour, Gear, Learn, Preview, Miss, Interrupted };

// These cues observe successful outcomes. They never write to a session.
struct FContactEffects
{
    struct FMark
    {
        EPristonVisualCue Kind;
        FVector P, Direction;
        float Weight;
        float Age=0;
    };
    TArray<FMark,TInlineAllocator<12>> Marks;
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TWeakObjectPtr<APawn> Traveller;
    uint32 Steps=0;
    int LastRoom=0, Look=-1;
    bool Preview=false;
    FVector Previous{};
    static void Play(UWorld* World,EPristonVisualCue Kind,const FVector* At=nullptr);
    void Tick(AMarketSquare& Owner,float Dt);
};
