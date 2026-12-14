#include "MarketSquare.h"
#include "MarketBuilder.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/BoxComponent.h"
#include "Sound/SoundWaveProcedural.h"

using namespace MarketArt;

void FMarketBuilder::Solid(V P, V Size, bool bCamera, bool bWalkable)
{
    if (!bPlay) return;
    auto* Box=NewObject<UBoxComponent>(&Owner,NAME_None,RF_Transient);
    Box->SetupAttachment(Owner.GetRootComponent());
    Box->SetMobility(EComponentMobility::Static);
    Box->InitBoxExtent(Size*.5);
    Box->SetRelativeLocationAndRotation(Town.Frame.TransformPosition(P),Town.Frame.GetRotation());
    Box->SetCollisionProfileName(TEXT("BlockAll"));
    Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Box->SetCollisionResponseToChannel(ECC_Camera,bCamera?ECR_Block:ECR_Ignore);
    Box->SetGenerateOverlapEvents(false);
    Box->SetCanEverAffectNavigation(true);
    Box->SetWalkableSlopeOverride(FWalkableSlopeOverride(
        bWalkable ? WalkableSlope_Default : WalkableSlope_Unwalkable,0));
    Box->RegisterComponent();
}

void FMarketBuilder::Fountain()
{
    Solid(V(0,0,46),V(424,424,92),false);
    Town.Ring(V(0,0,0),265,260,13,16,Stone);
    Town.Ring(V(0,0,13),239,231,17,16,Light);
    Town.Ring(V(0,0,30),213,216,44,16,Dye(0x898778));
    Town.Ring(V(0,0,74),206,206,2,32,Pool*.68f);
    for (int I=0; I<16; ++I)
    {
        const double A=I*22.5;
        const V Out=V::ForwardVector.RotateAngleAxis(A,V::UpVector);
        Town.Box(Out*208+V(0,0,80),V(37,81,20),I%2?Stone:Light,FRotator(0,A,0));
        if (I%2==0) Town.Gem(Out*215+V(0,0,52),V(12),Gold,5);
    }
    Town.Ring(V(0,0,76),70,48,23,10,Stone);
    Town.Ring(V(0,0,99),43,33,70,10,Light);
    Town.Ring(V(0,0,169),42,96,31,12,Stone);
    Town.Ring(V(0,0,200),100,100,9,12,Light);
    Town.Ring(V(0,0,209),93,93,3,16,Pool*.76f);
    Town.Ring(V(0,0,212),30,16,51,8,Sand);
    Town.Ring(V(0,0,263),24,20,10,8,Gold);
    Glass(EMarketGlow::Fountain).Gem(V(0,0,301),V(25,25,44),Jade,5);
    LightAt(V(0,0,289),Dye(0x7beaff),803,23200,EMarketGlow::Fountain);
    for (int I=0; I<8; ++I)
    {
        const V N=V::ForwardVector.RotateAngleAxis(I*45,V::UpVector);
        auto Flow=[N](double T){return N*(87+T*65)+V(0,0,212+24*T-158*T*T);};
        for(int J=0;J<9;++J) Town.Beam(Flow(J/9.),Flow((J+1)/9.),7,Dye(0x81e2dd));
        for(int J=0;J<9;++J)
        {
            const V P=N*153+V(Dice.FRandRange(-19,19),Dice.FRandRange(-19,19),78);
            Town.Gem(P,V(8,7,3),Dye(0xc7fff3),5);
        }
        for (int J=0;J<4;++J)
        {
            V P=N*Dice.FRandRange(65,183)+V(0,0,77);
            Foam.Box(P,V(4,Dice.FRandRange(7,26),1),Dye(0x98e9d8),FRotator(0,I*45,0));
        }
    }
}

void FMarketBuilder::Bench(V P, double Yaw)
{
    Frame(P,Yaw);
    Solid(V(0,0,42),V(68,208,84),false);
    for (int S:{-1,1})
    {
        Town.Box(V(0,S*80,21),V(61,20,42),Stone);
        Town.Box(V(26,S*80,60),V(9,10,80),Dark);
    }
    for(int I=-1;I<2;++I) Town.Box(V(I*21,0,46),V(19,207,9),Bronze);
    for(int H:{73,93}) Town.Box(V(20,0,H),V(7,207,17),Oak);
}

void FMarketBuilder::Lantern(V P, double Scale, float Radius, float Peak)
{
    auto At = [P,Scale](double Z){ return P+V(0,0,Z*Scale); };
    auto Band = [&](double Z,double A,double B,double H,C Tint)
    {
        Town.Ring(At(Z),A*Scale,B*Scale,H*Scale,6,Tint);
    };
    Band(-41,17,37,11,Iron);
    Band(-31,37,37,5,Brass);
    Glass(EMarketGlow::Lantern).Ring(At(-26),26*Scale,34*Scale,56*Scale,6,Dye(0xffd993));
    for (int I=0; I<6; ++I)
    {
        V D=V::ForwardVector.RotateAngleAxis(30+I*60,V::UpVector)*Scale;
        Town.Beam(At(-26)+D*27,At(30)+D*36,5*Scale,Iron);
    }
    Band(-20,29,30,3,Iron);
    Band(20,36,37,3,Iron);
    Band(29,43,43,6,Brass);
    Band(35,45,22,17,Iron);
    Band(52,22,8,20,Bronze);
    Town.Gem(At(76),V(8,8,13)*Scale,Gold,6);
    LightAt(P,Dye(0xffae50),Radius,Peak,EMarketGlow::Lantern);
}

