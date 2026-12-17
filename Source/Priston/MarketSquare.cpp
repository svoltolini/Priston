#include "MarketSquare.h"
#include "PristonPerf.h"
#include "ContactEffects.h"
#include "MarketBuilder.h"
#include "Windbell.h"
#include "Engine/GameInstance.h"
#include "MarketRoutes.h"
#include "SunwellCast.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/BoxComponent.h"
#include "Sound/SoundWaveProcedural.h"

using namespace MarketArt;

void FMarketBuilder::Solid(V P, V Size, bool bCamera, bool bWalkable, FName Site)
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
    if(!Site.IsNone()) Box->ComponentTags.Add(Site);
    Box->RegisterComponent();
}

// Sweep a stone with 4 cm rounded lips around one sixteenth of the basin.
// Retain a fine mortar joint and flat cut ends between neighbouring stones.
static void CopingStone(FFacets& Town, double Angle, C Tint)
{
    constexpr int Count=12, Steps=6;
    V Section[Count], Normal[Count];
    for(int I=0;I<Count;++I)
    {
        const int Corner=I/3;
        Normal[I]=V::ForwardVector.RotateAngleAxis(90.-90.*Corner-45.*(I%3),V::RightVector);
        Section[I]=V(Corner<2 ? 222.5 : 193.5,0,Corner==0 || Corner==3 ? 74 : 86)+Normal[I]*4;
    }
    const V Center(208,0,80);
    auto Slice=[Angle](int I){return FRotator(0,Angle-11.16+22.32*I/Steps,0).Quaternion();};
    for(int I=0;I<Steps;++I)
    {
        const FQuat A=Slice(I), B=Slice(I+1);
        for(int J=0;J<Count;++J)
        {
            const int K=(J+1)%Count;
            const V Start=A.RotateVector(Section[J]), End=B.RotateVector(Section[J]);
            const V Next=A.RotateVector(Section[K]), Far=B.RotateVector(Section[K]);
            Town.RoundQuad(Start,End,Far,Next,Tint,
                A.RotateVector(Normal[J]),B.RotateVector(Normal[J]),B.RotateVector(Normal[K]),A.RotateVector(Normal[K]));
            if(I==0) Town.Face(A.RotateVector(Center),Start,Next,Tint);
            if(I==Steps-1) Town.Face(B.RotateVector(Center),Far,End,Tint);
        }
    }
}

