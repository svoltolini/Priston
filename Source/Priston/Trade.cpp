#include "MarketPlay.h"
#include "PristonAudio.h"
#include "TownFigure.h"
#include "SunwellCast.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"

void AMarketController::ToggleBag()
{
    if(!GetPawn() || bGraphicsOpen) return;
    if(bBag) AtlasBack();
    else if(!bBook && !InDialogue() && !bPickingLight) AtlasNavigate(EAtlasPage::Bag);
}

void AMarketController::QuickUse(ETradeItem Item)
{
    if(bBook || bBag || bPickingLight || ClassesOpen() || bChangingMap || Atlas.Page!=EAtlasPage::World || InDialogue() || bGraphicsOpen || !GetPawn() || Item>ETradeItem::Endurance) return;
    auto& Bag=*GetGameInstance()->GetSubsystem<UWaylightSession>();
    if(const TCHAR* Why=Bag.ApplyBlock(Item)) { GetGameInstance()->GetSubsystem<UPristonAudio>()->Effect(EPristonCue::Blocked,Bag.Quantity(Item)?1:0); ShowLessonNotice(Why); }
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
    if(bBag && Action==A::Select && Item<I::Count)
    {
        if(ChosenItem!=Item) GetGameInstance()->GetSubsystem<UPristonAudio>()->UI(TEXT("Tab"));
        ChosenItem=Item;
        NoticeText.Reset();
        return;
    }
    if(bBag && !Room && (Action==A::FindReto || Action==A::FindLukas || Action==A::FindSilvan))
    {
        const Service Wanted=Action==A::FindReto?Service::Outfitter:Action==A::FindLukas?Service::Smith:Service::Potions;
        for(TActorIterator<ATownGuide> It(GetWorld());It;++It)
        {
            if(SunwellCast::At(It->ResidentIndex).Service!=Wanted) continue;
            TArray<FVector> Candidate;
            if(!ResidentRoute(*It,Candidate))
            {
                GetGameInstance()->GetSubsystem<UPristonAudio>()->Effect(EPristonCue::Blocked);
                ShowLessonNotice(TEXT("No clear route from here."));
                return;
            }
            Atlas.History.Reset(); Atlas.ReturnFocus.Reset();
            Atlas.Page=EAtlasPage::World;
            bBag=false;
            AtlasSync();
            Meet(*It);
            if(!InDialogue() && !bApproaching) { AtlasNavigate(EAtlasPage::Bag); ShowLessonNotice(TEXT("No clear route from here.")); }
            return;
        }
        return;
    }
    if(Action==A::CancelForge) { GetGameInstance()->GetSubsystem<UPristonAudio>()->UI(TEXT("Back")); bForgePreview=false; return; }
    // Keep deterministic tours on their simulation clock. Player clicks use
    // wall time so pausing or a long frame cannot swallow the next action.
    const double Time=bTour?GetWorld()->GetRealTimeSeconds():FPlatformTime::Seconds();
    // Reject repeated presses on a changing control (such as review/confirm),
    // but never swallow a fast, deliberate purchase from a different row.
    if(Time<NextServiceClick && Item==LastTrade) return;
    if(!InDialogue())
    {
        if(Action!=A::Apply) return;
        if(!bBag) { QuickUse(Item); return; }
        if(Item!=ChosenItem || !Bag.Apply(Item)) { GetGameInstance()->GetSubsystem<UPristonAudio>()->Effect(EPristonCue::Blocked); return; }
        if(Bag.Gear(Item)) ShowLessonNotice(Bag.Equipped(Item)?TEXT("Equipped"):TEXT("Removed"));
        else ShowLessonNotice(TradeInfo(Item).Effect);
    }
    else
    {
        if(!Guide()->CanTalkTo(GetPawn())) return;
        const Service Here=SunwellCast::At(Guide()->ResidentIndex).Service;
        if(Here==Service::Smith)
        {
            if(Action==A::Preview && !Bag.ForgeBlock()) { bForgePreview=true; GetGameInstance()->GetSubsystem<UPristonAudio>()->Effect(EPristonCue::Review); }
            else if(Action==A::Forge && bForgePreview && Bag.Forge())
            {
                bForgePreview=false;
                ChosenItem=I::SunClasp;
                ShowLessonNotice(Bag.Equipped(ChosenItem)?TEXT("Sunwell clasp equipped"):TEXT("Sunwell clasp added to your bag"));
            }
            else { GetGameInstance()->GetSubsystem<UPristonAudio>()->Effect(EPristonCue::Blocked); return; }
        }
        else if(Here==Service::Outfitter && Action==A::Sell && Bag.Sell(Item))
            ShowLessonNotice(*FString::Printf(TEXT("%s sold for 1 coin"),TradeInfo(Item).Name));
        else if(Action==A::Buy && ((Here==Service::Potions && Item<=I::Endurance) ||
            (Here==Service::Outfitter && Item>=I::Boots)) && Bag.Purchase(Item))
        {
            ChosenItem=Item;
            ShowLessonNotice(*FString::Printf(TEXT("%s added to your bag"),TradeInfo(Item).Name));
        }
        else
        {
            const int Reason=Bag.Gear(Item) && Bag.Quantity(Item)?2:
                Item<=I::Endurance && Bag.Quantity(Item)>=Bag.Limit()?1:0;
            GetGameInstance()->GetSubsystem<UPristonAudio>()->Effect(EPristonCue::Blocked,Reason);
            return;
        }
    }
    LastTrade=Item;
    NextServiceClick=Time+.32;
}
