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
#include "Engine/GameViewportClient.h"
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
    // Let the OS composite the pointer independently of the Metal frame.
    // The 32 point needle has two points of transparent padding at the tip.
    if(auto* Viewport=GetWorld()->GetGameViewport())
    {
        const FVector2D Hotspot(2./31.,2./31.);
        bNativeCursor=Viewport->SetHardwareCursor(EMouseCursor::Default,TEXT("Cursors/Needle"),Hotspot)
            && Viewport->SetHardwareCursor(EMouseCursor::Hand,TEXT("Cursors/Amber"),Hotspot);
        UE_LOG(LogTemp,Display,TEXT("Priston compass cursor native=%d"),int(bNativeCursor));
    }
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
        FParse::Param(FCommandLine::Get(),TEXT("CourtViews")) ||
        FParse::Param(FCommandLine::Get(),TEXT("RiverViews")) ||
        FParse::Param(FCommandLine::Get(),TEXT("LaneViews")) ||
        FParse::Param(FCommandLine::Get(),TEXT("AlpineViews")) ||
        FParse::Param(FCommandLine::Get(),TEXT("DetailViews")) ||
        FParse::Param(FCommandLine::Get(),TEXT("CollegeViews")) ||
        FParse::Param(FCommandLine::Get(),TEXT("CivicViews")) ||
        FParse::Param(FCommandLine::Get(),TEXT("GateViews")))) TownView = 0;
#endif
    if(GetWorld()->WorldType==EWorldType::PIE) PreviousQuality=Scalability::GetQualityLevels();
    if(!bTour) Graphics=PristonGraphics::Load(false);
    else
    {
        FString Preset;
        FParse::Value(FCommandLine::Get(),TEXT("GraphicsPreset="),Preset);
        Graphics=PristonGraphics::Index(Preset);
    }
    PristonGraphics::Apply(Graphics);
}

void AMarketController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if(PreviousQuality.IsSet()) Scalability::SetQualityLevels(PreviousQuality.GetValue());
    Super::EndPlay(EndPlayReason);
}

bool AMarketController::InputKey(const FInputKeyEventArgs& Params)
{
    // Only the optional benchmark owns its input stream. Normal play always uses the viewport.
    if (bTour && Params.Key != EKeys::Escape) return true;
    if(Params.Key==EKeys::LeftMouseButton) CapturePointerInput(Params.Event);
    return Super::InputKey(Params);
}

