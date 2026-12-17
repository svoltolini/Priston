#include "TownFigure.h"
#include "PristonAudio.h"
#include "GuildRules.h"
#include "Mage.h"
#include "Windbell.h"
#include "Engine/GameInstance.h"
#include "Facets.h"
#include "SunwellCast.h"
#include "Animation/Skeleton.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "MarketPortal.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Misc/PackageName.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"

using namespace MarketArt;

ATownFigure::ATownFigure(const FObjectInitializer& Initializer) : Super(Initializer)
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(36,92);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0,680,0);
    GetCharacterMovement()->MaxWalkSpeed = 370;
    GetCharacterMovement()->BrakingDecelerationWalking = 2300;
    Cloth = Dye(0x167686);
    Trim = Dye(0xee6840);
    Hair = Dye(0x582f25);

    Torso = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Outfit"));
    Torso->SetupAttachment(GetRootComponent());
    Torso->SetCanEverAffectNavigation(false);
    Torso->SetLightingChannels(true,true,false);
    for (const TCHAR* Name : {TEXT("LeftBoot"),TEXT("RightBoot"),TEXT("LeftSleeve"),TEXT("RightSleeve")})
    {
        auto* Part = CreateDefaultSubobject<UProceduralMeshComponent>(Name);
        Part->SetupAttachment(GetRootComponent());
        Part->SetCanEverAffectNavigation(false);
        Part->SetLightingChannels(true,true,false);
        Limbs.Add(Part);
    }
}

void ATownFigure::BeginPlay()
{
    Super::BeginPlay();
    if(GetMesh()->GetSkeletalMeshAsset()) return;
    if(auto* Mage=Cast<UMageMesh>(GetMesh()))
    {
        Mage->MakeRobes(Torso,Limbs,Paint);
        return;
    }
    Torso->SetLightingChannels(true,bGuide,false);
    for(auto& Part:Limbs) Part->SetLightingChannels(true,bGuide,false);
    const C Skin = Dye(0xefab78), Boot = Dye(0x552f2a), Gold = Dye(0xffbd4e);
    const C Cream = Dye(0xffe3ae), Ink = Dye(0x241d29);
    FFacets Body;
    auto Fabric=[&](V A,V B,double Width,C Tint)
    {
        Body.RoundedBox((A+B)*.5,V((B-A).Size(),Width,Width*.78),Tint,Width*.31,(B-A).Rotation());
    };
    Body.Ring(V(0,0,62), 42, 22, 31, 24, Cloth, .74);
    Body.Ring(V(0,0,61), 43, 42, 4, 24, Gold, .74);
    Body.Ring(V(0,0,88), 23, 30, 34, 24, Cloth, .72);
    Body.Ring(V(0,0,86), 27, 26, 9, 24, Boot, .77);
    Body.RoundedBox(V(21,0,91), V(5,14,9), Gold,1.3);
    Fabric(V(18,-19,121), V(19,18,92), 7, Boot);
    Body.Gem(V(0,0,148), V(28,30,31), Skin, 28);
    for (int Sign : {-1,1})
    {
        Body.Gem(V(24,Sign*11,146), V(3,3.8,6), Ink, 14);
        Body.Gem(V(26,Sign*11,148), V(1.5), Cream, 14);
        Body.Gem(V(0,Sign*28,145), V(6,6,8), Skin, 14);
        Body.Gem(V(-3,Sign*22,160), V(22,13,19), Hair, 20);
        Body.Gem(V(14,Sign*15,164), V(15,17,12), Hair, 20);
    }
    Body.Gem(V(-13,0,154), V(22,33,29), Hair, 20);
    Body.Gem(V(0,0,170), V(34,33,18), Hair, 20);
    Body.Ring(V(0,0,117), 32, 29, 12, 24, Trim, .85);
    Body.Gem(V(25,0,121), V(5,7,8), Gold, 14);
    Body.Ring(V(0,0,170), 49, 44, 5, 24, Trim);
    Body.Ring(V(0,0,175), 36, 18, 31, 24, Cloth);
    Body.Ring(V(0,0,176), 37, 33, 7, 24, Gold);
    Body.Gem(V(6,26,202), V(5,7,18), Cream, 14);
    Body.RoundedBox(V(-21,0,93), V(10,43,53), Trim, 3, FRotator(-10,0,0));
    Body.Upload(Torso, Paint);
    Torso->SetRelativeLocation(V(0,0,-92));

    for (int I=0; I<4; ++I)
    {
        const int S = I%2 ? 1 : -1;
        FFacets Limb;
        if (I<2)
        {
            Limb.Ring(V(0,0,-52), 10, 13, 51, 16, Ink);
            Limb.Ring(V(0,0,-66), 12, 13, 26, 16, Boot);
            Limb.Ring(V(0,0,-42), 14, 14, 5, 16, Dye(0xae6943));
            Limb.RoundedBox(V(6,0,-63), V(33,21,13), Boot,4.8);
            Limbs[I]->SetRelativeLocation(V(0,S*13,-21));
        }
        else
        {
            Limb.Gem(V(0,0,-8), V(14,13,18), Cloth, 14);
            Limb.Ring(V(0,0,-40), 9, 12, 28, 16, Cream);
            Limb.Ring(V(0,0,-43), 10, 10, 7, 16, Boot);
            Limb.Gem(V(2,0,-48), V(9,9,11), Skin, 14);
            Limbs[I]->SetRelativeLocation(V(0,S*29,23));
        }
        Limb.Upload(Limbs[I], Paint);
    }
}

