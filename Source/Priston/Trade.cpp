#include "MarketPlay.h"
#include "TownFigure.h"
#include "SunwellCast.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"

void AMarketController::ToggleBag()
{
    if(!GetPawn() || bGraphicsOpen) return;
    const bool Opening=!bBag;
    Cancel();
    bBag=Opening;
    if(bBag)
    {
        const auto& Bag=*GetGameInstance()->GetSubsystem<UWaylightSession>();
        if(!Bag.Quantity(ChosenItem))
            for(int I=0;I<int(ETradeItem::Count);++I)
                if(Bag.Quantity(ETradeItem(I))) { ChosenItem=ETradeItem(I); break; }
    }
}

void AMarketController::QuickUse(ETradeItem Item)
{
    if(InDialogue() || bGraphicsOpen || !GetPawn() || Item>ETradeItem::Endurance) return;
    auto& Bag=*GetGameInstance()->GetSubsystem<UWaylightSession>();
    if(const TCHAR* Why=Bag.ApplyBlock(Item)) ShowLessonNotice(Why);
    else if(Bag.Apply(Item)) ShowLessonNotice(TradeInfo(Item).Effect);
}

void AMarketController::Trade(ETradeAction Action,ETradeItem Item)
{
    using A=ETradeAction;
    using I=ETradeItem;
    using Service=SunwellCast::EService;
    if(!GetPawn() || bGraphicsOpen) return;
    auto& Bag=*GetGameInstance()->GetSubsystem<UWaylightSession>();
    if(Action==A::Bag && !InDialogue()) { ToggleBag(); return; }
    if(bBag && Action==A::Select && Bag.Quantity(Item))
    {
        ChosenItem=Item;
        NoticeText.Reset();
        return;
    }
    if(bBag && !Room && (Action==A::FindReto || Action==A::FindLukas || Action==A::FindSilvan))
    {
        const Service Wanted=Action==A::FindReto?Service::Outfitter:Action==A::FindLukas?Service::Smith:Service::Potions;
        for(TActorIterator<ATownGuide> It(GetWorld());It;++It)
        {
            if(SunwellCast::All()[It->ResidentIndex].Service!=Wanted) continue;
            Cancel();
            LocalGuide=*It;
            GoTo(It->GetActorLocation(),true);
            if(!InDialogue() && !bApproaching) ShowLessonNotice(TEXT("Try again from the street."));
            return;
        }
        return;
    }
    if(Action==A::CancelForge) { bForgePreview=false; return; }
    const double Time=GetWorld()->GetRealTimeSeconds();
    // Reject repeated presses on a changing control (such as review/confirm),
    // but never swallow a fast, deliberate purchase from a different row.
    if(Time<NextServiceClick && Item==LastTrade) return;
    if(!InDialogue())
    {
        if(Action!=A::Apply) return;
        if(!bBag) { QuickUse(Item); return; }
        if(Item!=ChosenItem || !Bag.Apply(Item)) return;
        if(Bag.Gear(Item)) ShowLessonNotice(Bag.Equipped(Item)?TEXT("Equipped"):TEXT("Removed"));
        else ShowLessonNotice(TradeInfo(Item).Effect);
    }
    else
    {
        if(!Guide()->CanTalkTo(GetPawn())) return;
        const Service Here=SunwellCast::All()[Guide()->ResidentIndex].Service;
        if(Here==Service::Smith)
        {
            if(Action==A::Preview && !Bag.ForgeBlock()) bForgePreview=true;
            else if(Action==A::Forge && bForgePreview && Bag.Forge())
            {
                bForgePreview=false;
                ChosenItem=I::SunClasp;
                ShowLessonNotice(Bag.Equipped(ChosenItem)?TEXT("Sunwell clasp equipped"):TEXT("Sunwell clasp added to your bag"));
            }
            else return;
        }
        else if(Here==Service::Outfitter && Action==A::Sell && Bag.Sell(Item))
            ShowLessonNotice(*FString::Printf(TEXT("%s sold for 1 coin"),TradeInfo(Item).Name));
        else if(Action==A::Buy && ((Here==Service::Potions && Item<=I::Endurance) ||
            (Here==Service::Outfitter && Item>=I::Boots)) && Bag.Purchase(Item))
        {
            ChosenItem=Item;
            ShowLessonNotice(*FString::Printf(TEXT("%s added to your bag"),TradeInfo(Item).Name));
        }
        else return;
    }
    LastTrade=Item;
    NextServiceClick=Time+.32;
}
