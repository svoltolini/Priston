#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "TownFigure.generated.h"

// All work is layered over the current idle pose, leaving optional
// vendor meshes, skeletons and animation sequences unmodified.
UCLASS()
class PRISTON_API UResidentMesh : public USkeletalMeshComponent
{
    GENERATED_BODY()
public:
    virtual void FinalizeBoneTransform() override;
    int32 Trade=0;
    float Weight=0, Beat=0;
    int32 Poses=0;
};

class UCameraComponent;
class UProceduralMeshComponent;
// Pull in immediately at a wall. Return to the orbit gradually when clear.
UCLASS()
class PRISTON_API UPristonBoom : public USpringArmComponent
{
    GENERATED_BODY()
public:
    virtual FVector BlendLocations(const FVector& Desired,const FVector& Hit,bool bBlocked,float Dt) override;
    float Obstruction=0;
};

UCLASS(Abstract)
class PRISTON_API ATownFigure : public ACharacter
{
    GENERATED_BODY()
public:
    ATownFigure(const FObjectInitializer& Initializer=FObjectInitializer::Get());
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditDefaultsOnly, Category="Look")
    TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look")
    FLinearColor Cloth;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look")
    FLinearColor Trim;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look")
    FLinearColor Hair;

protected:
    bool bGuide = false;
    float Work=0, Beat=0;
    int32 Trade=0;
private:
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Torso;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Limbs;
    float Phase = 0;
    float Stride = 0;
};

UCLASS()
class PRISTON_API ATraveler : public ATownFigure
{
    GENERATED_BODY()
public:
    ATraveler();
    virtual void Tick(float DeltaSeconds) override;
    void Orbit(float DeltaYaw, float DeltaPitch);
    void Zoom(float Steps);
    void SetHallView(bool Inside);
    float Heading() const;
    float Tilt() const;
    float Distance() const;
    float ActualZoom() const { return Boom->TargetArmLength; }
    void SetRunning(bool bRunning);
private:
    bool bIndoors=false;
    FRotator StreetView{};
    float StreetDistance=0;
    float ZoomTarget=2180;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPristonBoom> Boom;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> View;
};

UCLASS()
class PRISTON_API ATownGuide : public ATownFigure
{
    GENERATED_BODY()
public:
    ATownGuide(const FObjectInitializer& Initializer=FObjectInitializer::Get());
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    int32 ResidentIndex=0;
    bool HasOutfit() const;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conversation")
    FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conversation", meta=(MultiLine=true))
    FText Greeting;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conversation", meta=(ClampMin="110",ClampMax="300"))
    float TalkRadius = 185;
    bool CanTalkTo(const APawn* Visitor) const;
private:
    void PrepareWork();
    void WorkAtPost(float Dt,double Range);
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Handwork;
    double HomeYaw=0;
};