void ATownFigure::Tick(float Dt)
{
    Super::Tick(Dt);
    if(GetMesh()->GetSkeletalMeshAsset()) return;
    const float Speed = GetVelocity().Size2D();
    Stride = FMath::FInterpTo(Stride, FMath::Min(Speed / 375.f,1.f), Dt,14.f);
    Phase += Dt * (5 + 0.022f * Speed);
    const float Gait = FMath::Sin(Phase)*Stride;
    const auto* Hunt=!bGuide && Windbell::InVale(GetWorld())?GetGameInstance()->GetSubsystem<UWindbellHunt>():nullptr;
    const float Reach=Hunt && Hunt->EnemyHP>0 ? FMath::Max(0.f,1.f-FMath::Abs(Hunt->Strike-.63f)*5.f) : 0;
    const float Idle = FMath::Sin(GetWorld()->GetTimeSeconds()*2.6f);
    Torso->SetRelativeLocation(V(0,0,-92 + Idle*1.15f + FMath::Abs(Gait)*5));
    for (int I=0; I<4; ++I)
    {
        const int S = I%2 ? 1 : -1;
        const float Swing = I<2 ? Gait*37 : -Gait*29 + Idle*2 + (bGuide ? 8 : 0);
        // Mira points out the square and waves to passers-by. The
        // original public outfits can demonstrate the trade actions too.
        const float Wave=.5f+.5f*FMath::Sin(Beat);
        const float Lift=I<2 ? 0 : Trade!=SunwellCast::ERole::Mira ? (I==2?78+31*Wave:54+27*FMath::Cos(Beat*2)) :
            I==3 ? 117*FMath::SmoothStep(.18f,.84f,Wave):12*Wave;
        const float Fan=I<2 ? 0 : Trade!=SunwellCast::ERole::Mira ? 10 : 28+14*FMath::Sin(Beat*4);
        Limbs[I]->SetRelativeRotation(FRotator(S*Swing-Work*Lift-(I==3?Reach*89.f:0.f),S*Work*Fan,I<2 ? 0 : -S*8));
    }
}

FVector UPristonBoom::BlendLocations(const FVector& Desired,const FVector& Hit,bool bBlocked,float Dt)
{
    const FVector Ray=Desired-(GetComponentLocation()+TargetOffset);
    const float Length=Ray.Size();
    const float Limit=bBlocked ? FVector::Dist(Desired,Hit) : 0.f;
    Obstruction=FMath::Max(Limit,Obstruction*FMath::Exp(-10.f*Dt));
    if(Obstruction<.1f) Obstruction=0;
    if(!Obstruction || Length<1) return bBlocked ? Hit : Desired;
    return Desired-Ray*(FMath::Min(Obstruction,Length)/Length);
}

