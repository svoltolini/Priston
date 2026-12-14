#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MarketSquare.generated.h"

class UProceduralMeshComponent;
class USoundWaveProcedural;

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
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Town", meta=(ClampMin="0",ClampMax="1"))
    float AmbienceVolume = .38f;

private:
    void Assemble(bool bPlay);
    void StartAmbience();
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<USoundWaveProcedural> Air;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UProceduralMeshComponent> Ripples;
    TArray<int16> Samples;
};
