#include "MarketPlay.h"
#include "CanvasItem.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "TimerManager.h"
#include "TextureResource.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#if __has_include("Windbell.h")
#include "Windbell.h"
#endif

bool AMarketHUD::HasHudArt() const
{
    if(!Metalwork || !Chart || !Likeness || !Likeness->GetResource() || !PaintedPawn.IsValid()) return false;
#if !UE_BUILD_SHIPPING
    // Only the automated HUD walk calls this. A valid texture handle alone
    // does not prove that the portrait contains a face instead of a clear.
    TArray<FColor> Pixels;
    auto* Image=Likeness->GameThread_GetRenderTargetResource();
    if(!Image || !Image->ReadPixels(Pixels)) return false;
    int Pigment=0;
    for(const auto& P:Pixels)
        if(FMath::Max3(P.R,P.G,P.B)-FMath::Min3(P.R,P.G,P.B)>20) ++Pigment;
    return Pigment>Pixels.Num()/100;
#else
    return true;
#endif
}

void AMarketHUD::Stamp(float X,float Y,float Width,float Height,float U,float V,float UW,float VH,FLinearColor Tint)
{
    // The illustrator's grid is half the size of the Retina texture.
    if(Metalwork && Width>0 && Height>0)
        DrawTexture(Metalwork,X,Y,Width,Height,U/1024,V/512,UW/1024,VH/512,Tint,BLEND_Translucent);
}

void AMarketHUD::Disc(UTexture* Picture,FVector2D Centre,float Radius,FVector2D UV,float Extent)
{
    if(!Picture || !Picture->GetResource()) return;
    TArray<FCanvasUVTri> Fan;
    constexpr int Sides=64;
    Fan.Reserve(Sides);
    FVector2D A(1,0);
    for(int I=1;I<=Sides;++I)
    {
        const double Theta=2*UE_DOUBLE_PI*I/Sides;
        const FVector2D B(FMath::Cos(Theta),FMath::Sin(Theta));
        auto& T=Fan.AddDefaulted_GetRef();
        T.V0_Pos=Centre;
        T.V1_Pos=Centre+A*Radius;
        T.V2_Pos=Centre+B*Radius;
        T.V0_UV=UV;
        T.V1_UV=UV+A*Extent;
        T.V2_UV=UV+B*Extent;
        T.V0_Color=T.V1_Color=T.V2_Color=FLinearColor::White;
        if(Picture==Likeness)
        {
            auto Glaze=[](FVector2D P)
            {
                const float Light=.69f-.18f*P.X-.21f*P.Y;
                return FLinearColor(Light,Light*.97f,Light*.93f);
            };
            T.V1_Color=Glaze(A);
            T.V2_Color=Glaze(B);
        }
        A=B;
    }
    FCanvasTriangleItem Triangles(Fan,Picture->GetResource());
    Triangles.BlendMode=SE_BLEND_Opaque;
    Canvas->DrawItem(Triangles);
}

void AMarketHUD::PaintPortrait(APawn* Traveller)
{
    if(!Traveller || Traveller==PaintedPawn.Get()) return;
    // Let the mesh finish its first pose and material streaming before the
    // one-shot capture. A startup frame may still use grey fallback shaders.
    if(PortraitWarmup==0)
        if(auto* Model=Traveller->FindComponentByClass<USkeletalMeshComponent>())
            if(Model->GetSkeletalMeshAsset()) Model->PrestreamTextures(2.f,true);
    if(++PortraitWarmup<32) return;
    PortraitWarmup=0;
    PaintedPawn=Traveller;
    Likeness=NewObject<UTextureRenderTarget2D>(this,NAME_None,RF_Transient);
    Likeness->ClearColor=FLinearColor(.022,.068,.084);
    Likeness->InitCustomFormat(384,384,PF_B8G8R8A8,false);
    Likeness->UpdateResourceImmediate(true);
    // One exposure per possession. No second world view running each frame.
    auto* Lens=NewObject<USceneCaptureComponent2D>(Traveller,NAME_None,RF_Transient);
    Lens->bCaptureEveryFrame=false;
    Lens->bCaptureOnMovement=false;
    Lens->TextureTarget=Likeness;
    // A painted miniature stays legible by torchlight. Capture albedo alone
    // so outdoor exposure, fog and specular flashes do not enter the frame.
    Lens->CaptureSource=ESceneCaptureSource::SCS_BaseColor;
    Lens->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    Lens->ShowOnlyActors.Add(Traveller);
    Lens->ShowFlags.SetMotionBlur(false);
    const auto* Character=Cast<ACharacter>(Traveller);
    const bool Rigged=Character && Character->GetMesh() && Character->GetMesh()->GetSkeletalMeshAsset();
    Lens->FOVAngle=Rigged?25.f:47.f;
    const FVector Focus=Traveller->GetActorLocation()+FVector(0,0,Rigged?68:53);
    const FVector Offset=Traveller->GetActorForwardVector().RotateAngleAxis(18,FVector::UpVector)*123+FVector(0,0,9);
    Lens->SetWorldLocationAndRotation(Focus+Offset,(-Offset).Rotation());
    Lens->RegisterComponent();
    // DrawHUD runs after scene submission. Request the exposure in the next
    // world tick when the pawn's first pose is available.
    GetWorldTimerManager().SetTimerForNextTick(Lens,&USceneCaptureComponent2D::CaptureScene);
}

