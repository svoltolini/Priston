#include "MarketPlay.h"
#include "PristonEffects.h"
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

void AMarketHUD::DrawTrail(const AMarketController& Controller,float S)
{
    const auto& Lights=Controller.LightTrail();
    if(Lights.IsEmpty() || !Controller.GetPawn() || !Controller.PlayerCameraManager) return;
    const FVector Here=Controller.GetPawn()->GetActorLocation();
    const FVector Eye=Controller.PlayerCameraManager->GetCameraLocation();
    const float Left=Controller.TrailTime();
    const bool Quiet=PristonEffects::Reduced(GetWorld());
    FCollisionQueryParams Ignore(SCENE_QUERY_STAT(Waylight),false,Controller.GetPawn());
    for(int I=0;I<Lights.Num();++I)
    {
        const double Distance=FVector::DistSquared2D(Here,Lights[I]);
        if(Distance>FMath::Square(2200.) || Distance<FMath::Square(72.)) continue;
        const float Phase=Quiet?1.16f:(60.f-Left)*4.f-I*.75f;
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
            // A narrow dark edge keeps the warm guide visible in fresh snow.
            Ray({0,R*1.58},{R*.76,0},{.015f,.053f,.085f,A*.81f});
            Ray({R*1.32,0},{0,R*.76},{.015f,.053f,.085f,A*.81f});
            Ray({0,R*1.32},{R*.62,0},Halo);
            Ray({R*1.12,0},{0,R*.62},Halo);
            Ray({0,R},{R*.24,0},{1,1,.91f,A});
            Ray({R*.78,0},{0,R*.24},{1,1,.91f,A});
        }
    }
}
