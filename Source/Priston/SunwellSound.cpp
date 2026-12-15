#include "SunwellSound.h"
#include "PristonClimate.h"
#include "MarketRoutes.h"
#include "MarketShore.h"
#include "MarketPlaces.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

FSunwellMix FSunwellMix::At(FVector P,float Heading,const UPristonCalendar& State,
                            float RainVolume,float Heat,int Room,bool bShelter)
{
    FSunwellMix M;
    const auto& W=State.Weights;
    M.Spring=W.R; M.Summer=W.G; M.Autumn=W.B; M.Winter=W.A;
    const float Sun=State.SolarAltitude();
    const float Day=FMath::SmoothStep(-.11f,.24f,Sun);
    const float Dawn=1.f-FMath::SmoothStep(.045f,.42f,FMath::Abs(Sun-.08f));
    const float Outside=Room ? .085f : bShelter ? .29f:1.f;
    const float Fair=Outside*(1.f-State.Cloud*.75f);
    const FVector RightAxis=FVector::RightVector.RotateAngleAxis(Heading,FVector::UpVector);
    auto Bed=[&](int Bus,float Gain,float Pan=0.f)
    {
        M.Left[Bus]=Gain*FMath::Sqrt(1-Pan);
        M.Right[Bus]=Gain*FMath::Sqrt(1+Pan);
    };
    auto Source=[&](int Bus,FVector Q,float Near,float Far,float Gain)
    {
        const float Fade=1.f-FMath::SmoothStep(Near,Far,float(FVector::Dist2D(P,Q)));
        Bed(Bus,Gain*Fade,.66f*float((Q-P).GetSafeNormal2D()|RightAxis));
    };
    const FVector Riverbed(2450,FMath::Clamp(P.Y,-13000.,6900.),0);
    const FVector Water=MarketShore::NearestLake(P);
    const float Lake=1.f-FMath::SmoothStep(450.f,2850.f,float(FVector::Dist2D(P,Water)));
    const float Trees=FMath::SmoothStep(4900.f,8900.f,float(P.Size2D()));
    Bed(Air,(.55f+State.Wind*.49f)*(.84f+.26f*Trees)*(1-.42f*W.A)*Outside);
    Source(Fountain,FVector::ZeroVector,315,1870,Outside);
    Source(River,Riverbed,360,1920,Outside*(1-.74f*Lake));
    Source(Shore,Water,450,2850,Outside*(1-.28f*W.A));
    if(Room==MarketPlaces::Inn) Bed(Fire,.84f,.37f);
    else Source(Fire,MarketRoutes::Hearth,310,1590,Heat*Outside);
    Bed(Shower,RainVolume*State.Rain*(Room ? .16f : bShelter?.30f:1.f));
    Bed(Song,Day*Fair*(.71f+.54f*Dawn+.15f*Trees)*(.99f*W.R+.79f*W.G+.54f*W.B+.23f*W.A));
    Bed(Waterbird,Lake*Fair*(.18f+.82f*Day)*(1-.63f*W.A));
    Bed(Cricket,(1-Day)*Fair*(.32f*W.R+W.G+.43f*W.B));
    Bed(Owl,(1-Day)*Fair*(.44f+.43f*Trees));
    return M;
}

using FMix=FSunwellMix;
FSunwellSound::FSunwellSound(int32 Seed):Random(Seed)
{
    NextPhrase[0]=Rate;
    NextPhrase[1]=Rate*3;
    NextPhrase[2]=Rate/3;
    NextPhrase[3]=Rate*5;
}

void FSunwellSound::Note(int Bus,float Start,float Duration,float Pitch,float Slide,float Vibrato,float Level,float Pan)
{
    for(auto& Voice:Voices)
    {
        if(Voice.Length>0) continue;
        Voice={Bus,int(Start*Rate),int(Duration*Rate),0,Pitch,Slide,Vibrato,Level,Pan,0};
        return;
    }
}

