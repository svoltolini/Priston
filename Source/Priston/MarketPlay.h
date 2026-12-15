#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "PristonGraphics.h"
#include "Waylight.h"
#include "MarketPlay.generated.h"

class ATownGuide;
class UAudioComponent;
class UPointLightComponent;
class ACameraActor;
class UInputMappingContext;
struct FInputActionValue;

UCLASS()
class PRISTON_API AMarketMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AMarketMode();
};

UCLASS()
class PRISTON_API AMarketController : public APlayerController
{
    GENERATED_BODY()
public:
    AMarketController();
    virtual void SetupInputComponent() override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    virtual void FlushPressedKeys() override;
    virtual EMouseCursor::Type GetMouseCursor() const override;
    bool Pointer(FVector2D& Screen) const;
    bool DrawCursorOnCanvas() const { return bTour || !bNativeCursor; }
    double MarkerAge() const { return GetWorld()->GetTimeSeconds()-MarkerTime; }
    FVector Marker() const { return MarkerPoint; }
    bool Steering() const { return bSteering; }
    int32 GraphicsChoice() const { return Graphics; }
    bool BagOpen() const { return bBag; }
    bool PreviewingForge() const { return bForgePreview; }
    ETradeItem Selection() const { return ChosenItem; }
    bool Sprinting() const { return bSprint || IsInputKeyDown(EKeys::SpaceBar); }
    bool RoutesOpen() const { return bRoutes; }
    bool WideMap() const { return bWideMap; }
    bool GraphicsOpen() const { return bGraphicsOpen; }
    bool GraphicsSaved() const { return bGraphicsSaved; }
    double MusicNotice() const { return MusicNoticeUntil; }
    int Hall() const { return Room; }
    ATownGuide* Guide() const { return LocalGuide.Get(); }
    bool ReadingAloud() const;
    const FText& Line() const { return DialogueText; }
    bool InDialogue() const { return bTalking && LocalGuide.IsValid(); }
    int RouteIndex() const { return Waypoint; }
    const TArray<FVector>& Route() const { return Path; }
    bool ChoosingWaylight() const { return bPickingLight; }
    const FString& LessonNotice() const { return NoticeText; }
    const TArray<FVector>& LightTrail() const { return Sparks; }
    float TrailTime() const { return TrailLeft; }
private:
    bool PlanRoute(const FVector& Target,TArray<FVector>& Points) const;
    void UseWaylight(EWaylightAction Action);
    void CheckStreetView();
    void UpdateWaylight(float Dt);
    void ShowLessonNotice(const TCHAR* Message);
    bool bPickingLight=false;
    TArray<FVector> Sparks;
    FString NoticeText;
    float NoticeLeft=0, TrailLeft=0;
    double NextServiceClick=0;
    ETradeItem LastTrade=ETradeItem::Count;
    UPROPERTY() TObjectPtr<UInputMappingContext> Controls;
    TWeakObjectPtr<ATownGuide> LocalGuide;
    TArray<FVector> Path;
    int32 Waypoint = 0;
    bool bApproaching = false;
    bool bTalking = false;
    FVector2D CameraKeys = FVector2D::ZeroVector;
    FVector2D OrbitSpeed = FVector2D::ZeroVector;

