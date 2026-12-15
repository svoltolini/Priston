#include "MarketPlay.h"
#include "SunwellCast.h"
#include "TownFigure.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"

EWaylightAction AMarketHUD::LessonAt(FVector2D Cursor) const
{
    for(const auto& Button:LessonButtons)
        if(Button.Bounds.IsInside(Cursor)) return Button.Action;
    return EWaylightAction::None;
}

TOptional<FVector2D> AMarketHUD::LessonButton(EWaylightAction Action) const
{
    for(const auto& Button:LessonButtons)
        if(Button.Action==Action) return Button.Bounds.GetCenter()+CanvasOrigin;
    return {};
}

void AMarketHUD::DrawLesson(const AMarketController& Controller,FVector2D Cursor,float S,float PanelTop)
{
    using E=EWaylightAction;
    const auto& Lesson=*GetGameInstance()->GetSubsystem<UWaylightSession>();
    const bool Talking=Controller.InDialogue();
    if(!Talking && !Lesson.Learned() && !Lesson.Bottles()) return;

    const FLinearColor Ink(.008,.018,.031,.96), Bronze(.32,.17,.055), Gold(1,.68,.26), Ivory(1,.93,.75);
    const FLinearColor Teal(.012,.115,.14), Blue(.22,.84,1), Muted(.54,.56,.55);
    auto* Font=GEngine->GetMediumFont();
    const float W=Canvas->SizeX, H=Canvas->SizeY;
    auto Text=[&](const FString& Words,float X,float Y,float Size,FLinearColor Colour,bool Centre=false)
    {
        float Width,Height;
        GetTextSize(Words,Width,Height,Font,Size*S);
        DrawText(Words,Colour,X-(Centre?Width*.5f:0.f),Y-Height*.5f,Font,Size*S);
    };
    auto Frame=[&](float X,float Y,float Width,float Height,FLinearColor Edge,FLinearColor Inside)
    {
        DrawRect(Edge,X,Y,Width*S,Height*S);
        DrawRect(Inside,X+S,Y+S,(Width-2)*S,(Height-2)*S);
    };
    auto Button=[&](E Action,const TCHAR* Label,float X,float Y,float Width)
    {
        const FBox2D Box(FVector2D(X,Y),FVector2D(X+Width*S,Y+35*S));
        const bool Active=Action!=E::None;
        const bool Hot=Active && Box.IsInside(Cursor);
        if(Active) LessonButtons.Add(FLessonButton{Action,Box});
        Frame(X,Y,Width,35,Hot?Gold:Bronze,Hot?Teal:Ink);
        Text(Label,X+Width*.5f*S,Y+17*S,1.01f,!Active?Muted:Hot?Ivory:Gold,true);
    };
    const FString& Notice=Controller.LessonNotice();
    const FString Mana=FString::Printf(TEXT("Mana   %d / %d"),Lesson.ManaNow(),Lesson.ManaLimit());
    if(Talking)
    {
        const float X=W*.5f-292*S, Y=PanelTop;
        Frame(X,Y,584,74,Bronze,Ink);
        Text(TEXT("Waylight"),X+16*S,Y+19*S,1.2f,Gold);
        Text(TEXT("Light a route through Sunwell for one minute."),X+16*S,Y+39*S,.97f,Ivory);
        Text(!Notice.IsEmpty()?Notice:Lesson.Learned()?Mana:FString(TEXT("Free lesson with one cast")),X+16*S,Y+57*S,.93f,Blue);
        Button(!Lesson.Learned() || Lesson.CanRest()?E::Teach:E::Practise,
            !Lesson.Learned()?TEXT("Learn Waylight"):Lesson.CanRest()?TEXT("Restore mana"):TEXT("Practise"),
            X+404*S,Y+19*S,164);
        return;
    }
    const float X=W-380*S, Y=H-103*S;
    Frame(X,Y,356,79,Bronze,Ink);
    Text(!Lesson.Learned()?TEXT("Untrained"):Mana,
        X+16*S,Y+18*S,1,Blue);
    Text(FString::Printf(TEXT("%d draughts"),Lesson.Bottles()),X+184*S,Y+18*S,.99f,Ivory);
    Button(Lesson.Learned()?E::Choose:E::FindTeacher,Lesson.Learned()?TEXT("Waylight"):TEXT("Find Anselm"),
        X+10*S,Y+34*S,164);
    if(Lesson.Bottles())
        Button(Lesson.Learned()?E::Drink:E::None,Lesson.Learned()?TEXT("Drink draught"):TEXT("Mana draught"),X+182*S,Y+34*S,164);
    else if(Lesson.Coins()) Button(E::FindMerchant,TEXT("Find Silvan"),X+182*S,Y+34*S,164);
    else Button(E::FindTeacher,TEXT("Find Anselm"),X+182*S,Y+34*S,164);
    if(Controller.ChoosingWaylight())
    {
        Frame(X,Y-84*S,356,80,Bronze,Ink);
        Text(TEXT("Choose a destination    /    1 mana"),X+178*S,Y-65*S,.96f,Gold,true);
        Button(E::Fountain,TEXT("Market fountain"),X+10*S,Y-49*S,164);
        Button(E::Gate,TEXT("Sun Gate"),X+182*S,Y-49*S,164);
    }
}

