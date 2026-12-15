#include "MarketPlay.h"
#include "MarketRoutes.h"
#include "SunwellCast.h"
#include "Sound/SoundWave.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MarketPortal.h"
#include "MarketSquare.h"
#include "MarketPlaces.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CivicSquare.h"
#include "PristonClimate.h"
#include "Engine/GameInstance.h"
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
    for(TActorIterator<ATownGuide> It(GetWorld());It;++It)
        if(It->ResidentIndex==0) { LocalGuide=*It; break; }
#if !UE_BUILD_SHIPPING
    bCapture = FParse::Param(FCommandLine::Get(), TEXT("MarketShots"));
    bTour = FParse::Param(FCommandLine::Get(), TEXT("PristonTour"));
    if (bTour && FParse::Param(FCommandLine::Get(),TEXT("MarketCycle"))) LightingStage = 0;
    if (bTour && FParse::Param(FCommandLine::Get(),TEXT("SeasonCycle"))) SeasonStage = 0;
    if (bTour && bCapture && (FParse::Param(FCommandLine::Get(),TEXT("TownViews")) ||
        FParse::Param(FCommandLine::Get(),TEXT("LakeViews")) ||
        FParse::Param(FCommandLine::Get(),TEXT("DetailViews")) ||
        FParse::Param(FCommandLine::Get(),TEXT("CollegeViews")) ||
        FParse::Param(FCommandLine::Get(),TEXT("CivicViews")) ||
        FParse::Param(FCommandLine::Get(),TEXT("GateViews")))) TownView = 0;
#endif
}

bool AMarketController::InputKey(const FInputKeyEventArgs& Params)
{
    // Only the optional benchmark owns its input stream. Normal play always uses the viewport.
    if (bTour && Params.Key != EKeys::Escape) return true;
    return Super::InputKey(Params);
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
    Input->BindAction(Map(EKeys::W), ETriggerEvent::Triggered, this, &AMarketController::OrbitKey, FVector2D(1,0));
    Input->BindAction(Map(EKeys::S), ETriggerEvent::Triggered, this, &AMarketController::OrbitKey, FVector2D(-1,0));
    Input->BindAction(Map(EKeys::D), ETriggerEvent::Triggered, this, &AMarketController::OrbitKey, FVector2D(0,1));
    Input->BindAction(Map(EKeys::A), ETriggerEvent::Triggered, this, &AMarketController::OrbitKey, FVector2D(0,-1));
    Input->BindAction(Map(EKeys::LeftMouseButton), ETriggerEvent::Started, this, &AMarketController::Click);
    Input->BindAction(Map(EKeys::M),ETriggerEvent::Started,this,&AMarketController::ToggleMusic);
    Input->BindAction(Map(EKeys::Escape), ETriggerEvent::Started, this, &AMarketController::Cancel);
#if !UE_BUILD_SHIPPING
    Input->BindAction(Map(EKeys::R), ETriggerEvent::Started, this, &AMarketController::PreviewRain);
    Input->BindAction(Map(EKeys::F), ETriggerEvent::Started, this, &AMarketController::PreviewSeason);
    Input->BindAction(Map(EKeys::N), ETriggerEvent::Started, this, &AMarketController::PreviewLighting);
#endif
    auto* OrbitButton = Map(EKeys::RightMouseButton);
    Input->BindAction(OrbitButton,ETriggerEvent::Started,this,&AMarketController::SetOrbit,true);
    Input->BindAction(OrbitButton,ETriggerEvent::Completed,this,&AMarketController::SetOrbit,false);
    Input->BindAction(OrbitButton,ETriggerEvent::Canceled,this,&AMarketController::SetOrbit,false);
    Input->BindAction(Map(EKeys::MouseX,EInputActionValueType::Axis1D),
        ETriggerEvent::Triggered,this,&AMarketController::Look,FVector2D(1,0));
    Input->BindAction(Map(EKeys::MouseY,EInputActionValueType::Axis1D),
        ETriggerEvent::Triggered,this,&AMarketController::Look,FVector2D(0,1));
    Input->BindAction(Map(EKeys::MouseWheelAxis, EInputActionValueType::Axis1D),
        ETriggerEvent::Triggered, this, &AMarketController::Wheel);
    if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
        Subsystem->AddMappingContext(Controls, 0);
}

