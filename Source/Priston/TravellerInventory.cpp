#include "Waylight.h"
#include "Engine/GameInstance.h"
#if __has_include("Windbell.h")
#include "Windbell.h"
#endif

using TradeItem=ETradeItem;

const FTradeInfo& TradeInfo(ETradeItem Item)
{
    static const FTradeInfo Goods[]={
        {TEXT("Life potion"),TEXT("Life"),TEXT("Restores 40 HP"),1},
        {TEXT("Mana draught"),TEXT("Mana"),TEXT("Restores 1 mana"),1},
        {TEXT("Vigour tonic"),TEXT("Endurance"),TEXT("Restores 60 RES"),1},
        {TEXT("Trail boots"),TEXT("Boots"),TEXT("10% faster travel"),3},
        {TEXT("Leather belt"),TEXT("Belt"),TEXT("Carry 6 of each potion"),2},
        {TEXT("Cloak clasp"),TEXT("Clasp"),TEXT("+1 maximum mana"),2},
        {TEXT("Sunwell clasp"),TEXT("SunClasp"),TEXT("+2 maximum mana"),0},
        {TEXT("Rye loaf"),TEXT("Bread"),TEXT("Restores 15 HP and 25 RES"),1},
        {TEXT("Sunstone"),TEXT("Sunstone"),TEXT("Bring to Lukas with a cloak clasp"),0}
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
    return Equipped(TradeItem::SunClasp)?3:Equipped(TradeItem::Clasp)?2:1;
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
    return true;
}

bool UWaylightSession::Sell(TradeItem Item)
{
    if(!Quantity(Item) || Equipped(Item) || !TradeInfo(Item).Cost) return false;
    --Stock[int(Item)];
    ++Copper;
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
    return true;
}

const TCHAR* UWaylightSession::ApplyBlock(TradeItem Item) const
{
    if(!Quantity(Item)) return TEXT("None in your bag");
    if(Item==TradeItem::Sunstone) return TEXT("For the forge");
    if(Item==TradeItem::Life && Health()>=MaxHealth()) return TEXT("HP full");
    if(Item==TradeItem::Bread && Health()>=MaxHealth() && Stamina()>=100) return TEXT("HP and RES full");
    if(Item==TradeItem::Mana && !Learned()) return TEXT("Learn Waylight first");
    if(Item==TradeItem::Mana && Mana>=ManaLimit()) return TEXT("Mana full");
    if(Item==TradeItem::Endurance && Stamina()>=100) return TEXT("RES full");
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
        return true;
    }
#if __has_include("Windbell.h")
    if(Item==TradeItem::Life || Item==TradeItem::Bread)
        GetGameInstance()->GetSubsystem<UWindbellHunt>()->HP=FMath::Min(MaxHealth(),Health()+(Item==TradeItem::Life?40:15));
#endif
    if(Item==TradeItem::Mana) ++Mana;
    if(Item==TradeItem::Endurance || Item==TradeItem::Bread)
    {
        Reserve=FMath::Min(100.f,Reserve+(Item==TradeItem::Bread?25.f:60.f));
        bWinded=false;
    }
    --Stock[int(Item)];
    return true;
}

float UWaylightSession::UpdatePace(float Dt,bool Sprint,bool Moving)
{
    if(!Sprint || Reserve>=30) bWinded=false;
    const bool Fast=Sprint && Moving && !bWinded && Reserve>0;
    Reserve=FMath::Clamp(Reserve+Dt*(Fast?-14.f:7.f),0.f,100.f);
    if(Reserve<=0) bWinded=true;
    return (Equipped(TradeItem::Boots)?1.1f:1.f)*(Fast?1.25f:1.f);
}
