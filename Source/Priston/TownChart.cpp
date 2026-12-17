#include "MarketPlay.h"
#include "NavigationSystem.h"
#include "AtlasCanvas.h"
#include "MarketPlaces.h"
#include "MarketRoutes.h"
#include "MarketSquare.h"
#include "SunwellCast.h"
#include "TownFigure.h"
#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "Components/BoxComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "GlobalRenderResources.h"
#if __has_include("Windbell.h")
#include "Windbell.h"
#include "WindbellRim.h"
#endif

namespace TownChart
{
// North is world +X. Leave an apron around the walkable area for the wide view.
constexpr int Side=768;
constexpr double Span=84000.;
FVector2D Project(const FVector& P) { return FVector2D(P.Y,-P.X); }

FColor Land(FVector P,bool Field)
{
    const FColor Water(33,98,119), Road(224,193,134), Grass(82,102,75), Shore(132,131,87);
    const double X=P.X,Y=P.Y;
#if __has_include("Windbell.h")
    if(Field)
    {
        const double Margin=Windbell::Rim::Margin(X,Y);
        if(Margin<0) return FColor(29,54,47);
        if(Margin<160) return FColor(138,156,95);
        if(FMath::Abs(Y)<350 && X>-13600 && X<24600) return Road;
        const double Bank=FMath::Abs(X-Windbell::Brook(Y));
        if(Bank<720 && (FMath::Abs(Y+9600)<240 || FMath::Abs(Y-9800)<240)) return Road;
        if(Bank<600) return Water;
        if(Margin<780) return FColor(52,81,57);
        if(Windbell::Safe(P)) return Shore;
        const int Elev=FMath::Clamp(int(Windbell::Height(X,Y)/95),-4,18);
        return FColor(82+Elev*3,110+Elev*2,76+Elev*2);
    }
#endif
    if(FMath::Abs(X)>17900 || Y<-16100) return Grass;
    if(Y>6650 && !CivicSquare::Contains(P) && !MarketPortal::InCourt(P) &&
       !(X>=-250 && X<2030 && Y<MarketPortal::QuayEnd)) return Water;
    if(FMath::Abs(X-2450)<410)
    {
        if(FMath::Abs(Y)<335) return Road;
        for(int Cross:MarketRoutes::CrossStreets) if(FMath::Abs(Y-Cross)<243) return Road;
        return Water;
    }
    if(FVector::DistSquared2D(P,FVector::ZeroVector)<200*200) return Water;
    const double Distance=MarketRoutes::Verge(X,Y);
    return Distance<0?Road:Distance<210?Shore:Grass;
}

UTexture2D* Survey(UWorld* World,bool Field)
{
    TArray<FColor> Paper;
    Paper.SetNumUninitialized(Side*Side);
    FRandomStream Grain(319);
    for(int Row=0;Row<Side;++Row)
        for(int Col=0;Col<Side;++Col)
        {
            FColor C=Land(FVector(Side*.5-Row-.5,Col+.5-Side*.5,0)*Span/Side,Field);
            const int Noise=Grain.RandRange(-9,9);
            C.R+=Noise; C.G+=Noise; C.B+=Noise;
            Paper[Row*Side+Col]=C;
        }
    // Roof outlines come from the same rotated hulls that block movement.
    if(!Field)
    {
        for(TActorIterator<AMarketSquare> Town(World);Town;++Town)
        {
            TInlineComponentArray<UBoxComponent*> Hulls;
            Town->GetComponents(Hulls);
            for(const auto* Hull:Hulls)
            {
                const auto Half=Hull->GetScaledBoxExtent();
                if(Half.Z<95 || Half.X<100 || Half.Y<100 || Half.X>1800 || Half.Y>1800) continue;
                const auto Centre=Hull->GetComponentLocation();
                const auto UV=Project(Centre)*(Side/Span)+FVector2D(Side/2,Side/2);
                const int Radius=FMath::CeilToInt(Half.Size2D()*Side/Span);
                for(int R=int(UV.Y)-Radius;R<=int(UV.Y)+Radius;++R)
                    for(int C=int(UV.X)-Radius;C<=int(UV.X)+Radius;++C)
                    {
                        if(R<0 || R>=Side || C<0 || C>=Side) continue;
                        const auto Delta=Hull->GetComponentQuat().UnrotateVector(
                            FVector(UV.Y-R-.5,C+.5-UV.X,0)*Span/Side);
                        const double Edge=FMath::Min(Half.X-FMath::Abs(Delta.X),Half.Y-FMath::Abs(Delta.Y));
                        if(Edge>=0) Paper[R*Side+C]=Edge<80?FColor(64,43,32):
                            Delta.Y>0?FColor(137,73,45):FColor(176,103,61);
                    }
            }
        }
    }
    // Supplying pixels to CreateTransient queues an immediate upload. Fill
    // the allocated mip first so the final sampler settings need one upload.
    auto* Image=UTexture2D::CreateTransient(Side,Side,PF_B8G8R8A8);
    auto& Data=Image->GetPlatformData()->Mips[0].BulkData;
    void* Pixels=Data.Lock(LOCK_READ_WRITE);
    FMemory::Memcpy(Pixels,Paper.GetData(),Paper.Num()*sizeof(FColor));
    Data.Unlock();
    Image->NeverStream=true;
    Image->SRGB=true;
    Image->Filter=TF_Bilinear;
    Image->AddressX=Image->AddressY=TA_Clamp;
    Image->UpdateResource();
    return Image;
}
}

