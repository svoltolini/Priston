#include "MarketBuilder.h"
#include "MarketRoutes.h"
#include "Components/BoxComponent.h"

using namespace MarketArt;

void FMarketBuilder::CurtainWall()
{
    // The keep's two drums have 188 cm radii and centres at ±405 cm.
    // Socket the wall into the solid part of each drum, on the gate axis.
    const double X=MarketRoutes::GateX;
    Frame(V(X,0,0));
    for(int S : {-1,1})
    {
        Town.Plank(V(0,S*165,135),V(44,17,270),Dark);
        Solid(V(0,S*375,405),V(348,426,810));
        Solid(V(0,S*191,151),V(385,87,302));
    }
    Town.Plank(V(0,0,277),V(53,336,22),Dark);
    Solid(V(0,0,468),V(258,330,410));

    // Move the two approach fires off the street. Repeat the same iron
    // baskets on the far jambs so both sides light the handles and threshold.
    for(int Face : {-1,1})
    for(int Side : {-1,1})
    {
        Frame(V(X,Side*236,0));
        Town.Box(V(Face*128,0,181),V(29,32,121),Iron);
        Town.Beam(V(Face*128,0,161),V(Face*236,0,213),12,Iron);
        Town.Beam(V(Face*130,0,217),V(Face*241,0,217),13,Iron);
        FireBasket(V(X+Face*241,Side*236,57));
    }
    Flush();
    FRandomStream Quarry(8024);
    auto Wall=[&](int A,int B)
    {
        const int Span=B-A;
        Frame(V(X,A,0));
        Solid(V(0,Span*.5,193),V(112,Span,386));
        Town.Box(V(0,Span*.5,182),V(91,Span,365),Dye(0x685e52));
        for(int Course=0;Course<10;++Course)
        {
            int Start=0;
            while(Start<Span)
            {
                const int Width=Span-Start<145 ? Span-Start :
                    Start==0 && Course%2 ? 47 : Quarry.RandRange(83,113);
                Town.Box(V(0,Start+Width*.5,18+36*Course),V(102,Width-1.7,34.5),
                    Stone*Quarry.FRandRange(.74f,1.11f));
                Start+=Width;
            }
        }
        Town.Box(V(0,Span*.5,53),V(126,Span,30),Stone*.79f);
        Town.Box(V(0,Span*.5,349),V(119,Span,15),Bronze);
        Town.Box(V(0,Span*.5,369),V(138,Span,24),Light);
        const int Caps=FMath::Max(1,FMath::RoundToInt(Span/161.));
        for(int K=0;K<Caps;++K)
        {
            const double Y=(K+.5)*Span/Caps;
            Town.Box(V(0,Y,419),V(110,91,80),Stone);
            Town.Box(V(0,Y,462),V(120,103,11),Light);
            if (K%5==2)
            {
                Town.Box(V(0,Y,147),V(159,99,294),Stone);
                Town.Box(V(0,Y,296),V(169,113,14),Light);
                Town.Box(V(0,Y,86),V(182,121,33),Stone*.76f);
                Solid(V(0,Y,154),V(161,100,308));
            }
        }
        Flush();
    };
    auto Arcade=[&](int Y)
    {
        Frame(V(X,Y,0));
        // Segmental arch spanning the whole cross street, with a double
        // course of shaped stones on both faces and a continuous soffit.
        constexpr double Width=294, Rise=164;
        Solid(V(0,0,433),V(116,Width*2,108));
        for(int I=0;I<21;++I)
        {
            auto Arc=[](int K,double Band)
            {
                const double A=UE_DOUBLE_PI*K/21;
                return V(0,(Width+Band)*FMath::Cos(A),234+(Rise+Band)*FMath::Sin(A));
            };
            const V A=Arc(I,0),B=Arc(I+1,0),C0=Arc(I,43),D=Arc(I+1,43);
            const V Depth(I==10?87:73,0,0);
            const C Tint=I==10 ? Light : Stone*Quarry.FRandRange(.88f,1.23f);
            Town.Quad(A-Depth,A+Depth,B+Depth,B-Depth,Tint);
            for(int S : {-1,1})
            {
                const V Face=Depth*S,Backing(50*S,0,0);
                const V L(0,C0.Y,450),R(0,D.Y,450);
                if(S==1)
                {
                    Town.Quad(A+Face,C0+Face,D+Face,B+Face,Tint);
                    Town.Quad(C0+Backing,L+Backing,R+Backing,D+Backing,Stone);
                }
                else
                {
                    Town.Quad(A+Face,B+Face,D+Face,C0+Face,Tint);
                    Town.Quad(C0+Backing,D+Backing,R+Backing,L+Backing,Stone);
                }
                Town.Quad(C0+Face,D+Face,D+Backing,C0+Backing,Tint);
            }
        }
        for(int S : {-1,1})
        {
            Town.Box(V(0,S*323,171),V(163,61,342),Stone);
            Town.Box(V(0,S*323,225),V(187,81,26),Light);
            Town.Box(V(0,S*323,44),V(192,78,82),Stone*.84f);
            Solid(V(0,S*323,166),V(164,62,332));
        }
        Town.Box(V(0,0,457),V(139,685,23),Light);
        for(int K=-2;K<=2;++K)
            Town.Box(V(0,K*136,498),V(118,87,66),Stone);
        Flush();
    };
    int Start=-13000;
    for(int Y : MarketRoutes::Passages)
    {
        if(Start<0 && Y>0)
        {
            Wall(Start,-508);
            Start=508;
        }
        Wall(Start,Y-294);
        Arcade(Y);
        Start=Y+294;
    }
    Wall(Start,6900);
}

