#include "PristonEffects.h"
#include "HAL/IConsoleManager.h"
#include "MarketPlay.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TownFigure.h"
#include "Components/PrimitiveComponent.h"

// Residents ignore the camera trace. Anselm can otherwise fill the screen
// when opening the wardrobe immediately after a lesson. Mask only the
// foreground figure and its props for this view, never modify the actor.
void AMarketController::UpdateHiddenComponents(const FVector& Eye,TSet<FPrimitiveComponentId>& Out)
{
    Super::UpdateHiddenComponents(Eye,Out);
    if(!ClassesOpen() || !GetPawn() || InVale()) return;
    const FVector Focus=GetPawn()->GetActorLocation();
    const FVector Ray=(Eye-Focus).GetSafeNormal2D();
    for(TActorIterator<ATownGuide> It(GetWorld());It;++It)
    {
        const FVector Delta=It->GetActorLocation()-Focus;
        const double Along=Delta|Ray;
        if(Along<=0 || Along>FVector::Dist2D(Focus,Eye)+64 || FMath::Abs(Delta.Z)>174 ||
            (Delta-Ray*Along).SizeSquared2D()>FMath::Square(142.)) continue;
        TInlineComponentArray<UPrimitiveComponent*> Parts(*It);
        for(const auto* Part:Parts)
            if(Part->IsRegistered()) Out.Add(Part->GetPrimitiveSceneId());
    }
}

namespace PristonEffects
{
static TAutoConsoleVariable<int32> QuietMode(TEXT("priston.ReducedEffects"),0,
    TEXT("1 keeps warnings and impacts but suppresses decorative movement and glare."));
bool Quiet()
{
    static const bool Flag=FParse::Param(FCommandLine::Get(),TEXT("ReducedEffects"));
    return Flag || QuietMode.GetValueOnGameThread()!=0;
}
bool Reduced(const UWorld* World)
{
    static auto* Tier=IConsoleManager::Get().FindConsoleVariable(TEXT("sg.EffectsQuality"));
    const auto* PC=World?Cast<AMarketController>(World->GetFirstPlayerController()):nullptr;
    return Quiet() || (Tier && Tier->GetInt()<=1) || (PC && PC->ReducedMotion());
}
}
