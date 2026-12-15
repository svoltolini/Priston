#include "MarketPlay.h"
#include "TownFigure.h"
#include "SunwellCast.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"

const AMarketHUD::FTradeButton* AMarketHUD::TradeAt(FVector2D Cursor) const
{
    for(const auto& Button:TradeButtons)
        if(Button.Bounds.IsInside(Cursor)) return &Button;
    return nullptr;
}

TOptional<FVector2D> AMarketHUD::TradeButton(ETradeAction Action,ETradeItem Item) const
{
    for(const auto& Button:TradeButtons)
        if(Button.Action==Action && Button.Item==Item) return Button.Bounds.GetCenter()+CanvasOrigin;
    return {};
}

// All layout is in design units. Only convert to physical canvas pixels
// at the drawing boundary. Hit testing consumes those very same rectangles.
struct FTradeCanvas
{
    using I=ETradeItem;
    using A=ETradeAction;
    using C=FLinearColor;
    using Service=SunwellCast::EService;
    AMarketHUD& HUD;
    const AMarketController& Player;
    const UWaylightSession& Bag;
    FVector2D Cursor;
    float S,W,H;
    const C Sable{.011,.007,.006,.975}, Ink{.009,.018,.023,.97}, Steel{.025,.044,.049};
    const C Edge{.32,.16,.055}, Brass{.62,.36,.13}, Gold{1,.705,.31}, Cream{1,.924,.77};
    const C Jade{.018,.113,.108}, Mint{.42,.94,.75}, Dim{.62,.56,.46};