void AMarketSquare::BuildDoors(bool bPlay)
{
    // Hinge in local space. Collision follows the leaves while navigation
    // stays connected, allowing the route planner to request a crossing.
    for(int S : {-1,1})
    {
        FFacets Timberwork;
        const C Iron=Dye(0x2e2827), Gilt=Dye(0xdba752);
        for(int K=0;K<12;++K)
        {
            const V P(0,-S*(K+.5)*13,133);
            Timberwork.Plank(P,V(20,12.8,264),Dye(K%3 ? 0x86523a:0x724329));
        }
        for(int Face : {-1,1})
        {
            for(int Z : {31,143,241})
            {
                Timberwork.Plank(V(12*Face,-S*77,Z),V(7,151,15),Iron);
                for(int K=0;K<5;++K)
                    Timberwork.Gem(V(17*Face,-S*(13+31*K),Z),V(3.3),Gilt,5);
            }
            const V Ring(21*Face,-S*127,116);
            Timberwork.Gem(Ring+V(0,0,14),V(7,9,10),Gilt);
            for(int K=0;K<14;++K)
            {
                auto At=[&](int I){ return Ring+V(0,12,0).RotateAngleAxis(I*360./14,V::ForwardVector); };
                Timberwork.Beam(At(K),At(K+1),4,Gilt);
            }
        }
        auto* Door=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Door->SetupAttachment(GetRootComponent());
        Door->SetMobility(EComponentMobility::Movable);
        Door->SetRelativeLocation(V(MarketRoutes::GateX,S*157,0));
        Timberwork.Upload(Door,Paint,true,true);
        Door->RegisterComponent();
        Doors.Add(Door);
        if (!bPlay) continue;
        auto* Block=NewObject<UBoxComponent>(this,NAME_None,RF_Transient);
        Block->SetupAttachment(Door);
        Block->SetMobility(EComponentMobility::Movable);
        Block->SetRelativeLocation(V(0,-S*78,133));
        Block->InitBoxExtent(V(12,78,133));
        Block->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        Block->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
        Block->SetGenerateOverlapEvents(false);
        Block->SetCanEverAffectNavigation(false);
        Block->ComponentTags.Add(MarketRoutes::GateDoor);
        Block->RegisterComponent();
    }
}

