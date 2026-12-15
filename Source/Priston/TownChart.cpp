#include "MarketPlay.h"
#include "MarketPlaces.h"
#include "MarketRoutes.h"
#include "MarketSquare.h"
#include "SunwellCast.h"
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
        if(FMath::Abs(Y)<405 && X>-17200 && X<25000) return Road;
        if(FMath::Abs(X-Windbell::Brook(Y))<410) return Water;
        return Windbell::Safe(P)?Shore:Grass;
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
    const TConstArrayView64<uint8> Bytes(reinterpret_cast<const uint8*>(Paper.GetData()),Paper.Num()*sizeof(FColor));
    auto* Image=UTexture2D::CreateTransient(Side,Side,PF_B8G8R8A8,NAME_None,Bytes);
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
        DrawLine(A.X,A.Y,B.X,B.Y,Tint,S*Thickness);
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
    auto Pin=[&](FVector P,const FString& Title,FLinearColor Tint)
    {
        const auto Point=At(P);
        const double Gap=(Point-MapCentre).Size();
        if(Gap>R-6*S || Gap<8*S) return;
        if((Cursor-Point).Size()<8*S) Hint=Title;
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
        Pin(Windbell::Bell,TEXT("Return bell"),Aqua);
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
        Pin(CivicSquare::Bank().Landing(),TEXT("Bank"),Aqua);
        Pin(CivicSquare::University.Landing(),TEXT("University"),Aqua);
        Pin(MarketPortal::Base,TEXT("Starwater portal"),Aqua);
        Pin(MarketPlaces::Tavern,TEXT("Sun Bell"),Aqua);
        for(const auto& Resident:SunwellCast::All()) Pin(Resident.Feet,Resident.Name.ToString(),Gold);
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