void AMarketHUD::DrawMap(const AMarketController& Player,FVector2D Cursor,float S)
{
    if(!Player.GetPawn() || Player.Hall()) return;
    bool Field=false;
#if __has_include("Windbell.h")
    Field=Player.InVale();
#endif
    if(!Chart) Chart=TownChart::Survey(GetWorld(),Field);
    const FVector Here=Player.GetPawn()->GetActorLocation();
    const double Range=Player.WideMap()?14200.:4850.;
    const float R=87*S;
    MapCentre=FVector2D(Canvas->SizeX-125*S,123*S);
    MapRadius=108*S;
    Disc(Chart,MapCentre,R,FVector2D(.5,.5)+TownChart::Project(Here)/TownChart::Span,Range/TownChart::Span);
    const FLinearColor Gold(1,.72,.28), Ivory(1,.96,.76), Ink(.006,.013,.025,.96), Aqua(.16,1,.90);
    auto At=[&](FVector P) { return MapCentre+TownChart::Project(P-Here)*(R/Range); };
    auto Line=[&](FVector2D A,FVector2D B,FLinearColor Tint,float Thickness)
    {
        DrawStroke(A.X,A.Y,B.X,B.Y,Tint,S*Thickness);
    };
    auto Triangle=[&](FVector2D A,FVector2D B,FVector2D C,FLinearColor Tint)
    {
        FCanvasTriangleItem T(A,B,C,GWhiteTexture);
        T.BlendMode=SE_BLEND_Translucent;
        T.SetColor(Tint);
        Canvas->DrawItem(T);
    };
    auto Label=[&](FString Words,float Height,float Size,FLinearColor Tint,bool Panel)
    {
        float W,H;
        auto* Font=GEngine->GetMediumFont();
        GetTextSize(Words,W,H,Font,S*Size);
        const float X=FMath::Min(float(MapCentre.X)-W*.5f,Canvas->SizeX-W-20*S),Y=MapCentre.Y+Height*S-H*.5f;
        if(Panel) DrawRect(Ink,X-9*S,Y-5*S,W+18*S,H+10*S);
        DrawText(Words,Tint,X,Y,Font,S*Size);
    };
    // Clip the first exiting path segment to the inner bezel.
    FVector2D From=MapCentre;
    const auto& Path=Player.Route();
    for(int I=Player.RouteIndex();Path.IsValidIndex(I);++I)
    {
        auto To=At(Path[I]);
        const bool Exit=(To-MapCentre).SizeSquared()>R*R;
        if(Exit)
        {
            const auto D=(To-From).GetSafeNormal();
            const double Along=(From-MapCentre)|D;
            const double Root=Along*Along+R*R-(From-MapCentre).SizeSquared();
            To=From+D*(FMath::Sqrt(FMath::Max(0.,Root))-Along);
        }
        Line(From,To,Ink,3.4f);
        Line(From,To,Ivory,1.7f);
        if(Exit) break;
        From=To;
    }

    FString Hint;
    auto Pin=[&](FVector P,const FString& Title,FLinearColor Tint,int Shape=0)
    {
        const auto Point=At(P);
        const double Gap=(Point-MapCentre).Size();
        if(Gap>R-6*S || Gap<8*S) return;
        if((Cursor-Point).Size()<8*S) Hint=Title;
        if(Shape==1) // doorway
        {
            DrawRect(Ink,Point.X-5*S,Point.Y-6*S,10*S,12*S);
            DrawRect(Tint,Point.X-3*S,Point.Y-4*S,6*S,8*S);
            DrawRect(Ink,Point.X-S,Point.Y,2*S,4*S);
            return;
        }
        if(Shape==2) // hazard
        {
            for(int J:{7,4}) Triangle(Point+FVector2D(0,-J*S),Point+FVector2D(-J*S,J*S),Point+FVector2D(J*S,J*S),J==7?Ink:Tint);
            return;
        }
        if(Shape==3) // service
        {
            for(int J:{6,4})
            {
                const auto DX=FVector2D(J*S,0),DY=FVector2D(0,J*S);
                Line(Point-DX,Point+DX,J==6?Ink:Tint,J==6?5:2.5);
                Line(Point-DY,Point+DY,J==6?Ink:Tint,J==6?5:2.5);
            }
            return;
        }
        for(int J:{5,3})
        {
            const FVector2D DX(J*S,0),DY(0,J*S);
            Triangle(Point-DY,Point-DX,Point+DX,J==5?Ink:Tint);
            Triangle(Point+DY,Point-DX,Point+DX,J==5?Ink:Tint);
        }
    };
#if __has_include("Windbell.h")
    if(Field)
    {
        Pin(Windbell::Bell,TEXT("East Bell"),Aqua,1);
        const auto* Hunt=Player.GetGameInstance()->GetSubsystem<UWindbellHunt>();
        for(int J=0;J<Hunt->Packs.Num();++J)
            if(Hunt->Packs[J].Alive>0) Pin(Windbell::Clearings[J].Centre(),TEXT("Pack clearing"),FLinearColor(1,.28,.11),2);
        for(int J=0;J<Windbell::Sites().Num();++J)
        {
            const auto& Site=Windbell::Sites()[J];
            if(J==Hunt->Target && Hunt->Available(J)) Pin(Hunt->Position(J),Site.Name(),FLinearColor(1,.25,.14),2);
            else if(Site.Plant() && Hunt->Available(J)) Pin(Site.P,Site.Name(),FLinearColor(.55,1,.44));
        }
        for(const auto& Lap:Windbell::Laps())
            if(!Lap.Points.IsEmpty())
            {
                const auto Q=Lap.Points[0];
                Pin(FVector(Q.X*100-27000,Q.Y*100-20000,0),Lap.Name,Gold);
            }
    }
    else
#endif
    {
        Pin(MarketRoutes::Landing,TEXT("Lake"),Aqua);
        Pin(MarketRoutes::Mill,TEXT("Mill"),Aqua);
        Pin(FVector(MarketRoutes::GateX,0,0),TEXT("Sun Gate"),Aqua);
        Pin(CivicSquare::Bank().Landing(),TEXT("Bank"),Aqua,1);
        Pin(CivicSquare::University.Landing(),TEXT("University"),Aqua,1);
        Pin(MarketPortal::Base,TEXT("Starwater portal"),Aqua);
        Pin(MarketPlaces::Tavern,TEXT("Sun & Bell"),Aqua,1);
        Pin(Windbell::Cart,TEXT("Windbell cart"),Ivory,1);
        for(const auto& It:Player.Atlas.People)
            if(It.IsValid()) Pin(It->GetActorLocation(),It->DisplayName.ToString(),
                SunwellCast::At(It->ResidentIndex).Service==SunwellCast::EService::None?Gold:FLinearColor(.55,1,.44),
                SunwellCast::At(It->ResidentIndex).Service==SunwellCast::EService::None?0:3);
    }
    const auto View=Player.PlayerCameraManager?Player.PlayerCameraManager->GetCameraRotation():Player.GetControlRotation();
    const auto Facing=TownChart::Project(FRotator(0,View.Yaw,0).Vector());
    Triangle(MapCentre,MapCentre+Facing.GetRotated(31)*R*.73,MapCentre+Facing.GetRotated(-31)*R*.73,
             FLinearColor(1,.92,.67,.18));
    const auto Aim=TownChart::Project(Player.GetPawn()->GetActorForwardVector())*S;
    const FVector2D Side(-Aim.Y,Aim.X);
    for(int Size:{11,8})
        Triangle(MapCentre+Aim*Size,MapCentre-Aim*(Size*.6)+Side*(Size*.64),
            MapCentre-Aim*(Size*.6)-Side*(Size*.64),Size==11?Ink:Ivory);
    Stamp(MapCentre.X-112*S,MapCentre.Y-112*S,224*S,224*S,250,155,240,240);
    Label(TEXT("N"),-77,.88f,Gold,false);
    if(OverMap(Cursor))
        Label(Hint.IsEmpty()?(Player.WideMap()?TEXT("Tab    Zoom in"):TEXT("Tab    Zoom out")):Hint,125,.94f,Ivory,true);
}

