#include "CloverKnave.h"
#include "Windbell.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"

namespace
{
// First samples of the 30 fps take in Scripts/clover_knave.py.
enum EKnavePose { Watch=0,Patrol=121,Pivot=154,Guard=185,Rake=234,Scoop=271,Fall=321 };
constexpr float ContactFrame=18.f;
}

void UDenMesh::Sample(int Start,float Offset,float Dt,float BlendTime)
{
    if(Current!=Start)
    {
        Duration=Current==INDEX_NONE?0:BlendTime;
        if(Duration>0) Previous=GetComponentSpaceTransforms();
        Current=Start;
        Transition=0;
    }
    Frame=Offset;
    Transition+=Dt;
    SetPosition((Start+Offset)/30.f,false);
}

void UDenMesh::FinalizeBoneTransform()
{
    if(bNeedToFlipSpaceBaseBuffers && GetSkeletalMeshAsset())
    {
        auto& Pose=GetEditableComponentSpaceTransforms();
        const auto& Rig=GetSkeletalMeshAsset()->GetRefSkeleton();
        const bool Blending=Transition<Duration && Previous.Num()==Pose.Num();
        const UAnimSequence* Track=LowerWeight>0?Sequence.Get():nullptr;
        if((Track || Blending || Hurt>0) && Rig.GetNum()==Pose.Num())
        {
            // Blend in parent space so a rapid change of direction never
            // shortens a limb. Keep the counter running through incoming hits.
            const int Chest=Rig.FindBoneIndex(TEXT("Chest")), Head=Rig.FindBoneIndex(TEXT("Head"));
            const int Spine=Rig.FindBoneIndex(TEXT("Spine1")), Tail=Rig.FindBoneIndex(TEXT("Tail0"));
            const float Alpha=Blending?FMath::SmoothStep(0.f,Duration,Transition):1.f;
            TArray<FTransform,TInlineAllocator<20>> TargetPose(Pose);
            for(int I=0;I<Pose.Num();++I)
            {
                const int Parent=Rig.GetParentIndex(I);
                FTransform Local=Parent<0?TargetPose[I]:TargetPose[I].GetRelativeTransform(TargetPose[Parent]);
                if(Track)
                {
                    const FName Name=Rig.GetBoneName(I);
                    if(Name==TEXT("Hips") || Name==TEXT("ThighR") || Name==TEXT("ThighL") ||
                        Name==TEXT("ShinR") || Name==TEXT("ShinL") || Name==TEXT("FootR") || Name==TEXT("FootL"))
                    {
                        // Each package imports its own skeleton in the mesh's
                        // reference order. Read the same cooked, in-place take.
                        FTransform Stride;
                        Track->GetBoneTransform(Stride,FSkeletonPoseBoneIndex(I),FAnimExtractContext(double(LowerTime)),false);
                        const FTransform Upper=Local;
                        Local.Blend(Upper,Stride,LowerWeight);
                    }
                }
                if(Blending)
                {
                    const FTransform From=Parent<0?Previous[I]:Previous[I].GetRelativeTransform(Previous[Parent]);
                    const FTransform To=Local;
                    Local.Blend(From,To,Alpha);
                }
                Pose[I]=Parent<0?Local:Local*Pose[Parent];
                if(Hurt>0 && (I==Chest || I==Head || I==Spine || I==Tail))
                {
                    const FVector Forward=FVector::RightVector;
                    const FQuat Recoil(FVector::CrossProduct(FVector::UpVector,-Forward),
                        FMath::DegreesToRadians((I==Tail?-6.:I==Head?7.:14.)*Hurt));
                    Pose[I].SetRotation(Recoil*Pose[I].GetRotation());
                }
                Pose[I].NormalizeRotation();
            }
        }
        if(!FootTravel.IsNearlyZero() && Rig.GetNum()==Pose.Num())
        {
            // Keep the existing knee plane, two segment lengths and planted
            // sole orientation. Limit extension before the knee locks.
            auto Plant=[&](const TCHAR* Name,double Travel)
            {
                const int Foot=Rig.FindBoneIndex(FName(Name));
                if(Foot==INDEX_NONE) return;
                const int Shin=Rig.GetParentIndex(Foot);
                if(Shin==INDEX_NONE) return;
                const int Leg=Rig.GetParentIndex(Shin);
                if(Leg==INDEX_NONE) return;
                const FVector Hip=Pose[Leg].GetLocation();
                const FVector Knee=Pose[Shin].GetLocation();
                const FVector Ankle=Pose[Foot].GetLocation();
                const FVector Upper=Knee-Hip, Lower=Ankle-Knee;
                const double A=Upper.Size(), B=Lower.Size();
                if(A<.01 || B<.01) return;
                const FVector To=Ankle-Hip+FVector::RightVector*Travel;
                const double D=FMath::Clamp(To.Size(),FMath::Abs(A-B)+.001,A+B-.001);
                const FVector Axis=To.GetSafeNormal();
                const FVector Bend=FVector::VectorPlaneProject(Upper,(Ankle-Hip).GetSafeNormal());
                const FVector Normal=FVector::VectorPlaneProject(Bend,Axis).GetSafeNormal();
                if(Normal.IsNearlyZero()) return;
                const double X=(A*A-B*B+D*D)/(2.*D);
                const FVector Joint=Axis*X+Normal*FMath::Sqrt(FMath::Max(0.,A*A-X*X));
                Pose[Leg].SetRotation(FQuat::FindBetweenVectors(Upper,Joint)*Pose[Leg].GetRotation());
                Pose[Shin].SetTranslation(Hip+Joint);
                Pose[Shin].SetRotation(FQuat::FindBetweenVectors(Lower,Axis*D-Joint)*Pose[Shin].GetRotation());
                Pose[Foot].SetTranslation(Hip+Axis*D);
            };
            if(FourFeet)
            {
                Plant(TEXT("FrontFootR"),FootTravel.X);
                Plant(TEXT("FrontFootL"),FootTravel.Y);
                Plant(TEXT("HindFootR"),FootTravel.Y);
                Plant(TEXT("HindFootL"),FootTravel.X);
            }
            else
            {
                Plant(TEXT("FootR"),FootTravel.X);
                Plant(TEXT("FootL"),FootTravel.Y);
            }
        }
    }
    Super::FinalizeBoneTransform();
}