ATraveler::ATraveler(const FObjectInitializer& Initializer)
    : Super(Initializer.SetDefaultSubobjectClass<UMageMesh>(ACharacter::MeshComponentName))
{
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
    Boom = CreateDefaultSubobject<UPristonBoom>(TEXT("Orbit"));
    Boom->SetupAttachment(GetRootComponent());
    Boom->SetUsingAbsoluteRotation(true);
    Boom->SetRelativeLocation(V(0,0,45));
    Boom->SetRelativeRotation(FRotator(-37,6,0));
    Boom->TargetArmLength = 2180;
    Boom->ProbeSize = 20;
    Boom->bEnableCameraLag=true;
    Boom->CameraLagSpeed=19;
    Boom->CameraLagMaxDistance=28;
    Boom->bUseCameraLagSubstepping=true;
    Boom->CameraLagMaxTimeStep=1.f/120;
    GetCharacterMovement()->BrakingDecelerationWalking=3100;
    Boom->bDoCollisionTest = true;
    View = CreateDefaultSubobject<UCameraComponent>(TEXT("View"));
    View->SetupAttachment(Boom, USpringArmComponent::SocketName);
    View->SetConstraintAspectRatio(false);
    View->FieldOfView = 85;
    // Leave room below the traveller for the action bar and its prompts.
    View->SetRelativeRotation(FRotator(8,0,0));
}

void ATraveler::BeginPlay()
{
    CastChecked<UMageMesh>(GetMesh())->Equip(Paint);
    Super::BeginPlay();
}

void ATraveler::CastSpell()
{
    CastChecked<UMageMesh>(GetMesh())->CastSpell();
}

void ATraveler::Tick(float Dt)
{
    Super::Tick(Dt);
    auto& Body=*CastChecked<UMageMesh>(GetMesh());
    const uint32 Before=Body.Footfalls;
    Body.Advance(Dt,GetVelocity().Size2D());
    if(Before!=Body.Footfalls && GetGameInstance())
        GetGameInstance()->GetSubsystem<UPristonAudio>()->Contact(*this,Body,Before);
    const float Rest=ZoomTarget-Boom->TargetArmLength;
    Boom->TargetArmLength+=FMath::Abs(Rest)<.25f ? Rest : Rest*(1.f-FMath::Exp(-17.f*Dt));
    if(bIndoors) return;
    // Look down towards the traveller while crossing the waystone so the
    // whole compass fits on screen even at the default orbit distance.
    float Aim;
    if(Windbell::InVale(GetWorld()))
    {
        // Reframe without taking over the player's orbit or zoom. Leave space behind
        // the traveller for animals closing from the rear.
        const auto* Hunt=GetGameInstance()->GetSubsystem<UWindbellHunt>();
        Aim=Hunt->Alert!=INDEX_NONE ? -4.f : Hunt->EnemyHP>0 ? 5.f : 8.f;
    }
    else Aim=5.+3.*FMath::SmoothStep(325.,960.,FVector::Dist2D(GetActorLocation(),MarketPortal::Base));
    // At portrait distance keep the feet in frame. Restore the normal
    // look-ahead by the time the orbit reaches street distance.
    Aim=FMath::Lerp(-10.f,Aim,FMath::SmoothStep(310.f,850.f,Boom->TargetArmLength));
    const float Pitch=FMath::FInterpTo(float(View->GetRelativeRotation().Pitch),Aim,Dt,8.f);
    View->SetRelativeRotation(FRotator(Pitch,0,0));
}

void ATraveler::SetHallView(bool Inside)
{
    if(Inside==bIndoors) return;
    bIndoors=Inside;
    if(Inside)
    {
        StreetView=Boom->GetComponentRotation();
        StreetDistance=ZoomTarget;
    }
    Boom->bDoCollisionTest=!Inside;
    Boom->SetWorldRotation(Inside ? FRotator(-49,0,0) : StreetView);
    Boom->Obstruction=0;
    ZoomTarget=Boom->TargetArmLength=Inside ? 1075.f : StreetDistance;
    View->SetRelativeRotation(FRotator(Inside ? 4 : 8,0,0));
}