void AMarketHUD::DrawRibbon(const AMarketController& Player,FVector2D Cursor,float S)
{
    using A=ETradeAction;
    using I=ETradeItem;
    using E=EWaylightAction;
    const auto& Bag=*GetGameInstance()->GetSubsystem<UWaylightSession>();
    int Level=1,XP=0,Goal=90;
    bool Field=false;
    float Recovery=0;
#if __has_include("Windbell.h")
    const auto* Hunt=GetGameInstance()->GetSubsystem<UWindbellHunt>();
    Level=Hunt->Level;
    XP=Hunt->XP;
    Goal=Windbell::Goal(Level);
    Field=Player.InVale();
    if(Field) Recovery=Hunt->StarWait;
#endif
    const float X=Canvas->SizeX*.5f-464*S,Y=Canvas->SizeY-141*S;
    const FLinearColor Ink(.006,.012,.019,.97), Gold(1,.71,.30), Ivory(1,.97,.86), Aqua(.34,1,.88);
    auto Box=[&](float L,float T,float DX,float DY)
    {
        return FBox2D(FVector2D(X+L*S,Y+T*S),FVector2D(X+(L+DX)*S,Y+(T+DY)*S));
    };
    auto Label=[&](const FString& Text,float L,float T,float Size,FLinearColor Tint,float Align=.5f)
    {
        auto* Font=GEngine->GetMediumFont();
        float W,H;
        GetTextSize(Text,W,H,Font,S*Size);
        const float Left=X+L*S-W*Align,Top=Y+T*S-H*.5f;
        DrawText(Text,FLinearColor::Black,Left+S,Top+S,Font,Size*S);
        DrawText(Text,Tint,Left,Top,Font,Size*S);
    };
    RibbonBounds=Box(11,7,905,122);
    Stamp(X,Y,928*S,136*S,0,0,928,136);
    PaintPortrait(Player.GetPawn());
    if(Likeness) Disc(Likeness,FVector2D(X+80*S,Y+71*S),52*S,FVector2D(.5,.5),.5f);
    else Stamp(X+29*S,Y+20*S,102*S,102*S,10,428,72,72);
    Stamp(X+7*S,Y-S,146*S,146*S,499,154,146,146);
    Label(FString::FromInt(Level),80,124,1,Gold);
    FString Tip;
    struct FPool { const TCHAR* Name; int Now,Max; };
    const FPool Pools[]={{TEXT("HP"),Bag.Health(),Bag.MaxHealth()},{TEXT("MANA"),Bag.ManaNow(),Bag.ManaLimit()},
                         {TEXT("RES"),Bag.Stamina(),100}};
    for(int J=0;J<3;++J)
    {
        const auto& Pool=Pools[J];
        const float Ratio=FMath::Clamp(float(Pool.Now)/Pool.Max,0.f,1.f),Top=38+25*J;
        Stamp(X+138*S,Y+Top*S,226*Ratio*S,15*S,676,158+25*J,300*Ratio,19);
        Label(Pool.Name,146,Top+7,.89f,Ivory,0);
        Label(FString::Printf(TEXT("%d / %d"),Pool.Now,Pool.Max),355,Top+7,.94f,Ivory,1);
    }
    const float Progress=FMath::Clamp(float(XP)/Goal,0.f,1.f);
    Stamp(X+144*S,Y+111*S,715*Progress*S,3*S,676,233,300*Progress,19);
    if(Box(19,12,351,119).IsInside(Cursor) || Box(145,106,716,13).IsInside(Cursor))
        Tip=FString::Printf(TEXT("Level %d    ·    %d / %d XP    ·    RES powers your sprint"),Level,XP,Goal);

    // The same hit regions drive clicks, tooltips and the packaged walk.
    constexpr int Left[]={389,452,515,592,660,743,810};
    const TCHAR* Keys[]={TEXT("1"),TEXT("2"),TEXT("3"),TEXT("Q"),TEXT("E"),TEXT("V"),TEXT("G")};
    for(int J=0;J<7;++J)
    {
        const float L=Left[J],Mid=L+28.5f;
        const auto Bounds=Box(L,28,57,78);
        const bool Hover=Bounds.IsInside(Cursor);
        const bool Active=(J==4 && Player.Sprinting()) || (J==3 && Player.ChoosingWaylight());
        if(Hover || Active)
            DrawRect(Active?FLinearColor(.015,.56,.48,.45):FLinearColor(1,.71,.29,.22),X+(L+3)*S,Y+44*S,51*S,57*S);
        if(J<3)
        {
            const auto Item=I(J);
            const int Count=Bag.Quantity(Item);
            if(Item==I::Mana && Bag.Learned() && Count && !Field && !Player.Hall())
                LessonButtons.Add({E::Drink,Bounds});
            else TradeButtons.Add({A::Apply,Item,Bounds});
            if(TradeIcons[J]) DrawTexture(TradeIcons[J],X+(L+3.5f)*S,Y+43*S,50*S,50*S,0,0,1,1,
                Count?FLinearColor::White:FLinearColor(.47,.47,.47,.72),BLEND_Translucent);
            DrawRect(Ink,X+(L+33)*S,Y+83*S,20*S,17*S);
            Label(FString::FromInt(Count),L+43,92,.98f,Count?Ivory:Gold);
            if(Hover) Tip=FString(TradeInfo(Item).Name)+TEXT("    ·    ")+TradeInfo(Item).Effect;
        }
        else
        {
            int Icon=J-3;
            if(J==3)
            {
#if __has_include("Windbell.h")
                if(Field)
                {
                    StarButton=Bounds;
                    Icon=4;
                    if(Hover) Tip=TEXT("Starfall    ·    Strike the nearby pack");
                }
                else
#endif
                if(Player.Hall())
                {
                    if(Hover) Tip=TEXT("Waylight    ·    Step outside to cast");
                }
                else
                {
                    LessonButtons.Add({Bag.Learned()?E::Choose:E::FindTeacher,Bounds});
                    if(Hover) Tip=Bag.Learned()?TEXT("Waylight    ·    Choose a trail    ·    1 mana"):
                        TEXT("Walk to Anselm to learn Waylight");
                }
            }
            if(J==4)
            {
                SprintBounds=Bounds;
                if(Hover) Tip=Player.Sprinting()?TEXT("Sprint on    ·    E to stop"):TEXT("Sprint    ·    Toggle E or hold Space");
            }
            if(J==5)
            {
                TradeButtons.Add({A::Bag,I::Count,Bounds});
                if(Hover) Tip=FString::Printf(TEXT("Inventory and equipment    ·    %d copper"),Bag.Coins());
            }
            if(J==6)
            {
                GraphicsButton=Bounds;
                if(Hover) Tip=TEXT("Graphics quality");
            }
            Stamp(X+(Mid-23)*S,Y+47*S,46*S,46*S,10+90*Icon,428,72,72,
                  J==3 && Player.Hall()?FLinearColor(.4,.4,.4):FLinearColor::White);
            if(J==3 && Recovery>0)
            {
                DrawRect(FLinearColor(.005,.01,.02,.78),X+(L+3)*S,Y+46*S,51*S,54*S);
                Label(FString::Printf(TEXT("%.1f"),Recovery),Mid,73,1.1f,Gold);
            }
        }
        Label(Keys[J],Mid,37,.91f,Active?Aqua:Gold);
    }
    auto Offer=[&](E Action,float L,const TCHAR* Name)
    {
        const auto Bounds=Box(L,-30,175,34);
        LessonButtons.Add({Action,Bounds});
        Stamp(Bounds.Min.X,Bounds.Min.Y,175*S,34*S,3,Bounds.IsInside(Cursor)?272:237,226,34);
        Label(Name,L+88,-13,.96f,Ivory);
    };
    const bool Choosing=!Field && !Player.Hall() && Player.ChoosingWaylight();
    const bool Empty=!Field && !Player.Hall() && Bag.Learned() && !Bag.Charged() && !Bag.Bottles();
    if(Choosing)
    {
        Offer(E::Fountain,442,TEXT("Fountain"));
        Offer(E::Gate,624,TEXT("Sun Gate"));
    }
    else if(Empty)
        Offer(Bag.CanRest()?E::FindTeacher:E::FindMerchant,533,Bag.CanRest()?TEXT("Rest with Anselm"):TEXT("Find Silvan"));

    const auto& Notice=Player.LessonNotice();
    if(!Notice.IsEmpty()) Tip=Notice;
    if(!Tip.IsEmpty())
    {
        float W,H;
        GetTextSize(Tip,W,H,GEngine->GetMediumFont(),S);
        const float Top=(Choosing || Empty || Field)?-76:-34;
        DrawRect(Ink,X+464*S-W*.5f-15*S,Y+Top*S,W+30*S,32*S);
        DrawRect(Gold,X+464*S-W*.5f-15*S,Y+(Top+31)*S,W+30*S,S);
        Label(Tip,464,Top+16,1,Ivory);
    }
}
