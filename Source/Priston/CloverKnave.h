#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "CloverKnave.generated.h"

class UWindbellHunt;

// Pose and footstep state belongs to the individual den, including in a clearing.
UCLASS()
class PRISTON_API UDenMesh : public USkeletalMeshComponent
{
    GENERATED_BODY()
public:
    void AdvanceAnimal(UWindbellHunt& Hunt,int Index,float Dt,const FVector& Here);
    void ResetPoseClock();
    TWeakObjectPtr<class UAnimSequence> Sequence;
    virtual void FinalizeBoneTransform() override;

#if !UE_BUILD_SHIPPING

    void StartPatrol(float Seconds) { Clock=Seconds; }
    int ActionStart() const { return Current; }
    float ActionFrame() const { return Frame; }
#endif
protected:
    void Sample(int Start,float Offset,float Dt,float BlendTime);
    TArray<FTransform> Previous;
    float Clock=-1, GuardClock=0, Frame=0, Transition=0, Duration=0, Hurt=0;
    int Current=INDEX_NONE;
    bool Chosen=false;
    FVector OffsetWorld=FVector::ZeroVector;
    FVector FootTravel=FVector::ZeroVector;
    bool FourFeet=false;
    float StopTime=1, LastTurn=0, LowerTime=0, LowerWeight=0;
    int StepIndex=-1;
    bool Moving=false;
};

UCLASS()
class PRISTON_API UCloverKnaveMesh : public UDenMesh
{
    GENERATED_BODY()
public:
    void Advance(UWindbellHunt& Hunt,int Index,float Dt,const FVector& Here);
private:
    bool Alternate=false;
};