void AMarketController::PreviewRain()
{
    GetGameInstance()->GetSubsystem<UPristonClimate>()->GetCalendar()->ToggleShower();
}

void AMarketController::PreviewSeason()
{
    GetGameInstance()->GetSubsystem<UPristonClimate>()->GetCalendar()->NextSeason();
}

void AMarketController::PreviewLighting()
{
    GetGameInstance()->GetSubsystem<UPristonClimate>()->GetCalendar()->NextLight();
}

void AMarketController::OrbitKey(FVector2D Axis) { CameraKeys += Axis; }
void AMarketController::Look(const FInputActionValue& Value, FVector2D Axis)
{
    OrbitDelta += Axis*Value.Get<float>();
}

void AMarketController::Wheel(const FInputActionValue& Value)
{
    if (auto* Player = Cast<ATraveler>(GetPawn())) Player->Zoom(Value.Get<float>());
}

void AMarketController::ToggleMusic()
{
    for(TActorIterator<AMarketSquare> Town(GetWorld());Town;++Town) Town->ToggleMusic();
    MusicNoticeUntil=GetWorld()->GetTimeSeconds()+2.;
}

void AMarketController::Cancel()
{
    if(IsValid(Speech)) Speech->FadeOut(.09f,0.f);
    Speech=nullptr;
    if(bTalking && Portrait && GetPawn())
    {
        HiddenActors.Remove(GetPawn());
        if(KeyLight) KeyLight->SetVisibility(false);
        if(RimLight) RimLight->SetVisibility(false);
        SetViewTargetWithBlend(GetPawn(),.23f,VTBlend_Cubic);
    }
    Path.Reset();
    Waypoint = 0;
    bApproaching = bTalking = bFramePortal = false;
}

void AMarketController::Visit(int NextRoom)
{
    auto* Player=Cast<ATraveler>(GetPawn());
    TActorIterator<AMarketSquare> Town(GetWorld());
    if(!Player || !Town || (!NextRoom && !Room)) return;
    if(NextRoom && (Room || NextRoom!=MarketPlaces::Nearby(Player->GetActorLocation()))) return;
    const FVector Landing=NextRoom ? MarketPlaces::Entry(NextRoom) : MarketPlaces::Threshold(Room);
    Cancel();
    OrbitSpeed=FVector2D::ZeroVector;
    Player->GetCharacterMovement()->StopMovementImmediately();
    Player->SetActorLocation(Landing+FVector(0,0,100),false,nullptr,ETeleportType::TeleportPhysics);
    Player->SetHallView(NextRoom!=0);
    Room=NextRoom;
    Town->SetRoom(Room);
}

