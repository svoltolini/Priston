#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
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
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    virtual void FlushPressedKeys() override;
    virtual EMouseCursor::Type GetMouseCursor() const override;
    bool Pointer(FVector2D& Screen) const;
    double MarkerAge() const { return GetWorld()->GetTimeSeconds()-MarkerTime; }
    FVector Marker() const { return MarkerPoint; }
    bool Steering() const { return bSteering; }
    double MusicNotice() const { return MusicNoticeUntil; }
    int Hall() const { return Room; }
    ATownGuide* Guide() const { return LocalGuide.Get(); }
    bool ReadingAloud() const;
    const FText& Line() const { return DialogueText; }
    bool InDialogue() const { return bTalking && LocalGuide.IsValid(); }
    const TArray<FVector>& Route() const { return Path; }
private:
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
    void Click();
    void ReleaseGround();
    void FollowPointer(float Dt);
    void GroundClick(const FVector& Target);
    void ClearRoute();
    bool FindRoute(const FVector& Target);
    TOptional<FVector2D> PressPixel;
    bool bGroundDown=false, bSteering=false;
    double GroundPressedAt=0;
    float RepathIn=0;
    FVector MarkerPoint{};
    double MarkerTime=-10;
    void OrbitKey(FVector2D Axis);
    void Look(const FInputActionValue& Value, FVector2D Axis);
    FVector2D OrbitDelta = FVector2D::ZeroVector;
    bool bOrbit = false;
    void SetOrbit(bool bActive) { bOrbit = bActive; }
    void Wheel(const FInputActionValue& Value);
    void Cancel();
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
private:
    FVector2D CanvasOrigin{};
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
