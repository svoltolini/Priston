#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "SunwellCast.h"
#include "ResidentDay.h"
#include "TownFigure.generated.h"

// All work is layered over the current idle pose, leaving optional
// vendor meshes, skeletons and animation sequences unmodified.
UCLASS()
class PRISTON_API UResidentMesh : public USkeletalMeshComponent
{
    GENERATED_BODY()
public:
    virtual void FinalizeBoneTransform() override;
    SunwellCast::ERole Trade=SunwellCast::ERole::Mira;
    float Weight=0, Beat=0;
    int32 Poses=0;
    float Gait=0, TravelAmount=0, StepPhase=0, Carry=0, Talk=0, Notice=0, Nod=0, Look=0;
    float Lips=0, Round=0, Blink=0, Task=0, Weather=0, Bell=0, Offer=0;
    bool bOriginal=false;
    EWatch Watch=EWatch::Day;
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
    int LastSoundPlant=-1;
    float Work=0, Beat=0;
    SunwellCast::ERole Trade=SunwellCast::ERole::Mira;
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
    ATraveler(const FObjectInitializer& Initializer=FObjectInitializer::Get());
    virtual void BeginPlay() override;
    void CastSpell();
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
    bool Vendor=false;
    FResidentRoutine Routine;
    void StartReading(const FString& Key,float Duration);
    void StopReading();
    void Chime();
    bool ClearApproach(FVector Feet,const APawn* Visitor) const;
    FVector FacePoint() const;
    SunwellCast::ERole Role() const { return Trade; }
    bool HoldingBasket() const;
    bool PieVisible() const;
    bool BasketVisible() const;
    bool HasTool() const;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conversation")
    FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conversation", meta=(MultiLine=true))
    FText Greeting;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conversation", meta=(ClampMin="110",ClampMax="300"))
    float TalkRadius = 185;
    bool CanTalkTo(const APawn* Visitor) const;
private:
    void PrepareWork();
    void PrepareBoard();
    void UpdateBoard(UResidentDay& Day);
    void FollowRoutine(float Dt,UResidentDay& Day,const APawn& Visitor);
    bool WalkTo(FVector Goal);
    void Halt();
    void Face(double Yaw,float Dt);
    FString Mouth;
    float SpeechAt=0, SpeechLeft=0;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Basket;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Pie;
    void WorkAtPost(float Dt,double Range);
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Handwork;
    double HomeYaw=0;
};
