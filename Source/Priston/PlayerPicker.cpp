#include "MarketPlay.h"
#include "PristonAudio.h"
#include "Mage.h"
#include "PlayerClasses.h"
#include "TownFigure.h"
#include "Windbell.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Misc/PackageName.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UnrealClient.h"

namespace
{
const FKey ClassKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
static_assert(UE_ARRAY_COUNT(ClassKeys)==PristonClasses::Count);

UMageMesh* PlayerBody(APawn* Pawn)
{
    auto* Player=Cast<ATraveler>(Pawn);
    return Player ? Cast<UMageMesh>(Player->GetMesh()) : nullptr;
}
}

int AMarketController::PlayerLook() const
{
    const auto* Body=PlayerBody(GetPawn());
    return Body ? Body->CurrentLook() : INDEX_NONE;
}

void AMarketController::OpenClasses()
{
    if(ClassesOpen() || bChangingMap || PlayerLook()==INDEX_NONE || InDialogue() || bBag || bGraphicsOpen) return;
    auto* Hunt=GetGameInstance()->GetSubsystem<UWindbellHunt>();
    if(bInVale && (Hunt->Alert!=INDEX_NONE || Hunt->EnemyHP || Hunt->ChargingStars()))
    {
        GetGameInstance()->GetSubsystem<UPristonAudio>()->UI(TEXT("Reject"));
        Hunt->Notify(TEXT("Finish the encounter before changing class."));
        return;
    }
    auto* Player=CastChecked<ATraveler>(GetPawn());
    ClassCamera=GetWorld()->SpawnActor<ACameraActor>();
    if(!ClassCamera) return;
    // Load the optional wardrobe while the picker is open. Leave gameplay
    // free of persistent references to the other six meshes.
    TArray<FSoftObjectPath> Paths;
    for(const auto& Item:PristonClasses::Looks)
    {
        const FString Name=Item.Asset;
        for(const TCHAR* Prefix:{TEXT("SK_"),TEXT("A_")})
        {
            const FString Asset=Prefix+Name;
            const FString Package=TEXT("/Game/Characters/Players/")+Name+TEXT("/")+Asset;
            if(FPackageName::DoesPackageExist(Package)) Paths.Emplace(Package+TEXT(".")+Asset);
        }
    }
    if(!Paths.IsEmpty()) PreviewAssets=UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Paths));
    Cancel();
    bBook=bOrbit=false;
    DragRemaining=OrbitSpeed=FVector2D::ZeroVector;
    Player->GetCharacterMovement()->StopMovementImmediately();
    ClassFacing=Player->GetActorRotation();
    if(PristonClasses::ClassOf(PlayerLook())==0) MageStyle=PlayerLook();
    ClassCamera->GetCameraComponent()->bConstrainAspectRatio=false;
    FrameClass();
    SetViewTarget(ClassCamera);
    GetGameInstance()->GetSubsystem<UPristonAudio>()->UI(TEXT("Open"));
}

void AMarketController::FrameClass()
{
    if(!GetPawn()) return;
    // Frame the same pawn against the local scenery. Look for a clear sight
    // line in a doorway and keep the model to the right of the list.
    int W,H;
    GetViewportSize(W,H);
    const double Ratio=FMath::Max(double(W)/FMath::Max(H,1),1.);
    const FVector Centre=GetPawn()->GetActorLocation();
    FVector Eye,Target;
    constexpr double Distance=320;
    const double Span=FMath::Max(242.*Ratio,370.);
    FCollisionQueryParams Trace(SCENE_QUERY_STAT(ClassCamera),false,GetPawn());
    for(int Angle:{-12,24,-56,75,-98,134,174,-145})
    {
        const FVector Out=FRotator(0,ClassFacing.Yaw+Angle,0).Vector();
        const FVector Side=FVector::UpVector^Out;
        Target=Centre+Side*(Span*.15);
        Eye=Target+Out*Distance+FVector(0,0,18);
        if(!GetWorld()->LineTraceTestByChannel(Centre,Eye,ECC_Camera,Trace)) break;
    }
    ClassCamera->GetCameraComponent()->SetFieldOfView(FMath::RadiansToDegrees(2*FMath::Atan(Span/(2*Distance))));
    ClassCamera->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());
}