    FBox2D Box(float X,float Y,float DX,float DY) const
    {
        return FBox2D(FVector2D(X,Y)*S,FVector2D(X+DX,Y+DY)*S);
    }
    void Rect(float X,float Y,float DX,float DY,C Colour)
    {
        HUD.DrawRect(Colour,X*S,Y*S,DX*S,DY*S);
    }
    float Measure(const FString& Words,float Size) const
    {
        float DX,DY;
        HUD.GetTextSize(Words,DX,DY,GEngine->GetMediumFont(),Size*S);
        return DX/S;
    }
    void Text(const FString& Words,float X,float Y,float Size,C Tint,bool Centre=false,float Max=1000)
    {
        auto* Font=GEngine->GetMediumFont();
        float DX,DY;
        HUD.GetTextSize(Words,DX,DY,Font,Size*S);
        const float Fit=DX>Max*S?Max*S/DX:1.f;
        HUD.DrawText(Words,Tint,X*S-(Centre?DX*Fit*.5f:0),Y*S-DY*Fit*.5f,Font,Size*S*Fit);
    }
    void Icon(I Item,float X,float Y,float Size)
    {
        if(Item==I::Count) return;
        auto* Image=HUD.TradeIcons[int(Item)].Get();
        if(Image) HUD.DrawTexture(Image,X*S,Y*S,Size*S,Size*S,0,0,1,1,C::White,BLEND_Translucent);
    }
    void Star(float X,float Y,float R)
    {
        for(float J:{-1.f,1.f}) for(float K:{-1.f,1.f})
            HUD.DrawLine(X*S,(Y+J*R)*S,(X+K*R*.72f)*S,Y*S,Brass,1.3f*S);
        Rect(X-1,Y-1,2,2,Gold);
    }
    void Frame(float X,float Y,float DX,float DY,C Fill,C Border)
    {
        Rect(X,Y,DX,DY,Border);
        Rect(X+1,Y+1,DX-2,DY-2,Fill);
    }
    void Panel(float X,float Y,float DX,float DY)
    {
        Rect(X-4,Y-4,DX+8,DY+10,C(0,0,0,.48));
        Frame(X,Y,DX,DY,Sable,Brass);
        Frame(X+4,Y+4,DX-8,DY-8,Ink,Edge);
        for(int J:{0,1})
        {
            const float V=Y+5+(DY-10)*J;
            Rect(X+14,V,DX-28,1,Edge);
            for(int K:{0,1})
            {
                const float U=X+6+(DX-12)*K;
                Rect(U-21*K,V,21,1,Gold);
                Rect(U,V-21*J,1,21,Gold);
                Star(U,V,5);
            }
        }
    }
    FBox2D Button(float X,float Y,float DX,const FString& Label,A Action,I Item=I::Count,bool Accent=false,bool Passive=false)
    {
        const FBox2D Bounds=Box(X,Y,DX,34);
        const bool Enabled=Action!=A::None || Passive;
        const bool Hot=Enabled && Bounds.IsInside(Cursor);
        Frame(X,Y,DX,34,Hot?C(.055,.21,.18):Accent?Jade:Sable,Hot?Gold:Enabled?Brass:Steel);
        if(Enabled) Rect(X+3,Y+2,DX-6,1,Hot?Brass:Edge);
        Text(Label,X+DX*.5f,Y+17,1.01f,Enabled?(Hot?Cream:Gold):Dim,true,DX-10);
        if(Action!=A::None) HUD.TradeButtons.Add({Action,Item,Bounds});
        return Bounds;
    }
    void Purse(float X,float Y)
    {
        Star(X,Y,8);
        Text(FString::Printf(TEXT("%d %s"),Bag.Coins(),Bag.Coins()==1?TEXT("coin"):TEXT("coins")),X+14,Y,1.05f,Gold);
    }
    void Belt()
    {
        const float X=W*.5f-257,Y=H-92;
        Panel(X,Y,514,74);
        const TCHAR* Titles[]={TEXT("HP"),TEXT("MANA"),TEXT("RES")};
        const C Colour[]={{.8,.04,.025},{.055,.37,1},{.085,.59,.23}};
        const int Current[]={Bag.Health(),Bag.ManaNow(),Bag.Stamina()};
        const int Max[]={Bag.MaxHealth(),Bag.ManaLimit(),100};
        for(int J=0;J<3;++J)
        {
            const I Item=I(J);
            const float L=X+10+J*136;
            const FBox2D Bounds=Box(L,Y+9,134,56);
            const bool Hover=Bounds.IsInside(Cursor);
            HUD.TradeButtons.Add({A::Apply,Item,Bounds});
            Frame(L,Y+9,134,56,Hover?Jade:Sable,Hover?Gold:Edge);
            Icon(Item,L+2,Y+8,57);
            Text(FString::FromInt(J+1),L+5,Y+19,.87f,Gold);
            Text(FString::Printf(TEXT("%s   x%d"),Titles[J],Bag.Quantity(Item)),L+62,Y+21,.87f,Cream);
            Rect(L+62,Y+34,62,6,Steel);
            const float Fill=62.f*Current[J]/Max[J];
            if(Fill>0)
            {
                Rect(L+62,Y+34,Fill,6,Colour[J]);
                Rect(L+62,Y+34,Fill,1,C(1,1,1,.47));
            }
            Text(FString::Printf(TEXT("%d / %d"),Current[J],Max[J]),L+62,Y+51,.83f,Dim);
            if(Hover && Player.LessonNotice().IsEmpty())
            {
                Frame(L-32,Y-41,219,34,Ink,Edge);
                Text(TradeInfo(Item).Effect,L+77,Y-24,.95f,Cream,true);
            }
        }
        Button(X+421,Y+20,81,TEXT("Bag   V"),A::Bag);
        if(!Player.LessonNotice().IsEmpty())
        {
            Frame(X+27,Y-44,460,36,Ink,Edge);
            Text(Player.LessonNotice(),W*.5f,Y-26,1.03f,Cream,true,442);
        }
    }
    void Inventory(bool Routes)
    {
        const float X=W*.5f-353,Y=H*.5f-248;
        Rect(0,0,W,H,C(0,0,0,.37));
        Panel(X,Y,706,496);
        Text(TEXT("Traveller’s bag"),X+27,Y+37,1.58f,Gold);
        Purse(X+463,Y+37);
        Button(X+570,Y+20,113,TEXT("Close   Esc"),A::Bag);
        Rect(X+25,Y+68,656,1,Edge);
        Text(TEXT("INVENTORY"),X+26,Y+94,.96f,Gold);
        Text(FString::Printf(TEXT("Potion limit   %d each"),Bag.Limit()),X+191,Y+94,.93f,Dim);
        const I Selected=Player.Selection();
        for(int J=0;J<int(I::Count);++J)
        {
            const I Item=I(J);
            const float L=X+26+99*(J%3),T=Y+114+93*(J/3);
            const FBox2D Bounds=Box(L,T,91,85);
            const int Count=Bag.Quantity(Item);
            const bool Active=Item==Selected && Count;
            Frame(L,T,91,85,Active?Jade:Sable,Active || (Count && Bounds.IsInside(Cursor))?Gold:Edge);
            if(Count)
            {
                HUD.TradeButtons.Add({A::Select,Item,Bounds});
                Icon(Item,L+6,T+1,79);
                if(Bag.Equipped(Item))
                {
                    Rect(L+1,T+66,89,18,Ink);
                    Text(TEXT("WORN"),L+45,T+74,.81f,Mint,true);
                }
                else if(Count>1) Text(FString::Printf(TEXT("x%d"),Count),L+67,T+71,.94f,Cream);
            }
            else Star(L+45,T+42,3);
        }
        const float R=X+336;
        Frame(R,Y+82,344,141,Sable,Edge);
        if(Bag.Quantity(Selected))
        {
            const auto& D=TradeInfo(Selected);
            Icon(Selected,R+4,Y+91,115);
            Text(D.Name,R+118,Y+109,1.26f,Cream,false,210);
            Text(D.Effect,R+118,Y+139,.97f,Dim,false,215);
            const TCHAR* Why=Bag.ApplyBlock(Selected);
            const TCHAR* Label=Why?Why:Bag.Equipped(Selected)?TEXT("Unequip"):Bag.Gear(Selected)?TEXT("Equip"):TEXT("Use");
            Button(R+118,Y+166,201,Label,Why?A::None:A::Apply,Selected,!Why);
        }
        else Text(TEXT("Select an item"),R+172,Y+151,1.17f,Cream,true);
        Text(TEXT("EQUIPMENT"),R,Y+248,.96f,Gold);
        int K=0;
        for(I Item:{I::Boots,I::Belt,Bag.Equipped(I::SunClasp)?I::SunClasp:I::Clasp})
        {
            const float T=Y+266+40*K++;
            Frame(R,T,344,37,Steel,Edge);
            const TCHAR* Slot=Item==I::Boots?TEXT("Feet"):Item==I::Belt?TEXT("Waist"):TEXT("Cloak");
            Text(Slot,R+13,T+18,.99f,Dim);
            if(Bag.Equipped(Item))
            {
                Icon(Item,R+89,T,36);
                Text(TradeInfo(Item).Name,R+138,T+18,1.01f,Mint);
                HUD.TradeButtons.Add({A::Select,Item,Box(R,T,344,37)});
            }
            else Text(TEXT("Empty"),R+138,T+18,.98f,Dim);
        }
        const FString& Notice=Player.LessonNotice();
        Text(Notice.IsEmpty()?FString(TEXT("Hold Space while moving to sprint. Rest to recover RES.")):Notice,
            X+353,Y+407,1.f,Notice.IsEmpty()?Dim:Mint,true);
        if(Routes)
        {
            Button(X+25,Y+437,212,TEXT("Reto   ·   Outfitter"),A::FindReto);
            Button(X+247,Y+437,212,TEXT("Lukas   ·   Forge"),A::FindLukas);
            Button(X+469,Y+437,212,TEXT("Silvan   ·   Potions"),A::FindSilvan);
        }
        else Text(TEXT("Visit the merchants in Sunwell to trade."),X+353,Y+454,1.f,Cream,true);
    }