void UCloverKnaveMesh::Advance(UWindbellHunt& Hunt,int Index,float Dt,const FVector& Here)
{
    using namespace Windbell;
    const auto& Site=Sites()[Index];
    auto& A=Hunt.Animals[Index];
    Hurt=0;
    if(A.Fall>0)
    {
        Chosen=false;
        const float Age=KnaveFall-A.Fall;
        Sample(Fall,FMath::Min(54.f,Age*30),Dt,.09f);
        // Keep the point of impact, including the end of a leap. Only retire
        // the body after the shoulder, head and heels have come to rest.
        FVector Ground=GetComponentLocation();
        Ground.Z=Height(Ground.X,Ground.Y)-.6-35*FMath::SmoothStep(1.86f,KnaveFall,Age);
        SetWorldLocation(Ground);
        return;
    }

    const bool Selected=Hunt.Target==Index;
    if(Clock<0) Clock=FMath::Fmod(Index*1.71f,12.f);
    if(!Selected)
    {
        Clock=FMath::Fmod(Clock+Dt,12.f);
        const bool Back=Clock>=6;
        const float T=FMath::Fmod(Clock,6.f);
        const float Travel=FMath::Clamp((T-2.4f)*30/64,0.f,1.f);
        const float Turn=FMath::SmoothStep(5.f,6.f,T);
        const FVector Direction=FRotator(0,IdleYaw(Index),0).Vector();
        const FVector Destination=Site.P+Direction*(1.32*Site.Species().Size*(Back?1-Travel:Travel));
        // Freeze the patrol phase while selected. Resume from that same spot.
        A.Feet=Destination;
        const int Step=int(Travel*4);
        if(StepIndex>=0 && Step!=StepIndex && Step>0 && FVector::DistSquared2D(Here,A.Feet)<FMath::Square(1150.))
            Hunt.Cue(Index,ECue::Step);
        StepIndex=Step;
        A.Feet.Z=Height(A.Feet.X,A.Feet.Y);
        A.Yaw=FMath::FixedTurn(A.Yaw,float(IdleYaw(Index))-(Back?180.f:0.f)-180*Turn,Dt*370.f);
        if(T>=5) Sample(Pivot,(T-5)*30,Dt,.12f);
        else if(Travel>0 && Travel<1) Sample(Patrol,32*FMath::Fmod(Travel*2,1.f),Dt,.14f);
        else Sample(Watch,FMath::Fmod(Clock*30,120.f),Dt,.17f);
        OffsetWorld=FMath::VInterpConstantTo(OffsetWorld,FVector::ZeroVector,Dt,290.f);
    }
    else
    {
        if(!Chosen) Alternate=((Index+Hunt.Wins)%2)!=0;
        GuardClock=FMath::Fmod(GuardClock+Dt,1.6f);
        const FVector Aim=(Here-A.Feet).GetSafeNormal2D();
        A.Yaw=FMath::FixedTurn(A.Yaw,float(Aim.Rotation().Yaw),Dt*480.f);
        // Contact is resolved by TickHunt before presentation.
        const float ToHit=Hunt.Counter;
        const bool Attacking=Hunt.EnemyHP && Hunt.Counter>0;
        const float FromHit=1.15f-ToHit;
        const bool Returning=Attacking && FromHit<.55f && (Current==Rake || Current==Scoop);
        if(Attacking && (ToHit<=.6f || Returning))
        {
            if(!Returning && Frame>30 && (Current==Rake || Current==Scoop))
                Alternate=!Alternate;
            const float K=Returning?ContactFrame+30*FromHit:ContactFrame-30*FMath::Max(0.f,ToHit);
            Sample(Alternate?Scoop:Rake,K,Dt,.075f);
            // The boots leave the earth on 9 and 25. No travel during the
            // plant. Adapt the length of the jump to the actual stopping gap.
            const float Out=FMath::Clamp((K-9)/10,0.f,1.f);
            const float Back=FMath::Clamp((K-25)/8,0.f,1.f);
            const double Distance=FMath::Clamp(FVector::Dist2D(Here,A.Feet)-67.,-38.,90.);
            OffsetWorld=Aim*Distance*(Out-Back);
        }
        else
        {
            Sample(Guard,GuardClock*30,Dt,.14f);
            OffsetWorld=FMath::VInterpConstantTo(OffsetWorld,FVector::ZeroVector,Dt,290.f);
        }
        if(A.Recoil>0)
        {
            const float U=1-A.Recoil/.32f;
            Hurt=FMath::SmoothStep(0.f,.24f,U)*(1-FMath::SmoothStep(.24f,1.f,U));
            if(Current==Rake || Current==Scoop) Hurt*=.46f;
        }
    }
    Chosen=Selected;
    const FVector Facing=FRotator(0,A.Yaw,0).Vector();
    FVector P=A.Feet+OffsetWorld;
    P.Z=Height(P.X,P.Y)-.6;
    const FVector Side=FVector::CrossProduct(FVector::UpVector,Facing);
    auto Grade=[&](FVector V)
    {
        return (Height(P.X+29*V.X,P.Y+29*V.Y)-Height(P.X-29*V.X,P.Y-29*V.Y))/58.;
    };
    const FVector Normal=(FVector::UpVector-Facing*Grade(Facing)-Side*Grade(Side)).GetSafeNormal();
    SetWorldLocationAndRotation(P,FRotationMatrix::MakeFromZY(Normal,Facing).ToQuat());
}