void AMarketController::ClassKey(FKey Key)
{
    auto* Body=PlayerBody(GetPawn());
    if(!ClassesOpen() || !Body) return;
    auto* UI=Cast<AMarketHUD>(GetHUD());
    if(Key==EKeys::LeftMouseButton)
    {
        FVector2D Pixel;
        if(!UI || !Pointer(Pixel)) return;
        Key=UI->ClassAt(UI->LocalPixel(Pixel));
    }
    const int Look=PlayerLook();
    const int Row=PristonClasses::ClassOf(Look);
    if(Key==EKeys::Escape || Key==EKeys::C || Key==EKeys::Enter)
    {
        auto* Session=GetGameInstance()->GetSubsystem<UWaylightSession>();
        if(Key==EKeys::Enter)
        {
            Session->PlayerLook=Look;
            if(UI) UI->RefreshPortrait();
        }
        else if(!Body->SelectLook(Session->PlayerLook)) return;
        GetGameInstance()->GetSubsystem<UPristonAudio>()->UI(Key==EKeys::Enter?TEXT("Confirm"):TEXT("Back"));
        Body->StopPreview();
        GetPawn()->SetActorRotation(ClassFacing);
        SetViewTarget(GetPawn());
        ClassCamera->Destroy();
        ClassCamera=nullptr;
        PreviewAssets.Reset();
        return;
    }
    if(Key==EKeys::SpaceBar) { if(!Body->Previewing()) GetGameInstance()->GetSubsystem<UPristonAudio>()->UI(TEXT("Tab")); Body->PreviewBasic(); return; }
    if(Key==EKeys::Left || Key==EKeys::Right)
    {
        GetPawn()->AddActorWorldRotation(FRotator(0,Key==EKeys::Left ? -15 : 15,0));
        return;
    }
    int Next=INDEX_NONE;
    for(int I=0;I<PristonClasses::Count;++I)
        if(Key==ClassKeys[I]) Next=I;
    if(Key==EKeys::Up) Next=(Row+PristonClasses::Count-1)%PristonClasses::Count;
    if(Key==EKeys::Down) Next=(Row+1)%PristonClasses::Count;
    if(Next==0) Next=MageStyle;
    if(Key==EKeys::Tab && Row==0) Next=Look==0 ? PristonClasses::Court : 0;
    if(Next!=INDEX_NONE && Body->SelectLook(Next) && PristonClasses::ClassOf(Next)==0) MageStyle=Next;
    if(Look!=PlayerLook()) GetGameInstance()->GetSubsystem<UPristonAudio>()->UI(TEXT("Tab"));
}

FKey AMarketHUD::ClassAt(FVector2D P) const
{
    for(const auto& Button:ClassButtons)
        if(Button.Bounds.IsInside(P)) return Button.Key;
    return EKeys::Invalid;
}

FVector2D AMarketHUD::ClassCentre(FKey Key) const
{
    for(const auto& Button:ClassButtons)
        if(Button.Key==Key) return Button.Bounds.GetCenter()+CanvasOrigin;
    return FVector2D(-1,-1);
}

#include "AtlasCanvas.h"

void FAtlasCanvas::Picker()
{
    const int Look=P.PlayerLook();
    if(Look<0) return;
    const int Selected=PristonClasses::ClassOf(Look);
    const int Current=PristonClasses::ClassOf(Bag.PlayerLook);
    const float Width=FMath::Min(W*.44f,440+128*(T-1)),X=48,V=(Y-711)*.5f;
    Panel(X-18,V,Width+36,711);
    Text(TEXT("Choose a class"),X,V+39,1.89*T,Gold,Width-119);
    auto Key=[&](FKey K,FString Caption,float L,float Top,float D,float Height,bool Active=false)
    {
        const auto Bounds=Button(Caption,L,Top,D,Height,O::Legacy,0,Active);
        H.ClassButtons.Add({K,Bounds});
    };
    Key(EKeys::Escape,TEXT("Back"),X+Width-110,V+16,110,46);
    for(int J=0;J<PristonClasses::Count;++J)
    {
        const auto& Item=PristonClasses::Looks[J==Selected?Look:J];
        const float Top=V+75+J*64;
        Key(ClassKeys[J],TEXT(""),X,Top,Width,59,J==Selected);
        const C Dye=C::FromSRGBColor(FColor(Item.Colour>>16,Item.Colour>>8,Item.Colour));
        Text(FString::FromInt(J+1),X+28,Top+29,Body,Dye,34,.5);
        Text(Item.Title,X+62,Top+29,Body,Ivory,Width-183);
        if(J==Current) Text(TEXT("Worn"),X+Width-14,Top+29,Body,Mint,100,1);
    }
    Text(PristonClasses::Looks[Look].Order,X+Width*.5,V+486,Body,Gold,Width-16,.5);
    if(Selected==0) Key(EKeys::Tab,Look==0?TEXT("Try Court robes   ·   Tab"):TEXT("Try Sunwell robes   ·   Tab"),X,V+516,Width,48);
    else Text(TEXT("Keep your bag, level and skills"),X+Width*.5,V+537,Body,Muted,Width,.5);
    Key(EKeys::Left,TEXT("‹"),X,V+572,68,49);
    Key(EKeys::SpaceBar,TEXT("Preview   ·   Space"),X+76,V+572,Width-152,49);
    Key(EKeys::Right,TEXT("›"),X+Width-68,V+572,68,49);
    Key(EKeys::Enter,TEXT("Choose   ·   Enter"),X,V+632,Width,60,true);
}

