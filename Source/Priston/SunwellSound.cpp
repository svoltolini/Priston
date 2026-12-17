#include "SunwellSound.h"
#include "PristonClimate.h"
#include "MarketRoutes.h"
#include "MarketShore.h"
#include "MarketPlaces.h"
#include "MarketPortal.h"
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
    M.Day=Day;
    M.Room=Room;
    M.Snow=State.Snow;
    M.Wet=Room || bShelter ? 0.f:State.Wet;
    const float Dawn=1.f-FMath::SmoothStep(.045f,.42f,FMath::Abs(Sun-.08f));
    M.Warm=State.Hour<12?Dawn:0.f;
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
        Bed(Bus,Gain*Fade,.66f*Direction(Q-P,RightAxis));
    };
    const FVector Riverbed(2450,FMath::Clamp(P.Y,-13000.,6900.),0);
    const FVector Water=MarketShore::NearestLake(P);
    const float Lake=1.f-FMath::SmoothStep(450.f,2850.f,float(FVector::Dist2D(P,Water)));
    const float Trees=FMath::SmoothStep(4900.f,8900.f,float(P.Size2D()));
    Bed(Air,(.45f+State.Wind*.39f)*(.84f+.26f*Trees)*(1-.42f*W.A)*Outside);
    // Low street activity fades towards the water. The city music
    // continues there at a lower level and leaves space for the waves.
    const float Market=1.f-FMath::SmoothStep(2100.f,7200.f,float(P.Size2D()));
    Bed(Streets,.78f*Day*Market*Outside*(1-State.Cloud*.56f)*(1-.48f*W.A));
    Bed(Music,(.74f+.26f*Day)*(1-.33f*Lake)*(Room?.72f:1.f));
    const FVector Ear=Room?MarketPlaces::Threshold(Room):P;
    const FVector Tower(4068,658,2223);
    const float Transmission=Room?.31f:bShelter?.55f:1.f;
    Bed(Bell,1.31f*Transmission*(1-.73f*FMath::SmoothStep(3700.,17600.,FVector::Dist2D(Ear,Tower))),
        .49f*Direction(Tower-Ear,RightAxis));
    if(!Room)
    {
        Source(Mill,MarketRoutes::WheelHub,294,1570,.78f);
        for(const auto& B:MarketShore::Banks)
            if(B.Jetty && FMath::Abs(P.X-B.Jetty)<1250)
                Source(Hull,FVector(B.Jetty-426,B.Shore+669,0),214,1240,.72f);
        Bed(Leaves,Trees*State.Wind*(1-.73f*W.A)*Outside);
        Bed(Rushes,Lake*(.27f+.61f*State.Wind)*(1-.72f*W.A));
    }
    const float Rain=State.Snow>0.f?0.f:State.Rain;
    Bed(Shelter,(Room?.21f:bShelter?.51f:0.f)*(.4f+Rain));
    Bed(Flurry,Room?0.f:State.Snow*Outside*(.47f+.53f*State.Wind));
    if(!Room) Source(Portal,MarketPortal::Base,310,1180,.62f);
    Source(Fountain,FVector::ZeroVector,315,1870,Outside*.405f);
    Source(River,Riverbed,360,1920,Outside*.38f*(1-.74f*Lake));
    Source(Shore,Water,450,2850,.63f*Outside*(1-.28f*W.A));
    if(Room==MarketPlaces::Inn) Source(Fire,MarketPlaces::Floor(Room)+FVector(512,270,0),260,1930,.79f);
    else Source(Fire,MarketRoutes::Hearth,310,1590,.78f*Heat*Outside);
    Bed(Shower,.8f*RainVolume*Rain*(Room ? .16f : bShelter?.30f:1.f));
    Bed(Song,.66f*Day*Fair*(.71f+.54f*Dawn+.15f*Trees)*(.99f*W.R+.79f*W.G+.54f*W.B+.23f*W.A));
    Bed(Waterbird,Lake*Fair*(.18f+.82f*Day)*(1-.63f*W.A));
    Bed(Cricket,.61f*(1-Day)*Fair*(.32f*W.R+W.G+.43f*W.B));
    Bed(Owl,(1-Day)*Fair*(.44f+.43f*Trees));
    return M;
}