void AMarketController::Click()
{
    if (!GetPawn()) return;
    float X=0, Y=0;
    if (!GetMousePosition(X,Y) && !TestCursor.IsSet()) return;
    const FVector2D Cursor = TestCursor.Get(FVector2D(X,Y));
    const auto* UI = Cast<AMarketHUD>(GetHUD());
    if (InDialogue())
    {
        if(UI && UI->OverClose(Cursor.X,Cursor.Y)) Cancel();
        else if(UI && UI->OverReplay(Cursor)) ReadLine();
        return;
    }
    if(UI && !Room && UI->OverPortal(Cursor))
    {
        GoTo(MarketPortal::Landing(),false);
        bFramePortal=!Path.IsEmpty();
        return;
    }
    if(UI && UI->OverHall(Cursor))
    {
        if(Room) Visit(0);
        else if(const int Door=MarketPlaces::Nearby(GetPawn()->GetActorLocation())) Visit(Door);
        else GoTo(MarketPlaces::Threshold(MarketPlaces::Inn),false);
        return;
    }
    if (UI && UI->OverCollege(Cursor))
    {
        GoTo(CivicSquare::University.Landing(),false);
        return;
    }
    if (UI && UI->OverBank(Cursor))
    {
        GoTo(CivicSquare::Bank().Landing(),false);
        return;
    }
    if (UI && UI->OverRoute(Cursor))
    {
        GoTo(UI->RouteTarget(),false);
        return;
    }
    if(ATownGuide* Person=UI ? UI->PersonAt(Cursor) : nullptr)
    {
        LocalGuide=Person;
        GoTo(Person->GetActorLocation(),true);
        return;
    }
    FHitResult Hit;
    if (!GetHitResultAtScreenPosition(Cursor,ECC_Visibility,false,Hit)) return;
    if(Room)
    {
        if(Hit.ImpactNormal.Z>.65) GoTo(Hit.ImpactPoint,false);
        return;
    }
    if(MarketPortal::OnSeal(Hit.ImpactPoint))
    {
        GoTo(MarketPortal::Landing(),false);
        return;
    }
    if(Hit.GetComponent() && Hit.GetComponent()->ComponentHasTag(MarketPlaces::InnTag))
    {
        GoTo(MarketPlaces::Threshold(MarketPlaces::Inn),false);
        return;
    }
    if (Hit.GetComponent())
        for (const auto& Office:CivicSquare::Offices)
            if (Hit.GetComponent()->ComponentHasTag(Office.Id))
            {
                GoTo(Office.Landing(),false);
                return;
            }
    if (Hit.GetComponent() && Hit.GetComponent()->ComponentHasTag(CivicSquare::University.Id))
    {
        GoTo(CivicSquare::University.Landing(),false);
    }
    else if (Hit.GetComponent() && Hit.GetComponent()->ComponentHasTag(MarketRoutes::GateDoor))
    {
        const int Side=GetPawn()->GetActorLocation().X>MarketRoutes::GateX ? -1 : 1;
        GoTo(FVector(MarketRoutes::GateX+Side*758,0,0),false);
    }
    else if (ATownGuide* Person = Cast<ATownGuide>(Hit.GetActor()))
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
        Speak();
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

void AMarketController::UpdateTravel(float Dt)
{
    auto* Player = Cast<ATraveler>(GetPawn());
    if (!Player) return;
    Player->SetRunning(!(IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift)));
    if(bTalking && (!Guide() || !Guide()->CanTalkTo(Player))) Cancel();
    if(bTalking) return;
    // Camera input is independent of navigation, including approaches to an NPC.
    const FVector2D TargetSpeed(CameraKeys.Y*95.,-CameraKeys.X*41.);
    OrbitSpeed += (TargetSpeed-OrbitSpeed)*(1.-FMath::Exp(-16.*Dt));
    if (OrbitSpeed.SizeSquared() < .01) OrbitSpeed = FVector2D::ZeroVector;
    const FVector2D Turn = OrbitSpeed*Dt + (bOrbit ? OrbitDelta*FVector2D(.32,.20) : FVector2D::ZeroVector);
    if (!Turn.IsNearlyZero()) Player->Orbit(Turn.X,Turn.Y);
    // The portal is behind the spawn camera. Ease over its compass only
    // on an explicit HUD trip. The first manual orbit always takes over.
    if(!Turn.IsNearlyZero() || bOrbit) bFramePortal=false;
    if(bFramePortal && FVector::Dist2D(Player->GetActorLocation(),MarketPortal::Landing())<2200)
    {
        const double Yaw=FRotator::NormalizeAxis(MarketPortal::Yaw-Player->Heading());
        const double Tilt=-57.-Player->Tilt();
        const double Ease=1.-FMath::Exp(-3.2*Dt);
        Player->Orbit(FMath::Clamp(Yaw*Ease,-105.*Dt,105.*Dt),Tilt*Ease);
    }

    if (bApproaching && Guide() && Guide()->CanTalkTo(Player))
    {
        Cancel();
        Speak();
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
    UpdateTravel(Dt);
    CameraKeys = FVector2D::ZeroVector;
    OrbitDelta = FVector2D::ZeroVector;
}

bool AMarketController::ReadingAloud() const
{
    return IsValid(Speech) && Speech->IsPlaying();
}

void AMarketController::ReadLine()
{
    if(!InDialogue()) return;
    if(IsValid(Speech)) Speech->Stop();
    Speech=nullptr;
    const auto& Who=SunwellCast::All()[Guide()->ResidentIndex];
    if(auto* Sound=SunwellCast::Voice(Who,bNightLine))
        Speech=UGameplayStatics::SpawnSound2D(this,Sound,.40f);
}

void AMarketController::Speak()
{
    auto* Player=Cast<ATraveler>(GetPawn());
    auto* Person=Guide();
    if(!Person || !Person->CanTalkTo(Player)) return;
    Player->GetCharacterMovement()->StopMovementImmediately();
    OrbitSpeed=FVector2D::ZeroVector;
    bTalking=true;
    auto* Climate=GetGameInstance()->GetSubsystem<UPristonClimate>();
    bNightLine=Climate->GetCalendar()->SolarAltitude()<.04f;
    const auto& Who=SunwellCast::All()[Person->ResidentIndex];
    DialogueText=bNightLine ? Who.Night : Who.Day;
    const FVector Facing=(Player->GetActorLocation()-Person->GetActorLocation()).GetSafeNormal2D();
    Person->SetActorRotation(Facing.Rotation());
    Player->SetActorRotation((-Facing).Rotation());
    // Leave the spring arm and zoom intact. Try both sides of the
    // speaker, falling back to the street view in tight corners.
    const bool Detailed=Person->HasOutfit();
    const FVector Focus=Person->GetActorLocation()+FVector(0,0,Detailed?45:29);
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(Player);
    Params.AddIgnoredActor(Person);
    for(double Angle : {18.,-18.,0.})
    {
        const FVector Eye=Focus+Facing.RotateAngleAxis(Angle,FVector::UpVector)*(Detailed?263.:520.)
            +FVector(0,0,Detailed?22:128);
        if(GetWorld()->SweepTestByChannel(Focus,Eye,FQuat::Identity,ECC_Camera,
            FCollisionShape::MakeSphere(16),Params)) continue;
        if(!Portrait) Portrait=GetWorld()->SpawnActor<ACameraActor>();
        if(!Portrait) break;
        Portrait->GetCameraComponent()->SetFieldOfView(Detailed?46:56);
        Portrait->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
        HiddenActors.AddUnique(Player);
        {
            // Simulate soft light reflected from the paving and lanterns.
            // Channel 1 confines it to the cast, including under broad hats.
            auto Bounce=[&](TObjectPtr<UPointLightComponent>& Lamp,double Side,double Height,
                            float Lux,FColor Tint)
            {
                if(!Lamp)
                {
                    Lamp=NewObject<UPointLightComponent>(Portrait,NAME_None,RF_Transient);
                    Lamp->SetMobility(EComponentMobility::Movable);
                    Lamp->SetUseInverseSquaredFalloff(false);
                    Lamp->SetLightFalloffExponent(2);
                    Lamp->SetCastShadows(false);
                    Lamp->SetLightingChannels(false,true,false);
                    Lamp->SetSpecularScale(.27f);
                    Lamp->SetAttenuationRadius(355);
                    Lamp->RegisterComponent();
                }
                Lamp->SetWorldLocation(Focus+Facing.RotateAngleAxis(Side,FVector::UpVector)*141+
                                       FVector(0,0,Height));
                Lamp->SetIntensity(Lux);
                Lamp->SetLightColor(FLinearColor::FromSRGBColor(Tint));
                Lamp->SetVisibility(true);
            };
            const float Fabric=Detailed ? 1.f:.47f;
            Bounce(KeyLight,-11,50,Fabric*(bNightLine?56300:66300),
                   bNightLine?FColor(255,191,137):FColor(255,234,206));
            Bounce(RimLight,95,59,Fabric*(bNightLine?31100:32600),
                   bNightLine?FColor(127,172,255):FColor(203,226,255));
        }
        SetViewTargetWithBlend(Portrait,.31f,VTBlend_Cubic);
        break;
    }
    ReadLine();
}
