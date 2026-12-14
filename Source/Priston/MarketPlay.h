#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "MarketPlay.generated.h"

class ATownGuide;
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
    ATownGuide* Guide() const { return LocalGuide.Get(); }
    bool InDialogue() const { return bTalking && LocalGuide.IsValid(); }
    const TArray<FVector>& Route() const { return Path; }
private:
    UPROPERTY() TObjectPtr<UInputMappingContext> Controls;
    TWeakObjectPtr<ATownGuide> LocalGuide;
    TArray<FVector> Path;
    int32 Waypoint = 0;
    bool bApproaching = false;
    bool bTalking = false;
    FVector2D Manual = FVector2D::ZeroVector;

    void Click();
    void Walk(FVector2D Axis);
    void Wheel(const FInputActionValue& Value);
    void Cancel();
    void GoTo(FVector Target, bool bMeet);
    void UpdateTravel();
    void AdvanceTour(float Dt);
    bool bTour = false;
    int32 Stage = 0;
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
    bool OverClose(float X, float Y) const;
private:
    FVector2D CloseMin = FVector2D::ZeroVector;
    FVector2D CloseMax = FVector2D::ZeroVector;
};