    void Shop(Service Role)
    {
        const bool Potions=Role==Service::Potions, Smith=Role==Service::Smith;
        const float X=W-363,Y=H*.5f-259;
        Panel(X,Y,348,518);
        Text(Smith?TEXT("Guild forge"):Potions?TEXT("Apothecary"):TEXT("Outfitter"),X+22,Y+37,1.47f,Gold);
        Purse(X+237,Y+37);
        Rect(X+20,Y+65,308,1,Edge);
        if(Smith)
        {
            const bool Preview=Player.PreviewingForge();
            const bool Done=Bag.Quantity(I::SunClasp)>0;
            Icon(I::SunClasp,X+91,Y+69,166);
            Text(TEXT("Sunwell clasp"),X+174,Y+240,1.47f,Cream,true);
            Text(TEXT("+2 maximum mana while worn"),X+174,Y+269,1.05f,Mint,true);
            if(!Done)
            {
                int K=0;
                for(I Item:{I::Clasp,I::Sunstone})
                {
                    const float T=Y+292+K++*43;
                    Frame(X+21,T,306,40,Sable,Edge);
                    Icon(Item,X+30,T,40);
                    Text(TradeInfo(Item).Name,X+82,T+19,1,Cream);
                    Text(Bag.Quantity(Item)?TEXT("1 / 1"):TEXT("0 / 1"),X+269,T+19,1,Bag.Quantity(Item)?Mint:Dim);
                }
                Text(Preview?TEXT("Use both items and pay 2 coins?"):TEXT("Reforging fee   ·   2 coins"),X+174,Y+402,1.05f,Gold,true);
                if(Preview)
                {
                    Button(X+21,Y+437,148,TEXT("Cancel"),A::CancelForge);
                    Button(X+179,Y+437,148,TEXT("Confirm"),A::Forge,I::Count,true);
                }
                else
                {
                    const TCHAR* Why=Bag.ForgeBlock();
                    Button(X+21,Y+437,306,Why?Why:TEXT("Review upgrade"),Why?A::None:A::Preview,I::Count,!Why);
                }
            }
            else
            {
                Star(X+174,Y+339,20);
                Text(TEXT("Forged by Lukas"),X+174,Y+392,1.32f,Gold,true);
                Text(Bag.Equipped(I::SunClasp)?TEXT("Equipped"):TEXT("Open your bag to equip"),X+174,Y+430,1.06f,Cream,true);
            }
        }
        else
        {
            const I Sundries[]={I::Boots,I::Belt,I::Clasp,I::Bread};
            const float Row=Potions?128:97;
            for(int K=0;K<(Potions?3:4);++K)
            {
                const I Item=Potions?I(K):Sundries[K];
                const auto& D=TradeInfo(Item);
                const float T=Y+79+K*Row,L=X+116;
                const float Size=Potions?108:86;
                Frame(X+15,T,318,Row-6,Sable,Edge);
                Icon(Item,X+(Potions?11:21),T+(Row-Size-6)*.5f,Size);
                Text(D.Name,L,T+(Potions?22:16),1.19f,Cream);
                Text(D.Effect,L,T+(Potions?46:38),.92f,Dim);
                if(Potions)
                    Text(FString::Printf(TEXT("Carrying    %d / %d"),Bag.Quantity(Item),Bag.Limit()),L,T+66,.91f,Mint);
                const TCHAR* Why=Bag.PurchaseBlock(Item);
                const bool Sell=!Potions && Bag.Quantity(Item) && !Bag.Equipped(Item);
                const FString Label=Why?FString(Why):FString::Printf(TEXT("Buy   ·   %d %s"),D.Cost,D.Cost==1?TEXT("coin"):TEXT("coins"));
                const float Top=T+Row-46;
                Button(L,Top,Potions?205:109,Label,Why?A::None:A::Buy,Item,!Why);
                if(Sell) Button(L+116,Top,89,TEXT("Sell   ·   1"),A::Sell,Item);
                else if(!Potions) Text(Bag.Equipped(Item)?FString(TEXT("Worn")):
                    FString::Printf(TEXT("Owned   %d"),Bag.Quantity(Item)),L+161,Top+17,.94f,Dim,true);
            }
        }
        const FString& Notice=Player.LessonNotice();
        if(!Notice.IsEmpty()) Text(Notice,X+174,Y+488,.97f,Mint,true,308);
        else if(!Smith) Text(Potions?TEXT("Use keys 1, 2 and 3 on the road."):TEXT("Open your bag with V to equip."),X+174,Y+486,.97f,Dim,true);
    }
    void Conversation()
    {
        const auto& Who=SunwellCast::All()[Player.Guide()->ResidentIndex];
        const bool Mage=Who.Service==Service::Lesson;
        if(!Mage && Who.Service!=Service::None) Shop(Who.Service);
        TArray<FString> Words,Lines;
        Player.Line().ToString().ParseIntoArrayWS(Words);
        FString Line;
        for(const auto& Word:Words)
        {
            const FString Next=Line.IsEmpty()?Word:Line+TEXT(" ")+Word;
            if(!Line.IsEmpty() && Measure(Next,1.17f)>552)
            {
                Lines.Add(Line);
                Line=Word;
            }
            else Line=Next;
        }
        Lines.Add(Line);
        const float Height=147+Lines.Num()*25+(Mage?87:0);
        const float Mid=W*.5f,Y=H-Height-28;
        Panel(Mid-308,Y,616,Height);
        Text(Who.Name.ToString(),Mid,Y+31,1.67f,Gold,true);
        Text(Who.Trade.ToString().ToUpper(),Mid,Y+57,.95f,Dim,true);
        for(int J:{-1,1})
        {
            Star(Mid+J*123,Y+33,6);
            Rect(Mid+(J<0?-276:135),Y+33,141,1,Edge);
        }
        for(int J=0;J<Lines.Num();++J) Text(Lines[J],Mid,Y+90+25*J,1.17f,Cream,true);
        if(Mage) HUD.DrawLesson(Player,Cursor,S,(Y+Height-139)*S);
        HUD.ReplayBounds=Button(Mid-166,Y+Height-54,156,TEXT("Hear again"),A::None,I::Count,false,true);
        const FBox2D Exit=Button(Mid+10,Y+Height-54,156,TEXT("Farewell"),A::None,I::Count,true,true);
        HUD.CloseMin=Exit.Min;
        HUD.CloseMax=Exit.Max;
    }
};

void AMarketHUD::DrawTrade(const AMarketController& Controller,FVector2D Cursor,float S,bool ShowRoutes)
{
    if(!TradeIcons.Num())
    {
        for(int J=0;J<int(ETradeItem::Count);++J)
        {
            const TCHAR* Name=TradeInfo(ETradeItem(J)).Icon;
            TradeIcons.Add(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Trade/T_%s.T_%s"),Name,Name)));
        }
    }
    FTradeCanvas View{*this,Controller,*GetGameInstance()->GetSubsystem<UWaylightSession>(),Cursor,S,Canvas->SizeX/S,Canvas->SizeY/S};
    if(Controller.BagOpen()) View.Inventory(ShowRoutes);
    else if(Controller.InDialogue()) View.Conversation();
    else View.Belt();
}
