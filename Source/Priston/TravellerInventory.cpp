#include "Waylight.h"
#include "PristonAudio.h"
#include "ContactEffects.h"
#include "Engine/GameInstance.h"
#if __has_include("Windbell.h")
#include "Windbell.h"
#endif

using TradeItem=ETradeItem;

const FTradeInfo& TradeInfo(ETradeItem Item)
{
    static const FTradeInfo Goods[]={
        {TEXT("Life potion"),TEXT("Life"),TEXT("Restores 40 HP"),GuildRules::Goods[0].Cost},
        {TEXT("Mana draught"),TEXT("Mana"),TEXT("Restores 1 mana"),GuildRules::Goods[1].Cost},
        {TEXT("Vigour tonic"),TEXT("Endurance"),TEXT("Restores 60 stamina"),GuildRules::Goods[2].Cost},
        {TEXT("Trail boots"),TEXT("Boots"),TEXT("10% faster travel"),GuildRules::Goods[3].Cost},
        {TEXT("Leather belt"),TEXT("Belt"),TEXT("Carry 6 of each potion"),GuildRules::Goods[4].Cost},
        {TEXT("Cloak clasp"),TEXT("Clasp"),TEXT("+1 maximum mana"),GuildRules::Goods[5].Cost},
        {TEXT("Sunwell clasp"),TEXT("SunClasp"),TEXT("+2 maximum mana"),GuildRules::Goods[6].Cost},
        {TEXT("Rye loaf"),TEXT("Bread"),TEXT("Restores 15 HP and 25 stamina"),GuildRules::Goods[7].Cost},
        {TEXT("Sunstone"),TEXT("Sunstone"),TEXT("Bring to Lukas with a cloak clasp"),GuildRules::Goods[8].Cost}
    };
    static_assert(UE_ARRAY_COUNT(Goods)==int(TradeItem::Count));
    check(Item<TradeItem::Count);
    return Goods[int(Item)];
}

int UWaylightSession::Health() const
{
#if __has_include("Windbell.h")
    return GetGameInstance()->GetSubsystem<UWindbellHunt>()->HP;
#else
    return MaxHealth();
#endif
}

int UWaylightSession::MaxHealth() const
{
#if __has_include("Windbell.h")
    return Windbell::Life(GetGameInstance()->GetSubsystem<UWindbellHunt>()->Level);
#else
    return 80;
#endif
}

int UWaylightSession::ManaLimit() const
{
    return GuildRules::Cap(Equipped(TradeItem::SunClasp)?6:Equipped(TradeItem::Clasp)?5:0);
}

const TCHAR* UWaylightSession::PurchaseBlock(TradeItem Item) const
{
    if(Item>=TradeItem::Count || !TradeInfo(Item).Cost) return TEXT("Unavailable");
    if(Gear(Item) && (Quantity(Item) || (Item==TradeItem::Clasp && Quantity(TradeItem::SunClasp))))
        return TEXT("Already owned");
    if(Item<=TradeItem::Endurance && Quantity(Item)>=Limit()) return TEXT("Belt full");
    if(TradeInfo(Item).Cost>Copper) return TEXT("Need coins");
    return nullptr;
}

bool UWaylightSession::Purchase(TradeItem Item)
{
    if(PurchaseBlock(Item)) return false;
    Copper-=TradeInfo(Item).Cost;
    ++Stock[int(Item)];
    GetGameInstance()->GetSubsystem<UPristonAudio>()->Effect(EPristonCue::Buy,int(Item));
    return true;
}

bool UWaylightSession::CanSell(TradeItem Item) const
{
    return Item>=TradeItem::Boots && Quantity(Item) && !Equipped(Item) && TradeInfo(Item).Cost;
}

bool UWaylightSession::Sell(TradeItem Item)
{
    if(!CanSell(Item)) return false;
    --Stock[int(Item)];
    Copper+=GuildRules::Resale;
    GetGameInstance()->GetSubsystem<UPristonAudio>()->Effect(EPristonCue::Sell,int(Item));
    return true;
}

const TCHAR* UWaylightSession::ForgeBlock() const
{
    if(Quantity(TradeItem::SunClasp)) return TEXT("Already forged");
    if(!Quantity(TradeItem::Clasp)) return TEXT("Buy a clasp from Reto");
    if(!Quantity(TradeItem::Sunstone)) return TEXT("Need a sunstone");
    if(Copper<ForgeCost) return TEXT("Need two coins");
    return nullptr;
}