    int Room=0;
    void Visit(int NextRoom);
    void CapturePointerInput(EInputEvent Event);
    void Click();
    void ToggleBag();
    void ToggleSprint();
    void ToggleMap();
    void ToggleRoutes();
    void PrimarySkill();
    bool bSprint=false, bRoutes=true, bWideMap=false;
    void QuickUse(ETradeItem Item);
    void Trade(ETradeAction Action,ETradeItem Item);
    bool bBag=false, bForgePreview=false;
    ETradeItem ChosenItem=ETradeItem::Life;
    void ReleaseGround();
    void FollowPointer(float Dt);
    void GroundClick(const FVector& Target);
    void ClearRoute();
    bool FindRoute(const FVector& Target);
    TOptional<FVector2D> PressPixel;
    TOptional<FHitResult> PressHit;
    bool bGroundDown=false, bSteering=false;
    double GroundPressedAt=0;
    bool bNativeCursor=false;
    float RepathIn=0, LostGround=0;
    FVector2D DragRemaining=FVector2D::ZeroVector;
    FVector MarkerPoint{};
    double MarkerTime=-10;
    void OrbitKey(FVector2D Axis);
    void Look(const FInputActionValue& Value, FVector2D Axis);
    FVector2D OrbitDelta = FVector2D::ZeroVector;
    bool bOrbit = false;
    void SetOrbit(bool bActive) { bOrbit = bActive; }
    void Wheel(const FInputActionValue& Value);
    void Cancel();
    void Back();
    void ToggleGraphics();
    int32 Graphics=PristonGraphics::Default;
    bool bGraphicsOpen=false, bGraphicsSaved=true;
    TOptional<Scalability::FQualityLevels> PreviousQuality;
    void ToggleMusic();
    void Speak();
    void ReadLine();
    FText DialogueText;
    bool bNightLine=false;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Speech;
    UPROPERTY(Transient) TObjectPtr<ACameraActor> Portrait;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> KeyLight;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> RimLight;
    double MusicNoticeUntil=0;
    bool bFramePortal=false;
    void PreviewLighting();
    void PreviewRain();
    void PreviewSeason();
    void GoTo(FVector Target, bool bMeet);
    void UpdateTravel(float Dt);
    void AdvanceTour(float Dt);
    bool bTour = false;
    bool bCapture = false;
    TOptional<FVector2D> TestCursor;
    int32 Stage = 0;
    int32 Visiting=1;
    int32 SteerFrames=0, SteerUpdates=0;
    int32 GraphicsFrames=0;
    FVector LastSteerAim{};
    int32 FishPhase=0, RoomPhase=0;
    int32 SeasonStage = INDEX_NONE;
    int32 LightingStage = INDEX_NONE;
    float FlameLow = MAX_flt, FlameHigh = 0;
    float GustLow = MAX_flt, GustHigh = 0;
    int32 TownView = INDEX_NONE;
    float Elapsed = 0;
    TArray<float> FrameTimes;
    double LastFrame = 0;
    FVector Origin = FVector::ZeroVector;
};

UCLASS()
class PRISTON_API AMarketHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    FVector2D LocalPixel(FVector2D Screen) const { return Screen-CanvasOrigin; }
    bool OverControl(FVector2D P) const;
    bool OverMap(FVector2D P) const { return MapRadius>0 && (P-MapCentre).SizeSquared()<FMath::Square(MapRadius); }
    bool OverSprint(FVector2D P) const { return SprintBounds.bIsValid && SprintBounds.IsInside(P); }
    bool OverClock(FVector2D P) const { return ClockBounds.bIsValid && ClockBounds.IsInside(P); }
    bool OverRibbon(FVector2D P) const { return RibbonBounds.bIsValid && RibbonBounds.IsInside(P); }
    FVector2D MinimapCentre() const { return MapCentre+CanvasOrigin; }
    FVector2D SprintCentre() const { return SprintBounds.GetCenter()+CanvasOrigin; }
    bool HasHudArt() const;
    bool OverGraphics(FVector2D P) const { return GraphicsButton.bIsValid && GraphicsButton.IsInside(P); }
    int32 ProfileAt(FVector2D P) const;
    FVector2D GraphicsCenter() const { return GraphicsButton.GetCenter()+CanvasOrigin; }
    FVector2D ProfileCenter(int32 Choice) const { return ProfileBounds[Choice].GetCenter()+CanvasOrigin; }
    bool OverClose(float X, float Y) const;
    ATownGuide* PersonAt(FVector2D Cursor) const;
    bool OverReplay(FVector2D Cursor) const { return ReplayBounds.bIsValid && ReplayBounds.IsInside(Cursor); }
    FVector2D ReplayCenter() const { return ReplayBounds.GetCenter(); }
    bool OverRoute(FVector2D Cursor) const { return RouteBounds.bIsValid && RouteBounds.IsInside(Cursor); }
    FVector2D RouteCenter() const { return RouteBounds.GetCenter(); }
    bool OverCollege(FVector2D Cursor) const { return CampusBounds.bIsValid && CampusBounds.IsInside(Cursor); }
    FVector2D CollegeCenter() const { return CampusBounds.GetCenter(); }
    bool OverBank(FVector2D Cursor) const { return BankBounds.bIsValid && BankBounds.IsInside(Cursor); }
    FVector2D BankCenter() const { return BankBounds.GetCenter(); }
    bool OverMill(FVector2D P) const { return MillBounds.bIsValid && MillBounds.IsInside(P); }
    FVector2D MillCenter() const { return MillBounds.GetCenter(); }
    bool OverPortal(FVector2D Cursor) const { return PortalBounds.bIsValid && PortalBounds.IsInside(Cursor); }
    FVector2D PortalCenter() const { return PortalBounds.GetCenter(); }
    bool OverHall(FVector2D Cursor) const { return HallBounds.bIsValid && HallBounds.IsInside(Cursor); }
    FVector2D HallCenter() const { return HallBounds.GetCenter(); }
    FVector RouteTarget() const { return Destination; }
    FVector2D CloseCenter() const { return (CloseMin+CloseMax)*.5; }
    struct FTradeButton { ETradeAction Action; ETradeItem Item; FBox2D Bounds; };
    const FTradeButton* TradeAt(FVector2D Cursor) const;
    TOptional<FVector2D> TradeButton(ETradeAction Action,ETradeItem Item=ETradeItem::Count) const;
    EWaylightAction LessonAt(FVector2D Cursor) const;
    TOptional<FVector2D> LessonButton(EWaylightAction Action) const;
