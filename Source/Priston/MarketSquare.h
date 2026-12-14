#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MarketSquare.generated.h"

class UProceduralMeshComponent;
class USoundWaveProcedural;
class UPointLightComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UMaterialInstanceDynamic;
class UPostProcessComponent;
class UExponentialHeightFogComponent;

// Each group shares one material instance, regardless of the number of panes.
enum class EMarketGlow : uint8 { Supper, Evening, Late, Lantern, Fountain, Fire, Interior, Count };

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
    virtual void BeginPlay() override;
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
    TObjectPtr<UStaticMesh> KilnRoof;
    UPROPERTY(EditDefaultsOnly, Category="Town|Crafts")
    TObjectPtr<UMaterialInterface> CraftPaint;
    UPROPERTY(EditDefaultsOnly, Category="Town|Crafts")
    TObjectPtr<UMaterialInterface> LeafPaint;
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
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Town|Lighting", meta=(ClampMin="0",ClampMax="24"))
    float StartingHour = 15.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Town|Lighting", meta=(ClampMin="0.5"))
    float CycleMinutes = 24.f;

    void PreviewNextLight();
    double Hour() const { return LocalHour; }

private:
    void Assemble(bool bPlay);
    void StartAmbience();
    void StartLighting();
    void AdvanceLighting(float Dt);
    void UpdateFires(float Strength);
    double LocalHour = 0;
    double PreviewStart = 0, PreviewSpan = 0;
    float PreviewElapsed = 0;
    float FireTime = 0, FireInterval = 0;
    TWeakObjectPtr<UDirectionalLightComponent> Sun, Moon;
    TWeakObjectPtr<USkyLightComponent> Sky;
    TWeakObjectPtr<UPostProcessComponent> Bloom;
    TWeakObjectPtr<UExponentialHeightFogComponent> Haze;
    TArray<FMarketLight> Lights;
    UPROPERTY(Transient, DuplicateTransient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Glow;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> Flames;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<USoundWaveProcedural> Air;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> Ripples;
    TArray<int16> Samples;
};