bool UWaylightSession::Forge()
{
    if(ForgeBlock()) return false;
    Copper-=ForgeCost;
    --Stock[int(TradeItem::Sunstone)];
    --Stock[int(TradeItem::Clasp)];
    ++Stock[int(TradeItem::SunClasp)];
    Worn[int(TradeItem::SunClasp)]=Equipped(TradeItem::Clasp);
    Worn[int(TradeItem::Clasp)]=false;
    GetGameInstance()->GetSubsystem<UPristonAudio>()->Effect(EPristonCue::Forge);
    const FVector Anvil(-4819,738,116);
    FContactEffects::Play(GetWorld(),EPristonVisualCue::Forge,&Anvil);
    return true;
}

const TCHAR* UWaylightSession::ApplyBlock(TradeItem Item) const
{
    if(!Quantity(Item)) return TEXT("None in your bag");
    if(Item==TradeItem::Sunstone) return TEXT("For the forge");
    if(Item==TradeItem::Life && Health()>=MaxHealth()) return TEXT("HP full");
    if(Item==TradeItem::Bread && Health()>=MaxHealth() && Stamina()>=100) return TEXT("HP and stamina full");
    if(Item==TradeItem::Mana && !Learned()) return TEXT("Learn Waylight first");
    if(Item==TradeItem::Mana && Mana>=ManaLimit()) return TEXT("Mana full");
    if(Item==TradeItem::Endurance && Stamina()>=100) return TEXT("Stamina full");
    if(Equipped(Item))
    {
        if(Item==TradeItem::Belt && (Stock[0]>2 || Stock[1]>2 || Stock[2]>2))
            return TEXT("Carry at most 2 of each");
        if((Item==TradeItem::Clasp || Item==TradeItem::SunClasp) && Mana>1)
            return TEXT("Spend extra mana first");
    }
    return nullptr;
}

bool UWaylightSession::Apply(TradeItem Item)
{
    if(ApplyBlock(Item)) return false;
    if(Gear(Item))
    {
        Worn[int(Item)]=!Worn[int(Item)];
        GetGameInstance()->GetSubsystem<UPristonAudio>()->Effect(Equipped(Item)?EPristonCue::Equip:EPristonCue::Remove,int(Item));
        FContactEffects::Play(GetWorld(),EPristonVisualCue::Gear);
        return true;
    }
#if __has_include("Windbell.h")
    if(Item==TradeItem::Life || Item==TradeItem::Bread)
        GetGameInstance()->GetSubsystem<UWindbellHunt>()->HP=FMath::Min(MaxHealth(),Health()+(Item==TradeItem::Life?GuildRules::Heal:GuildRules::BreadHP));
#endif
    FContactEffects::Play(GetWorld(),Item==TradeItem::Mana?EPristonVisualCue::Mana:
        Item==TradeItem::Endurance?EPristonVisualCue::Vigour:EPristonVisualCue::Life);
    if(Item==TradeItem::Mana) ++Mana;
    if(Item==TradeItem::Endurance || Item==TradeItem::Bread)
    {
        Reserve=FMath::Min(100.f,Reserve+(Item==TradeItem::Bread?GuildRules::BreadRES:GuildRules::Tonic));
        bWinded=false;
    }
    --Stock[int(Item)];
    GetGameInstance()->GetSubsystem<UPristonAudio>()->Effect(Item==TradeItem::Bread?EPristonCue::Bread:EPristonCue::Drink,int(Item));
    return true;
}

float UWaylightSession::UpdatePace(float Dt,bool Sprint,bool Moving)
{
    if(!Sprint || Reserve>=GuildRules::Winded) bWinded=false;
    const bool Fast=Sprint && Moving && !bWinded && Reserve>0;
    Reserve=FMath::Clamp(Reserve+Dt*(Fast?-GuildRules::Drain:GuildRules::Restore),0.f,100.f);
    if(Reserve<=0) bWinded=true;
    return (Equipped(TradeItem::Boots)?GuildRules::Boots/100.f:1.f)*(Fast?GuildRules::Sprint/100.f:1.f);
}
