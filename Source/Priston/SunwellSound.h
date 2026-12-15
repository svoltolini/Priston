#pragma once
#include "CoreMinimal.h"

class UPristonCalendar;

// The listener follows the traveller. Only stereo orientation follows the camera.
struct FSunwellMix
{
    enum EBus { Air, Fountain, River, Shore, Fire, Shower, Song, Waterbird, Cricket, Owl, Count };
    float Left[Count]{}, Right[Count]{};
    float Spring=0, Summer=0, Autumn=0, Winter=0;
    static FSunwellMix At(FVector P,float Heading,const UPristonCalendar& State,
                          float RainVolume,float Heat,int Room,bool bShelter);
};

// A bounded, sample-clock-driven stereo source. No audio device calls or
// calendar changes from the generator. The tour can render it offline too.
class FSunwellSound
{
public:
    static constexpr int Rate=24000;
    explicit FSunwellSound(int32 Seed);
    void Render(const FSunwellMix& Target,int16* PCM,int Frames);
    void Splash(float Pan);
    void Chime();
    static bool Check();
private:
    struct FVoice
    {
        int Bus=0, Delay=0, Length=0, Age=0;
        float Pitch=0, Slide=0, Vibrato=0, Level=0, Pan=0, Phase=0;
    };
    struct FBreeze
    {
        float Bass=0, Air=0, Mid=0, Treble=0, Gust=0, Swell=0, Wave=0;
        float Rain=0, Drop=0, Pop=0, SplashLow=0;
    };
    FBreeze Channel[2];
    FVoice Voices[32];
    int NextPhrase[5]{};
    float Mix[2][FSunwellMix::Count]{};
    float SplashDecay=0,SplashPan=0;
    FRandomStream Random;
    void Note(int Bus,float Start,float Duration,float Pitch,float Slide,float Vibrato,float Level,float Pan);
    void Phrase(int Bus,const FSunwellMix& Target);
};
