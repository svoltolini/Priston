#include "SunwellSound.h"
#include "PristonClimate.h"
#include "Windbell.h"
#include "PristonRoofs.h"
#include "PlayerClasses.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

FSunwellMix FSunwellMix::Vale(FVector P,float Heading,const UPristonCalendar& State,
    float RainVolume,float Heat,float Threat,float Speed)
{
    FSunwellMix M;
    M.Wild=true;
    M.Safe=Windbell::Safe(P);
    // Share the refuge footprint with rain and foot contacts. Changes at
    // the eaves are smoothed on the sample clock by the scene renderer.
    const float Roof=PristonRoofs::Covered(P,true)?1.f:0.f;
    const float Rain=State.Snow>0.f?0.f:State.Rain;
    M.Snow=State.Snow;
    M.Wet=State.Wet*(1-Roof);
    M.Floor=EFooting::Grass;
    M.Danger=FMath::Clamp(Threat,0.f,1.f);
    M.Footfall=FMath::Clamp(Speed/385.f,0.f,1.f);
    const auto W=State.Weights;
    M.Spring=W.R; M.Summer=W.G; M.Autumn=W.B; M.Winter=W.A;
    M.Day=FMath::SmoothStep(-.12f,.18f,State.SolarAltitude());
    const FVector RightAxis=FVector::RightVector.RotateAngleAxis(Heading,FVector::UpVector);
    auto Layer=[&](int Bus,float Gain,float Pan=0)
    {
        M.Left[Bus]=Gain*FMath::Sqrt(1-Pan);
        M.Right[Bus]=Gain*FMath::Sqrt(1+Pan);
    };
    auto Pan=[&](FVector Source){ return .78f*Direction(Source-P,RightAxis); };
    const float Fair=1-State.Cloud*.72f;
    const float Forest=1-FMath::SmoothStep(-14200.,3400.,P.X);
    const FVector Bank(Windbell::Brook(P.Y),P.Y,0);
    const float Wetland=1-FMath::SmoothStep(620.,3540.,FVector::Dist2D(Bank,P));
    const float Exposure=1-.68f*Roof;
    Layer(Shelter,Roof*(.22f+.42f*Rain));
    Layer(Flurry,State.Snow*Exposure*(.47f+.53f*State.Wind));
    Layer(Leaves,(.26f+.57f*Forest+.28f*(P.X>9000 && P.Y<0))*State.Wind*(1-.72f*W.A)*Exposure);
    Layer(Rushes,Wetland*(.32f+State.Wind*.52f),Pan(Bank));
    Layer(Gust,(.19f+.59f*FMath::SmoothStep(6000.,16500.,-P.X))*State.Wind*Exposure);
    Layer(Air,Exposure*(.79f+State.Wind*.52f)*(.78f+.31f*Forest));
    Layer(River,Wetland*.52f,Pan(Bank));
    Layer(Waterbird,Wetland*Fair*(.2f+.65f*M.Day)*(1-W.A),Pan(Bank));
    Layer(Song,(.76f+.24f*Forest)*Fair*M.Day*(1-.78f*W.A)*(1-.72f*M.Danger));
    Layer(Cricket,(.19f+.53f*(1-M.Day))*Fair*(.63f*W.R+W.G+.32f*W.B));
    Layer(Owl,(.24f+.66f*Forest)*Fair*(1-M.Day));
    Layer(Shower,.81f*RainVolume*Rain*Exposure);
    Layer(Music,.93f-.18f*Wetland);
    for(auto Camp:Windbell::Camps)
    {
        const FVector Pit(Camp,0);
        const float Close=1-FMath::SmoothStep(205.,1430.,FVector::Dist2D(Pit,P));
        if(Close>0) Layer(Fire,Close*(.48f+.46f*Heat),Pan(Pit));
    }
    return M;
}

void FSunwellSound::HuntCues(const UWindbellHunt& Hunt,FVector Place,float Heading)
{
    Hunt.Sounds.Read(EncounterHead,Place,Heading,[this](FPristonEvent E,int){ Dispatch(E); });
}

void FSunwellSound::FootContact(uint32 Serial,int Side,float Strength)
{
    if(StepsSeen==Serial) return;
    StepsSeen=Serial;
    if(Strength>0) Dispatch({EPristonCue::Step,0,Side?.105f:-.105f,Strength,Side,EFooting::Grass});
}

