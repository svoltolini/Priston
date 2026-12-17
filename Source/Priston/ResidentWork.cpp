#include "TownFigure.h"
#include "PristonPerf.h"
#include "PristonAudio.h"
#include "Engine/GameInstance.h"
#include "Components/PointLightComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Facets.h"
#include "Apothecary.h"
#include "TradeArt.h"
#include "SunwellCast.h"
#include "Components/BoxComponent.h"

using namespace MarketArt;
using EJob=SunwellCast::ERole;

bool ATownGuide::HasTool() const
{
    return Handwork && Handwork->GetComponentScale().Equals(V::OneVector,.001) &&
        Handwork->Bounds.SphereRadius>3 && Handwork->Bounds.SphereRadius<70;
}

void ATownGuide::PrepareWork()
{
    if(SunwellCast::At(ResidentIndex).Service==SunwellCast::EService::Potions)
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
        if(!Front && (Trade==EJob::Ulrich || Trade==EJob::Matthias || Trade==EJob::Elsbet)) continue;
        auto* Lamp=NewObject<UPointLightComponent>(this,NAME_None,RF_Transient);
        Lamp->SetupAttachment(GetRootComponent());
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetRelativeLocation(Front?V(134,-36,Trade==EJob::Rowan?32:69):V(-88,75,109));
        Lamp->SetLightingChannels(false,true,false);
        Lamp->SetCastShadows(false);
        Lamp->SetUseInverseSquaredFalloff(false);
        Lamp->SetLightFalloffExponent(2);
        Lamp->SetAttenuationRadius(291);
        Lamp->SetSpecularScale(.19f);
        const bool Shade=Trade==EJob::Matthias || Trade==EJob::Ulrich;
        Lamp->SetIntensity((Front?82800.f:51000.f)*(HasOutfit()?(Front && Shade?1.48f:1.f):.34f));
        Lamp->SetLightColor(Dye(Front?0xffe8cb:0xa5caff));
        Lamp->MaxDrawDistance=3000;
        Lamp->MaxDistanceFadeRange=900;
        Lamp->RegisterComponent();
    }
    if(!HasOutfit() || !GetMesh()->DoesSocketExist(TEXT("middle_01_l"))) return;
    auto* Body=CastChecked<UResidentMesh>(GetMesh());
    Body->Trade=Trade;
    FFacets Item;
    const C Gold=Dye(0xf2b854), Teal=Dye(0x27898d), Rope=Dye(0xbd915b);
    if(Vendor && Trade==EJob::Ulrich)
    {
        // A flour-sprinkled canvas half-apron over the miller's dark tunic.
        // Build it from the same dimensions as the pouch at his belt.
        FFacets Canvas;
        auto Fold=[](double U,double T)
        {
            const double Depth=19.8+4*T+T*(1.2*FMath::Cos(11*U)+.73*FMath::Cos(18*U));
            return V(Depth*FMath::Cos(U), (24+4*T)*FMath::Sin(U), 101-34*T+.65*FMath::Cos(7*U)*T);
        };
        for(int K=0;K<26;++K)
        {
            const double A=(K-13)*.069,B=A+.069;
            const double Cuts[]={0,.08,.79,.82,.90,.93,1};
            for(int J=0;J<6;++J)
            {
                const double T=Cuts[J],U=Cuts[J+1];
                Canvas.Quad(Fold(A,T),Fold(A,U),Fold(B,U),Fold(B,T),
                    Dye(J==0?0x99572c:(J==2 || J==4)?0x9b5135:0xdbc899));
            }
        }
        FRandomStream Flour(137);
        for(int J=0;J<42;++J)
            Canvas.Gem(Fold(Flour.FRandRange(-.6f,.6f),Flour.FRandRange(.17f,.72f)),
                      V(.39,.54,.43),Dye(0xfff4d4),6);
        auto* Apron=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
        Apron->SetupAttachment(GetRootComponent());
        Apron->SetRelativeLocation(V(0,0,-92));
        Apron->SetLightingChannels(true,true,false);
        Apron->SetCullDistance(3650);
        Apron->SetCanEverAffectNavigation(false);
        Apron->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Canvas.Upload(Apron,Paint);
        Apron->RegisterComponent();
    }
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
    case EJob::Matthias:
        for(int I=-1;I<=1;++I) Loop(V(I*1.66,0,-7),10.5,1.8,Rope);
        for(int I=0;I<16;++I)
            Item.Gem(V(FMath::Sin(I*2.),1,5-I*2.4),V(1.8,1.9,2.5),Dye(0xcea868),8);
        Item.Ring(V(0,1,-34),3.2,2.8,5,12,Gold);
        break;
    case EJob::Ulrich:
        Item.Gem(V(0,0,6),V(9,8,10),Dye(0xe1c293),18);
        for(int K=0;K<10;++K)
        {
            const V Edge=V(8.3,0,7).RotateAngleAxis(K*36.,V::UpVector);
            Item.Beam(Edge,V(4.4,0,15).RotateAngleAxis(K*36.,V::UpVector),1.16,Dye(0xdbbd89));
        }
        for(int S:{-1,1})
        {
            Item.Beam(V(4,0,14),V(7,S*3,13),1.04,Rope);
            Item.Beam(V(7,S*3,13),V(9,S*4,9),.79,Rope);
        }
        Item.Ring(V(0,0,12),4,5,7,14,Dye(0xf5e1b1));
        Item.Ring(V(0,0,14),4.6,4.6,1.7,12,Dye(0xae493a));
        Item.Gem(V(0,0,19),V(4.7,4.7,1.8),Dye(0xfffadd));
        break;
    case EJob::Elsbet:
        Item.Ring(V(0,0,0),9,10.5,3,32,Dye(0x884239));
        Item.Gem(V(0,0,3),V(10,10,1.5),Dye(0xeec585),20);
        for(int I=0;I<25;++I) Item.Gem(V(9,0,4).RotateAngleAxis(14.4*I,V::UpVector),V(1.42),Dye(0xffda8b),8);
        break;
    case EJob::Rowan:
        Item.Gem(V(0,0,5),V(4.2,4.2,4.6),Dye(0xd69f2e),12);
        Item.Gem(V(0,0,9),V(3.3,3.3,4.6),Dye(0xe6b63e),10);
        Item.Beam(V(0,0,12),V(0,2,16),.9,Dye(0x52311a));
        Item.Gem(V(0,3,14),V(1,3.3,1.4),Dye(0x669335));
        break;
    case EJob::Oswin:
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
    case EJob::Aldren:
        Loop(V(0,0,12),11,1.8,Gold);
        Loop(V(0,0,12),8,1.1,Teal);
        for(int I=0;I<8;++I)
            Item.Beam(V(0,0,12),V(0,0,12)+V(0,10,0).RotateAngleAxis(I*45.,V::ForwardVector),.9,Gold);
        for(int J=0;J<32;++J)
            Item.Beam(V(0,0,12)+V(0,J%4?10:9,0).RotateAngleAxis(J*11.25,V::ForwardVector),
                      V(0,0,12)+V(0,11,0).RotateAngleAxis(J*11.25,V::ForwardVector),.55,Gold);
        Item.Gem(V(0,0,12),V(2.8),Teal);
        break;
    case EJob::Tobin:
        for(int I=-2;I<=2;++I) Loop(V(I*1.9,0,-10),12+I*.6,2.2,Rope*(I%2?.83f:1.f));
        for(int J=-1;J<=1;++J) Item.Beam(V(-6,1+J*1.6,3),V(6,1+J*1.6,3),1.5,Dye(0x663824));
        Item.Beam(V(0,12,-10),V(0,16,-32),1.8,Rope);
        Item.Gem(V(0,15,-27),V(3,3,5),Dye(0xc35128));
        break;
    case EJob::Anselm:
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
    case EJob::Silvan:
        PotionFlask(Item,V(0,0,-3),.86,0,Dye(0x268ef4));
        break;
    case EJob::Reto:
        TrailBoot(Item,V(0,0,-3),.86);
        break;
    case EJob::Lukas:
        SunPin(Item,V(0,0,5),1.14);
        break;
    default: return;
    }
    Handwork=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
    Handwork->SetupAttachment(Body,TEXT("middle_01_l"));
    // FBX can put the metre-to-centimetre scale on the root bone. Only
    // inherit the grip position. The procedural object is already in cm.
    Handwork->SetAbsolute(false,true,true);
    Handwork->SetWorldScale3D(V::OneVector);
    Handwork->SetLightingChannels(true,true,false);
    Handwork->SetCullDistance(3200);
    Handwork->SetVisibility(true);
    // Keep the small props below the skin highlights in the cast lights.
    for(auto& Tint:Item.Colors) { Tint*=.49f; Tint.A=1.f; }
    Item.Upload(Handwork,Paint);
    Handwork->RegisterComponent();
}