void FMarketBuilder::Fountain()
{
    Solid(V(0,0,46),V(424,424,92),false);
    Town.Ring(V(0,0,0),265,260,13,96,Stone);
    Town.Ring(V(0,0,13),239,231,17,96,Light);
    Town.Ring(V(0,0,30),213,216,44,96,Dye(0x898778));
    // A dark lip below the coping makes the water line readable.
    Town.Ring(V(0,0,74),208,207,1,96,Dark);
    for (int I=0; I<16; ++I)
    {
        const double A=I*22.5;
        const V Out=V::ForwardVector.RotateAngleAxis(A,V::UpVector);
        CopingStone(Town,A,I%2?Stone:Light);
        if (I%2==0) Town.Gem(Out*215+V(0,0,52),V(12),Gold,16);
    }
    // Enamel-set skirt and alternating shell brackets. Respect the eight
    // jet origins and leave the wet upper coping free of relief.
    Town.Ring(V(0,0,27),219,222,6,96,Bronze);
    Town.Ring(V(0,0,34),217,217,27,96,Jade);
    Town.Ring(V(0,0,62),221,220,5,96,Brass);
    for(int I=0;I<32;++I)
    {
        const double Angle=I*11.25;
        const V D=V::ForwardVector.RotateAngleAxis(Angle,V::UpVector);
        const V T=V::UpVector^D;
        Town.Box(D*218+V(0,0,49),V(6,15,15),I%2?Sand:Gold,FRotator(0,Angle,45));
        if(I%4) continue;
        Town.Beam(D*44+V(0,0,106),D*35+V(0,0,166),9,Jade);
        for(int S:{-1,1})
        {
            Town.Beam(D*74+T*S*29+V(0,0,201),D*96+V(0,0,192),6,Gold);
            Town.Gem(D*92+T*10*S+V(0,0,204),V(7,7,9),Jade,8);
        }
        Town.Beam(D*16+V(0,0,260),D*29+V(0,0,296),5,Brass);
        Town.Gem(D*29+V(0,0,296),V(4,4,10),Gold,8);
    }
    Town.Ring(V(0,0,76),70,48,23,64,Stone);
    Town.Ring(V(0,0,99),43,33,70,64,Light);
    Town.Ring(V(0,0,169),42,96,31,64,Stone);
    Town.Ring(V(0,0,200),100,100,9,64,Light);
    for(int J=0;J<96;++J)
    {
        const V A=V::ForwardVector.RotateAngleAxis(3.75*J,V::UpVector);
        const V B=V::ForwardVector.RotateAngleAxis(3.75*(J+1),V::UpVector);
        auto PoolSurface=[&](double Level,double Inside,double Outside)
        {
            const V Z(0,0,Level);
            for (int K=0;K<6;++K)
            {
                double R=Inside+(Outside-Inside)*K/6.;
                double End=Inside+(Outside-Inside)*(K+1)/6.;
                const int I=Waterways.Points.Num();
                Waterways.Quad(Z+A*R,Z+A*End,Z+B*End,Z+B*R,Pool);
                for(int L=0;L<4;++L)
                {
                    float Depth=(L==0||L==3 ? K : K+1)/6.f;
                    Waterways.Colors[I+L]=FMath::Lerp(Dye(0x104451),Pool*.61f,Depth);
                }
            }
        };
        PoolSurface(77,48,198);
        PoolSurface(211,18,96);
        if (J%12==0)
        {
            Town.Beam(A*78+V(0,0,209),A*103+V(0,0,209),15,Brass);
            Town.Gem(A*102+V(0,0,206),V(9,9,10),Gold);
        }
    }
    Town.Ring(V(0,0,212),30,16,51,64,Sand);
    Town.Ring(V(0,0,263),24,20,10,64,Gold);
    Glass(EMarketGlow::Fountain).Gem(V(0,0,301),V(25,25,44),Jade,20);
    LightAt(V(0,0,289),Dye(0x7beaff),803,23200,EMarketGlow::Fountain);

}

void FMarketBuilder::Bench(V P, double Yaw)
{
    Frame(P,Yaw);
    Solid(V(0,0,42),V(68,208,84),false);
    for (int S:{-1,1})
    {
        Town.RoundedBox(V(0,S*80,21),V(61,20,42),Stone,2.8);
        Town.RoundedBox(V(26,S*80,60),V(9,10,80),Dark,1.85);
    }
    for(int I=-1;I<2;++I) Town.RoundedBox(V(I*21,0,46),V(19,207,9),Bronze,1.85);
    for(int H:{73,93}) Town.RoundedBox(V(20,0,H),V(7,207,17),Oak,1.85);
}

void FMarketBuilder::Lantern(V P, double Scale, float Radius, float Peak)
{
    auto At = [P,Scale](double Z){ return P+V(0,0,Z*Scale); };
    auto Band = [&](double Z,double A,double B,double H,C Tint)
    {
        Town.Ring(At(Z),A*Scale,B*Scale,H*Scale,6,Tint);
    };
    SnowCap(P,Scale);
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
    Town.Gem(At(76),V(8,8,13)*Scale,Gold,12);
    LightAt(P,Dye(0xffae50),Radius,Peak,EMarketGlow::Lantern);
}

void FMarketBuilder::Lamp(V P)
{
    Drift(P,121.);
    Frame(P);
    Solid(V(0,0,150),V(41,41,300),false);
    Town.Ring(V(0,0,0),36,28,23,16,Stone);
    Town.Ring(V(0,0,23),22,16,41,16,Iron);
    Town.Ring(V(0,0,64),13,8,185,16,Iron);
    for (int Z : {23,60,74,218,238}) Town.Ring(V(0,0,Z),Z>100?15:21,Z>100?15:21,5,16,Brass);
    Lantern(V(0,0,289),1,675,55400);
}