using FMix=FSunwellMix;
FSunwellSound::FSunwellSound(int32 Seed):Score(Seed^0x35bd),Field(Seed^0x194b),Random(Seed)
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
    ++DroppedNotes;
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
        Next=Rate*Random.FRandRange(5.8f,12.7f)*(1+Target.Winter*1.5f+Target.Autumn*.54f);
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
    SplashDecay=.64f;
    SplashPan=FMath::Clamp(Pan,-.82f,.82f);
    for(int J=0;J<7;++J)
        Note(FMix::Shore,J*.049f,.082,Random.FRandRange(410,1260),426,29,.042,SplashPan);
}

void FSunwellSound::Chime()
{
    BellDuck=Rate*5;
    for(int J=0;J<2;++J)
        for(float Ratio : {.5f,1.f,1.185f,2.003f,2.69f,3.81f})
            Note(FMix::Bell,.023f+J*1.68f,3.8f,294.f*Ratio,0,0,.031f/(.43f+Ratio),0.f);
}

void FSunwellSound::CityDetails(const FMix& Target)
{
    // A short group of hoofbeats, heard occasionally on market days.
    // Leave plenty of space for birds and bell tones between passes.
    if(--NextCart<=0)
    {
        if(Target.Left[FMix::Streets]>.22f)
        {
            const float Pan=Random.FRandRange(-.64f,.64f);
            for(int I=0;I<6;++I)
            {
                const float Beat=I*.32f+(I%2?.065f:0.f);
                const float Gain=I==0 || I==5 ? .012f:.022f;
                const float Pitch=Random.FRandRange(147.f,199.f);
                Note(FMix::Streets,Beat,.093f,Pitch,-42,6,Gain,Pan);
                Note(FMix::Streets,Beat,.045f,Pitch*2.64f,-149,19,Gain*.51f,Pan);
            }
            NextCart=Rate*Random.FRandRange(21,47);
        }
        else NextCart=Rate;
    }
    // A fifth and a high harmonic drift above the inlaid compass.
    if(--NextRipple<=0)
    {
        if(Target.Left[FMix::Portal]+Target.Right[FMix::Portal]>.04f)
        {
            Note(FMix::Portal,0,4.1f,146.83f,0,.41f,.038f,-.10f);
            Note(FMix::Portal,.22f,3.9f,220.f,0,.19f,.028f,.12f);
            Note(FMix::Portal,.55f,2.3f,587.33f,1.55f,.52f,.015f,.31f);
            NextRipple=Rate*2;
        }
        else NextRipple=Rate/5;
    }
}

void FSunwellSound::Dispatch(FPristonEvent E)
{
    if(E.Cue==EPristonCue::Bell) Chime();
    else if(E.Cue==EPristonCue::Splash) Splash(E.Pan);
    else Foley.Play(E);
}

