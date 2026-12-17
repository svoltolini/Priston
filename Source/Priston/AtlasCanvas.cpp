#include "AtlasCanvas.h"
#include "Engine/Texture2D.h"
#include "Engine/Font.h"
#include "CanvasItem.h"

namespace
{
// Rasterise the engine typeface at display size. Scaling a fixed-size atlas
// glyph after rasterisation loses the counters of small text on Retina screens.
struct FAtlasLabel final : FCanvasTextStringViewItem
{
    using FCanvasTextStringViewItem::FCanvasTextStringViewItem;
    FVector2D Extent() const { return GetTextSize(1); }
};

FSlateFontInfo AtlasFont(float Scale)
{
    FSlateFontInfo Font=GEngine->GetMediumFont()->GetLegacySlateFontInfo();
    Font.Size=FMath::Max(6,FMath::RoundToInt(Font.Size*Scale));
    return Font;
}
}

FAtlasCanvas::FAtlasCanvas(AMarketHUD& HUD,AMarketController& PC,FVector2D Cursor,float Scale)
    : H(HUD),P(PC),U(PC.Atlas),Opt(U.Options),
      Bag(*PC.GetGameInstance()->GetSubsystem<UWaylightSession>()),
      Hunt(*PC.GetGameInstance()->GetSubsystem<UWindbellHunt>()),
      Mouse(Cursor),S(Scale),W(H.Canvas->SizeX/S),Y(H.Canvas->SizeY/S),
      T(Opt.Text*.01f),Body(1.35f*T),Row(29*T+16)
{
}

void FAtlasCanvas::Border(FBox2D B,C Colour,float D) const
{
    const FVector2D L=B.Min/S,R=B.Max/S;
    Rect(L.X,L.Y,R.X-L.X,D,Colour);
    Rect(L.X,R.Y-D,R.X-L.X,D,Colour);
    Rect(L.X,L.Y,D,R.Y-L.Y,Colour);
    Rect(R.X-D,L.Y,D,R.Y-L.Y,Colour);
}

