#pragma once
#include "CoreMinimal.h"

// A chamber arrangement for Sunwell, clocked by the same stereo stream as
// the environmental mix. No player, UObject or device access from here.
class FSunwellMusic
{
public:
    static constexpr int Rate=24000;
    explicit FSunwellMusic(int32 Seed);
    void Sample(float Day,float Winter,float* Out,int Room=0,float Dawn=0);
    int Stem=0;
private:
    struct FStringNote
    {
        int Age=0, Length=0;
        float Phase=0, Step=0, Left=0, Right=0;
        float Decay=1, Damping=1;
        bool Bow=false;
        int Part=0;
    };
    FStringNote Notes[18];
    FRandomStream Timing;
    int Part=1;
    float Close=0,Lift=0;
    float Levels[4]={1,1,1,1};
    int Pulse=0, Remaining=Rate/4;
    void Strike(int Midi,float Level,float Pan,float Duration,bool Bow=false);
    void Arrange(float Day,float Winter);
    // Four damped, cross-coupled delays give the strings a shared room.
    TArray<float> Delays[4];
    float Tail[4]{};
    int Head[4]{};
};
