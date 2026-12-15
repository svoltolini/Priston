#include "TownFigure.h"
#include "Components/PointLightComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Facets.h"
#include "Apothecary.h"
#include "TradeArt.h"
#include "SunwellCast.h"
#include "Components/BoxComponent.h"

using namespace MarketArt;

void ATownGuide::PrepareWork()
{
    if(SunwellCast::All()[ResidentIndex].Service==SunwellCast::EService::Potions)
    {
        // The sign stays on the stall when Silvan turns to greet a visitor.
        auto* Sign=NewObject<UBoxComponent>(this,NAME_None,RF_Transient);
        Sign->SetupAttachment(GetRootComponent());
        Sign->SetAbsolute(true,true,true);
        Sign->SetWorldTransform(Apothecary::SignPose());
        Sign->SetBoxExtent(V(11,39,39));
        Sign->SetCanEverAffectNavigation(false);
        Sign->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Sign->SetCollisionResponseToAllChannels(ECR_Ignore);
        Sign->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Sign->RegisterComponent();
    }
    // Simulate bounced skylight under hats and a soft edge on dark wool.
    // Short range, channel 1 only. Neither the cobbles nor the player glow.
    for(int Side:{-1,1})
    {
        const bool Front=Side==1;
        auto* Lamp=NewObject<UPointLightComponent>(this,NAME_None,RF_Transient);
        Lamp->SetupAttachment(GetRootComponent());
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetRelativeLocation(Front?V(134,-36,69):V(-88,75,109));
        Lamp->SetLightingChannels(false,true,false);
        Lamp->SetCastShadows(false);
        Lamp->SetUseInverseSquaredFalloff(false);
        Lamp->SetLightFalloffExponent(2);
        Lamp->SetAttenuationRadius(291);
        Lamp->SetSpecularScale(.19f);
        Lamp->SetIntensity((Front?82800.f:51000.f)*(HasOutfit()?1.f:.34f));
        Lamp->SetLightColor(Dye(Front?0xffe8cb:0xa5caff));
        Lamp->MaxDrawDistance=5000;
        Lamp->RegisterComponent();
    }
    if(!HasOutfit() || !GetMesh()->DoesSocketExist(TEXT("middle_01_l"))) return;
    auto* Body=CastChecked<UResidentMesh>(GetMesh());
    Body->Trade=Trade;
    FFacets Item;
    const C Gold=Dye(0xf2b854), Teal=Dye(0x27898d), Rope=Dye(0xbd915b);
    auto Loop=[&](V P,double R,double Gauge,C Tint)
    {
        // A continuous rounded profile around the handle, star and line.
        constexpr int Steps=48, Sides=8;
        const int Start=Item.Points.Num();
        for(int K=0;K<Steps;++K)
        {
            const V Out=V::RightVector.RotateAngleAxis(K*360./Steps,V::ForwardVector);
            for(int J=0;J<Sides;++J)
            {
                const double A=J*2.*UE_DOUBLE_PI/Sides;
                const V N=V::ForwardVector*FMath::Sin(A)+Out*FMath::Cos(A);
                Item.Vertex(P+Out*R+N*(Gauge*.5),N,Tint);
                const int L=Start+K*Sides,H=Start+(K+1)%Steps*Sides;
                const int Next=(J+1)%Sides;
                Item.Indices.Append({L+J,H+Next,H+J,L+J,L+Next,H+Next});
            }
        }
    };
    switch(Trade)
    {
    case 1:
        Item.Gem(V(0,0,5),V(5.3,5.3,5),Dye(0xd69f2e),12);
        Item.Gem(V(0,0,9),V(3.3,3.3,4.6),Dye(0xe6b63e),10);
        Item.Beam(V(0,0,12),V(0,2,16),.9,Dye(0x52311a));
        Item.Gem(V(0,3,14),V(1,3.3,1.4),Dye(0x669335));
        break;
    case 2:
        Item.Ring(V(0,0,0),5,8,7,20,Teal);
        Item.Ring(V(0,0,7),8,7,5,20,Teal);
        Item.Ring(V(0,0,12),7,4,4,20,Teal);
        Item.Ring(V(0,0,16),4,4,3,20,Gold);
        Item.Ring(V(0,0,19),3.3,3.3,.1,20,Dye(0x1b2423));
        Item.Ring(V(0,0,8),8.1,8,1,20,Gold);
        Item.Ring(V(0,0,6),7.84,8.13,1,20,Gold);
        for(int J=0;J<12;++J)
            Item.Gem(V(7.54,0,10.5).RotateAngleAxis(J*30.,V::UpVector),V(.47,.47,1),Gold);
        Loop(V(0,-8,11),4,1.9,Teal);
        break;
    case 3:
        Loop(V(0,0,12),11,1.8,Gold);
        Loop(V(0,0,12),8,1.1,Teal);
        for(int I=0;I<8;++I)
            Item.Beam(V(0,0,12),V(0,0,12)+V(0,10,0).RotateAngleAxis(I*45.,V::ForwardVector),.9,Gold);
        for(int J=0;J<32;++J)
            Item.Beam(V(0,0,12)+V(0,J%4?10:9,0).RotateAngleAxis(J*11.25,V::ForwardVector),
                      V(0,0,12)+V(0,11,0).RotateAngleAxis(J*11.25,V::ForwardVector),.55,Gold);
        Item.Gem(V(0,0,12),V(2.8),Teal);
        break;
    case 4:
        for(int I=-2;I<=2;++I) Loop(V(I*1.9,0,-10),12+I*.6,2.2,Rope*(I%2?.83f:1.f));
        for(int J=-1;J<=1;++J) Item.Beam(V(-6,1+J*1.6,3),V(6,1+J*1.6,3),1.5,Dye(0x663824));
        Item.Beam(V(0,12,-10),V(0,16,-32),1.8,Rope);
        Item.Gem(V(0,15,-27),V(3,3,5),Dye(0xc35128));
        break;
    case 5:
        // A pocket folio with a blue leather binding, gilt page edges
        // and a hovering four-pointed star along the central fold.
        for(int Side:{-1,1})
        {
            const FRotator Tilt(0,0,-Side*11);
            Item.RoundedBox(V(0,Side*7,2),V(20,14,1.4),Dye(0x214884),.5,Tilt);
            Item.RoundedBox(V(0,Side*7,3.7),V(19,13.6,2.4),Gold,.6,Tilt);
            Item.RoundedBox(V(0,Side*7,5),V(18.6,13.4,.5),Dye(0xffefbd),.2,Tilt);
            for(int J=-2;J<=2;++J)
                Item.Beam(V(J*2,Side*3,4.6),V(J*2,Side*11,6.1),.42,Dye(0x5c443d));
        }
        for(int I=0;I<4;++I)
        {
            const V Mid(0,0,16);
            const V Tip=V(0,0,I%2?5.4:7.2).RotateAngleAxis(I*90.,V::ForwardVector);
            const V Base=V(0,1.7,0).RotateAngleAxis(I*90.,V::ForwardVector);
            for(int Side:{-1,1})
                Item.Face(Mid+Tip,Mid+Side*Base,Mid+V(Side*1.8,0,0),Gold);
            Item.Beam(Mid+Tip,Mid+Base,1.15,Gold);
            Item.Beam(Mid+Tip,Mid-Base,1.15,Gold);
        }
        Item.Gem(V(0,0,16),V(2.2),Dye(0x67edff),12);
        break;
    case 6:
        PotionFlask(Item,V(0,0,-3),.86,0,Dye(0x268ef4));
        break;
    case 7:
        TrailBoot(Item,V(0,0,-3),.86);
        break;
    case 8:
        SunPin(Item,V(0,0,5),1.14);
        break;
    default: return;
    }
    Handwork=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
    Handwork->SetupAttachment(Body,TEXT("middle_01_l"));
    Handwork->SetAbsolute(false,true,false);
    Handwork->SetLightingChannels(true,true,false);
    Handwork->SetCullDistance(3200);
    Handwork->SetVisibility(false);
    // Keep the small props below the skin highlights in the cast lights.
    for(auto& Tint:Item.Colors) { Tint*=.49f; Tint.A=1.f; }
    Item.Upload(Handwork,Paint);
    Handwork->RegisterComponent();
}