void AMarketSquare::UpdateDoors(float Dt)
{
    const auto* PC=GetWorld()->GetFirstPlayerController();
    if(!PC || !PC->GetPawn() || Doors.Num()!=2) return;
    const V Offset=GetActorTransform().InverseTransformPosition(PC->GetPawn()->GetActorLocation())-
        V(MarketRoutes::GateX,0,0);
    if(!bOpening && Offset.SizeSquared2D()<FMath::Square(628.) && FMath::Abs(Offset.Y)<458)
    {
        if(DoorTravel==0) Swing=Offset.X<0 ? 1 : -1;
        bOpening=true;
    }
    if(bOpening && Offset.SizeSquared2D()>FMath::Square(702.)) bOpening=false;
    const float NewValue=FMath::FInterpConstantTo(DoorTravel,bOpening ? 1.f:0.f,Dt,bOpening?1.24f:.85f);
    if(NewValue==DoorTravel) return;
    DoorTravel=NewValue;
    const float Angle=Swing*90.f*FMath::SmoothStep(0.f,1.f,DoorTravel);
    for(int I=0;I<2;++I) Doors[I]->SetRelativeRotation(FRotator(0,I?Angle:-Angle,0));
}

// A gathering circle on the orchard side. Leave the gate axis clear on
// both sides of the fire and keep seats behind the dark ring of paving.
void FMarketBuilder::FireCourt()
{
    Frame(MarketRoutes::Hearth);
    Solid(V(0,0,70),V(296,296,140),false);
    FRandomStream Coals(3594);
    Town.Ring(V::ZeroVector,207,196,13,24,Stone);
    Town.Ring(V(0,0,13),164,156,19,24,Dark);
    for(int I=0;I<24;++I)
    {
        const double Angle=I*15.;
        const V Out=V::ForwardVector.RotateAngleAxis(Angle,V::UpVector);
        for(int K=0;K<2;++K)
        {
            const V D=Out.RotateAngleAxis(K*7.5,V::UpVector);
            Town.Box(D*(161-K*5)+V(0,0,23+K*19),V(49,41-K,19),
                Stone*Coals.FRandRange(.72f,1.19f),FRotator(0,Angle+K*7.5,0));
        }
        const V A=Out.RotateAngleAxis(-7.35,V::UpVector), B=Out.RotateAngleAxis(7.35,V::UpVector);
        const V Z(0,0,.4);
        for(double Radius : {227.,582.})
            Town.Quad(Z+A*Radius,Z+A*(Radius+9),Z+B*(Radius+9),Z+B*Radius,I%2 ? Sand : Brass);
    }
    Town.Ring(V(0,0,32),132,130,8,20,Iron);
    for(int K=0;K<54;++K)
    {
        V P(Coals.FRandRange(12,114),0,43);
        P=P.RotateAngleAxis(K*137.5,V::UpVector);
        Glass(EMarketGlow::Hearth).Gem(P,V(15,19,8),Dye(K%3 ? 0xca3512:0xff8d1c),5);
    }
    for(int K=0;K<12;++K)
    {
        const V D=V::ForwardVector.RotateAngleAxis(30.*K,V::UpVector);
        const V A=D*105+V(0,0,52),B=D.RotateAngleAxis(47,V::UpVector)*27+V(0,0,123+K%3*16);
        Town.Rafter(A,B,25,K%3 ? Dark : Bronze);
        Town.Beam(A-(B-A)*.02,A,21,Sand*.61f);
    }
    LightAt(V(0,0,185),Dye(0xff8933),1040,121000,EMarketGlow::Hearth);
    Flush();
    for(int Angle : {56,102,133,227,258,304})
    {
        const V D=V::ForwardVector.RotateAngleAxis(Angle,V::UpVector);
        Bench(MarketRoutes::Hearth+D*675,Angle);
    }
    Flush();
}
