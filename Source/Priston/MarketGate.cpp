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
        // A tall pair of recessed arrow windows breaks up the gate drums.
        const V Drum(0,405*S,0);
        for(int A=0;A<8;++A)
        {
            const FRotator Rot(0,45*A,0);
            const V Out=Rot.RotateVector(V::ForwardVector);
            const V Slit=Drum+Out*192+V(0,0,463);
            Town.Box(Slit,V(21,49,172),Dark,Rot);
            Glass(EMarketGlow::Late).Box(Slit+Out*12,V(6,21,139),Dye(0x443623),Rot);
            for(int Z:{-1,1})
                Town.Box(Slit+V(0,0,Z*89),V(39,81,18),Light,Rot);
            Town.Box(Drum+Out*210+V(0,0,745),V(12,58,13),Brass,Rot);
            Town.Rafter(Drum+Out*176+V(0,0,583),Drum+Out*212+V(0,0,640),17,Stone);
        }
        for(int Z:{320,621,777})
            Town.Ring(Drum+V(0,0,Z),Z==777?211:191,Z==777?211:190,10,20,Z==621?Jade:Bronze);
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
    // A surviving section of the old defences along the approach to the
    // orchard. The two short returns meet a pair of capped end towers.
    constexpr int End=MarketRoutes::WallEnd;
    Wall(-End,-508);
    Wall(508,End);
    for(int S : {-1,1})
    {
        Frame(V(X,S*End,0));
        Solid(V(0,0,319),V(391,391,638));
        Town.Ring(V(0,0,0),239,221,72,16,Stone);
        Town.Ring(V(0,0,72),227,221,22,16,Light);
        Town.Ring(V(0,0,94),208,194,461,16,Stone*.83f);
        for(int K=0;K<13;++K)
        {
            const double Radius=211.-K;
            Town.Ring(V(0,0,96+K*35),Radius,Radius-1,32,16,Stone*Quarry.FRandRange(.87f,1.1f));
        }
        Town.Ring(V(0,0,548),204,239,52,16,Stone);
        Town.Ring(V(0,0,600),246,246,25,16,Light);
        for(int K=0;K<12;++K)
        {
            const V D=V::ForwardVector.RotateAngleAxis(K*30,V::UpVector);
            Town.Box(D*211+V(0,0,545),V(39,29,92),Light,FRotator(0,K*30,0));
            Town.Plank(D*155+V(0,0,679),V(33,31,114),Dark,FRotator(0,K*30,0));
        }
        Town.Ring(V(0,0,623),180,180,118,16,Oak);
        for(int K=0;K<8;++K)
        {
            Frame(V(X,S*End,0),K*45.);
            Town.Box(V(-209,0,411),V(14,25,96),Dark);
            Town.Box(V(-212,0,466),V(17,50,11),Light);
            Town.Box(V(-212,0,358),V(17,50,11),Stone);
            Glass(EMarketGlow::Evening).Box(V(-217,0,414),V(5,14,78),Dye(0x384348));
        }
        Frame(V(X,S*End,0));
        Spire(V(0,0,734),257,325,Dye(0x374654));
        Flush();
        for(int Side : {-1,1}) Bench(V(X+Side*327,S*End,0),Side>0 ? 180:0);
        Flush();
    }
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
            for(int Z:{31,143,241})
            {
                Timberwork.Ring(V(14*Face,-S*9,Z-15),9,9,30,10,Iron);
                Timberwork.Ring(V(14*Face,-S*9,Z+13),10,10,6,10,Gilt);
            }
            Timberwork.Rafter(V(14*Face,-S*19,41),V(14*Face,-S*125,133),10,Iron);
            Timberwork.Rafter(V(14*Face,-S*125,153),V(14*Face,-S*19,233),10,Iron);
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
        if(I%3==0)
        {
            Town.Ring(Out*161+V(0,0,45),12,9,31,8,Iron);
            Town.Gem(Out*161+V(0,0,76),V(10),Brass);
        }
        Town.Beam(A*159+V(0,0,61),B*159+V(0,0,61),8,Iron);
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
        for(int S:{-1,1})
        {
            Town.Box(V(14,77*S,86),V(8,17,46),Jade);
            Town.Gem(V(10,77*S,92),V(5),Brass);
        }
        for(int K=0;K<4;++K)
        {
            const V Log(8,-28+19*K,11);
            Town.Beam(Log-V(35,0,0),Log+V(35,0,0),16,Oak);
            Town.Beam(Log-V(36,0,0),Log-V(33,0,0),13,Sand);
        }
    }
    Flush();
}