void FSunwellSound::Phrase(int Bus,const FMix& Target)
{
    const float Pan=Random.FRandRange(-.81f,.81f);
    const float Tune=Random.FRandRange(.86f,1.14f);
    const float Weight=Target.Left[Bus]+Target.Right[Bus];
    int& Next=NextPhrase[Bus-FMix::Song];
    if(Weight<.03f) { Next=Rate/2; return; }
    auto Call=[&](float At,float Time,float Hz,float Sweep,float Trill,float Gain)
    {
        Note(Bus,At*Tune,Time*Tune,Hz*Tune,Sweep*Tune,Trill,Gain,Pan);
    };
    if(Bus==FMix::Song)
    {
        // A low, fluted blackbird, a bright warble and a descending
        // finch phrase. Leave space between calls for an answering trill.
        const int Motif=Random.RandRange(0,2);
        if(Motif==0)
        {
            Call(0,.24,1520,690,38,.095);
            Call(.25,.16,2210,-430,62,.079);
            Call(.48,.24,1630,320,36,.085);
            for(int I=0;I<4;++I) Call(.78+I*.078,.069,2860-I*112,-470,76,.051);
        }
        else if(Motif==1)
        {
            Call(0,.14,2400,560,34,.068);
            Call(.19,.19,2690,-665,96,.071);
            Call(.44,.14,2290,270,55,.058);
            Call(.62,.22,2100,-512,124,.06);
        }
        else
        {
            for(int I=0;I<6;++I) Call(I*.101,.092,3520-I*194,-570,67,.048);
            Call(.69,.17,1780,810,45,.069);
        }
        if(Random.FRand()<.5f+Target.Spring*.27f)
            for(int J=0;J<3;++J) Note(Bus,1.23f+J*.162f,.13,2150+J*129,320,53,.039,-Pan);
        Next=Rate*Random.FRandRange(2.45f,5.8f)*(1+Target.Winter*1.5f+Target.Autumn*.54f);
    }
    else if(Bus==FMix::Waterbird)
    {
        Call(0,.37,1080,-406,32,.067);
        Call(.53,.24,940,-303,17,.041);
        Next=Rate*Random.FRandRange(8,22);
    }
    else if(Bus==FMix::Cricket)
    {
        for(int J=0;J<4;++J) Call(J*.047f,.039,4170,166,31,.028);
        Next=Rate*Random.FRandRange(.64,2.8);
    }
    else
    {
        Call(0,.57,458,-103,6,.071);
        Call(.78,.21,366,64,4,.052);
        Call(1.08,.59,433,-99,9,.066);
        Next=Rate*Random.FRandRange(22,53);
    }
}

void FSunwellSound::Splash(float Pan)
{
    SplashDecay=1;
    SplashPan=FMath::Clamp(Pan,-.82f,.82f);
    for(int J=0;J<7;++J)
        Note(FMix::Shore,J*.049f,.082,Random.FRandRange(410,1260),426,29,.042,SplashPan);
}

void FSunwellSound::Chime()
{
    for(int J=0;J<2;++J)
        for(float Ratio : {.5f,1.f,1.185f,2.003f,2.69f,3.81f})
            Note(FMix::Air,.023f+J*1.68f,3.8f,294.f*Ratio,0,0,.031f/(.43f+Ratio),-.24f);
}

void FSunwellSound::Render(const FMix& Target,int16* PCM,int Frames)
{
    constexpr float Step=2.f*UE_PI/Rate;
    for(int I=0;I<Frames;++I)
    {
        for(int J=FMix::Song;J<=FMix::Owl;++J)
            if(--NextPhrase[J-FMix::Song]<=0) Phrase(J,Target);
        if(Random.FRand()<.00195f && Target.Left[FMix::Fountain]+Target.Left[FMix::River]>.03f)
            Note(Random.FRand()<.75f ? FMix::Fountain:FMix::River,0,Random.FRandRange(.025,.080),
                 Random.FRandRange(540,2270),Random.FRandRange(120,830),19,Random.FRandRange(.009,.037),
                 Random.FRandRange(-.58,.58));
        float Out[2]{};
        for(auto& V:Voices)
        {
            if(!V.Length || --V.Delay>0) continue;
            const float T=float(V.Age)/V.Length;
            const float Seconds=float(V.Age)/Rate;
            const bool Bell=V.Bus==FMix::Air;
            const float Env=Bell ? FMath::Min(Seconds*73.f,1.f)*FMath::Exp(-5.8f*T)*(1.f-T) :
                FMath::Square(FMath::Sin(UE_PI*T));
            const float Freq=V.Pitch+V.Slide*T+V.Vibrato*FMath::Sin(Seconds*99.f);
            V.Phase=FMath::Fmod(V.Phase+Step*Freq,2.f*UE_PI);
            const float Tone=FMath::Sin(V.Phase)+.12f*FMath::Sin(2.f*V.Phase);
            const float A=Tone*Env*V.Level;
            Out[0]+=A*Mix[0][V.Bus]*(1-V.Pan*.65f);
            Out[1]+=A*Mix[1][V.Bus]*(1+V.Pan*.65f);
            if(++V.Age>=V.Length) V.Length=0;
        }
        const float Shared=Random.FRandRange(-1,1);
        for(int E=0;E<2;++E)
        {
            auto& B=Channel[E];
            auto& M=Mix[E];
            const auto& Goals=E ? Target.Right:Target.Left;
            // Smooth all gains on the sample clock, including hard indoor cuts.
            for(int J=0;J<FMix::Count;++J) M[J]+=(Goals[J]-M[J])*.00015f;
            const float Noise=.51f*Shared+.72f*Random.FRandRange(-1,1);
            B.Bass+=(Noise-B.Bass)*.012f;
            B.Air+=(Noise-B.Air)*.048f;
            B.Mid+=(Noise-B.Mid)*.16f;
            B.Treble+=(Noise-B.Treble)*.61f;
            B.Gust+=(Shared-B.Gust)*.00006f;
            B.Swell+=(Noise-B.Swell)*.00032f;
            B.Wave+=(B.Swell-B.Wave)*.000105f;
            const float Breeze=FMath::Clamp(.20f+34.f*B.Gust,.04f,.39f);
            const float Lap=FMath::Clamp(47.f*B.Wave+.16f,.015f,.76f);
            float A=Out[E]+M[FMix::Air]*(B.Bass*.93f+(B.Air-B.Bass)*.25f)*Breeze;
            A+=M[FMix::Fountain]*(.087f*(B.Treble-B.Air)+.134f*B.Mid)*(.76f+Lap*.58f);
            A+=M[FMix::River]*(B.Air*.32f+B.Bass*.34f+.047f*B.Mid)*(.84f+Lap*.5f);
            A+=M[FMix::Shore]*(.45f*B.Air+.14f*(B.Mid-B.Air)+.61f*B.Bass)*Lap;
            if(Random.FRand()<.00155f) B.Drop=Random.FRandRange(.07,.46);
            B.Drop*=.989f;
            B.Rain+=(Noise-B.Rain)*.36f;
            A+=M[FMix::Shower]*(.23f*B.Mid+(.103f+B.Drop)*(B.Rain-B.Air));
            if(Random.FRand()<.00047f) B.Pop=Random.FRandRange(.036,.23);
            B.Pop*=.980f;
            A+=M[FMix::Fire]*(.28f*B.Air+B.Pop*(B.Treble-B.Air));
            B.SplashLow+=(Noise-B.SplashLow)*.27f;
            A+=SplashDecay*M[FMix::Shore]*(.19f*B.Treble+.53f*B.SplashLow)*(1+(E?1:-1)*SplashPan*.65f);
            *PCM++=int16(30300.f*FMath::Clamp(A,-.999f,.999f));
        }
        SplashDecay=SplashDecay>.0001f ? SplashDecay*.99960f:0.f;
    }
}

