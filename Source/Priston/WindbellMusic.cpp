#include "WindbellMusic.h"
#include "SunwellMusic.h"

namespace
{
constexpr int SampleRate=FSunwellMusic::Rate;
constexpr float Radians=2.f*UE_PI/SampleRate;
}

FWindbellMusic::FWindbellMusic(int32 Seed):Variation(Seed)
{
    Echo[0].SetNumZeroed(4831);
    Echo[1].SetNumZeroed(6857);
}

void FWindbellMusic::Sound(EVoice Kind,int Midi,float Time,float Volume,float Pan)
{
    for(auto& N:Notes)
    {
        if(N.Age<N.Length) continue;
        const float Hertz=440.f*FMath::Exp2((Midi-69)/12.f);
        const float Gain=Volume*Variation.FRandRange(.90f,1.07f);
        N={Kind,0,int(Time*SampleRate),0,Hertz*Radians,Gain*FMath::Sqrt(1-Pan),Gain*FMath::Sqrt(1+Pan)};
        return;
    }
}

void FWindbellMusic::Arrange(float Day)
{
    // An original, asymmetric reed call answered by a short plucked figure.
    // Open fifths leave room for the lower night melody and nearby wildlife.
    constexpr int Root[]={38,38,41,36,38,34,36,38,38,43,41,36,34,36,38,38};
    constexpr int Pipe[][6]={
        {0,0,69,72,0,69},{65,0,0,62,0,0},{0,0,0,0,0,0},{0,60,62,67,0,0},
        {69,0,0,0,65,64},{62,0,0,0,0,0},{0,0,60,64,67,0},{62,0,0,0,0,0},
        {0,0,0,0,0,0},{67,0,69,70,0,67},{65,0,0,69,72,0},{67,0,0,0,64,60},
        {62,0,0,0,65,0},{67,0,64,60,0,0},{62,0,0,0,0,0},{0,0,0,0,0,0}
    };
    const int Bar=(Beat/6)%16,Step=Beat%6,Pitch=Pipe[Bar][Step];
    const bool Dark=Day<.32f;
    if(Pitch && (!Dark || Bar%4!=2))
        Sound(EVoice::Pipe,Pitch-(Dark?12:0),Step<5 && !Pipe[Bar][Step+1]?.73f:.305f,
              (.068f+.019f*Day)*(1-.29f*Pressure),-.24f);
    if(!Step || Step==3)
        Sound(EVoice::String,Root[Bar]+(Step?7:0),1.48f,Step?.073f:.105f,.27f);
    if(Step==2 || (Step==5 && Bar%2))
        Sound(EVoice::String,Root[Bar]+(Step==2?19:12),.78f,.034f,-.36f);
    if(!Step || Step==3 || (Pressure>.23f && (Step==2 || Step==5)))
        Sound(EVoice::Drum,Step==0?36:Step==3?43:48,.4f,
              (!Step?.068f:Step==3?.044f:.013f)+.075f*Pressure,Step%2?.18f:-.12f);
    if(Step%3==2 || Pressure>.38f)
        Sound(EVoice::Shaker,60,.105f,.012f+.026f*Pressure,Step%2?.48f:-.44f);
    Beat=(Beat+1)%(96*13);
    Until=int(SampleRate*(FMath::Lerp(.307f,.245f,Pressure)+.02f*Frost+.016f*Refuge));
}

void FWindbellMusic::Sample(float Day,float Danger,float* Stereo,bool Safe,bool Pack,float Winter)
{
    // Mix the existing parts independently, with a slower release after danger.
    Refuge+=((Safe?1.f:0.f)-Refuge)*.000068f;
    Group+=((Pack?1.f:0.f)-Group)*.000083f;
    Frost+=(Winter-Frost)*.00004f;
    Pressure+=(Danger-Pressure)*(Danger>Pressure?.000089f:.000018f);
    After=FMath::Max(Pressure,After*.999993f);
    const int Loop=Beat/96,Bar=Beat/6%16;
    const bool Quiet=(Loop==2 || Loop==6 || Loop==11) && Bar<4 && After<.16f;
    const float Targets[]={
        (.86f-.41f*Group-.25f*After)*(Loop%4==3?.31f:1.f),
        .71f+.21f*Refuge,
        (.46f+.31f*Pressure)*(1-.85f*Refuge),
        (.38f+.25f*Group)*(1-.56f*Frost)
    };
    for(int I=0;I<4;++I) Levels[I]+=((Quiet?0.f:Targets[I])-Levels[I])*.000113f;
    if(--Until<=0) Arrange(Day);
    const float Noise=Variation.FRandRange(-1,1);
    Breath+=.19f*(Noise-Breath);
    Stereo[0]=Stereo[1]=0;
    for(auto& N:Notes)
    {
        if(N.Age>=N.Length) continue;
        const float T=float(N.Age)/N.Length,Sec=float(N.Age++)/SampleRate;
        const float Attack=FMath::Min(1.f,Sec*231.f),Release=1-T;
        float A;
        if(N.Kind==EVoice::Pipe)
        {
            N.Phase+=N.Step*(1-.023f*FMath::Exp(-58*Sec)+.0036f*FMath::Sin(31*Sec)+.006f*Breath);
            const float Envelope=FMath::Square(FMath::Sin(UE_PI*FMath::Min(1.f,Sec*8.f)*.5f))*FMath::Min(1.f,Release*3.7f);
            A=Envelope*(FMath::Sin(N.Phase)+.18f*FMath::Sin(N.Phase*2)+.07f*FMath::Sin(N.Phase*3)+.13f*Breath);
        }
        else if(N.Kind==EVoice::String)
        {
            N.Phase+=N.Step;
            const float D=FMath::Exp(-3.9f*T);
            A=Attack*D*Release*(FMath::Sin(N.Phase)+D*(.41f*FMath::Sin(2.003f*N.Phase)+.23f*FMath::Sin(3.01f*N.Phase)));
        }
        else if(N.Kind==EVoice::Drum)
        {
            N.Phase+=N.Step*(1+.87f*FMath::Exp(-34*Sec));
            A=Attack*Release*FMath::Exp(-5*T)*(FMath::Sin(N.Phase)+.31f*FMath::Sin(1.59f*N.Phase)+Breath*.28f);
        }
        else A=Attack*Release*Release*(Noise-Breath);
        const int Part=int(N.Kind);
        if(!Stem || Stem==Part+1)
        {
            Stereo[0]+=N.Left*A*Levels[Part];
            Stereo[1]+=N.Right*A*Levels[Part];
        }
    }
    const float L=Echo[0][Write[0]],R=Echo[1][Write[1]];
    for(int E=0;E<2;++E)
    {
        Echo[E][Write[E]]=Stereo[E]+.32f*(E?L:R);
        Stereo[E]+=.21f*(E?R:L);
        if(++Write[E]>=Echo[E].Num()) Write[E]=0;
    }
}