// Engraved strokes on a square grid. Project directly to the display canvas.
// The same symbols appear on the directory, pins, key strips and controls.
void FAtlasCanvas::Glyph(int Shape,float X,float V,float R,C Colour) const
{
    auto Stroke=[&](std::initializer_list<FVector2D> Path)
    {
        FVector2D Last{};
        bool First=true;
        for(auto Q:Path)
        {
            if(!First) Line(X+Last.X*R,V+Last.Y*R,X+Q.X*R,V+Q.Y*R,Colour,FMath::Max(1.6f,R*.136f));
            Last=Q; First=false;
        }
    };
    switch(Shape)
    {
    case 1: // arch
        Stroke({{-.8,.8},{-.8,-.3},{-.48,-.8},{0,-1},{.48,-.8},{.8,-.3},{.8,.8}});
        Stroke({{-1,.8},{1,.8}}); Stroke({{0,.8},{0,-.68}}); break;
    case 2: // bust
        Stroke({{-.95,.88},{-.65,.38},{0,.2},{.65,.38},{.95,.88}});
        Stroke({{0,.12},{-.4,-.24},{-.4,-.69},{0,-1},{.4,-.69},{.4,-.24},{0,.12}}); break;
    case 3: // awning
        Stroke({{-.75,.05},{-.75,.83},{.75,.83},{.75,.05}});
        Stroke({{-1,-.1},{-.65,-.8},{.65,-.8},{1,-.1},{.5,.1},{0,-.1},{-.5,.1},{-1,-.1}}); break;
    case 4: // signpost
        Stroke({{0,1},{0,-1}}); Stroke({{-.65,-.7},{.6,-.7},{1,-.38},{.6,-.08},{-.65,-.08}});
        Stroke({{.6,.18},{-.6,.18},{-1,.46},{-.6,.74},{.6,.74}}); break;
    case 5:
        Stroke({{-1,.82},{0,-.94},{1,.82},{-1,.82}});Stroke({{0,-.27},{0,.24}});Rect(X-1,V+.46*R,2,2,Colour);break;
    case 6:
        Stroke({{-.8,.94},{.55,-.56}}); Stroke({{-.52,.62},{-.54,-.35},{0,-.8},{.97,-.99},{.78,0},{.35,.49},{-.52,.62}});break;
    case 7:
        for(float D:{-1.f,1.f}) Stroke({{0,-.46},{D*.93,-.8},{D*.93,.55},{0,.87},{0,-.46}});
        break;
    case 8:
        Stroke({{-.8,.05},{-.12,.74},{.94,-.7}});break;
    case 9:
        Stroke({{-1,-.6},{-.4,-.9},{.4,-.6},{1,-.9},{1,.6},{.4,.9},{-.4,.56},{-1,.91},{-1,-.6}});
        Stroke({{-.4,-.9},{-.4,.56}});Stroke({{.4,-.6},{.4,.9}});break;
    case 10:
        Stroke({{-.4,-.78},{-.4,.78}}); Stroke({{.4,-.78},{.4,.78}});break;
    case 11:
        Stroke({{-.72,-.16},{-.72,.78},{.72,.78},{.72,-.16},{-.72,-.16}});
        Stroke({{-.43,-.16},{-.43,-.66},{0,-1},{.43,-.66},{.43,-.16}});break;
    case 12:
        for(float D:{-1.f,1.f}) Stroke({{D,-.5},{D,.5},{0,1},{0,0},{D,-.5},{0,-1},{0,0}});
        break;
    case 13:
        for(int J=0;J<3;++J)
        {
            const float L=-.64f+J*.64f,Q=J==1?.37f:-.25f;
            Stroke({{L,.9},{L,-.9}});Rect(X+(L-.2)*R,V+(Q-.17)*R,.4*R,.34*R,Colour);
        }
        break;
    // Field specimens. The guide and the satchel share the same mark for
    // an enemy and its drop. Indices match the stable inventory slots.
    case 101: // clover knot
        for(int J=0;J<3;++J)
        {
            const auto Petal=[J](double L,double B){ return FVector2D(L,B).GetRotated(120.*J); };
            Stroke({{0,0},Petal(-.4,-.53),Petal(-.31,-.93),Petal(0,-.82),
                Petal(.31,-.93),Petal(.4,-.53),{0,0}});
        }
        Stroke({{0,0},{-.05,.61},{-.33,1}}); break;
    case 102: // pear seal
        Stroke({{0,-.6},{-.32,-.46},{-.46,-.02},{-.74,.37},{-.6,.78},{0,.94},
                {.6,.78},{.74,.37},{.46,-.02},{.32,-.46},{0,-.6},{-.18,-1}});
        Stroke({{.03,-.66},{.4,-.97},{.78,-.95},{.51,-.66},{.03,-.66}});break;
    case 103: // briar seed
        Stroke({{0,-.63},{-.56,-.35},{-.65,.3},{0,.98},{.65,.3},{.56,-.35},{0,-.63},{0,-1}});
        Stroke({{-.92,-.71},{0,.04},{.92,-.71}});Stroke({{0,.04},{0,.5}});break;
    case 104: // thorn ring
        for(int J=0;J<6;++J)
        {
            const FVector2D Spoke=FVector2D(0,-.68).GetRotated(J*60.);
            Stroke({Spoke,Spoke.GetRotated(60.)});
            Stroke({Spoke,Spoke.GetRotated(19.)*1.5});
        }
        break;
    case 105: // reed mask
        Stroke({{0,-.48},{-.83,-.9},{-.7,.22},{0,.96},{.7,.22},{.83,-.9},{0,-.48},{0,.37}});
        for(float D:{1.f,-1.f}) Stroke({{.27*D,.05},{.55*D,-.11}});
        break;
    case 106: // brook glass
        Stroke({{0,-1},{-.72,.08},{-.57,.69},{0,.95},{.57,.69},{.72,.08},{0,-1}});
        Stroke({{-.4,.3},{-.19,.12},{.12,.32},{.4,.17}}); break;
    case 107: // ember scale
        for(float D:{1.f,-1.f}) Stroke({{0,-.97},{.8*D,-.46},{.66*D,.35},{0,1},{.32*D,.04},{0,-.42}});
        break;
    case 108: // iron crest
        for(float D:{1.f,-1.f}) Stroke({{0,.98},{D*.8,.28},{D*.92,-.8},{D*.32,-.4},{0,-1},{0,.38}});
        break;
    case 109: // wyrm heart
        for(float D:{1.f,-1.f}) Stroke({{0,.94},{D*.9,-.07},{D*.73,-.75},{D*.35,-.6},{0,-.15},{0,.47}});
        break;
    case 110: // brass bell
        for(float D:{1.f,-1.f}) Stroke({{0,-.71},{.44*D,-.53},{D*.59,.25},{D*.85,.55},{0,.55}});
        Stroke({{0,-1},{0,-.71}}); Stroke({{-.2,.67},{0,.92},{.2,.67}});break;
    case 100+Windbell::Sweetleaf:
        Stroke({{-.6,.63},{-.68,-.21},{-.16,-.78},{.93,-.92},{.79,-.06},{.16,.5},{-.6,.63}});
        Stroke({{-.94,.99},{.56,-.56}});Stroke({{-.14,.15},{.38,.06}});break;
    case 100+Windbell::Rush:
        for(float D:{-1.f,0.f,1.f})
        {
            const float Tip=-1.f+.32f*FMath::Abs(D);
            Stroke({{0,.98},{D*.46,.07},{D*.71,Tip}});
            Stroke({{D*.63,Tip+.31},{D*.71,Tip}});
        }
        break;
    default:
        for(int J=0;J<8;++J)
        {
            const FVector2D D=FVector2D(0,-1).GetRotated(J*45.);
            Stroke({D*.7,D*(J%2?.83:1.16)});
        }
        Stroke({{0,-.58},{.46,0},{0,.58},{-.46,0},{0,-.58}});
    }
}

