#pragma once

#include "CoreMinimal.h"

// Six eighth notes per bar. The pulse continues underneath the combat layer.
class FWindbellMusic
{
public:
    explicit FWindbellMusic(int32 Seed);
    void Sample(float Day,float Danger,float* Stereo,bool Safe=false,bool Pack=false,float Winter=0);
    int Stem=0;
private:
    enum class EVoice : uint8 { Pipe, String, Drum, Shaker };
    struct FNote
    {
        EVoice Kind;
        int Age=0,Length=0;
        float Phase=0,Step=0,Left=0,Right=0;
    };
    FNote Notes[14];
    float Levels[4]={1,1,1,1};
    float Refuge=0,Group=0,Frost=0,After=0;
    int Beat=0,Until=0;
    float Breath=0,Pressure=0;
    FRandomStream Variation;
    TArray<float> Echo[2];
    int Write[2]{};
    void Sound(EVoice Kind,int Midi,float Time,float Volume,float Pan);
    void Arrange(float Day);
};