void ATraveler::Orbit(float Yaw, float Pitch)
{
    FRotator R = Boom->GetComponentRotation();
    R.Yaw += Yaw;
    const float Horizon=FMath::Lerp(-10.f,-27.f,FMath::SmoothStep(310.f,650.f,ZoomTarget));
    R.Pitch = FMath::Clamp(float(R.Pitch)+Pitch, -68.f, Horizon);
    if(bIndoors)
    {
        R.Yaw=FMath::Clamp(R.Yaw,-48.,48.);
        R.Pitch=FMath::Min(R.Pitch,-41.);
    }
    Boom->SetWorldRotation(R);
}

void ATraveler::Zoom(float Steps)
{
    ZoomTarget = FMath::Clamp(ZoomTarget - Steps*95.f, bIndoors ? 490.f : 310.f, bIndoors ? 1200.f : 3100.f);
    if(!bIndoors && Tilt()>-27.f) Orbit(0,0);
}

float ATraveler::Heading() const { return Boom->GetComponentRotation().Yaw; }
float ATraveler::Tilt() const { return Boom->GetComponentRotation().Pitch; }
float ATraveler::Distance() const { return ZoomTarget; }
void ATraveler::SetRunning(bool bRunning) { GetCharacterMovement()->MaxWalkSpeed = bRunning ? GuildRules::Run : GuildRules::Walk; }

ATownGuide::ATownGuide(const FObjectInitializer& Initializer)
    : Super(Initializer.SetDefaultSubobjectClass<UResidentMesh>(ACharacter::MeshComponentName))
{
    bGuide = true;
    AutoPossessAI = EAutoPossessAI::Disabled;
    GetCharacterMovement()->bRunPhysicsWithNoController = true;
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    Cloth = Dye(0x7d3953);
    Trim = Dye(0xf19934);
    Hair = Dye(0x522733);
    DisplayName = NSLOCTEXT("Market", "Guide", "Mira");
    Greeting = NSLOCTEXT("Market", "Welcome", "Welcome to Sunwell Market! Toss a copper in the fountain. They say the first wish a traveler makes here always comes true.");
}

bool ATownGuide::CanTalkTo(const APawn* Visitor) const
{
    if(!IsValid(Visitor) || FVector::DistSquared(GetActorLocation(),Visitor->GetActorLocation())>FMath::Square(TalkRadius))
        return false;
    return ClearApproach(Visitor->GetNavAgentLocation(),Visitor);
}

bool ATownGuide::ClearApproach(FVector Feet,const APawn* Visitor) const
{
    const FVector Here=GetNavAgentLocation();
    if(FMath::Abs(Feet.Z-Here.Z)>56 || FVector::Dist2D(Feet,Here)>TalkRadius) return false;
    FCollisionQueryParams Ignore(SCENE_QUERY_STAT(ResidentReach),false,this);
    Ignore.AddIgnoredActor(Visitor);
    if(GetWorld()->LineTraceTestByChannel(Feet+FVector(0,0,139),Here+FVector(0,0,139),ECC_Visibility,Ignore)) return false;
    // Nav ray is inexpensive enough to repeat when applying a service action.
    FVector Hit;
    return !UNavigationSystemV1::NavigationRaycast(GetWorld(),Feet,Here,Hit);
}

FVector ATownGuide::FacePoint() const
{
    if(HasOutfit() && GetMesh()->DoesSocketExist(TEXT("head")))
    {
        const FVector Head=GetMesh()->GetSocketLocation(TEXT("head"));
        if(FMath::Abs(Head.Z-GetActorLocation().Z-65)<24) return Head-FVector(0,0,Trade==SunwellCast::ERole::Mira?8:16);
    }
    return GetActorLocation()+FVector(0,0,HasOutfit()?45:29);
}

bool ATownGuide::HasOutfit() const
{
    return GetMesh()->GetSkeletalMeshAsset()!=nullptr;
}

