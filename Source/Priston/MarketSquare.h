#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PristonTwilight.h"
#include "MarketSquare.generated.h"

namespace MarketArt { struct FFacets; }
class UProceduralMeshComponent;
class UPristonCalendar;
class USoundWaveProcedural;
class UPointLightComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UMaterialInstanceDynamic;
class UPostProcessComponent;
class UExponentialHeightFogComponent;

// Each group shares one material instance, regardless of the number of panes.
enum class EMarketGlow : uint8 { Supper, Evening, Late, Lantern, Fountain, Fire, Hearth, Interior, Count };

struct FMarketLight
{
    FVector Location;
    FLinearColor Color;
    float Reach;
    float Brightness;
    EMarketGlow Group;
    TWeakObjectPtr<UPointLightComponent> Component = nullptr;
};

// The placed Blueprint holds the palette and seed. Transient meshes are rebuilt locally.
UCLASS()
class PRISTON_API AMarketSquare : public AActor
{
    GENERATED_BODY()
public:
    AMarketSquare();
    bool IsVale() const { return bVale; }
    virtual void BeginPlay() override;
#if !UE_BUILD_SHIPPING
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void StartMixProof();
    void CheckMix();
    int32 ProofFrame() const;
    TSharedPtr<class FPristonMixProof, ESPMode::ThreadSafe> MixProof;
#endif
    virtual void Tick(float Dt) override;
#if WITH_EDITOR
    virtual bool ShouldTickIfViewportsOnly() const override { return true; }
#endif
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Town")
    int32 Seed = 1837;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Town")
    FLinearColor Water;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Town")
    FLinearColor Timber;
    UPROPERTY(EditDefaultsOnly, Category="Town")
    TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY(EditDefaultsOnly, Category="Town")
    TObjectPtr<UStaticMesh> SunGate;
    UPROPERTY(EditDefaultsOnly, Category="Town")
    TObjectPtr<UStaticMesh> Cathedral;
    UPROPERTY(EditDefaultsOnly, Category="Town|Crafts")
    TObjectPtr<UStaticMesh> Guildhall;
    UPROPERTY(EditDefaultsOnly, Category="Town|Crafts")
    TObjectPtr<UStaticMesh> Weaver;
    UPROPERTY(EditDefaultsOnly, Category="Town|Crafts")
    TObjectPtr<UStaticMesh> Malthouse;
    UPROPERTY(EditDefaultsOnly, Category="Town|Crafts")
    TObjectPtr<UStaticMesh> CountingHouse;
    UPROPERTY(EditDefaultsOnly, Category="Town|Crafts")
    TObjectPtr<UStaticMesh> Dyers;
    UPROPERTY(EditDefaultsOnly, Category="Town|Crafts")
    TObjectPtr<UStaticMesh> KilnRoof;
    UPROPERTY(EditDefaultsOnly, Category="Town|Crafts")
    TObjectPtr<UStaticMesh> SunBell;
    UPROPERTY(EditDefaultsOnly, Category="Town|Crafts")
    TObjectPtr<UStaticMesh> FishingSkiff;
    UPROPERTY(EditDefaultsOnly, Category="Town|Crafts")
    TObjectPtr<UMaterialInterface> CraftPaint;
    UPROPERTY(EditDefaultsOnly, Category="Town|Crafts")
    TObjectPtr<UMaterialInterface> LeafPaint;
    UPROPERTY(EditDefaultsOnly, Category="Town|Weather")
    TObjectPtr<UMaterialInterface> RiverPaint;
    UPROPERTY(EditDefaultsOnly, Category="Town|Portal")
    TObjectPtr<UMaterialInterface> PortalPaint;
    UPROPERTY(EditDefaultsOnly, Category="Town|Weather")
    TObjectPtr<UMaterialInterface> SprayPaint;
    UPROPERTY(EditDefaultsOnly, Category="Town|Weather")
    TObjectPtr<UMaterialInterface> Cobbles;
    UPROPERTY(EditDefaultsOnly, Category="Town|Weather")
    TObjectPtr<UMaterialInterface> SkyPaint;
    UPROPERTY(EditDefaultsOnly, Category="Town|Weather")
    TObjectPtr<UMaterialInterface> RainPaint;
    UPROPERTY(EditAnywhere, Category="Town|Weather")
    bool bAutomaticShowers = true;
    UPROPERTY(EditDefaultsOnly, Category="Town|Weather")
    TObjectPtr<UMaterialInterface> SnowPaint;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Town|Weather", meta=(ClampMin="0",ClampMax="1"))
    float RainVolume = .54f;
    UPROPERTY(Transient, DuplicateTransient)
    TObjectPtr<UProceduralMeshComponent> ShopRoof;
    static FVector PotteryOrigin() { return FVector(300,2470,0); }
    bool InsidePottery(FVector WorldPoint) const
    {
        const FVector P = GetActorTransform().InverseTransformPosition(WorldPoint)-PotteryOrigin();
        return FMath::Abs(P.X)<476 && P.Y>-642 && P.Y<348;
    }
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Town", meta=(ClampMin="0",ClampMax="1"))
    float AmbienceVolume = .38f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Town|Sound", meta=(ClampMin="0",ClampMax="1"))
    float MusicVolume = .48f;
    bool MusicEnabled() const { return bMusicEnabled; }
    void ToggleMusic() { bMusicEnabled=!bMusicEnabled; }
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Town|Lighting", meta=(ClampMin="0",ClampMax="24"))
    float StartingHour = 15.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Town|Lighting", meta=(ClampMin="0.5"))
    float CycleMinutes = 60.f;

    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> MillWheel;
    void AddInlay(UMaterialInstanceDynamic* Material) { Inlays.Add(Material); }
    float SealProgress() const { return SealTime; }
    void AddHall(UProceduralMeshComponent* Hall,UPointLightComponent* HearthLight);
    void SetRoom(int Room);
    void BuildDoors(bool bPlay);
    float GatePosition() const { return DoorTravel; }
    void AddDial(FTransform Origin);
    int32 ActiveFlues() const { return Chimneys.Num(); }
    const FPristonTwilight& NightLevels() const { return TwilightLights; }
    float RainAmount() const { return Rain; }
    float WindStrength() const { return Wind; }
    float Wetness() const { return Wet; }
    bool WeatherReady() const;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UMaterialInstanceDynamic> Needles;
    UMaterialInstanceDynamic* ClimateMaterial(UMaterialInterface* Parent);
    double Hour() const { return LocalHour; }

#if !UE_BUILD_SHIPPING
    double StreamSeconds() const;
    void WatchTrout();
    float TroutTime() const { return LeapTime; }
    double FilmClock() const { return WeatherTime; }
#endif
private:
    friend struct FContactEffects;
    TSharedPtr<struct FContactEffects> Contacts;
    bool bVale=false;
    void UpdatePortal(float Dt);
    float SealTime=0;
    UPROPERTY(Transient, DuplicateTransient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Inlays;
    void UpdateFish(float Dt);
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> Trout;
    FRandomStream FishSeed{827};
    FVector LeapCentre{}, LeapDirection{};
    float LeapTime=-1.f, WaitForFish=4.f;
    void Assemble(bool bPlay);
    void StartAmbience();
    void CaptureDaylight();
    void StartLighting();
    void AdvanceWeather(float Dt);
    void MixAmbience();
    void UpdateJets();
    void UpdateBunting();
    void UpdateDoors(float Dt);
    UPROPERTY(Transient, DuplicateTransient) TArray<TObjectPtr<UProceduralMeshComponent>> Doors;
    float DoorTravel=0.f;
    int32 Swing=1;
    bool bOpening=false;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> Bunting;
    void BuildWeather(MarketArt::FFacets& Waterways, MarketArt::FFacets& Drifts, bool bPlay);
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> Snowbanks;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> Jets;
    float Rain=0, Wet=0, Wind=0, JetInterval=0, WeatherTime=0;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UPristonCalendar> Calendar;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> Flurries;
    TArray<FTransform> Dials;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> Hands;
    void UpdateDials();
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> Smoke;
    TArray<FVector> Chimneys;
    void UpdateSmoke();
    UPROPERTY(Transient, DuplicateTransient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Climate;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> Showers;
    uint32 SoundHead=0;
    float LastDoor=0;
    int DoorDirection=0,LastPaddle=-1;
    bool LowHealth=false,OutsideBell=false,SealRinging=false,Exhausted=false;
    bool bMusicEnabled=true;
    int LastChime=INDEX_NONE;
    float ChimeTime=-45;
    UPROPERTY(Transient, DuplicateTransient) TArray<TObjectPtr<UProceduralMeshComponent>> Halls;
    TArray<TWeakObjectPtr<class UMeshComponent>> StreetParts;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> StreetSections;
    TWeakObjectPtr<UPointLightComponent> TaproomLight;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> InnFlames;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UMaterialInstanceDynamic> Firelight;
    int ActiveRoom=0;
    FPristonTwilight TwilightLights;
    void AdvanceLighting(float Dt);
    void UpdateFires(float Strength);
    double LocalHour = 0;
    float FireTime = 0, FireInterval = 0;
    TWeakObjectPtr<UDirectionalLightComponent> Sun, Moon;
    TWeakObjectPtr<USkyLightComponent> Sky;
    TWeakObjectPtr<UPostProcessComponent> Bloom;
    TWeakObjectPtr<UExponentialHeightFogComponent> Haze;
    TArray<FMarketLight> Lights;
    UPROPERTY(Transient, DuplicateTransient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Glow;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> Flames;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> Bonfire;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> Ripples;
};