void ATownGuide::WorkAtPost(float Dt,double Range)
{
    PRISTON_PERF_SCOPE(WorkAtPost);
    auto& Day=*GetGameInstance()->GetSubsystem<UResidentDay>();
    auto& R=Routine;
    const auto& Person=SunwellCast::At(ResidentIndex);
    const bool Held=R.bHeld || R.bTalking || R.Farewell>0;
    const bool Social=(Trade==EJob::Elsbet && Day.Receiving()) ||
        (Trade==EJob::Rowan && Day.Busy());
    const float PreviousBeat=Beat;
    if(!Held) Beat+=Dt*Person.Tempo*(Day.Watch==EWatch::Night?.72f:1.f);
    Work=FMath::FInterpConstantTo(Work,Held || R.bMoving || Social?0.f:1.f,Dt,2.8f);
    const int Plant=FMath::FloorToInt(R.Stride*2);
    if(Range<950 && !Held)
    {
        auto& Audio=*GetGameInstance()->GetSubsystem<UPristonAudio>();
        if(R.bMoving && Plant!=LastSoundPlant && LastSoundPlant>=0)
            Audio.At(EPristonCue::Neighbour,int(Trade),GetActorLocation(),920,HoldingBasket()?.53f:.37f);
        if(Work>.87f && !Social && HasOutfit() && FMath::Cos(PreviousBeat)>0 && FMath::Cos(Beat)<=0)
            Audio.At(EPristonCue::Work,int(Trade),GetActorLocation(),835);
    }
    LastSoundPlant=Plant;
    if(!HasOutfit()) return;
    auto* Body=CastChecked<UResidentMesh>(GetMesh());
    Body->Weight=Range<3600?Work:0;
    Body->Beat=Beat;
    Body->Watch=Day.Watch;
    Body->Weather=FMath::FInterpTo(Body->Weather,Day.bStorm?1.f:0.f,Dt,2.f);
    Body->Task=FMath::SmoothStep(-.26f,.46f,FMath::Sin(.39f*Beat+int(Day.Watch)));
    Body->Bell=FMath::Clamp(R.Chime,0.f,1.f);
    const float Turn=FMath::Abs(FRotator::NormalizeAxis(R.Facing-GetActorRotation().Yaw));
    Body->Gait=FMath::FInterpTo(Body->Gait,FMath::Clamp(float(R.Speed/90+Turn/48),0.f,1.f),Dt,11.f);
    Body->TravelAmount=FMath::FInterpTo(Body->TravelAmount,FMath::Clamp(float(R.Speed/70.),0.f,1.f),Dt,10.f);
    Body->StepPhase=UE_TWO_PI*float(R.Stride+R.FootTurn/196.);
    Body->Talk=FMath::FInterpTo(Body->Talk,R.bTalking?1.f:0.f,Dt,6.f);
    Body->Notice=FMath::FInterpTo(Body->Notice,Held?1.f:0.f,Dt,6.f);
    const APawn* Player=GetWorld()->GetFirstPlayerController()->GetPawn();
    const double Angle=FRotator::NormalizeAxis((Player->GetActorLocation()-GetActorLocation()).Rotation().Yaw-GetActorRotation().Yaw);
    const float Glance=FMath::Clamp(float(Angle),-31.f,31.f)*(1-FMath::SmoothStep(175.f,440.f,float(Range)));
    Body->Look=FMath::FInterpTo(Body->Look,Glance,Dt,5.f);
    Body->Nod=FMath::Max(R.Farewell*1.5f,Social && Day.Receiving()?1.f:0.f);
    Body->Blink=FMath::SmoothStep(.990f,.998f,FMath::Sin(R.Time*(1.37f+Person.Tempo*.12f)+Person.Tempo*14));
    SpeechLeft-=Dt;
    SpeechAt+=Dt;
    const int Index=FMath::FloorToInt(SpeechAt*25)*2;
    auto Cue=[&](int I)
    {
        if(SpeechLeft<=0 || !Mouth.IsValidIndex(I)) return 0.f;
        const auto Hex=Mouth[I];
        return (Hex>='a'?Hex-'a'+10:Hex-'0')/15.f;
    };
    Body->Lips=FMath::FInterpTo(Body->Lips,Cue(Index),Dt,22.f);
    Body->Round=FMath::FInterpTo(Body->Round,Cue(Index+1),Dt,16.f);
    const bool Failed=Day.StageNow==EErrand::Return && Day.Attempt!=Day.Delivered;
    const float Load=Trade!=EJob::Rowan?0.f:
        Day.StageNow==EErrand::Lift?FMath::SmoothStep(.98f,1.65f,Day.Phase):
        (HoldingBasket() || Failed)?1.f:0.f;
    Body->Carry=FMath::FInterpTo(Body->Carry,Load,Dt,9.f);
    Body->Offer=Day.StageNow==EErrand::Offer?FMath::SmoothStep(.1f,1.3f,Day.Phase):0.f;
    if(!Handwork) return;
    // Items remain full-sized at the hand while work eases into a resting pose.
    // The loose pear is packed just before both hands take the basket.
    const bool Packed=Trade==EJob::Rowan && (Day.Busy() || Day.AtInn());
    const bool Baking=Trade==EJob::Elsbet && (Day.Receiving() || Day.Pie());
    Handwork->SetVisibility(!Packed && !Baking);
    const float Spin=Trade==EJob::Oswin?48.f:12.f;
    const float Tip=Trade==EJob::Aldren?26.f:Trade==EJob::Anselm?3.f:Trade==EJob::Silvan?18.f:9.f;
    Handwork->SetWorldRotation(FRotator(0,GetActorRotation().Yaw+Spin*FMath::Cos(Beat)*Work,Tip*FMath::Sin(Beat)*Work));
}