void ATownGuide::BeginPlay()
{
    if(!SunwellCast::All().IsValidIndex(ResidentIndex)) ResidentIndex=0;
    Trade=SunwellCast::At(ResidentIndex).Role;
    HomeYaw=GetActorRotation().Yaw;
    const auto& Person=SunwellCast::At(ResidentIndex);
    Routine.Home=Trade==SunwellCast::ERole::Mira?GetActorLocation()-FVector(0,0,94):Person.Feet;
    Routine.Facing=HomeYaw;
    Routine.Delay=2.f+FMath::Fmod(13.7f*Person.Tempo,9.f);
    Beat=7*Person.Tempo;
    GetCharacterMovement()->bOrientRotationToMovement=false;
    GetCharacterMovement()->BrakingDecelerationWalking=780;
    GetCharacterMovement()->MaxAcceleration=590;
    GetCapsuleComponent()->SetCanEverAffectNavigation(false);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
    UAnimSequence* Idle=nullptr;
    auto Install=[&](const FString& Path,const FString& Motion,bool LocalKit)
    {
        if(!FPackageName::DoesPackageExist(Path) || !FPackageName::DoesPackageExist(Motion)) return false;
        auto* Body=LoadObject<USkeletalMesh>(nullptr,*(Path+TEXT(".")+FPackageName::GetShortName(Path)));
        auto* Clip=LoadObject<UAnimSequence>(nullptr,*(Motion+TEXT(".")+FPackageName::GetShortName(Motion)));
        if(!Body || !Clip || !Body->GetSkeleton() || Body->GetSkeleton()!=Clip->GetSkeleton()) return false;
        for(const TCHAR* Joint:{TEXT("neck_01"),TEXT("head"),TEXT("hand_l"),TEXT("hand_r"),TEXT("middle_01_l"),
                               TEXT("middle_01_r"),TEXT("thigh_l"),TEXT("thigh_r"),TEXT("foot_l"),TEXT("foot_r")})
            if(Body->GetRefSkeleton().FindBoneIndex(Joint)==INDEX_NONE) return false;
        Idle=Clip;
        Vendor=LocalKit;
        auto* Mesh=CastChecked<UResidentMesh>(GetMesh());
        Mesh->bOriginal=!Vendor;
        Mesh->Trade=Trade;
        Mesh->SetSkeletalMeshAsset(Body);
        Mesh->SetRelativeLocationAndRotation(FVector(0,0,-92),FRotator(0,-90,0));
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetLightingChannels(true,true,false);
        Mesh->SetCullDistance(6400);
        Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
#if !UE_BUILD_SHIPPING
        UE_LOG(LogTemp,Display,TEXT("Sunwell rig %s %s skeleton=%s bones=%d morphs=%d lods=%d materials=%d sockets=%d jaw=%d live=%s"),
            Person.Id,*Body->GetName(),*GetNameSafe(Body->GetSkeleton()),Body->GetRefSkeleton().GetNum(),
            Body->GetMorphTargets().Num(),Body->GetLODNum(),Body->GetMaterials().Num(),Body->GetActiveSocketList().Num(),
            Mesh->GetBoneIndex(TEXT("jaw")),*GetActorLocation().ToString());
#endif
        return true;
    };
    if(Person.Preset)
        Install(FString::Printf(TEXT("/Game/Fantacy_NPC/Mesh/Male/Presets/SKM_Preset_Male_%02d"),Person.Preset),
                TEXT("/Game/Fantacy_NPC/Demo/Animations/Male/A_MM_Idle"),true);
    if(!Idle)
        Install(FString(TEXT("/Game/Residents/SK_"))+Person.Id,FString(TEXT("/Game/Residents/A_"))+Person.Id,false);
    if(!Idle)
    {
        Cloth=Dye(Person.Dye);
        Trim=Dye(0xe0bf81);
    }
    Super::BeginPlay();
    PrepareWork();
    PrepareBoard();
    if(Idle)
    {
        GetMesh()->PlayAnimation(Idle,true);
        GetMesh()->SetPosition(Idle->GetPlayLength()*FMath::Frac(Beat),false);
        GetMesh()->SetPlayRate(.79f+.14f*Person.Tempo);
    }
    Routine.Last=GetActorLocation();
}

void ATownGuide::Tick(float Dt)
{
    Super::Tick(Dt);
    const auto* Local=GetWorld()->GetFirstPlayerController();
    const APawn* Traveller=Local ? Local->GetPawn():nullptr;
    if(!Traveller) return;
    auto& Day=*GetGameInstance()->GetSubsystem<UResidentDay>();
    FollowRoutine(Dt,Day,*Traveller);
    WorkAtPost(Dt,FVector::Dist2D(Traveller->GetActorLocation(),GetActorLocation()));
    UpdateBoard(Day);
}