private:
    friend struct FTradeCanvas;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Metalwork;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Chart;
    UPROPERTY(Transient) TObjectPtr<class UTextureRenderTarget2D> Likeness;
    TWeakObjectPtr<APawn> PaintedPawn;
    int PortraitWarmup=0;
    FVector2D MapCentre{};
    float MapRadius=0;
    FBox2D SprintBounds=FBox2D(ForceInit), ClockBounds=FBox2D(ForceInit), RibbonBounds=FBox2D(ForceInit);
    void Stamp(float X,float Y,float Width,float Height,float U,float V,float UW,float VH,FLinearColor Tint=FLinearColor::White);
    void Disc(UTexture* Picture,FVector2D Centre,float Radius,FVector2D UV,float Extent);
    void PaintPortrait(APawn* Traveller);
    void DrawMap(const AMarketController& Player,FVector2D Cursor,float S);
    void DrawRibbon(const AMarketController& Player,FVector2D Cursor,float S);
    void LoadIcons();
    TArray<FTradeButton> TradeButtons;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UTexture2D>> TradeIcons;
    void DrawTrade(const AMarketController& Controller,FVector2D Cursor,float S,bool ShowRoutes);
    struct FLessonButton { EWaylightAction Action; FBox2D Bounds; };
    TArray<FLessonButton> LessonButtons;
    void DrawLesson(const AMarketController& Controller,FVector2D Cursor,float S,float PanelTop);
    void DrawTrail(const AMarketController& Controller,float S);
    FVector2D CanvasOrigin{};
    FBox2D GraphicsButton=FBox2D(ForceInit);
    FBox2D ProfileBounds[PristonGraphics::Count];
    void DrawPointer(FVector2D Tip, float Scale, bool Highlight, bool Pressed);
    void DrawDestination(const AMarketController& Controller,float Scale);
    FBox2D MillBounds = FBox2D(ForceInit);
    FBox2D PortalBounds = FBox2D(ForceInit);
    FBox2D HallBounds = FBox2D(ForceInit);
    FBox2D CampusBounds = FBox2D(ForceInit);
    FBox2D BankBounds = FBox2D(ForceInit);
    FBox2D RouteBounds = FBox2D(ForceInit);
    FVector Destination = FVector::ZeroVector;
    struct FNameTag { TWeakObjectPtr<ATownGuide> Owner; FBox2D Rect; };
    TArray<FNameTag> NameTags;
    FBox2D ReplayBounds=FBox2D(ForceInit);
    FVector2D CloseMin = FVector2D::ZeroVector;
    FVector2D CloseMax = FVector2D::ZeroVector;
};