void AMarketController::AtlasPlaces()
{
    auto& U=Atlas;
    U.Places.Reset();
    U.Pin=0;
    auto Add=[&](FString Name,FString Caption,FVector At,int Kind,ATownGuide* Person=nullptr)
    {
        if(!U.Filter || U.Filter==Kind) U.Places.Add({Name,Caption,At,Kind,Person});
    };
    if(!bInVale)
    {
        Add(TEXT("Market fountain"),TEXT("Sunwell Market"),MarketRoutes::Market,1);
        Add(TEXT("Windbell cart"),TEXT("Choose Enter beside the cart"),Windbell::Cart,4);
        Add(TEXT("Sun & Bell"),TEXT("Tavern entrance"),MarketPlaces::Threshold(MarketPlaces::Inn),1);
        Add(TEXT("University"),TEXT("Library entrance"),MarketPlaces::Threshold(MarketPlaces::Library),1);
        Add(TEXT("National Bank"),TEXT("Banking hall entrance"),MarketPlaces::Threshold(MarketPlaces::Bank),1);
        Add(TEXT("Sun Gate"),TEXT("Orchard Ward crossing"),FVector(MarketRoutes::GateX+(GetPawn()->GetActorLocation().X>MarketRoutes::GateX?-758:758),0,0),4);
        Add(TEXT("Lake Sunwell"),TEXT("Central pier"),MarketRoutes::Landing,1);
        Add(TEXT("Sun Mill"),TEXT("Upper River bridge"),MarketRoutes::Mill,1);
        Add(TEXT("Starwater Court"),TEXT("Portal · no cities linked"),MarketPortal::Landing(),1);
        Add(TEXT("Market bridge"),TEXT("Cathedral approach"),FVector(2450,0,0),4);
        for(auto Weak:U.People)
        {
            if(!Weak.IsValid()) continue;
            const auto& Who=SunwellCast::At(Weak->ResidentIndex);
            Add(Who.Name.ToString(),Who.Trade.ToString(),Weak->GetActorLocation(),
                Who.Service==SunwellCast::EService::None?2:3,Weak.Get());
        }
    }
    else
    {
        using namespace Windbell;
        const auto& Hunt=*GetGameInstance()->GetSubsystem<UWindbellHunt>();
        Add(TEXT("East Bell"),TEXT("Shelter · return to Sunwell"),Bell,4);
        for(int J=0;J<Laps().Num();++J)
        {
            const FSite* Best=nullptr;
            double Distance=DBL_MAX;
            for(int K=0;K<Sites().Num();++K)
            {
                const auto& Site=Sites()[K];
                if(Site.Field!=J) continue;
                const double Gap=FVector::Dist2D(GetPawn()->GetActorLocation(),Site.P)+(Hunt.Available(K)?0.:1.e6);
                if(Gap<Distance) { Best=&Site; Distance=Gap; }
            }
            if(Best) Add(Laps()[J].Name,Distance>=1.e6?TEXT("Quiet trail"):Best->Name(),Best->P,1);
        }
        for(double East:{-9600.,0.,9800.})
            Add(East<0?TEXT("West crossing"):East>0?TEXT("East crossing"):TEXT("Bell Road"),East?TEXT("Brook bridge"):TEXT("Safe road"),FVector(Brook(East),East,0),4);
        for(int J=0;J<Hunt.Packs.Num();++J)
        {
            const auto& Pack=Hunt.Packs[J];
            if(Pack.Alive>0) Add(Sites()[Pack.First].Name(),FString::Printf(TEXT("Pack of %d · approach edge"),Pack.Alive),Clearings[J].Edge(),5);
        }
        for(int K=0;K<Sites().Num();++K)
        {
            const auto& Site=Sites()[K];
            if(!Site.Plant() || !Hunt.Available(K)) continue;
            Add(Site.Name(),TEXT("Select the plant to gather"),Site.P,6);
        }
    }
    AtlasPreview();
}

