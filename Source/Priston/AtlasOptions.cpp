#include "MarketPlay.h"
#include "MarketSquare.h"
#include "Windbell.h"
#include "Engine/GameInstance.h"
#include "Misc/FileHelper.h"
#if __has_include("PristonAudio.h")
#include "PristonAudio.h"
#endif

namespace
{
FString AtlasPath(bool Test)
{
    return FPaths::ProjectSavedDir()/(Test?TEXT("Tests/Interface.txt"):TEXT("Settings/Interface.txt"));
}
}

void FAtlasOptions::Save(bool Test)
{
    const auto Data=FString::Printf(TEXT("2 %d %d %d %d %d %d %d"),
        Text,Captions,Scale,int(Contrast),int(Still),int(Tips),int(Routes));
    Saved=FFileHelper::SaveStringToFile(Data,*AtlasPath(Test));
}

void FAtlasOptions::Load(bool Test)
{
    FString Data;
    TArray<FString> Values;
    if(!FFileHelper::LoadFileToString(Data,*AtlasPath(Test)) || Data.ParseIntoArrayWS(Values)!=8 || Values[0]!=TEXT("2")) return;
    const int Low[]={100,100,85,0,0,0,0},High[]={200,200,115,1,1,1,1};
    int V[7];
    for(int J=0;J<7;++J)
        if(Values[J+1].Len()>3 || !LexTryParseString(V[J],*Values[J+1]) || Values[J+1]!=FString::FromInt(V[J]) ||
           V[J]<Low[J] || V[J]>High[J]) return;
    Text=V[0]; Captions=V[1]; Scale=V[2];
    Contrast=V[3]; Still=V[4]; Tips=V[5]; Routes=V[6];
}

void AMarketController::AtlasCue(FName Name)
{
#if __has_include("PristonAudio.h")
    if(auto* Audio=GetGameInstance()->GetSubsystem<UPristonAudio>()) Audio->UI(Name);
#endif
}

void AMarketController::AtlasOptions(int Option,int Delta)
{
    auto& A=Atlas.Options;
    auto Cycle=[Delta](int& N,int Lo,int Hi,int Step)
    {
        N+=Delta*Step;
        if(N>Hi) N=Lo;
        if(N<Lo) N=Hi;
    };
#if __has_include("PristonAudio.h")
    auto* Audio=GetGameInstance()->GetSubsystem<UPristonAudio>();
    if(Option>=20 && Option<=27)
    {
        const int Bus=Option-20;
        if(Bus==UPristonAudio::Count) Audio->SetReducedDynamics(!Audio->ReducedDynamics);
        else
        {
            int Level=FMath::RoundToInt(Audio->GetLevel(Bus)*100.f);
            Audio->SetLevel(Bus,FMath::Clamp(Level+Delta*10,0,100)*.01f);
        }
        AtlasCue(TEXT("Tab"));
        return;
    }
    if(Option<0) Audio->ResetLevels();
#endif
    switch(Option)
    {
    case 0: ToggleMusic(); return;
    case 3: ToggleSteps(); return;
    case 4: Cycle(A.Text,100,200,25); break;
    case 5: Cycle(A.Captions,100,200,25); break;
    case 6: Cycle(A.Scale,85,115,15); break;
    case 7: A.Contrast=!A.Contrast; break;
    case 8: A.Still=!A.Still; break;
    case 9: A.Tips=!A.Tips; Atlas.ShowTip=A.Tips; break;
    case 10: bRoutes=A.Routes=!A.Routes; break;
    default:
        A=FAtlasOptions();
        bRoutes=false;
        Atlas.ShowTip=true;
        Graphics=PristonGraphics::Default;
        PristonGraphics::Apply(Graphics);
        bGraphicsSaved=PristonGraphics::Save(Graphics,bTour);
    }
    A.Save(bTour);
    AtlasCue(TEXT("Tab"));
}
