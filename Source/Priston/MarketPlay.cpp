#include "MarketPlay.h"
#include "TownFigure.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

AMarketMode::AMarketMode()
{
    DefaultPawnClass = ATraveler::StaticClass();
    PlayerControllerClass = AMarketController::StaticClass();
    HUDClass = AMarketHUD::StaticClass();
}

AMarketController::AMarketController()
{
    bShowMouseCursor = true;
    DefaultMouseCursor = EMouseCursor::Default;
}

void AMarketController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    FInputModeGameAndUI Mode;
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Mode.SetHideCursorDuringCapture(false);
    SetInputMode(Mode);
    TActorIterator<ATownGuide> FirstGuide(GetWorld());
    if (FirstGuide) LocalGuide = *FirstGuide;
#if !UE_BUILD_SHIPPING
    bTour = FParse::Param(FCommandLine::Get(), TEXT("PristonTour"));
#endif
}

void AMarketController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if (!IsLocalController()) return;
    UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
    Controls = NewObject<UInputMappingContext>(this);
    auto Map = [this](FKey Key, EInputActionValueType Type = EInputActionValueType::Boolean)
    {
        UInputAction* Action = NewObject<UInputAction>(Controls);
        Action->ValueType = Type;
        Controls->MapKey(Action, Key);
        return Action;
    };
    Input->BindAction(Map(EKeys::W), ETriggerEvent::Triggered, this, &AMarketController::Walk, FVector2D(1,0));
    Input->BindAction(Map(EKeys::S), ETriggerEvent::Triggered, this, &AMarketController::Walk, FVector2D(-1,0));
    Input->BindAction(Map(EKeys::D), ETriggerEvent::Triggered, this, &AMarketController::Walk, FVector2D(0,1));
    Input->BindAction(Map(EKeys::A), ETriggerEvent::Triggered, this, &AMarketController::Walk, FVector2D(0,-1));
    Input->BindAction(Map(EKeys::LeftMouseButton), ETriggerEvent::Started, this, &AMarketController::Click);
    Input->BindAction(Map(EKeys::Escape), ETriggerEvent::Started, this, &AMarketController::Cancel);
    Input->BindAction(Map(EKeys::MouseWheelAxis, EInputActionValueType::Axis1D),
        ETriggerEvent::Triggered, this, &AMarketController::Wheel);
    if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
        Subsystem->AddMappingContext(Controls, 0);
}

void AMarketController::Walk(FVector2D Axis) { Manual += Axis; }
void AMarketController::Wheel(const FInputActionValue& Value)
{
    if (auto* Player = Cast<ATraveler>(GetPawn())) Player->Zoom(Value.Get<float>());
}

void AMarketController::Cancel()
{
    Path.Reset();
    Waypoint = 0;
    bApproaching = bTalking = false;
}

void AMarketController::Click()
{
    if (!GetPawn()) return;
    if (InDialogue())
    {
        float X,Y;
        const auto* UI = Cast<AMarketHUD>(GetHUD());
        if (UI && GetMousePosition(X,Y) && UI->OverClose(X,Y)) Cancel();
        return;
    }

    FHitResult Hit;
    if (!GetHitResultUnderCursor(ECC_Visibility,false,Hit)) return;
    if (ATownGuide* Person = Cast<ATownGuide>(Hit.GetActor()))
    {
        LocalGuide = Person;
        GoTo(Person->GetActorLocation(),true);
    }
    else if (Hit.ImpactNormal.Z > .65)
    {
        GoTo(Hit.ImpactPoint,false);
    }
}

void AMarketController::GoTo(FVector Target, bool bMeet)
{
    Cancel();
    APawn* Player = GetPawn();
    if (!Player) return;
    if (bMeet && Guide() && Guide()->CanTalkTo(Player))
    {
        bTalking = true;
        return;
    }
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    FNavLocation Destination;
    if (!Nav || !Nav->ProjectPointToNavigation(Target,Destination,FVector(95,95,200))) return;
    const FVector Start = Player->GetNavAgentLocation();
    UNavigationPath* Result = Nav->FindPathToLocationSynchronously(GetWorld(),Start,Destination.Location,Player);
    if (!Result || !Result->IsValid() || Result->IsPartial() || Result->PathPoints.Num()<2) return;
    Path = Result->PathPoints;
    Waypoint = 1;
    bApproaching = bMeet;
}

void AMarketController::UpdateTravel()
{
    auto* Player = Cast<ATraveler>(GetPawn());
    if (!Player) return;
    Player->SetRunning(!(IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift)));
    if (IsInputKeyDown(EKeys::RightMouseButton))
    {
        float X,Y;
        GetInputMouseDelta(X,Y);
        Player->Orbit(X*.32f,Y*.20f);
    }

    if (!Manual.IsNearlyZero())
    {
        Cancel();
        FVector M(Manual.X,Manual.Y,0);
        Player->AddMovementInput(M.GetSafeNormal().RotateAngleAxis(Player->Heading(),FVector::UpVector));
        return;
    }

    if (bTalking && (!Guide() || !Guide()->CanTalkTo(Player))) Cancel();
    if (bApproaching && Guide() && Guide()->CanTalkTo(Player))
    {
        Cancel();
        bTalking = true;
        FRotator Facing = (Guide()->GetActorLocation()-Player->GetActorLocation()).Rotation();
        Facing.Pitch = 0;
        Player->SetActorRotation(Facing);
        Facing.Yaw += 180;
        Guide()->SetActorRotation(Facing);
        return;
    }

    while (Path.IsValidIndex(Waypoint))
    {
        const FVector Gap = Path[Waypoint]-Player->GetActorLocation();
        if (Gap.Size2D()>20)
        {
            Player->AddMovementInput(Gap.GetSafeNormal2D());
            return;
        }
        ++Waypoint;
    }
    if (Path.Num()) Cancel();
}

void AMarketController::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (!IsLocalController()) return;
    if (bTour) AdvanceTour(Dt);
    UpdateTravel();
    Manual = FVector2D::ZeroVector;
}