void AMarketController::AtlasPreview()
{
    auto& U=Atlas;
    U.Preview.Reset();
    U.Metres=-1;
    U.RetryAfter=FPlatformTime::Seconds()+.4;
    if(Room || !U.Places.IsValidIndex(U.Pin) || !GetPawn()) return;
    const auto& Place=U.Places[U.Pin];
    if(Place.Category!=2 && Place.Category!=3 && FVector::Dist2D(Place.Point,GetPawn()->GetActorLocation())<78)
    {
        U.Metres=-3;
        return;
    }
    const bool Ready=Place.Category==2 || Place.Category==3?ResidentRoute(Place.Person.Get(),U.Preview):PlanRoute(Place.Point,U.Preview);
    if(!Ready)
    {
        if(UNavigationSystemV1::IsNavigationBeingBuiltOrLocked(GetWorld())) U.Metres=-2;
        return;
    }
    U.Metres=0;
    for(int J=1;J<U.Preview.Num();++J) U.Metres+=FVector::Dist(U.Preview[J-1],U.Preview[J])*.01;
}

void AMarketController::AtlasWalk()
{
    AtlasPreview();
    auto& U=Atlas;
    if(U.Metres<0 || U.Page!=EAtlasPage::Chart) return;
    const auto Chosen=U.Places[U.Pin];
    U.Page=EAtlasPage::World;
    U.History.Reset(); U.ReturnFocus.Reset();
    AtlasSync();
    if(Chosen.Person.IsValid()) Meet(Chosen.Person.Get());
    else
    {
        Cancel();
        Path=MoveTemp(U.Preview);
        Waypoint=1;
        bFramePortal=!bInVale && MarketPortal::Near(Chosen.Point);
    }
    U.Places.Reset(); U.Preview.Reset();
}

