#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PristonClimate.generated.h"

class UMaterialInstanceDynamic;

UENUM(BlueprintType)
enum class EPristonSeason : uint8 { Spring, Summer, Autumn, Winter };

// One serializable clock and forecast. It never holds a reference to a level,
// its lights or its actors. The forecast runs in game minutes.
UCLASS(BlueprintType)
class PRISTON_API UPristonCalendar : public USaveGame
{
    GENERATED_BODY()
public:
    void Start(float InitialHour, int32 Seed, EPristonSeason Season, bool bStorm);
    void Advance(float Dt, float CycleMinutes, bool bAutomatic);
    void NextLight();
    // Non-serialised count of real midnights. Previewing a season is not a day.
    int64 SunwellDay() const { return Midnights; }
    void NextSeason();
    void ToggleShower();
    UFUNCTION(BlueprintPure, Category="Climate")
    EPristonSeason Season() const { return EPristonSeason(Day/2); }
    UFUNCTION(BlueprintPure, Category="Climate")
    int32 DayOfSeason() const { return Day%2+1; }
    UFUNCTION(BlueprintPure, Category="Climate")
    float SolarAltitude() const;
    float FreshSnow() const;
    UFUNCTION(BlueprintPure, Category="Climate")
    float SolarArc() const { return 65.f+6.f*Weights.G-22.f*Weights.A-7.f*Weights.B; }
    UFUNCTION(BlueprintCallable, Category="Climate")
    void ApplyToMaterial(UMaterialInstanceDynamic* Material, bool bSky=false) const;
    UPROPERTY(BlueprintReadOnly, Category="Climate") double Hour = 15;
    UPROPERTY(BlueprintReadOnly, Category="Climate") float Rain = 0;
    UPROPERTY(BlueprintReadOnly, Category="Climate") float Snow = 0;
    UPROPERTY(BlueprintReadOnly, Category="Climate") float Cover = 0;
    UPROPERTY(BlueprintReadOnly, Category="Climate") float Wet = 0;
    UPROPERTY(BlueprintReadOnly, Category="Climate") float Cloud = 0;
    UPROPERTY(BlueprintReadOnly, Category="Climate") float Wind = .46f;
    // Spring, summer, autumn and winter. The four weights always sum to one.
    UPROPERTY(BlueprintReadOnly, Category="Climate") FLinearColor Weights = FLinearColor(1,0,0,0);
private:
    int64 Midnights=0;
    void Schedule(bool bStorm);
    void BeginSeason(bool bPreview);
    float Tilt() const { return .24f*Weights.G-.27f*Weights.A-.06f*Weights.B; }
    UPROPERTY() int32 Day = 0;
    UPROPERTY() FRandomStream Forecast;
    UPROPERTY() bool bPrecipitating = false;
    UPROPERTY() float Remaining = 0;
    UPROPERTY() float Strength = 0;
    UPROPERTY() float WindPhase = 0;
    UPROPERTY() FLinearColor Previous = FLinearColor(1,0,0,0);
    UPROPERTY() float Transition = 1;
    UPROPERTY() bool bQuickSeason = false;
    UPROPERTY() float PreviewLeft = 0;
    UPROPERTY() double PreviewHours = 0;
    UPROPERTY() bool bQuickWeather = false;
};

UCLASS()
class PRISTON_API UPristonClimate : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    UFUNCTION(BlueprintPure, Category="Climate")
    UPristonCalendar* GetCalendar() const { return Calendar; }
    void StartOnce(float Hour, float Minutes, bool bAutomatic);
private:
    void BeforeActors(UWorld* World, ELevelTick TickType, float Dt);
    void Save();
    UPROPERTY(Transient) TObjectPtr<UPristonCalendar> Calendar;
    bool bStarted = false, bShowers = true, bPersistent = false;
    float DayMinutes = 60, SinceSave = 0;
};