#if !UE_BUILD_SHIPPING
bool FSunwellSound::Check()
{
    UPristonCalendar* Season=NewObject<UPristonCalendar>();
    const FVector Quay(1900,0,0);
    const auto Hear=[&](FVector P,float Yaw=0,int Room=0)
    {
        return FMix::At(P,Yaw,*Season,.54f,.78f,Room,false);
    };
    Season->Start(9,9,EPristonSeason::Spring,false);
    const auto Near=Hear(FVector(370,0,0)), Current=Hear(Quay), Lake=Hear(MarketRoutes::Landing);
    if(Near.Left[FMix::Fountain]<.95f || Near.Left[FMix::Shore]!=0 ||
       Current.Left[FMix::River]<.88f || Lake.Left[FMix::Fountain]!=0 ||
       Lake.Left[FMix::Shore]<.9f || Lake.Left[FMix::Waterbird]<=0 ||
       Hear(Quay,90).Left[FMix::River]<=Hear(Quay,-90).Left[FMix::River] ||
       Hear(Quay,0,MarketPlaces::Bank).Left[FMix::River]>.15f) return false;

    FSunwellSound Stream(256);
    TArray<int16> Scratch;
    Scratch.SetNumUninitialized(Rate*2);
    TArray<uint8> Bytes;
    for(int I=0;I<6;++I)
    {
        if(I==3) Season->Start(23,9,EPristonSeason::Summer,false);
        if(I==4) Season->Start(23,9,EPristonSeason::Winter,true);
        const FMix M=I==0 ? Near:I==1 ? Current:I==2 ? Lake:
            I==5 ? Hear(MarketPlaces::Floor(MarketPlaces::Inn),0,MarketPlaces::Inn):Hear(MarketRoutes::Landing);
        if((I==3 && (M.Left[FMix::Cricket]<.9f || M.Left[FMix::Song]>0)) ||
           (I==4 && (M.Left[FMix::Cricket]>0 || M.Left[FMix::Owl]<=0))) return false;
        int Peak=0;
        double Energy=0;
        for(int S=0;S<8;++S)
        {
            if(I==2 && S==4) Stream.Splash(.4f);
            if(I==0 && S==5) Stream.Chime();
            Stream.Render(M,Scratch.GetData(),Rate);
            for(int16 Sample:Scratch)
            {
                Peak=FMath::Max(Peak,FMath::Abs(int(Sample)));
                Energy+=double(Sample)*Sample;
            }
            Bytes.Append(reinterpret_cast<const uint8*>(Scratch.GetData()),Scratch.Num()*sizeof(int16));
        }
        const double RMS=FMath::Sqrt(Energy/(16*Rate));
        UE_LOG(LogTemp,Display,TEXT("PristonTour sound scene=%d peak=%d rms=%.2f"),I,Peak,RMS);
        if(Peak>30200 || RMS<12.) return false;
    }
    return FFileHelper::SaveArrayToFile(Bytes,*(FPaths::ProjectSavedDir()/TEXT("SunwellMix.pcm")));
}
#endif