void FAtlasCanvas::Panel(float X,float V,float Width,float Height) const
{
    Rect(X-4,V-3,Width+8,Height+10,Shade);
    Rect(X,V,Width,Height,Opt.Contrast?C::Black:Ink);
    Border(Box(X,V,Width,Height),Trim,1.25);
    Rect(X+12,V,Width-24,1.6,Gold);
    for(int J:{0,1})
    {
        const float L=X+J*(Width-5)+2;
        Rect(L,V,2,19,Gold);
        Rect(L,V+Height-17,2,15,Trim);
    }
}

float FAtlasCanvas::Measure(const FString& Words,float Size) const
{
    return FAtlasLabel(FVector2D::ZeroVector,Words,AtlasFont(Size*S),Ivory).Extent().X/S;
}

void FAtlasCanvas::Text(const FString& Words,float X,float V,float Size,C Colour,float Max,float Align) const
{
    if(Words.IsEmpty() || Max<=0) return;
    FAtlasLabel Label(FVector2D::ZeroVector,Words,AtlasFont(Size*S),Colour);
    auto Extent=Label.Extent();
    if(Extent.X>Max*S)
    {
        Label.SlateFontInfo=AtlasFont(Size*S*Max*S/Extent.X);
        Extent=Label.Extent();
        const double Fit=FMath::Min(1.,Max*S/FMath::Max(Extent.X,1.));
        Label.Scale=FVector2D(Fit);
        Extent*=Fit;
    }
    Label.Position=FVector2D(FMath::RoundToFloat(X*S-Extent.X*Align),FMath::RoundToFloat(V*S-Extent.Y*.5));
    H.Canvas->DrawItem(Label);
}