void FSunwellSound::Wildlife(const FSunwellMix& Target)
{
    Brush*=.99937f;
    if(--NextWing<=0)
    {
        const float Side=Random.FRandRange(-.74f,.74f);
        if(Target.Day>.4f && Target.Danger<.23f)
        {
            for(int J=0;J<4;++J)
                Note(FSunwellMix::Air,.159f*J,.096f,230+J*15,-84,10,.019f,Side-.12f*J);
            Note(FSunwellMix::Song,.48,.75,1840,-1130,17,.054f,Side);
        }
        else if(Target.Day<=.4f)
        {
            Note(FSunwellMix::Owl,0,1.72,299,68,3,.068f,Side);
            Note(FSunwellMix::Owl,1.65,1.12,358,-96,5,.042f,Side);
        }
        NextWing=Rate*Random.FRandRange(17.f,37.f);
    }
    if(Target.Danger>.58f && Alarm<=0)
    {
        Brush=.19f;
        Alarm=5.2f;
    }
    if(Alarm>0) Alarm-=1.f/Rate;
}

#if !UE_BUILD_SHIPPING
bool FSunwellSound::CheckVale()
{
    auto* Weather=NewObject<UPristonCalendar>();
    Weather->Start(13,9,EPristonSeason::Spring,false);
    // Subtract two identical performances. The only difference must be the player's steps.
    FSunwellSound Walking(521),Still(521);
    auto Walk=FSunwellMix::Vale(Windbell::Bell,0,*Weather,.54f,0,0,190);
    auto Silent=Walk;
    Silent.Footfall=0;
    TArray<int16> Steps,Background;
    Steps.SetNumUninitialized(Rate*2*5);
    Background.SetNumUninitialized(Steps.Num());
    for(int I=0,J=1;I<Steps.Num()/2;I+=Rate*2/5,++J)
    {
        Walking.FootContact(J,J%2,.5f);
        Walking.Render(Walk,Steps.GetData()+2*I,FMath::Min(Rate*2/5,Steps.Num()/2-I));
    }
    Still.Render(Silent,Background.GetData(),Steps.Num()/2);
    int FootPeak=0;
    for(int I=0; I<Steps.Num(); ++I)
    {
        Steps[I]-=Background[I];
        FootPeak=FMath::Max(FootPeak,FMath::Abs(int(Steps[I])));
    }
    UE_LOG(LogTemp,Display,TEXT("PristonTour Windbell footsteps peak=%d"),FootPeak);
    if(FootPeak<100 || FootPeak>3200 || !FFileHelper::SaveArrayToFile(
        TArrayView<const uint8>(reinterpret_cast<const uint8*>(Steps.GetData()),Steps.Num()*2),
        *(FPaths::ProjectSavedDir()/TEXT("WindbellSteps.pcm")))) return false;
    FSunwellSound Source(977);
    TArray<int16> PCM;
    constexpr int Seconds=8;
    for(int Scene=0;Scene<4;++Scene)
    {
        if(Scene==3) Weather->Start(22,9,EPristonSeason::Summer,false);
        const FVector Places[]={Windbell::Bell,FVector(-4400,0,0),Windbell::Clearings[2].Centre(),FVector(23100,-410,0)};
        auto M=FSunwellMix::Vale(Places[Scene],90,*Weather,.54f,Scene==3?1:0,Scene==2?1:0,Scene==1?.9f:0);
        M.SetMusicLevel(Scene==3?0:.48f);
        for(int B:{int(FSunwellMix::Streets),int(FSunwellMix::Portal),int(FSunwellMix::Fountain),int(FSunwellMix::Bell)})
            if(M.Left[B] || M.Right[B]) return false;
        if(!M.Wild || (Scene==1 && M.Right[FSunwellMix::River]<=M.Left[FSunwellMix::River]) ||
           (Scene==3 && (M.Left[FSunwellMix::Fire]<.7f || M.Left[FSunwellMix::Music] || M.Left[FSunwellMix::Song]))) return false;
        const int Start=PCM.AddUninitialized(Rate*Seconds*2);
        Source.Render(M,PCM.GetData()+Start,Rate*Seconds);
        double Sum=0;
        int Peak=0;
        for(int I=Start;I<PCM.Num();++I)
        {
            Peak=FMath::Max(Peak,FMath::Abs(int(PCM[I])));
            Sum+=double(PCM[I])*PCM[I];
        }
        const float RMS=FMath::Sqrt(Sum/(PCM.Num()-Start));
        UE_LOG(LogTemp,Display,TEXT("PristonTour Windbell sound scene=%d rms=%.1f peak=%d"),Scene,RMS,Peak);
        if(Peak>30200 || RMS<80) return false;
    }
    return FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*2),
        *(FPaths::ProjectSavedDir()/TEXT("WindbellMix.pcm")));
}
#endif