void AMarketController::CapturePointerInput(EInputEvent Event)
{
    // Don't steer for an extra frame while waiting for Completed.
    if(Event==IE_Released && bSteering) ReleaseGround();
    if(Event!=IE_Pressed && Event!=IE_DoubleClick) return;
    // The camera can orbit between the press and Enhanced Input dispatch.
    // Preserve the original pick (including a miss) for this click only.
    PressHit.Reset();
    PressPixel.Reset();
    FVector2D Pixel;
    if(!Pointer(Pixel)) return;
    PressPixel=Pixel;
    if(!InDialogue() && !bGraphicsOpen && !bBag)
    {
        FHitResult Hit;
        GetHitResultAtScreenPosition(Pixel,ECC_Visibility,false,Hit);
        PressHit=Hit;
    }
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
    for(auto Key:{EKeys::I,EKeys::V})
        Input->BindAction(Map(Key),ETriggerEvent::Started,this,&AMarketController::ToggleBag);
    Input->BindAction(Map(EKeys::One),ETriggerEvent::Started,this,&AMarketController::QuickUse,ETradeItem::Life);
    Input->BindAction(Map(EKeys::Two),ETriggerEvent::Started,this,&AMarketController::QuickUse,ETradeItem::Mana);
    Input->BindAction(Map(EKeys::Three),ETriggerEvent::Started,this,&AMarketController::QuickUse,ETradeItem::Endurance);
    Input->BindAction(Map(EKeys::Q),ETriggerEvent::Started,this,&AMarketController::PrimarySkill);
    Input->BindAction(Map(EKeys::E),ETriggerEvent::Started,this,&AMarketController::ToggleSprint);
    Input->BindAction(Map(EKeys::Tab),ETriggerEvent::Started,this,&AMarketController::ToggleMap);
    Input->BindAction(Map(EKeys::L),ETriggerEvent::Started,this,&AMarketController::ToggleRoutes);
    auto* Select=Map(EKeys::LeftMouseButton);
    Input->BindAction(Select,ETriggerEvent::Started,this,&AMarketController::Click);
    Input->BindAction(Select,ETriggerEvent::Completed,this,&AMarketController::ReleaseGround);
    Input->BindAction(Select,ETriggerEvent::Canceled,this,&AMarketController::ReleaseGround);
    Input->BindAction(Map(EKeys::M),ETriggerEvent::Started,this,&AMarketController::ToggleMusic);
    Input->BindAction(Map(EKeys::G),ETriggerEvent::Started,this,&AMarketController::ToggleGraphics);
    Input->BindAction(Map(EKeys::Escape), ETriggerEvent::Started, this, &AMarketController::Back);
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

void AMarketController::ClearRoute()
{
    Path.Reset();
    Waypoint=0;
    bApproaching=bFramePortal=false;
}

void AMarketController::Back()
{
    if(bForgePreview) Trade(ETradeAction::CancelForge,ETradeItem::Count);
    else if(bBag) ToggleBag();
    else if(bGraphicsOpen) bGraphicsOpen=false;
    else if(bPickingLight) bPickingLight=false;
    else Cancel();
}

void AMarketController::ToggleGraphics()
{
    if(InDialogue()) return;
    if(!bGraphicsOpen) Cancel();
    bGraphicsOpen=!bGraphicsOpen;
}

void AMarketController::Cancel()
{
    bBag=false;
    bForgePreview=false;
    bPickingLight=false;
    NoticeText.Reset();
    ReleaseGround();
    MarkerTime=-10;
    if(IsValid(Speech)) Speech->FadeOut(.09f,0.f);
    Speech=nullptr;
    if(bTalking && Portrait && GetPawn())
    {
        CheckStreetView();
        HiddenActors.Remove(GetPawn());
        if(KeyLight) KeyLight->SetVisibility(false);
        if(RimLight) RimLight->SetVisibility(false);
        SetViewTargetWithBlend(GetPawn(),.23f,VTBlend_Cubic);
    }
    ClearRoute();
    bTalking=false;
}

void AMarketController::Visit(int NextRoom)
{
    auto* Player=Cast<ATraveler>(GetPawn());
    TActorIterator<AMarketSquare> Town(GetWorld());
    if(!Player || !Town || (!NextRoom && !Room)) return;
    if(NextRoom && (Room || NextRoom!=MarketPlaces::Nearby(Player->GetActorLocation()))) return;
    const FVector Landing=NextRoom ? MarketPlaces::Entry(NextRoom) : MarketPlaces::Threshold(Room);
    Cancel();
    DragRemaining=OrbitSpeed=FVector2D::ZeroVector;
    Player->GetCharacterMovement()->StopMovementImmediately();
    Player->SetActorLocation(Landing+FVector(0,0,100),false,nullptr,ETeleportType::TeleportPhysics);
    Player->SetHallView(NextRoom!=0);
    Room=NextRoom;
    Sparks.Reset();
    Town->SetRoom(Room);
}

EMouseCursor::Type AMarketController::GetMouseCursor() const
{
    const auto* UI=Cast<AMarketHUD>(GetHUD());
    if(!UI || !UI->bShowHUD) return Super::GetMouseCursor();
    if(!bNativeCursor) return EMouseCursor::None;
    FVector2D Pixel;
    if(!Pointer(Pixel)) return EMouseCursor::Default;
    const FVector2D P=UI->LocalPixel(Pixel);
    const bool Hover=InDialogue() ? UI->OverReplay(P) || UI->OverClose(P.X,P.Y) ||
        UI->LessonAt(P)!=EWaylightAction::None || UI->TradeAt(P) : UI->OverControl(P);
    return Hover ? EMouseCursor::Hand : EMouseCursor::Default;
}

bool AMarketController::Pointer(FVector2D& Screen) const
{
    if(bTour)
    {
        if(!TestCursor.IsSet()) return false;
        Screen=TestCursor.GetValue();
        return true;
    }
    float X,Y;
    int32 Width,Height;
    GetViewportSize(Width,Height);
    // FSceneViewport already maps Slate points to physical viewport pixels.
    if(!GetMousePosition(X,Y) || X<0 || Y<0 || X>=Width || Y>=Height) return false;
    Screen=FVector2D(X,Y);
    return true;
}

void AMarketController::FlushPressedKeys()
{
    PressHit.Reset();
    PressPixel.Reset();
    ReleaseGround();
    DragRemaining=OrbitDelta=FVector2D::ZeroVector;
    Super::FlushPressedKeys();
}

void AMarketController::PrimarySkill()
{
    if(InDialogue() || bBag || bGraphicsOpen || !GetPawn()) return;
    if(Room) { ShowLessonNotice(TEXT("Step outside to use Waylight.")); return; }
    const auto* Bag=GetGameInstance()->GetSubsystem<UWaylightSession>();
    UseWaylight(Bag->Learned()?EWaylightAction::Choose:EWaylightAction::FindTeacher);
}

void AMarketController::ToggleSprint()
{
    if(!InDialogue() && !bBag && !bGraphicsOpen) bSprint=!bSprint;
}

void AMarketController::ToggleMap()
{
    if(!InDialogue() && !bBag && !bGraphicsOpen && !Room) bWideMap=!bWideMap;
}

void AMarketController::ToggleRoutes()
{
    if(!InDialogue() && !bBag && !bGraphicsOpen) bRoutes=!bRoutes;
}

void AMarketController::Click()
{
    FVector2D Screen;
    if(PressPixel.IsSet()) Screen=PressPixel.GetValue();
    else if(!Pointer(Screen)) return;
    PressPixel.Reset();
    const TOptional<FHitResult> Selection=MoveTemp(PressHit);
    PressHit.Reset();
    if(!GetPawn()) return;
    const auto* UI=Cast<AMarketHUD>(GetHUD());
    const FVector2D Cursor=UI ? UI->LocalPixel(Screen):Screen;
    if(bGraphicsOpen)
    {
        const int32 Choice=UI ? UI->ProfileAt(Cursor) : INDEX_NONE;
        if(Choice==INDEX_NONE) bGraphicsOpen=false;
        else
        {
            Graphics=Choice;
            PristonGraphics::Apply(Graphics);
            bGraphicsSaved=PristonGraphics::Save(Graphics,bTour);
        }
        return;
    }
    if(UI)
        if(const auto* Button=UI->TradeAt(Cursor))
        {
            Trade(Button->Action,Button->Item);
            return;
        }
    if(bBag) return;
    if(UI && UI->LessonAt(Cursor)!=EWaylightAction::None)
    {
        UseWaylight(UI->LessonAt(Cursor));
        return;
    }
    if (InDialogue())
    {
        if(UI && UI->OverClose(Cursor.X,Cursor.Y)) Cancel();
        else if(UI && UI->OverReplay(Cursor)) ReadLine();
        return;
    }
    if(UI && UI->OverMap(Cursor)) { ToggleMap(); return; }
    if(UI && UI->OverClock(Cursor)) { ToggleRoutes(); return; }
    if(UI && UI->OverSprint(Cursor)) { ToggleSprint(); return; }
    if(UI && UI->OverGraphics(Cursor))
    {
        ToggleGraphics();
        return;
    }
    if(UI && UI->OverRibbon(Cursor)) return;
    if(UI && !Room && UI->OverMill(Cursor))
    {
        GoTo(MarketRoutes::Mill,false);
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
    if(Selection.IsSet())
    {
        Hit=Selection.GetValue();
        if(!Hit.bBlockingHit) return;
    }
    else if(!GetHitResultAtScreenPosition(Screen,ECC_Visibility,false,Hit)) return;
    if(Room)
    {
        if(Hit.ImpactNormal.Z>.65) GroundClick(Hit.ImpactPoint);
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
        GroundClick(Hit.ImpactPoint);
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
    if(FindRoute(Target)) bApproaching=bMeet;
}

bool AMarketController::FindRoute(const FVector& Target)
{
    if(!PlanRoute(Target,Path)) return false;
    Waypoint=1;
    return true;
}

bool AMarketController::PlanRoute(const FVector& Target,TArray<FVector>& Points) const
{
    APawn* Player=GetPawn();
    if(!Player) return false;
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    FNavLocation Destination;
    if (!Nav || !Nav->ProjectPointToNavigation(Target,Destination,FVector(95,95,200))) return false;
    const FVector Start = Player->GetNavAgentLocation();
    UNavigationPath* Result = Nav->FindPathToLocationSynchronously(GetWorld(),Start,Destination.Location,Player);
    if (!Result || !Result->IsValid() || Result->IsPartial() || Result->PathPoints.Num()<2) return false;
    Points = Result->PathPoints;
    return true;
}

void AMarketController::GroundClick(const FVector& Target)
{
    GoTo(Target,false);
    bGroundDown=true;
    GroundPressedAt=GetWorld()->GetTimeSeconds();
    LostGround=RepathIn=0;
    if(Path.Num())
    {
        MarkerPoint=Path.Last();
        MarkerTime=GetWorld()->GetTimeSeconds();
    }
}

void AMarketController::ReleaseGround()
{
    // Let CharacterMovement brake over the last few centimetres.
    if(bSteering) ClearRoute();
    bSteering=bGroundDown=false;
}

void AMarketController::FollowPointer(float Dt)
{
    if(!bGroundDown || bTalking) return;
    if(!IsInputKeyDown(EKeys::LeftMouseButton)) { ReleaseGround(); return; }
    // The frame that precedes a click can be long, especially during
    // loading or a screenshot. Only count time since the press.
    if(GetWorld()->GetTimeSeconds()-GroundPressedAt<.22) return;
    bSteering=true;
    // A held press steers only. Never dispatch another click, start a
    // conversation, or enter a building as the cursor travels over it.
    FVector2D Screen;
    const auto* UI=Cast<AMarketHUD>(GetHUD());
    if(!Pointer(Screen) || (UI && UI->OverControl(UI->LocalPixel(Screen))))
    {
        ClearRoute();
        RepathIn=0;
        return;
    }
    RepathIn=FMath::Max(0.f,RepathIn-Dt);
    FHitResult Hit;
    if(!GetHitResultAtScreenPosition(Screen,ECC_Visibility,false,Hit) ||
        Hit.ImpactNormal.Z<.65 || Cast<ATownGuide>(Hit.GetActor()))
    {
        // One frame on a lamp or stair riser shouldn't break a stride.
        LostGround+=Dt;
        if(LostGround>.06f) ClearRoute();
        return;
    }
    LostGround=0;
    const FVector Start=GetPawn()->GetNavAgentLocation();
    if(FVector::DistSquared2D(Hit.ImpactPoint,Start)<FMath::Square(40.))
    {
        ClearRoute();
        return;
    }

    // Update a clear line across walkable ground every frame. Reserve full
    // path searches for actual obstructions, including the canal and fountain.
    auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    FNavLocation End;
    FVector Block;
    if(Nav && Nav->ProjectPointToNavigation(Hit.ImpactPoint,End,FVector(48,48,110)) &&
        !UNavigationSystemV1::NavigationRaycast(this,Start,End.Location,Block,{},this))
    {
        Path.Reset(2);
        Path.Add(Start);
        Path.Add(End.Location);
        Waypoint=1;
        RepathIn=0;
        return;
    }
    if(RepathIn>0 || (!Path.IsEmpty() && FVector::DistSquared2D(Hit.ImpactPoint,Path.Last())<FMath::Square(12.))) return;
    RepathIn=.05f;
    if(!FindRoute(Hit.ImpactPoint)) ClearRoute();
}

void AMarketController::UpdateTravel(float Dt)
{
    auto* Player = Cast<ATraveler>(GetPawn());
    if (!Player) return;
    const bool Run=!(IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift));
    Player->SetRunning(Run);
    Player->GetCharacterMovement()->MaxWalkSpeed*=GetGameInstance()->GetSubsystem<UWaylightSession>()->UpdatePace(
        Dt,Run && Sprinting(),Player->GetVelocity().SizeSquared2D()>25);
    if(bSprint && !GetGameInstance()->GetSubsystem<UWaylightSession>()->Stamina()) bSprint=false;
    if(bBag) return;
    if(bTalking && (!Guide() || !Guide()->CanTalkTo(Player))) Cancel();
    if(bTalking) return;
    // Camera input is independent of navigation, including approaches to an NPC.
    const FVector2D TargetSpeed(CameraKeys.Y*95.,-CameraKeys.X*41.);
    OrbitSpeed += (TargetSpeed-OrbitSpeed)*(1.-FMath::Exp(-16.*Dt));
    if (OrbitSpeed.SizeSquared() < .01) OrbitSpeed = FVector2D::ZeroVector;
    // Consume the complete drag, including the tail after button-up.
    if(bOrbit) DragRemaining+=OrbitDelta*FVector2D(.32,.20);
    const FVector2D Drag=DragRemaining*(1.-FMath::Exp(-42.*Dt));
    DragRemaining-=Drag;
    const FVector2D Turn=OrbitSpeed*Dt+Drag;
    if (!Turn.IsNearlyZero()) Player->Orbit(Turn.X,Turn.Y);
    FollowPointer(Dt);
    // Ease over the compass on a HUD trip until the first manual orbit.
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
    if (Path.Num()) ClearRoute();
}

void AMarketController::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (!IsLocalController()) return;
    if (bTour) AdvanceTour(Dt);
    UpdateTravel(Dt);
    UpdateWaylight(Dt);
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
        Portrait->GetCameraComponent()->SetConstraintAspectRatio(false);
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
            Bounce(KeyLight,-11,50,Fabric*(bNightLine?68700:71900),
                   bNightLine?FColor(255,191,137):FColor(255,234,206));
            Bounce(RimLight,95,59,Fabric*(bNightLine?38500:42800),
                   bNightLine?FColor(127,172,255):FColor(203,226,255));
        }
        SetViewTargetWithBlend(Portrait,.31f,VTBlend_Cubic);
        break;
    }
    ReadLine();
}
