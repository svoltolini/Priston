#include "MarketSquare.h"
#include "Facets.h"
#include "MarketShore.h"
#include "PristonClimate.h"
#include "PristonAudio.h"
#include "Engine/GameInstance.h"
#include "TownFigure.h"

using namespace MarketArt;

#if !UE_BUILD_SHIPPING
void AMarketSquare::WatchTrout()
{
    LeapCentre=FVector(830,8930,MarketShore::WaterZ);
    LeapDirection=FVector::ForwardVector;
    LeapTime=0;
}
#endif

void AMarketSquare::UpdateFish(float Dt)
{
    const auto* PC=GetWorld()->GetFirstPlayerController();
    const auto* Player=PC ? Cast<ATraveler>(PC->GetPawn()) : nullptr;
    if(!Player) return;
    const V P=GetActorTransform().InverseTransformPosition(Player->GetActorLocation());
    if(LeapTime<0)
    {
        if(ActiveRoom || P.Y<5760 || Calendar->Weights.A>.78f ||
           V::DistSquared2D(P,MarketShore::NearestLake(P))>FMath::Square(1020.)) return;
        WaitForFish-=Dt;
        if(WaitForFish>0) return;
        WaitForFish=FishSeed.FRandRange(19,46)*(1+.6f*Calendar->Weights.B+.8f*Calendar->Weights.A);
        for(int I=0;I<24;++I)
        {
            LeapCentre=V(P.X+FishSeed.FRandRange(-1060,1060),P.Y+FishSeed.FRandRange(416,1250),MarketShore::WaterZ);
            LeapDirection=V::ForwardVector.RotateAngleAxis(FishSeed.FRandRange(-40,40),V::UpVector);
            if(FishSeed.FRand()<.5f) LeapDirection*=-1;
            if(!MarketShore::OpenWater(LeapCentre) || !MarketShore::OpenWater(LeapCentre+LeapDirection*130) ||
               !MarketShore::OpenWater(LeapCentre-LeapDirection*130)) continue;
            LeapTime=0;
            break;
        }
        if(LeapTime<0) { WaitForFish=5; return; }
    }
    const float Previous=LeapTime;
    LeapTime+=Dt;
    if(LeapTime>2.34f || ActiveRoom)
    {
        if(Trout) Trout->SetVisibility(false);
        LeapTime=-1;
        return;
    }
    if(!Trout)
    {
        Trout=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
        Trout->SetupAttachment(GetRootComponent());
        Trout->SetMobility(EComponentMobility::Movable);
        Trout->RegisterComponent();
    }
    FFacets Mesh;
    const V Start=LeapCentre-LeapDirection*122, End=LeapCentre+LeapDirection*122;
    // Leave the short mixer and device window before landing.
    if(Previous<.95f && LeapTime>=.95f)
    {
#if !UE_BUILD_SHIPPING
        if(FParse::Param(FCommandLine::Get(),TEXT("FishWatch")))
            UE_LOG(LogTemp,Display,TEXT("FX_FISH time=%.4f mixerLead=0.0500"),LeapTime);
#endif
        const V Right=V::RightVector.RotateAngleAxis(Player->Heading(),V::UpVector);
        GetGameInstance()->GetSubsystem<UPristonAudio>()->Send({EPristonCue::Splash,0,float(((End-P).GetSafeNormal2D()|Right)*.77)});
    }
    const double T=LeapTime;
    if(T<1.08)
    {
        const V Here=Start+LeapDirection*(244*T)+V::UpVector*(490*T*(1-T));
        const V Velocity=LeapDirection*244+V::UpVector*(490-980*T);
        Mesh.Frame=FTransform(Velocity.Rotation(),Here);
        const double Wag=FMath::Sin(T*31)*6;
        Mesh.Gem(V::ZeroVector,V(31,7,11),Dye(0xbcd6c6),11);
        Mesh.Gem(V(0,0,4),V(29,6.5,8),Dye(0x225557),10);
        Mesh.Gem(V(-25,Wag*.46,0),V(12,4,5),Dye(0x548d85),8);
        auto Fin=[&](V A,V B,V D)
        {
            Mesh.Face(A,B,D,Dye(0xc58152));
            Mesh.Face(A,D,B,Dye(0xc58152));
        };
        Fin(V(5,0,8),V(-12,0,19),V(-17,0,8));
        for(double Side:{-1.,1.})
        {
            Fin(V(-31,Wag*.6,0),V(-45,Wag,12*Side),V(-40,Wag,0));
            Fin(V(8,5*Side,-3),V(-6,13*Side,-10),V(-9,6*Side,-1));
            Mesh.Gem(V(20,5*Side,3),V(2),Dye(0x191b20),5);
            for(int I=-3;I<3;++I) Mesh.Gem(V(I*5,6.3*Side,3+I%2),V(1.3),Dye(0x344448),4);
        }
        Mesh.Frame=FTransform::Identity;
    }
    auto Splash=[&](V Centre,double Age,double Scale)
    {
        if(Age<=0 || Age>=1.34) return;
        Centre.Z+=2.4;
        Centre+=V(1,.41,0)*(Age*Wind*9);
        if(Age>.12 && Age<.92)
        {
            const double R=Scale*(5+94*(Age-.12));
            for(int I=0;I<32;++I)
            {
                const V D=V::ForwardVector.RotateAngleAxis(11.25*I,V::UpVector);
                if((I+1)%5) Mesh.Beam(Centre+D*R,Centre+D.RotateAngleAxis(11.,V::UpVector)*R,
                    (.92-Age)*1.65*Scale,Dye(0x80b8ba));
            }
        }
        for(int I=0;I<38;++I)
        {
            const V D=V::ForwardVector.RotateAngleAxis(360.*I/38.,V::UpVector);
            const double R=Scale*(13+Age*113);
            if(I%7!=0) Mesh.Beam(Centre+D*R,Centre+D.RotateAngleAxis(9.5,V::UpVector)*R,
                (1.34-Age)*2.5*Scale,Dye(0xa0e6e5));
            const double H=Age*(Scale*(204+I%6*41)-490*Age);
            if(H>0 && I%2) Mesh.Gem(Centre+D*(Age*(77+I%9*11))+V::UpVector*H,
                V(2,2,4)*Scale,Dye(0xd6f6fa),4);
        }
    };
    Splash(Start,T,.59);
    Splash(End,T-1,1);
    Mesh.Upload(Trout,Paint,false);
    Trout->SetVisibility(true);
}