#if !UE_BUILD_SHIPPING
// -ClassWalk drives the same buttons and pawn as live play. Check animated
// joints in component space so moving the whole pawn cannot satisfy the test.
void AMarketController::AdvanceClassTour(float Dt)
{
    const auto* UI=Cast<AMarketHUD>(GetHUD());
    auto* Player=Cast<ATraveler>(GetPawn());
    auto* Body=PlayerBody(Player);
    auto Fail=[&](const TCHAR* Why)
    {
        UE_LOG(LogTemp,Error,TEXT("PristonTour FAIL class stage %d %s"),Stage,Why);
        bTour=false;
        FPlatformMisc::RequestExitWithStatus(false,1);
    };
    if(!UI || !Body || PlayerLook()==INDEX_NONE) { Fail(TEXT("missing roster")); return; }
    if(FParse::Param(FCommandLine::Get(),TEXT("PlayerMigration")))
    {
        Elapsed+=Dt;
        if(Elapsed<1.2f) return;
        if(PlayerLook()!=0 || Body->HasPlayerClips() || Body->SelectLook(1) || PlayerLook()!=0)
        { Fail(TEXT("legacy or missing look")); return; }
        OpenClasses();
        ClassKey(EKeys::SpaceBar);
        if(!Body->Previewing()) { Fail(TEXT("legacy preview")); return; }
        ClassKey(EKeys::Tab);
        if(PlayerLook()!=6 || !Body->HasPlayerClips()) { Fail(TEXT("mixed wardrobe")); return; }
        ClassKey(EKeys::Escape);
        if(PlayerLook()!=0 || Body->Previewing()) { Fail(TEXT("legacy restore")); return; }
        int W,H;
        GetViewportSize(W,H);
        UE_LOG(LogTemp,Display,TEXT("PristonTour PASS %dx%d legacy, missing and v2 look"),W,H);
        bTour=false;
        FPlatformMisc::RequestExit(false);
        return;
    }
    auto ClickClass=[&](FKey Key)
    {
        TestCursor=UI->ClassCentre(Key);
        if(Key==EKeys::C) Click();
        else ClassKey(EKeys::LeftMouseButton);
        TestCursor.Reset();
    };
    auto Shot=[&](const FString& Name)
    {
        if(bCapture) FScreenshotRequest::RequestScreenshot(TEXT("MarketClass")+Name+TEXT(".png"),true,false);
    };
    const int Order[]={0,PristonClasses::Court,1,2,3,4,5};
    const int Step=Stage%8;
    const int Index=Order[Stage/8];
    const auto& Item=PristonClasses::Looks[Index];
    auto Joint=[&](FName Name) { return Body->GetSocketTransform(Name,RTS_Component).GetLocation(); };
    Elapsed+=Dt;
    if(Step==0)
    {
        if(Elapsed<1.2f) return;
        if(Elapsed-Dt<1.2f)
        {
            if(!Stage) Origin=Player->GetActorLocation();
            if(!Stage || Index==2) Shot(!Stage ? TEXT("Travel") : TEXT("KnightHUD"));
        }
        if(Elapsed<1.42f) return;
        ClickClass(EKeys::C);
        if(!ClassesOpen()) { Fail(TEXT("open")); return; }
    }
    if(Step==1)
    {
        if(Elapsed<.18f) return;
        const double Start=FPlatformTime::Seconds();
        ClickClass(Index==PristonClasses::Court ? EKeys::Tab : ClassKeys[Index]);
        UE_LOG(LogTemp,Display,TEXT("PLAYER_SWAP %s %.3f"),Item.Asset,(FPlatformTime::Seconds()-Start)*1000);
        if(PlayerLook()!=Index || !Body->DoesSocketExist(TEXT("foot_l")) ||
            Body->GetSkeletalMeshAsset()->GetName()!=FString(TEXT("SK_"))+Item.Asset)
        { Fail(TEXT("selection")); return; }
    }
    if(Step==2)
    {
        if(Elapsed<1.4f) return;
        const auto* Hunt=GetGameInstance()->GetSubsystem<UWindbellHunt>();
        PreviewStarts=Hunt->Casts;
        PreviewHits=Hunt->Hits;
        RestHand=Joint(TEXT("hand_l"));
        OtherHand=Joint(TEXT("hand_r"));
        Shot(Item.Asset);
    }
    if(Step==3)
    {
        if(Elapsed<.12f) return;
        const float Yaw=Player->GetActorRotation().Yaw;
        ClassKey(EKeys::Left);
        if(FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw,float(Player->GetActorRotation().Yaw)))<10)
        { Fail(TEXT("rotate")); return; }
        ClassKey(EKeys::Right);
        ClickClass(EKeys::SpaceBar);
        ClassKey(EKeys::SpaceBar);
    }
    if(Step==4)
    {
        if(Elapsed<.42f) return;
        const auto* Hunt=GetGameInstance()->GetSubsystem<UWindbellHunt>();
        if(!Body->Previewing() || PreviewStarts!=Hunt->Casts || PreviewHits!=Hunt->Hits)
        { Fail(TEXT("unsafe preview")); return; }
        const float Reach=FMath::Max(FVector::Dist(RestHand,Joint(TEXT("hand_l"))),
            FVector::Dist(OtherHand,Joint(TEXT("hand_r"))));
        UE_LOG(LogTemp,Display,TEXT("Class %s reach=%.1f foot=%s focus=%s"),Item.Asset,Reach,
            *Joint(TEXT("foot_l")).ToString(),*(Body->FocusWorld()-Player->GetActorLocation()).ToString());
        if(!FMath::IsFinite(Reach) || Reach<2 || Reach>150) { Fail(TEXT("attack")); return; }
        Shot(FString(Item.Asset)+TEXT("Attack"));
    }
    if(Step==5)
    {
        if(Elapsed<.5f) return;
        ClickClass(EKeys::Enter);
        if(ClassesOpen() || Body->Previewing() || GetGameInstance()->GetSubsystem<UWaylightSession>()->PlayerLook!=Index)
        { Fail(TEXT("commit")); return; }
        RestFoot=Joint(TEXT("foot_l"));
        bTourWalk=true;
    }
    if(Step==6 || Step==7)
    {
        Player->AddMovementInput(FVector::ForwardVector);
        if(Elapsed<.38f) return;
        const float Pace=Player->GetVelocity().Size2D();
        const float Stride=FVector::Dist(RestFoot,Joint(TEXT("foot_l")));
        UE_LOG(LogTemp,Display,TEXT("Class %s pace=%.0f foot delta=%.1f"),Item.Asset,Pace,Stride);
        if(Stride<2 || Stride>125 || (Step==6 ? (Pace<140 || Pace>230) : Pace<300))
        { Fail(TEXT("locomotion")); return; }
        RestFoot=Joint(TEXT("foot_l"));
        bTourWalk=false;
        if(Step==6)
        {
            if(Index==0) Shot(TEXT("Walk"));
            Body->CastSpell();
        }
        else
        {
            if(Index==0) Shot(TEXT("RunCast"));
            Player->GetCharacterMovement()->StopMovementImmediately();
            Player->SetActorLocation(Origin,false,nullptr,ETeleportType::TeleportPhysics);
        }
    }
    ++Stage;
    Elapsed=0;
    if(Stage==8*UE_ARRAY_COUNT(Order))
    {
        OpenClasses();
        ClassKey(EKeys::One);
        ClassKey(EKeys::Escape);
        if(ClassesOpen() || PlayerLook()!=Index) { Fail(TEXT("cancel")); return; }
        int W,H;
        GetViewportSize(W,H);
        UE_LOG(LogTemp,Display,TEXT("PristonTour PASS %dx%d six classes, seven looks, attack preview, cast, walk, run and cancel"),W,H);
        bTour=false;
        FPlatformMisc::RequestExit(false);
    }
}
#endif