void FMarketBuilder::Torch(V P)
{
    Drift(P,111.);
    Frame(P);
    Solid(V(0,0,112),V(47,47,224),false);
    Town.Ring(V(0,0,0),44,40,16,16,Stone);
    Town.Ring(V(0,0,16),35,24,39,16,Light);
    Town.Ring(V(0,0,55),28,28,8,16,Iron);
    Town.Ring(V(0,0,63),15,10,113,16,Oak);
    for(int Z : {67,80,139,154}) Town.Ring(V(0,0,Z),17,17,6,16,Iron);
    FireBasket(P);
}

void FMarketBuilder::FireBasket(V P)
{
    Frame(P);
    Town.Ring(V(0,0,160),13,27,23,16,Iron);
    Town.Ring(V(0,0,182),27,27,5,16,Brass);
    for(int I=0;I<7;++I)
    {
        const V D=V::ForwardVector.RotateAngleAxis(360*I/7.,V::UpVector);
        Town.Beam(D*22+V(0,0,179),D*26+V(0,0,218),5,Iron);
        Town.Gem(D*26+V(0,0,219),V(4,4,9),Brass,5);
        Town.Beam(D*8+V(0,0,180),D*13+V(0,0,222-I%3*4),10,Dark);
        Town.Ring(V(0,0,187+4*I),20,21,3.8,16,Bronze);
    }
    Town.Ring(V(0,0,203),28,28,5,16,Iron);
    LightAt(V(0,0,257),Dye(0xff8c37),581,75200,EMarketGlow::Fire);
}

// Separate street sections so distant houses can be culled as the camera turns.
UProceduralMeshComponent* FMarketBuilder::Flush(UMaterialInterface* Surface, const TArray<FVector2D>* UV,
    bool bCastShadow, float CullDistance)
{
    if (Town.Points.IsEmpty()) return nullptr;
    auto* Mesh = NewObject<UProceduralMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    Mesh->SetupAttachment(Owner.GetRootComponent());
    Mesh->SetMobility(EComponentMobility::Static);
    Town.Upload(Mesh,Surface ? Surface : Owner.ClimateMaterial(Owner.Paint),bCastShadow,!UV,UV);
    if(CullDistance>0) Mesh->SetCullDistance(CullDistance);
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
    PRISTON_PERF_SCOPE(Assemble);
    FMarketBuilder Layout(*this,bPlay);
    bVale=Windbell::InVale(GetWorld());
    if(bVale) Layout.Vale();
    else
    {
        Layout.Build();
        Layout.BellPost(Windbell::Cart+V(0,388,0));
        Layout.Cart(Windbell::Cart+V(0,615,0),90);
    }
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
    if(bPlay && !bVale) Layout.Interiors();
    Chimneys=MoveTemp(Layout.Flues);
    BuildWeather(Layout.Waterways,Layout.Drifts,bPlay);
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
    CaptureDaylight();
    Assemble(true);
    StartLighting();
    Contacts=MakeShared<FContactEffects>();
    auto* Hunt=GetGameInstance()->GetSubsystem<UWindbellHunt>();
    bMusicEnabled=!Hunt->Muted;
    if(bVale) Windbell::Populate(*this,Paint);
    else SunwellCast::Populate(GetWorld(),Paint);
#if !UE_BUILD_SHIPPING
    StartMixProof();
#endif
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
        Contacts->Tick(*this,Dt);
        if(bVale) { MixAmbience(); return; }
        UpdateDoors(Dt);
        UpdatePortal(Dt);
        if(MillWheel && !ActiveRoom)
            MillWheel->SetRelativeRotation(FRotator(0,0,WeatherTime*MarketRoutes::WheelDegrees));
        UpdateFish(Dt);
        if (ShopRoof)
        {
            const auto* PC=GetWorld()->GetFirstPlayerController();
            const bool bCutaway=PC && PC->GetPawn() && InsidePottery(PC->GetPawn()->GetActorLocation());
            if (ShopRoof->IsVisible()==bCutaway) ShopRoof->SetVisibility(!bCutaway,true);
        }
    }
    if (HasActorBegunPlay()) MixAmbience();
}