void UResidentMesh::FinalizeBoneTransform()
{
    if(bNeedToFlipSpaceBaseBuffers && GetSkeletalMeshAsset() && (Weight>0 || Gait>.01f || Notice>.01f || Carry>0 || Nod>0))
    {
        const FReferenceSkeleton& Skeleton=GetSkeletalMeshAsset()->GetRefSkeleton();
        auto& Pose=GetEditableComponentSpaceTransforms();
        auto Move=[&](int Root,FQuat Turn,V Offset)
        {
            if(!Pose.IsValidIndex(Root)) return;
            const V Centre=Pose[Root].GetTranslation();
            for(int I=Root;I<Pose.Num();++I)
            {
                if(I!=Root && !Skeleton.BoneIsChildOf(I,Root)) continue;
                Pose[I].SetTranslation(Centre+Offset+Turn.RotateVector(Pose[I].GetTranslation()-Centre));
                Pose[I].SetRotation((Turn*Pose[I].GetRotation()).GetNormalized());
            }
        };
        auto Aim=[&](int A,int B,V Direction,double Alpha=1.)
        {
            if(!Pose.IsValidIndex(A) || !Pose.IsValidIndex(B) || Direction.IsNearlyZero()) return;
            const V Current=Pose[B].GetTranslation()-Pose[A].GetTranslation();
            if(Current.IsNearlyZero()) return;
            const auto Delta=FQuat::FindBetweenNormals(Current.GetSafeNormal(),Direction.GetSafeNormal());
            Move(A,FQuat::Slerp(FQuat::Identity,Delta,Alpha),V::ZeroVector);
        };
        // Analytic two-link solve in mesh space. The pole keeps elbows and knees
        // off the line of action even when the target is beyond full extension.
        auto Reach=[&](int A,int B,int C,V Goal,V Pole)
        {
            const V Start=Pose[A].GetTranslation();
            const double L=V::Dist(Start,Pose[B].GetTranslation()),K=V::Dist(Pose[B].GetTranslation(),Pose[C].GetTranslation());
            if(L<1 || K<1) return;
            const V D=(Goal-Start).GetSafeNormal();
            const double R=FMath::Clamp(V::Dist(Goal,Start),FMath::Abs(L-K)+.1,L+K-.08);
            const double U=(L*L+R*R-K*K)/(2*R);
            const V Bend=(Pole-D*(D|Pole)).GetSafeNormal();
            Aim(A,B,D*U+Bend*FMath::Sqrt(FMath::Max(0.,L*L-U*U)));
            Aim(B,C,Goal-Pose[B].GetTranslation());
        };
        const double Lift=.5+.5*FMath::Sin(Beat), Turn=FMath::Cos(Beat), Sway=FMath::Sin(Beat*.49);
        const bool Dusk=Watch==EWatch::Evening || Watch==EWatch::Night;
        const double Scan=Task*(Dusk?-.35:.23)*Weight;
        const double Time=GetWorld()->GetTimeSeconds();
        const double Bow=-.22*Weight+.12*Lift*Weight-.1*Weather+.14*Bell-.12*Nod+.066*Lips;
        Move(GetBoneIndex(TEXT("neck_01")),FRotator(0,Look+FMath::RadiansToDegrees(Scan)+Talk*3*FMath::Sin(Time*2),0).Quaternion()*
            FQuat(V::ForwardVector,Bow),V::ZeroVector);
        if(bOriginal)
        {
            auto Shift=[&](FName Bone,V Offset){ Move(GetBoneIndex(Bone),FQuat::Identity,Offset); };
            Shift(TEXT("jaw"),V(0,.19*Round,-1.15*Lips));
            Shift(TEXT("lip"),V(0,.28*Round,.18*Lips));
            // The iris stays on the eye surface while the lid crosses it.
            Shift(TEXT("gaze"),V(-Look*.013,0,.13*Sway));
            Shift(TEXT("brow"),V(0,0,.47*Notice+.24*Lips-.28*Blink));
            Shift(TEXT("lid"),V(0,3.69*Blink,0));
        }
        if(Gait>.01)
            Move(GetBoneIndex(TEXT("pelvis")),FQuat::Identity,V(2.3*FMath::Sin(StepPhase),0,-2.7+1.2*FMath::Cos(StepPhase*2))*Gait);
        for(int Side:{-1,1})
        {
            auto Bone=[&](const TCHAR* Base){return GetBoneIndex(FName(*(FString(Base)+(Side>0?TEXT("_l"):TEXT("_r")))));};
            const int A=Bone(TEXT("upperarm")),B=Bone(TEXT("lowerarm")),H=Bone(TEXT("hand")),P=Bone(TEXT("middle_01"));
            if(!Pose.IsValidIndex(A) || !Pose.IsValidIndex(B) || !Pose.IsValidIndex(H) || !Pose.IsValidIndex(P)) continue;
            const double U=FMath::Frac(double(StepPhase)/UE_DOUBLE_TWO_PI+(Side<0?.5:0.));
            const double Air=FMath::Clamp((U-.5)*2,0.,1.);
            const double Swing=U<.5?.5-2*U:FMath::SmoothStep(0.,1.,Air)-.5;
            if(Gait>.01)
            {
                const int Thigh=Bone(TEXT("thigh")),Calf=Bone(TEXT("calf")),Foot=Bone(TEXT("foot"));
                if(Pose.IsValidIndex(Thigh) && Pose.IsValidIndex(Calf) && Pose.IsValidIndex(Foot))
                {
                    const V FootAt=Pose[Foot].GetTranslation();
                    const FQuat Flat=Pose[Foot].GetRotation();
                    // Pivot steps lift one heel at a time, with no forward treadmill motion.
                    const double LiftHeight=5+6*TravelAmount;
                    const V Target=V(11.*Side,(56-13*Carry)*Swing*TravelAmount,
                        9+LiftHeight*FMath::Sin(Air*UE_DOUBLE_PI));
                    Reach(Thigh,Calf,Foot,FMath::Lerp(FootAt,Target,double(Gait)),V(.14*Side,1,0));
                    Move(Foot,(Flat*Pose[Foot].GetRotation().Inverse()).GetNormalized(),V::ZeroVector);
                }
            }
            // One target for each palm, defined in centimetres from the sole.
            V Left(15,40,112+Lift*11),Right(2,42,114+Turn*7);
            switch(Trade)
            {
            case EJob::Mira:
                Left=V(20,19,94);
                Right=FMath::Lerp(V(-32+10*FMath::Sin(Beat*3),25,154+7*Turn),
                    V(-31+6*Turn,42,136+8*Lift),double(Task));
                break;
            case EJob::Rowan: Left=V(11,38,112+23*Lift); Right=Left+V(-10,0,Task*7-3); break;
            case EJob::Oswin: Left=V(8,42,109+Lift*8); Right=Left+V(-8,-1,7+Task*11+Turn*2); break;
            case EJob::Aldren: Left=V(8,36,113+Task*11); Right=Left+V(-5+Turn*6,1,12+7*FMath::Sin(Beat)); break;
            case EJob::Tobin: Left=V(12,35,120-Task*16); Right=Left+V(-15-14*Lift,0,-8-12*Turn); break;
            case EJob::Anselm: Left=V(7,39,116+Lift*4); Right=Left+V(-11+8*Turn,1,7+10*Task); break;
            case EJob::Silvan: Left=V(15,34,111+30*Lift); Right=Left+V(-10,-3,-9-Task*15); break;
            case EJob::Reto: Left=V(9,40,106+9*Lift); Right=Left+V(-6,4*Turn,12+7*Task); break;
            case EJob::Lukas: Left=V(7,37,110+Lift*10); Right=Left+V(-6,6*Turn,5+4*Task); break;
            case EJob::Ulrich: Left=V(9,37,104); Right=FMath::Lerp(V(4,38,125+Turn*4),V(-8,21,114-16*Lift),double(Task)); break;
            case EJob::Matthias: Left=V(12,32,121+Turn*11); Right=V(-10,36,108+Turn*8+Bell*26); break;
            case EJob::Elsbet: Left=V(7,39,102); Right=FMath::Lerp(V(-2+Turn*5,40+5*Sway,107+Lift*4),
                V(-6+Sway*5,26,116-15*Lift),double(Task)); break;
            }
            // Alternate between a close working grip and a settled inspection.
            // The heavy objects stay low. Light catches the glass at arm's length.
            const double Pause=FMath::SmoothStep(.53,.94,FMath::Sin(.23*Beat+int(Trade)));
            if(Trade==EJob::Silvan)
                Left+=V(11*Task,5*Turn,Task*(Dusk?10:4)-12*Pause);
            if(Trade==EJob::Anselm)
                Right=FMath::Lerp(Right,Left+V(-7+9*Sway,0,7+5*Lift),Pause);
            if(Trade==EJob::Lukas || Trade==EJob::Reto)
                Right+=V(5*Task*FMath::Sin(Beat*3),4*Lift,Pause*6);
            if(Trade==EJob::Rowan || Trade==EJob::Oswin)
            {
                Left+=V(9*Pause,3,-15*Pause);
                Right+=V(5*Pause,3,-12*Pause);
            }
            if(Trade==EJob::Matthias)
                Right=FMath::Lerp(Right,Left+V(-3,0,-17+9*Turn),double(Task*(1-Bell)));
            if(Trade==EJob::Mira)
                Right=FMath::Lerp(Right,V(-22,20,98),Pause);
            if(Dusk) { Left.Z-=7; Right.Z-=7; }
            if(Watch==EWatch::Morning) Right.Y+=3;
            V Idle(22.*Side,11-23*Swing*Gait*TravelAmount,86+2*Sway);
            V Greeting=Side>0?V(17,25,97):V(-18-6*Nod,23+8*Lips,98+12*Talk+9*Lips+15*Nod);
            const double Expression=FMath::Sin(Time*(1.35+.07*int(Trade))+int(Trade));
            if(Side<0)
            {
                if(Trade==EJob::Mira || Trade==EJob::Tobin || Trade==EJob::Matthias)
                    Greeting+=V(-8*Expression,5,15*Talk+8*Nod);
                if(Trade==EJob::Oswin || Trade==EJob::Ulrich || Trade==EJob::Lukas)
                    Greeting+=V(6,1,-7+3*Expression);
                if(Trade==EJob::Anselm || Trade==EJob::Aldren)
                    Greeting+=V(7*Expression,8,8*Talk+7*Lips);
                if(Trade==EJob::Elsbet || Trade==EJob::Silvan || Trade==EJob::Reto)
                    Greeting+=V(-6,6*Expression,5*Talk);
            }
            V Palm=FMath::Lerp(Idle,Greeting,double(Notice));
            Palm=FMath::Lerp(Palm,Side>0?Left:Right,double(Weight));
            if(Trade==EJob::Rowan) Palm=FMath::Lerp(Palm,V(24.*Side,42+Offer*6,112+Offer),double(Carry));
            if(Trade==EJob::Elsbet && Nod>0) Palm=FMath::Lerp(Palm,V(24.*Side,41+Offer*6,109),double(Nod));
            const V Fingers=FMath::Lerp(V(-.25*Side,.48,-.78),V(-.55*Side,1,.06),
                double(FMath::Max3(Weight,Carry,Notice))).GetSafeNormal();
            Reach(A,B,H,Palm-Fingers*V::Dist(Pose[H].GetTranslation(),Pose[P].GetTranslation()),V(.78*Side,-.22,-1));
            Aim(H,P,Fingers);
            for(const TCHAR* Finger:{TEXT("index_01"),TEXT("middle_01"),TEXT("ring_01"),TEXT("pinky_01")})
                Move(Bone(Finger),FQuat(V::ForwardVector,-.32*Weight-.63*Carry),V::ZeroVector);
        }
        ++Poses;
    }
    Super::FinalizeBoneTransform();
}