void AMarketHUD::DrawTrail(const AMarketController& Controller,float S)
{
    const auto& Lights=Controller.LightTrail();
    if(Lights.IsEmpty() || !Controller.GetPawn() || !Controller.PlayerCameraManager) return;
    const FVector Here=Controller.GetPawn()->GetActorLocation();
    const FVector Eye=Controller.PlayerCameraManager->GetCameraLocation();
    const float Left=Controller.TrailTime();
    FCollisionQueryParams Ignore(SCENE_QUERY_STAT(Waylight),false,Controller.GetPawn());
    for(int I=0;I<Lights.Num();++I)
    {
        const double Distance=FVector::DistSquared2D(Here,Lights[I]);
        if(Distance>FMath::Square(2200.) || Distance<FMath::Square(72.)) continue;
        const float Phase=(60.f-Left)*4.f-I*.75f;
        const float Pulse=.5f+.5f*FMath::Cos(Phase);
        const FVector At=Lights[I]+FVector(0,0,19+8*FMath::Sin(Phase));
        const FVector P=Project(At);
        if(P.Z<=0 || P.X<0 || P.Y<0 || P.X>Canvas->SizeX || P.Y>Canvas->SizeY) continue;
        if(GetWorld()->LineTraceTestByChannel(Eye,At,ECC_Camera,Ignore)) continue;
        const float R=S*(3+Pulse*5), A=FMath::Min(1.f,Left)*(.48f+.52f*Pulse);
        // A tapered glint in the same shape as the star above Anselm's book.
        const FVector2D Centre(P.X,P.Y);
        const FLinearColor Halo=I%5 ? FLinearColor(.04,.74,1,A*.52) : FLinearColor(1,.53,.08,A*.65);
        for(int J:{-1,1})
        {
            auto Ray=[&](FVector2D Tip,FVector2D Side,FLinearColor Tint)
            {
                FCanvasTriangleItem Tri(Centre-Side,Centre+Tip*J,Centre+Side,GWhiteTexture);
                Tri.BlendMode=SE_BLEND_Translucent;
                Tri.SetColor(Tint);
                Canvas->DrawItem(Tri);
            };
            Ray({0,R*1.32},{R*.62,0},Halo);
            Ray({R*1.12,0},{0,R*.62},Halo);
            Ray({0,R},{R*.24,0},{1,1,.91f,A});
            Ray({R*.78,0},{0,R*.24},{1,1,.91f,A});
        }
    }
}
