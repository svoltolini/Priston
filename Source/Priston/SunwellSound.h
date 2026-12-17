#pragma once
#include "CoreMinimal.h"
#include "SunwellMusic.h"
#include "WindbellMusic.h"
#include "PristonFoley.h"

class UPristonCalendar;

// The listener follows the traveller. Only stereo orientation follows the camera.
struct FSunwellMix
{
    enum EBus { Air, Fountain, River, Shore, Fire, Shower, Song, Waterbird, Cricket, Owl, Streets, Portal, Music, Bell, Mill, Hull, Leaves, Rushes, Gust, Shelter, Flurry, Count };
    float Left[Count]{}, Right[Count]{};
    float Day=0, Spring=0, Summer=0, Autumn=0, Winter=0;
    bool Wild=false, Safe=false, Reduced=false, Pack=false, Speaking=false;
    float Levels[7]={1,1,1,1,1,1,1};
    int Room=0;
    float Warm=0, Snow=0, Wet=0, Breath=0;
    EFooting Floor=EFooting::Stone;
    float Danger=0,Footfall=0;
    // A close source spreads across both ears. Normalising a one-centimetre
    // offset would otherwise swing a crossing from full left to full right.
    static float Direction(const FVector& Offset,const FVector& RightAxis)
    {
        return float((Offset|RightAxis)/FMath::Max(180.,Offset.Size2D()));
    }
    static FSunwellMix Vale(FVector P,float Heading,const UPristonCalendar& State,
                           float RainVolume,float Heat,float Threat,float Speed);
    void SetMusicLevel(float Level) { Left[Music]*=Level; Right[Music]*=Level; }
    static FSunwellMix At(FVector P,float Heading,const UPristonCalendar& State,
                          float RainVolume,float Heat,int Room,bool bShelter);
};

// A bounded, sample-clock-driven stereo source. No audio device calls or
// calendar changes from the generator. The tour can render it offline too.
class FSunwellSound
{
public:
    static constexpr int Rate=FSunwellMusic::Rate;
    explicit FSunwellSound(int32 Seed);
    void Render(const FSunwellMix& Target,int16* PCM,int Frames,bool Menu=false);
    FPristonFoley Foley;
    void Dispatch(FPristonEvent E);
    int DroppedNotes=0;
    void Stem(int Part) { Score.Stem=Field.Stem=Part; }
    void Splash(float Pan);
    void Chime();
    void FootContact(uint32 Serial,int Side,float Strength);
    void HuntCues(const class UWindbellHunt& Hunt,FVector Place,float Heading);
    static bool Check();
#if !UE_BUILD_SHIPPING
    static bool CheckVale();
    static bool Lab();
#endif
private:
    struct FVoice
    {
        int Bus=0, Delay=0, Length=0, Age=0;
        float Pitch=0, Slide=0, Vibrato=0, Level=0, Pan=0, Phase=0;
    };
    struct FBreeze
    {
        float Bass=0, Air=0, Mid=0, Treble=0, Gust=0, Swell=0, Wave=0;
        float Distant=0, Rain=0, Drop=0, Pop=0, SplashLow=0;
    };
    FBreeze Channel[2];
    FVoice Voices[56];
    int NextPhrase[4]{};
    FSunwellMusic Score;
    FWindbellMusic Field;
    int NextWing=Rate*2;
    uint32 StepsSeen=0,EncounterHead=0;
    int Detail=Rate,Detail2=Rate*3;
    float Gains[7]{},Ducking=0,Pressure=0,RoomSend=0,AirTone[2]{};
    float Reflections[3][2][3000]{};
    int Head=0;
    bool Started=false;
    float Brush=0,Alarm=0;
    void Wildlife(const FSunwellMix& Target);
    int NextCart=Rate*6, NextRipple=0, BellDuck=0;
    float MusicGain=1;
    void CityDetails(const FSunwellMix& Target);
    float Mix[2][FSunwellMix::Count]{};
    float SplashDecay=0,SplashPan=0;
    FRandomStream Random;
    void Note(int Bus,float Start,float Duration,float Pitch,float Slide,float Vibrato,float Level,float Pan);
    void Phrase(int Bus,const FSunwellMix& Target);
};