TArray<FString> FAtlasCanvas::Wrap(const FString& Words,float Max,float Size) const
{
    TArray<FString> Lines,Parts;
    Words.ParseIntoArrayWS(Parts);
    FString Current;
    for(const auto& Part:Parts)
    {
        const FString Next=Current.IsEmpty()?Part:Current+TEXT(" ")+Part;
        if(!Current.IsEmpty() && Measure(Next,Size)>Max) { Lines.Add(Current); Current=Part; }
        else Current=Next;
    }
    if(!Current.IsEmpty()) Lines.Add(Current);
    return Lines;
}

void FAtlasCanvas::Copy(const FString& Words,float X,float V,float Max,float Height,C Colour) const
{
    const auto Lines=Wrap(Words,Max,Body);
    const float Pitch=FMath::Min(27*T,Height/FMath::Max(Lines.Num(),1));
    for(int J=0;J<Lines.Num();++J)
        Text(Lines[J],X,V+(J+.5)*Pitch,FMath::Min(Body,Pitch/19),Colour,Max);
}

bool FAtlasCanvas::Register(FBox2D Bounds,O Action,int Value,bool Enabled)
{
    const int J=U.Hits.Add({Action,Value,Bounds,Enabled});
    const bool Focus=U.Keyboard && J==U.Focus && U.Context!=0 && U.Context!=6;
    const bool Hot=!U.Keyboard && Bounds.IsInside(Mouse);
    if(Focus) Border(Bounds,Mint,2.6);
    else if(Hot) Border(Bounds,Gold,1.6);
    return Focus || Hot;
}

FBox2D FAtlasCanvas::Button(const FString& Label,float X,float V,float Width,float Height,O Action,
    int Value,bool Selected,bool Enabled,int Symbol)
{
    const auto Bounds=Box(X,V,Width,Height);
    const bool Hot=!U.Keyboard && Bounds.IsInside(Mouse);
    const bool Active=Enabled && Hot && P.IsInputKeyDown(EKeys::LeftMouseButton);
    Rect(X,V,Width,Height,Active?C(.107,.064,.016):Selected?Lit:Hot?Teal:Deep);
    if(Selected) Rect(X,V,4,Height,Gold);
    const bool Focus=Register(Bounds,Action,Value,Enabled);
    const C Tint=!Enabled?Muted:Focus || Selected?Gold:Ivory;
    const float Pad=Symbol<0?0:FMath::Min(Height,42*T);
    if(Symbol>=0) Glyph(Symbol,X+Pad*.55,V+Height*.5,Pad*.258,Tint);
    Text(Label,X+(Width+Pad)*.5,V+Height*.5,Body,Tint,Width-Pad-16,.5);
    return Bounds;
}

void FAtlasCanvas::Icon(I Item,float X,float V,float D) const
{
    if(H.TradeIcons.IsValidIndex(int(Item)) && H.TradeIcons[int(Item)])
        H.DrawTexture(H.TradeIcons[int(Item)],X*S,V*S,D*S,D*S,0,0,1,1,C::White,BLEND_Translucent);
    else Glyph(0,X+D*.5,V+D*.5,D*.38,Gold);
}

void FAtlasCanvas::Pager(float X,float V,float Width,int Count,int Shown)
{
    U.MaxScroll=FMath::Max(0,Count-Shown);
    U.Scroll=FMath::Clamp(U.Scroll,0,U.MaxScroll);
    if(!U.MaxScroll) return;
    Button(TEXT("‹"),X,V,54,Row,O::Scroll,-1,false,U.Scroll>0);
    Text(FString::Printf(TEXT("%d–%d / %d"),U.Scroll+1,U.Scroll+Shown,Count),X+Width*.5,V+Row*.5,Body,Muted,Width-118,.5);
    Button(TEXT("›"),X+Width-54,V,54,Row,O::Scroll,1,false,U.Scroll<U.MaxScroll);
}