void AMarketController::AtlasZoom(float Step)
{
    auto& U=Atlas;
    if(Step) AtlasCue(TEXT("Zoom"));
    U.Zoom=FMath::Clamp(U.Zoom*FMath::Pow(1.4f,Step),1.f,8.f);
    const double Limit=TownChart::Span*.5-(bInVale?29000.:20600.)/U.Zoom;
    U.Pan.X=FMath::Clamp(U.Pan.X,-Limit,Limit);
    U.Pan.Y=FMath::Clamp(U.Pan.Y,-Limit,Limit);
}

void FAtlasCanvas::Area()
{
    namespace Map=TownChart;
    if(U.Metres==-2 && FPlatformTime::Seconds()>U.RetryAfter) P.AtlasPreview();
    const bool Vale=P.InVale();
    if(!H.Chart) H.Chart=Map::Survey(H.GetWorld(),Vale);
    const float Width=FMath::Min(W-32,1470.f),X=(W-Width)*.5,Top=(Y-728)*.5;
    const float D=FMath::Min(570.f,Width*.48f),L=X+18,V=Top+81,Z=L+D+25,A=Width-D-65;
    const double Span=(Vale?58000.:41200.)/U.Zoom;
    const float K=D/Span;
    U.Map=Box(L,V,D,D);
    U.MapPixels=S*K;
    if(U.Dragging) U.Pan=U.Anchor-(Mouse-U.DragStart)/U.MapPixels;
    P.AtlasZoom(0);
    Rect(0,0,W,Y,Shade);
    Panel(X,Top,Width,728);
    Glyph(9,L+25,Top+40,19,Gold);
    Text(Vale?TEXT("Windbell Vale"):TEXT("Sunwell"),L+64,Top+40,1.97*T,Gold,D-72);
    Text(Vale?TEXT("Gold   ·   Safe road"):TEXT("North   ↑"),Z,Top+40,Body,Muted,A-180);
    Button(TEXT("Back"),Z+A-156,Top+12,156,55,O::Back);
    const auto UV=FVector2D(.5,.5)+(U.Pan-FVector2D(Span*.5))/Map::Span;
    H.DrawTexture(H.Chart,L*S,V*S,D*S,D*S,UV.X,UV.Y,Span/Map::Span,Span/Map::Span,C::White,BLEND_Opaque);
    auto Place=[&](FVector Q){ return FVector2D(L+D*.5,V+D*.5)+(Map::Project(Q)-U.Pan)*K; };
    const FVector2D Lo(L+3,V+3),Hi(L+D-3,V+D-3);
    auto Segment=[&](FVector2D From,FVector2D To,C Colour,float Weight)
    {
        const auto Dir=To-From;
        double A0=0,B0=1;
        for(int J=0;J<2;++J)
        {
            if(FMath::Abs(Dir[J])<.001) { if(From[J]<Lo[J] || From[J]>Hi[J]) return; continue; }
            const double B1=(Lo[J]-From[J])/Dir[J], B2=(Hi[J]-From[J])/Dir[J];
            A0=FMath::Max(A0,FMath::Min(B1,B2)); B0=FMath::Min(B0,FMath::Max(B1,B2));
        }
        if(A0>=B0) return;
        const auto Start=From+Dir*A0,End=From+Dir*B0;
        Line(Start.X,Start.Y,End.X,End.Y,Colour,Weight);
    };
    if(Vale)
    {
        Segment(Place(Windbell::Bell),Place({-13600,0,0}),Gold,4);
        for(const auto& Lap:Windbell::Laps())
        {
            auto Point=[&](FVector2D Pos){return Place({Pos.X*100-27000,Pos.Y*100-20000,0});};
            for(int J=0;J<Lap.Points.Num();++J)
                Segment(Point(Lap.Points[J]),Point(Lap.Points[(J+1)%Lap.Points.Num()]),C(.55,.68,.40,.7),2);
        }
    }
    for(int J=1;J<U.Preview.Num();++J)
    {
        const auto From=Place(U.Preview[J-1]),To=Place(U.Preview[J]);
        Segment(From,To,Ink,7); Segment(From,To,Mint,3.5);
    }
    const float PinR=11+3*T;
    auto Inside=[&](FVector2D Q){return Q.X>L+PinR && Q.X<L+D-PinR && Q.Y>V+PinR && Q.Y<V+D-PinR;};
    const C Colours[]={Ivory,Gold,Ivory,Mint,Gold,Warn,Mint};
    FString Hover;
    const auto Here=Place(P.Hall()?MarketPlaces::Threshold(P.Hall()):P.GetPawn()->GetActorLocation());
    // Keep the dot on the exact survey point. Fan crowded crests out onto
    // short leader lines, in stable order even when selection changes.
    struct FMark { int Index; FVector2D At; };
    TArray<FMark,TInlineAllocator<40>> Marks;
    for(int J=0;J<U.Places.Num();++J)
    {
        const auto& Pin=U.Places[J];
        const auto Dot=Place(Pin.Person.IsValid()?Pin.Person->GetActorLocation():Pin.Point);
        if(!Inside(Dot)) continue;
        auto At=Dot;
        auto Clear=[&](FVector2D Point)
        {
            if(!Inside(Point) || (Point.X<L+80 && Point.Y<V+65)) return false;
            auto Near=[&](FVector2D Q)
            {
                return FMath::Abs(Q.X-Point.X)<2*PinR+3 && FMath::Abs(Q.Y-Point.Y)<2*PinR+3;
            };
            if(Near(Here)) return false;
            for(const auto& M:Marks) if(Near(M.At)) return false;
            return true;
        };
        if(!Clear(At))
        {
            for(int N=0;N<48;++N)
            {
                const auto Try=Dot+FVector2D(0,-(2*PinR+5)*(1+N/12)).GetRotated(30*(N%12));
                if(Clear(Try)) { At=Try; break; }
            }
            Segment(At,Dot,Ink,4);
            Segment(At,Dot,Colours[Pin.Category],1.5);
            Rect(Dot.X-2,Dot.Y-2,4,4,Colours[Pin.Category]);
        }
        Marks.Add({J,At});
    }
    for(const auto& Mark:Marks)
    {
        const auto& Pin=U.Places[Mark.Index];
        const auto At=Mark.At;
        const bool Selected=Mark.Index==U.Pin;
        const auto Bounds=Box(At.X-PinR,At.Y-PinR,2*PinR,2*PinR);
        Rect(At.X-PinR,At.Y-PinR,2*PinR,2*PinR,Selected?Lit:Ink);
        Glyph(Pin.Category,At.X,At.Y,PinR*.69,Colours[Pin.Category]);
        if(Selected) Border(Bounds,Gold,2);
        if(!U.Keyboard && Bounds.IsInside(Mouse))
        {
            Border(Bounds,Mint,2);
            Hover=Pin.Title;
        }
    }
    if(Inside(Here))
    {
        Glyph(0,Here.X,Here.Y,13,Ink);
        Glyph(0,Here.X,Here.Y,10,Mint);
        Rect(Here.X-3,Here.Y-3,6,6,Ivory);
    }
    Rect(L+6,V+6,56,43,Ink);
    Text(TEXT("N ↑"),L+34,V+27,1.44,Gold,51,.5);
    if(!Hover.IsEmpty())
    {
        Rect(L+12,V+D-59,D-24,49,Ink);
        Text(Hover,L+D*.5,V+D-35,Body,Ivory,D-44,.5);
    }
    const float B=V+D+10;
    Button(TEXT("−"),L,B,66,52,O::Zoom,-1,false,U.Zoom>1);
    Button(TEXT("+"),L+72,B,66,52,O::Zoom,1,false,U.Zoom<8);
    Button(TEXT("Centre"),L+144,B,D-144,52,O::Centre);
    const int Town[]={0,1,2,3,4},Field[]={0,1,4,5,6};
    const TCHAR* Categories[]={TEXT("All"),TEXT("Places"),TEXT("People"),TEXT("Services"),TEXT("Travel"),TEXT("Packs"),TEXT("Herbs")};
    const int* Kinds=Vale?Field:Town;
    const float Cell=A/5;
    for(int J=0;J<5;++J)
    {
        const int Kind=Kinds[J];
        Button(TEXT(""),Z+J*Cell,V,Cell-4,74,O::Filter,Kind,U.Filter==Kind);
        Glyph(Kind,Z+(J+.5)*Cell,V+20,11,Colours[Kind]);
        Text(Categories[Kind],Z+(J+.5)*Cell,V+51,Body,Ivory,Cell-12,.5);
    }
    const float Start=V+84;
    const int Shown=FMath::Min(U.Places.Num(),FMath::Max(1,int((310-Row)/(Row+4))));
    Pager(Z,V+395-Row,A,U.Places.Num(),Shown);
    for(int J=0;J<Shown;++J)
    {
        const int Index=U.Scroll+J;
        const auto& PlaceRow=U.Places[Index];
        Button(PlaceRow.Title,Z,Start+J*(Row+4),A,Row,O::Pin,Index,U.Pin==Index,true,PlaceRow.Category);
    }
    const bool Can=U.Places.IsValidIndex(U.Pin) && U.Metres>=0 && !P.Hall();
    const float Info=V+414;
    if(U.Places.IsValidIndex(U.Pin))
    {
        const auto& Pin=U.Places[U.Pin];
        Text(Pin.Title,Z,Info+18,1.55*T,Gold,A);
        Text(Pin.Detail,Z,Info+67,Body,Muted,A);
    }
    Text(P.Hall()?FString(TEXT("Return outside first")):Can?FString::Printf(TEXT("Walking route   ·   %.0f m"),U.Metres):
        U.Places.IsEmpty()?FString(TEXT("No places here")):U.Metres==-3?FString(TEXT("You’re here")):U.Metres==-2?FString(TEXT("Checking the roads…")):FString(TEXT("No clear route")),Z,Info+117,Body,Can || U.Metres==-3?Mint:Warn,A);
    Button(TEXT("Walk"),Z,B,A*.52,52,O::Walk,0,Can,Can,4);
    Button(TEXT("Cancel"),Z+A*.53,B,A*.47,52,O::Back);
    // The list owns keyboard traversal, independent of pan and zoom.
    for(const auto& Mark:Marks)
        U.Hits.Add({O::Marker,Mark.Index,Box(Mark.At.X-PinR,Mark.At.Y-PinR,2*PinR,2*PinR),true});
}