void FSunwellSound::Render(const FMix& Target,int16* PCM,int Frames,bool Menu)
{
    constexpr float Step=2.f*UE_PI/Rate;
    using F=FPristonFoley;
    if(!Started) { FMemory::Memcpy(Gains,Target.Levels,sizeof(Gains)); Started=true; }
    const float RoomTarget=Target.Room==1?.34f:Target.Room==2?.105f:Target.Room==3?.19f:0;
    for(int I=0;I<Frames;++I)
    {
        for(int J=0;J<7;++J)
        {
            const float D=Target.Levels[J]-Gains[J];
            Gains[J]=FMath::Abs(D)<.00001f?Target.Levels[J]:Gains[J]+D*.0037f;
        }
        float Layers[F::Buses][2]{};
        Foley.Sample(Layers);
        if(Menu)
        {
            for(int E=0;E<2;++E)
            {
                float Feedback=Layers[F::Action][E]*Gains[3];
                if(Target.Reduced) Feedback=Feedback*1.32f/(1.f+2.12f*FMath::Abs(Feedback));
                const float Both=Layers[F::Menu][E]*Gains[6]+Feedback;
                *PCM++=int16(30300.f*FMath::Clamp(Both*Gains[0],-.98f,.98f));
            }
            continue;
        }
        Ducking+=((Target.Speaking?1.f:0.f)-Ducking)*(Target.Speaking?.0054f:.000094f);
        Pressure+=(FMath::Max(Target.Danger,Foley.Alert?1.f:0.f)-Pressure)*(Foley.Alert?.0029f:.000083f);
        RoomSend+=(RoomTarget-RoomSend)*.00055f;
        if(--Detail<=0)
        {
            if(Target.Room) Dispatch({Target.Room==3?EPristonCue::Crockery:EPristonCue::Room,Target.Room,Random.FRandRange(-.5f,.5f)});
            else if(Target.Left[FMix::Streets]>.31f) Dispatch({EPristonCue::Fabric,0,Random.FRandRange(-.61f,.61f)});
            Detail=Rate*Random.FRandRange(6.4f,16.2f);
        }
        if(--Detail2<=0)
        {
            const float L=Target.Left[FMix::Hull],R=Target.Right[FMix::Hull];
            if(L+R>.14f) Dispatch({EPristonCue::Mooring,0,(R-L)/(L+R),.71f*(L+R)});
            Detail2=Rate*Random.FRandRange(3.6f,10.9f);
        }
        for(int J=FMix::Song;J<=FMix::Owl;++J)
            if(--NextPhrase[J-FMix::Song]<=0) Phrase(J,Target);
        // Sparse droplets sit below the continuous water bed. Keep the
        // bright, upper part of the spectrum clear for birds and the bell.
        if(Random.FRand()<.00072f && Target.Left[FMix::Fountain]+Target.Left[FMix::River]>.03f)
            Note(Random.FRand()<.75f ? FMix::Fountain:FMix::River,0,Random.FRandRange(.025,.080),
                 Random.FRandRange(510,1740),Random.FRandRange(85,420),12,Random.FRandRange(.005,.016),
                 Random.FRandRange(-.58,.58));

        float Music[2];
        if(Target.Wild)
        {
            Wildlife(Target);
            Field.Sample(Target.Day,Target.Danger,Music,Target.Safe,Target.Pack,Target.Winter);
        }
        else
        {
            CityDetails(Target);
            Score.Sample(Target.Day,Target.Winter,Music,Target.Room,Target.Warm);
        }
        if(BellDuck>0) --BellDuck;
        MusicGain+=((BellDuck>0?.37f:1.f)-MusicGain)*(BellDuck>0?.0014f:.000058f);
        float Out[2]{};
        for(auto& V:Voices)
        {
            if(!V.Length || --V.Delay>0) continue;
            const float T=float(V.Age)/V.Length;
            const float Seconds=float(V.Age)/Rate;
            const bool Bell=V.Bus==FMix::Bell;
            const float Env=Bell ? FMath::Min(Seconds*73.f,1.f)*FMath::Exp(-5.8f*T)*(1.f-T) :
                FMath::Square(FMath::Sin(UE_PI*T));
            const float Freq=V.Pitch+V.Slide*T+V.Vibrato*FMath::Sin(Seconds*99.f);
            V.Phase=FMath::Fmod(V.Phase+Step*Freq,2.f*UE_PI);
            const float Tone=FMath::Sin(V.Phase)+.12f*FMath::Sin(2.f*V.Phase);
            const bool Call=V.Bus>=FMix::Song && V.Bus<=FMix::Owl;
            const float A=Tone*Env*V.Level*(Call?.53f*(1-.86f*Pressure)*(1-.78f*Ducking):1.f);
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
            B.Distant+=.064f*(B.Mid-B.Distant);
            const float Crowd=(B.Distant-B.Bass)*(.153f+Lap*.071f);
            float A=Out[E]+M[FMix::Streets]*Crowd;
            if(Target.Wild) A+=(B.Mid-B.Air)*(.019f+Brush)*(1+Lap*.74f);
            A+=M[FMix::Leaves]*(B.Treble-B.Mid)*Breeze*.092f;
            A+=M[FMix::Rushes]*(B.Mid-B.Air)*(.031f+Lap*.23f);
            A+=M[FMix::Gust]*B.Bass*(.041f+Breeze*.35f);
            A+=M[FMix::Mill]*(B.Distant*.36f+(B.Mid-B.Bass)*(.071f+Lap*.15f));
            A+=M[FMix::Hull]*Lap*(B.Air*.29f+B.Bass*.32f);
            A+=M[FMix::Shelter]*(B.Bass*.24f+B.Distant*.15f);
            A+=M[FMix::Air]*(B.Bass*.93f+(B.Air-B.Bass)*.25f)*Breeze;
            A+=M[FMix::Fountain]*(.066f*(B.Treble-B.Air)+.106f*B.Mid)*(.76f+Lap*.58f);
            A+=M[FMix::River]*(B.Air*.32f+B.Bass*.34f+.047f*B.Mid)*(.84f+Lap*.5f);
            A+=M[FMix::Shore]*(.45f*B.Air+.14f*(B.Mid-B.Air)+.61f*B.Bass)*Lap;
            if(Random.FRand()<.00155f) B.Drop=Random.FRandRange(.07,.46);
            B.Drop*=.989f;
            B.Rain+=(Noise-B.Rain)*.36f;
            A+=M[FMix::Shower]*(.23f*B.Mid+(.103f+B.Drop)*(B.Rain-B.Air));
            // Dry, windblown powder. Reuse the weather noise and gust
            // envelopes without moving the seed sequence for other sources.
            A+=M[FMix::Flurry]*((B.Mid-B.Air)*(.019f+.051f*Breeze)
                +(B.Treble-B.Mid)*B.Drop*.10f+B.Distant*Lap*.046f);
            if(Random.FRand()<.00047f) B.Pop=Random.FRandRange(.036,.23);
            B.Pop*=.980f;
            A+=M[FMix::Fire]*(.28f*B.Air+B.Pop*(B.Treble-B.Air));
            B.SplashLow+=(Noise-B.SplashLow)*.27f;
            A+=SplashDecay*M[FMix::Shore]*(.19f*B.Treble+.53f*B.SplashLow)*(1+(E?1:-1)*SplashPan*.65f);
            Layers[F::World][E]+=A;
            float Total=Music[E]*MusicGain*M[FMix::Music]*Gains[1]*(1-.60f*Ducking)*(1-.38f*Pressure);
            for(int Bus=0;Bus<3;++Bus)
            {
                auto& Line=Reflections[Bus][E];
                const float Early=Line[(Head+3000-(E?773:631))%3000];
                const float Late=Line[(Head+3000-(E?2159:2393))%3000];
                const float Dry=Layers[Bus][E];
                Line[Head]=Dry+RoomSend*Late;
                const float Wet=Dry+RoomSend*(Early+.63f*Late);
                Total+=Wet*Gains[2+Bus]*(Bus==0?(1-.48f*Ducking)*(1-.18f*Pressure):Bus==1?1-.24f*Ducking:1.f);
            }
            if(Target.Reduced) Total=Total*1.32f/(1.f+2.12f*FMath::Abs(Total));
            *PCM++=int16(30300.f*FMath::Clamp(Total*Gains[0],-.965f,.965f));
        }
        Head=(Head+1)%3000;
        SplashDecay=SplashDecay>.0001f ? SplashDecay*.99960f:0.f;
    }
}