void ATownGuide::WorkAtPost(float Dt,double Range)
{
    constexpr float Rate[]={1.43f,1.92f,1.38f,1.07f,2.36f,1.26f,1.62f,1.85f,1.13f};
    Beat+=Dt*Rate[Trade];
    const float Aim=FMath::SmoothStep(TalkRadius+17.f,382.f,float(Range));
    Work=FMath::FInterpConstantTo(Work,Aim,Dt,3.9f);
    if(!Handwork) return;
    auto* Body=CastChecked<UResidentMesh>(GetMesh());
    Body->Weight=Range<3600 ? Work:0;
    Body->Beat=Beat;
    const float Scale=FMath::SmoothStep(.12f,.67f,Body->Weight);
    if(Handwork->IsVisible()!=(Scale>0)) Handwork->SetVisibility(Scale>0);
    if(Scale>0)
    {
        const float Spin=Trade==2?48.f:12.f;
        const float Tip=Trade==3?26.f:Trade==5?3.f:Trade==6?18.f:9.f;
        Handwork->SetWorldScale3D(V(Scale));
        Handwork->SetWorldRotation(FRotator(0,GetActorRotation().Yaw+Spin*FMath::Cos(Beat),Tip*FMath::Sin(Beat)));
    }
}

void UResidentMesh::FinalizeBoneTransform()
{
    // Only touch the freshly evaluated pose, before the component swaps
    // buffers. Aim whole bone subtrees so fingers, cuffs and sockets follow.
    if(bNeedToFlipSpaceBaseBuffers && Trade && Weight>0 && GetSkeletalMeshAsset())
    {
        const FReferenceSkeleton& Skeleton=GetSkeletalMeshAsset()->GetRefSkeleton();
        auto& Pose=GetEditableComponentSpaceTransforms();
        auto Rotate=[&](int Root,FQuat Delta)
        {
            const V Centre=Pose[Root].GetTranslation();
            const FQuat Turn=FQuat::Slerp(FQuat::Identity,Delta,Weight);
            for(int I=Root;I<Pose.Num();++I)
            {
                if(I!=Root && !Skeleton.BoneIsChildOf(I,Root)) continue;
                Pose[I].SetTranslation(Centre+Turn.RotateVector(Pose[I].GetTranslation()-Centre));
                Pose[I].SetRotation((Turn*Pose[I].GetRotation()).GetNormalized());
            }
        };
        auto Aim=[&](FName Parent,FName Child,V Direction)
        {
            const int A=GetBoneIndex(Parent), B=GetBoneIndex(Child);
            if(!Pose.IsValidIndex(A) || !Pose.IsValidIndex(B)) return;
            const V Current=Pose[B].GetTranslation()-Pose[A].GetTranslation();
            if(!Current.IsNearlyZero()) Rotate(A,FQuat::FindBetweenNormals(Current.GetSafeNormal(),Direction.GetSafeNormal()));
        };
        const double Lift=.5+.5*FMath::Sin(Beat), Turn=FMath::Cos(Beat);
        // After the mesh's quarter turn, +Y faces forward and +X points
        // to the resident's left. Bring both hands towards the centre.
        const int Neck=GetBoneIndex(TEXT("neck_01"));
        if(Pose.IsValidIndex(Neck)) Rotate(Neck,FQuat(V::ForwardVector,-.32+.12*Lift));
        Aim(TEXT("upperarm_l"),TEXT("lowerarm_l"),V(.12,.4+Lift*.25,-1));
        Aim(TEXT("lowerarm_l"),TEXT("hand_l"),V(-.43,1,.08+Lift*(Trade==1?1.42:Trade==6?1.85:.65)));
        Aim(TEXT("hand_l"),TEXT("middle_01_l"),V(-.64,1,.15));
        Aim(TEXT("upperarm_r"),TEXT("lowerarm_r"),V(-.08,.49+.15*Turn,-1));
        const int Palm=GetBoneIndex(TEXT("middle_01_l"));
        const int Elbow=GetBoneIndex(TEXT("lowerarm_r"));
        if(Pose.IsValidIndex(Palm) && Pose.IsValidIndex(Elbow))
        {
            V Grip=Pose[Palm].GetTranslation();
            if(Trade==1) Grip+=V(-6,-4,-11+8*Lift);
            if(Trade==2) Grip+=V(-7,0,9+6*FMath::Cos(Beat*2));
            if(Trade==3) Grip+=V(-5+3*Turn,0,11+8*FMath::Sin(Beat));
            if(Trade==4) Grip+=V(-6-16*Lift,-3,-7-13*Turn);
            if(Trade==5) Grip+=V(-8+6*Turn,2,11+2*FMath::Sin(Beat*2));
            if(Trade==6) Grip+=V(-6,-3,-5-12*Lift);
            if(Trade==7) Grip+=V(-6,-3,9+10*Lift);
            if(Trade==8) Grip+=V(-3,2+4*Turn,6+4*Lift);
            Aim(TEXT("lowerarm_r"),TEXT("hand_r"),Grip-Pose[Elbow].GetTranslation());
            const int Hand=GetBoneIndex(TEXT("hand_r"));
            if(Pose.IsValidIndex(Hand))
                Aim(TEXT("hand_r"),TEXT("middle_01_r"),Grip-Pose[Hand].GetTranslation());
        }
        ++Poses;
    }
    Super::FinalizeBoneTransform();
}