void FMarketBuilder::Lamp(V P)
{
    Frame(P);
    Solid(V(0,0,150),V(41,41,300),false);
    Town.Ring(V(0,0,0),36,28,23,8,Stone);
    Town.Ring(V(0,0,23),22,16,41,8,Iron);
    Town.Ring(V(0,0,64),13,8,185,8,Iron);
    for (int Z : {23,60,74,218,238}) Town.Ring(V(0,0,Z),Z>100?15:21,Z>100?15:21,5,8,Brass);
    Lantern(V(0,0,289),1,675,55400);
}

void FMarketBuilder::Brazier(V P)
{
    Frame(P);
    Solid(V(0,0,56),V(100,100,112),false);
    Town.Ring(V(0,0,0),68,57,17,8,Stone);
    Town.Ring(V(0,0,17),47,31,43,8,Dark);
    Town.Ring(V(0,0,56),38,38,6,8,Brass);
    Town.Ring(V(0,0,62),31,65,38,10,Iron);
    Town.Ring(V(0,0,97),67,67,6,10,Brass);
    Town.Ring(V(0,0,103),61,59,4,10,Dark);
    for(int I=0; I<10; ++I)
    {
        V Radial=V::ForwardVector.RotateAngleAxis(18+I*36,V::UpVector);
        Town.Beam(Radial*33+V(0,0,62),Radial*72+V(0,0,116),7,Iron);
        Town.Gem(Radial*72+V(0,0,116),V(5,5,9),Brass,5);
        Town.Gem(Radial*42+V(0,0,108),V(13,13,9),Iron,5);
    }
    LightAt(V(0,0,153),Dye(0xff862b),485,63500,EMarketGlow::Fire);
}

// Separate street sections so distant houses can be culled as the camera turns.
UProceduralMeshComponent* FMarketBuilder::Flush()
{
    if (Town.Points.IsEmpty()) return nullptr;
    auto* Mesh = NewObject<UProceduralMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    Mesh->SetupAttachment(Owner.GetRootComponent());
    Mesh->SetMobility(EComponentMobility::Static);
    Town.Upload(Mesh,Owner.Paint,true,true);
    Mesh->RegisterComponent();
    Town = FFacets();
    return Mesh;
}

AMarketSquare::AMarketSquare()
{
    PrimaryActorTick.bCanEverTick=true;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
    RootComponent->SetMobility(EComponentMobility::Static);
    Water=Dye(0x33b6bb);
    Timber=Dye(0x59372b);
}

void AMarketSquare::Assemble(bool bPlay)
{
    FMarketBuilder Layout(*this,bPlay);
    Layout.Build();
    auto Upload=[this](FFacets& Parts, bool Moving)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Mesh->SetupAttachment(GetRootComponent());
        Mesh->SetMobility(Moving ? EComponentMobility::Movable : EComponentMobility::Static);
        Parts.Upload(Mesh,Paint,!Moving);
        Mesh->RegisterComponent();
        return Mesh;
    };
    Layout.Flush();
    Ripples=Upload(Layout.Foam,true);
    if (bPlay) Lights = MoveTemp(Layout.Fixtures);
    for (FFacets& Parts : Layout.Luminous)
    {
        if (!bPlay)
        {
            if (!Parts.Points.IsEmpty()) Upload(Parts,false);
            continue;
        }
        auto* Material = UMaterialInstanceDynamic::Create(Paint,this);
        Glow.Add(Material);
        if (!Parts.Points.IsEmpty())
        {
            auto* Mesh=Upload(Parts,false);
            Mesh->SetMaterial(0,Material);
        }
    }
}

void AMarketSquare::BeginPlay()
{
    Super::BeginPlay();
    Assemble(true);
    StartLighting();
    StartAmbience();
}

void AMarketSquare::Tick(float Dt)
{
    Super::Tick(Dt);
#if WITH_EDITOR
    if (!GetWorld()->IsGameWorld() && !Ripples && Paint && !IsTemplate()) Assemble(false);
#endif
    if (HasActorBegunPlay())
    {
        AdvanceLighting(Dt);
        if (ShopRoof)
        {
            const auto* PC=GetWorld()->GetFirstPlayerController();
            const bool bCutaway=PC && PC->GetPawn() && InsidePottery(PC->GetPawn()->GetActorLocation());
            if (ShopRoof->IsVisible()==bCutaway) ShopRoof->SetVisibility(!bCutaway,true);
        }
    }
    if (Ripples) Ripples->AddLocalRotation(FRotator(0,12*Dt,0));
    if (Air && Air->GetAvailableAudioByteCount()<48000)
        Air->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
}