#if !UE_BUILD_SHIPPING
bool FSunwellSound::Check()
{
    if(FParse::Param(FCommandLine::Get(),TEXT("AudioLab")) && !Lab()) return false;
    UPristonCalendar* Season=NewObject<UPristonCalendar>();
    const FVector Quay(1900,0,0);
    const auto Hear=[&](FVector P,float Yaw=0,int Room=0)
    {
        auto M=FMix::At(P,Yaw,*Season,.54f,.78f,Room,false);
        M.SetMusicLevel(.48f);
        return M;
    };
    Season->Start(9,9,EPristonSeason::Spring,false);
    const auto Near=Hear(FVector(370,0,0)), Current=Hear(Quay), Lake=Hear(MarketRoutes::Landing);
    // Check both ends of each gain window, including the quieter mix.
    if(!FMath::IsNearlyEqual(Near.Left[FMix::Fountain],.403f,.005f) || Near.Left[FMix::Shore]!=0 ||
       !FMath::IsNearlyEqual(Current.Left[FMix::River],.365f,.005f) || Lake.Left[FMix::Fountain]!=0 ||
       !FMath::IsNearlyEqual(Lake.Left[FMix::Shore],.63f,.01f) || Lake.Left[FMix::Waterbird]<=0 ||
       Hear(Quay,90).Left[FMix::River]<=Hear(Quay,-90).Left[FMix::River] ||
       Hear(Quay,0,MarketPlaces::Bank).Left[FMix::River]>.15f) return false;

    const auto Seal=Hear(MarketPortal::Landing());
    if(Seal.Left[FMix::Portal]<.6f || Lake.Left[FMix::Portal]!=0 || Lake.Left[FMix::Streets]!=0 ||
       Lake.Left[FMix::Music]>=Near.Left[FMix::Music] || Near.Left[FMix::Streets]<.74f) return false;
    auto Muted=Near;
    Muted.SetMusicLevel(0);
    if(Muted.Left[FMix::Music]!=0 || Muted.Right[FMix::Music]!=0 ||
       Muted.Left[FMix::Bell]!=Near.Left[FMix::Bell]) return false;
    FSunwellSound Stream(256);
    TArray<int16> Scratch;
    Scratch.SetNumUninitialized(Rate*2);
    // Verify what reaches the PCM buffer, including the ducked score and
    // a bell audible with music off, without involving an output device.
    {
        FSunwellSound Solo(301);
        FMix Isolated{};
        Isolated.Day=1;
        Isolated.Left[FMix::Music]=Isolated.Right[FMix::Music]=.48f;
        const auto Measure=[&]()
        {
            Solo.Render(Isolated,Scratch.GetData(),Rate);
            double Sum=0;
            for(int16 Sample:Scratch) Sum+=double(Sample)*Sample;
            return FMath::Sqrt(Sum/Scratch.Num());
        };
        Measure();
        const double Music=Measure();
        Solo.Chime();
        const double Ducked=Measure();
        Isolated.SetMusicLevel(0);
        // Allow the gain smoother two seconds (about seven time constants) to settle.
        Measure();
        Measure();
        const double Quiet=Measure();
        Isolated.Left[FMix::Bell]=Isolated.Right[FMix::Bell]=Muted.Left[FMix::Bell];
        Solo.Chime();
        const double Bell=Measure();
        UE_LOG(LogTemp,Display,TEXT("PristonTour music rms=%.1f ducked=%.1f muted=%.1f bell=%.1f"),
            Music,Ducked,Quiet,Bell);
        if(Music<180 || Ducked>=Music*.72 || Quiet>2 || Bell<320) return false;
    }
    TArray<uint8> Bytes;
    for(int I=0;I<8;++I)
    {
        if(I==3) Season->Start(23,9,EPristonSeason::Summer,false);
        if(I==4) Season->Start(23,9,EPristonSeason::Winter,true);
        if(I==6) Season->Start(12,9,EPristonSeason::Spring,false);
        const FMix M=I==6 ? Seal:I==7 ? Muted:I==0 ? Near:I==1 ? Current:I==2 ? Lake:
            I==5 ? Hear(MarketPlaces::Floor(MarketPlaces::Inn),0,MarketPlaces::Inn):Hear(MarketRoutes::Landing);
        if((I==3 && (!FMath::IsNearlyEqual(M.Left[FMix::Cricket],.61f,.001f) || M.Left[FMix::Song]>0)) ||
           (I==4 && (M.Left[FMix::Cricket]>0 || M.Left[FMix::Owl]<=0))) return false;
        int Peak=0;
        double Energy=0;
        for(int S=0;S<8;++S)
        {
            if(I==2 && S==4) Stream.Splash(.4f);
            if((I==0 && S==5) || (I==7 && S==2)) Stream.Chime();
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
