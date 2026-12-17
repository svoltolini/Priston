#include "SunwellMusic.h"

FSunwellMusic::FSunwellMusic(int32 Seed):Timing(Seed)
{
    constexpr int Lengths[]={1291,1553,1879,2143};
    for(int I=0;I<4;++I) Delays[I].SetNumZeroed(Lengths[I]);
}

void FSunwellMusic::Strike(int Midi,float Level,float Pan,float Duration,bool Bow)
{
    for(auto& N:Notes)
    {
        if(N.Age<N.Length) continue;
        const float Hz=440.f*FMath::Exp2((Midi-69)/12.f)*Timing.FRandRange(.9992f,1.0008f);
        const float Gain=Level*Timing.FRandRange(.93f,1.04f);
        N={0,int(Duration*Rate),0,2.f*UE_PI*Hz/Rate,
           Gain*FMath::Sqrt(1-Pan),Gain*FMath::Sqrt(1+Pan),1.f,
           FMath::Exp(-5.1f/(Duration*Rate)),Bow,Part};
        return;
    }
}

void FSunwellMusic::Arrange(float Day,float Winter)
{
    // "Lanterns of Sunwell". Original D Dorian tune in 6/8. Each row
    // contains a bass, two accompaniment notes and six melody pulses.
    struct FBar { int Bass, Low, High, Tune[6]; };
    static constexpr FBar Air[]={
        {38,57,62,{69, 0,72,74, 0, 0}}, {36,55,64,{76, 0,74,72, 0,67}},
        {43,59,62,{71, 0,69,67, 0, 0}}, {38,53,57,{65, 0, 0, 0,64,62}},
        {41,57,60,{69, 0, 0,72, 0,69}}, {36,55,64,{67, 0,64, 0, 0, 0}},
        {43,59,62,{62, 0,67,69, 0,71}}, {38,57,65,{69, 0, 0, 0, 0, 0}},
        {38,57,62,{ 0, 0, 0,65, 0,67}}, {41,57,60,{69, 0,72,77, 0,76}},
        {36,55,64,{72, 0, 0,67, 0, 0}}, {43,59,62,{71, 0, 0,69,67, 0}},
        {33,52,60,{64, 0,69,72, 0, 0}}, {36,55,64,{67, 0,64, 0, 0, 0}},
        {43,55,59,{62, 0,67,71, 0,69}}, {38,53,57,{62, 0, 0, 0, 0, 0}}
    };
    const int Index=Pulse/6%16,Beat=Pulse%6,Pass=Pulse/96;
    const FBar& B=Air[Index];
    const float Unit=.395f+.068f*(1-Day)+.037f*Winter-.029f*Close;
    // Preserve all the supplied score events. Split the two bows, lute and lead.
    Part=3;
    if(Beat==0)
    {
        Strike(B.Bass,.052f,-.12f,Unit*7.8f,true);
        Part=4;
        Strike(B.Low,.025f,.26f,Unit*7.6f,true);
    }
    Part=2;
    // Some phrases leave the melody to the lower strings. Night is more
    // spacious, with longer bows and a simpler pattern from the lute.
    if(Beat==1 || (Beat==4 && Day>.32f) || (Beat==5 && Pass%2==1 && Index%4==2))
        Strike(Beat==1 ? B.Low : B.High,.042f,-.44f,2.35f);
    if(Beat==3 && Index%4!=3) Strike(B.High,.035f,.49f,1.98f);
    Part=1;
    const int Lead=B.Tune[Beat];
    if(Lead && (Day>.27f || Beat==0 || Beat==3) && !(Pass%3==1 && Index<4))
    {
        const bool Answer=Pass%2 && Index>=8;
        Strike(Lead-(Answer?12:0),Beat%3?.055f:.083f,Answer?-.22f:.17f,Beat%3?1.95f:3.13f);
    }
    Pulse=(Pulse+1)%(96*12);
    Remaining=FMath::RoundToInt(Unit*Rate*Timing.FRandRange(.984f,1.016f));
}

void FSunwellMusic::Sample(float Day,float Winter,float* Out,int Room,float Dawn)
{
    Close+=((Room==3?1.f:0.f)-Close)*.000055f;
    Lift+=(Dawn-Lift)*.000039f;
    // Automated stem faders only. Keep the clock running through quiet spans.
    const int Loop=Pulse/96,Bar=Pulse/6%16;
    const bool Break=(Loop==3 || Loop==9) && Bar<3;
    const bool Thin=Loop==2 || Loop==6 || Loop==11;
    const float Targets[]={
        (Thin?.23f:.86f)+.16f*Lift,
        (.67f+.34f*Close)*(Loop==7?.2f:1.f),
        (.83f-.48f*Close)*(Loop==5?.15f:1.f),
        (.65f+.24f*Lift)*(Thin?.51f:1.f)
    };
    for(int I=0;I<4;++I) Levels[I]+=((Break?0.f:Targets[I])-Levels[I])*.000118f;
    if(--Remaining<=0) Arrange(Day,Winter);
    float L=0,R=0;
    for(auto& N:Notes)
    {
        if(N.Age>=N.Length) continue;
        const float Seconds=float(N.Age)/Rate;
        const float End=float(N.Length-N.Age)/Rate;
        const float Bend=N.Bow ? .0019f*FMath::Sin(29.f*Seconds)*FMath::Min(Seconds,1.f) : 0.f;
        N.Phase+=N.Step*(1.f+Bend);
        if(N.Phase>=2*UE_PI) N.Phase-=2*UE_PI;
        float S,C;
        FMath::SinCos(&S,&C,N.Phase);
        const float Second=2*S*C,Third=S*(3-4*S*S);
        const float Tone=N.Bow ?
            (S+.30f*Second+.21f*Third)*FMath::SmoothStep(0.f,.57f,Seconds)*FMath::SmoothStep(0.f,.93f,End) :
            (S+N.Decay*(.4f*Second+.22f*Third+.13f*Second*(4*C*C-2)))*
            N.Decay*FMath::Min(1.f,Seconds*145.f)*FMath::Min(1.f,End*12.f);
        N.Decay*=N.Damping;
        if(!Stem || Stem==N.Part)
        {
            const float Level=Levels[N.Part-1];
            L+=Tone*N.Left*Level;
            R+=Tone*N.Right*Level;
        }
        ++N.Age;
    }
    for(int J=0;J<4;++J) Tail[J]+=.47f*(Delays[J][Head[J]]-Tail[J]);
    const float Sum=(Tail[0]+Tail[1]+Tail[2]+Tail[3])*.5f;
    for(int J=0;J<4;++J)
    {
        Delays[J][Head[J]]=(J%2 ? R:L)*(.39f-.19f*Close)+.72f*(Sum-Tail[J]);
        if(++Head[J]==Delays[J].Num()) Head[J]=0;
    }
    Out[0]=L+.43f*(Tail[0]+Tail[3]);
    Out[1]=R+.43f*(Tail[1]+Tail[2]);
}
