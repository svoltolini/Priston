#include "MarketBuilder.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace MarketArt;

// A semicircle of individual voussoirs with projecting keystone. Faces local -X.
void FMarketBuilder::Arch(V P, double Radius, double Thickness, C Tint, int Stones)
{
    for (int I=0; I<Stones; ++I)
    {
        const double A = (I+.018)*UE_DOUBLE_PI/Stones, B = (I+.982)*UE_DOUBLE_PI/Stones;
        const V R(0,FMath::Cos(A),FMath::Sin(A)), S(0,FMath::Cos(B),FMath::Sin(B));
        const double Depth = Thickness*(I==Stones/2 ? 1.35 : 1);
        const V X(Depth,0,0);
        const V A0=P+R*Radius-X, B0=P+S*Radius-X;
        const V A1=A0+R*Depth, B1=B0+S*Depth;
        const C Block=Tint*Dice.FRandRange(.77f,1.1f);
        Town.Quad(A0,B0,B1,A1,Block);
        Town.Quad(A1,B1,B1+X,A1+X,Block);
        Town.Quad(B0,A0,A0+X,B0+X,Block);
        Town.Quad(A0,A1,A1+X,A0+X,Block);
        Town.Quad(B1,B0,B0+X,B1+X,Block);
    }
}

void FMarketBuilder::Window(V P, C Shutter, bool Flowers)
{
    Town.Plank(P,V(16,106,143),Dark);
    const int Room=Candle.RandRange(0,3);
    auto& Pane=Room==3 ? Town : Glass(EMarketGlow(Room));
    Pane.Box(P+V(-9,0,0),V(6,88,122),Dye(0x375359)*Candle.FRandRange(.65f,1.2f));
    for(int S : {-1,1})
    {
        for(int I=-1;I<=1;++I)
            Town.Box(P+V(-6,S*74+I*12,0),V(10,11,123),Shutter*Dice.FRandRange(.8f,1.22f));
        for(int H : {-44,44}) Town.Plank(P+V(-13,S*74,H),V(6,37,7),Oak);
        Town.Rafter(P+V(-13,S*60,-40),P+V(-13,S*87,40),5,Oak);
        Town.Plank(P+V(-15,S*45,0),V(9,7,132),Bronze);
        // Leaded diamond panes, clipped to the rectangular frame.
        for(int I=-1; I<=1; ++I)
            Town.Beam(P+V(-13,-43,I*39-S*20),P+V(-13,43,I*39+S*20),2.7,Iron);
    }
    Town.Plank(P+V(-16,0,0),V(8,6,127),Bronze);
    Town.Plank(P+V(-16,0,21),V(7,91,6),Bronze);
    Town.Box(P+V(-18,0,-72),V(40,126,12),Stone);
    Town.Plank(P+V(-11,0,72),V(26,127,10),Oak);
    if (Flowers) Planter(P+V(-25,0,-62),6,Dice.FRand()<.5 ? Poppy : Linen);
}

void FMarketBuilder::Entry(V P, C Wood, int Style)
{
    // Recessed round-headed door, hand-set boards and hammered iron straps.
    Town.Plank(P+V(-5,0,90),V(12,155,178),Dark);
    for(int K=-4; K<=4; ++K)
    {
        double H=158+FMath::Sqrt(70.*70-K*K*225.);
        Town.Box(P+V(-14,15*K,H*.5),V(10,14.3,H),Wood*Dice.FRandRange(.77f,1.12f));
    }
    for(int S : {-1,1})
    {
        for(int K=0; K<5; ++K)
            Town.Box(P+V(-15,S*82,16+32*K),V(33,27,31),Stone*Dice.FRandRange(.74f,1.12f));
        for(int Z : {50,142})
        {
            Town.Box(P+V(-21,S*43,Z),V(6,49,9),Iron);
            for(int Y : {27,56}) Town.Gem(P+V(-25,S*Y,Z),V(3),Brass,4);
        }
    }
    Arch(P+V(-9,0,158),68,25,Stone,11);
    Town.Gem(P+V(-26,14,107),V(7,6,8),Gold,6);
    Town.Box(P+V(-25,0,6),V(85,219,12),Stone);
    Town.Box(P+V(-24,0,15),V(49,184,8),Light);
    TradeSign(P,Style);
}

void FMarketBuilder::TradeSign(V P, int Style)
{
    // A hanging trade sign, with relief on both sides for the two directions of travel.
    Town.Beam(P+V(-8,-111,256),P+V(-150,-111,256),8,Iron);
    Town.Beam(P+V(-8,-111,213),P+V(-73,-111,256),7,Iron);
    const V Sign=P+V(-104,-111,204);
    for(int S : {-1,1})
    {
        Town.Beam(Sign+V(S*23,0,27),Sign+V(S*23,0,52),3,Brass);
        Town.Box(Sign+V(0,6*S,0),V(70,3,49),Style%2 ? Jade : Dye(0x803d30));
        Town.Box(Sign+V(0,0,S*28),V(84,14,6),Brass);
        const V Center=Sign+V(0,S*9,0);
        if(Style%3==0) // tankard
        {
            Town.Box(Center,V(24,4,29),Gold);
            Town.Box(Center+V(0,0,14),V(27,5,6),Linen);
            Town.Box(Center+V(14,0,0),V(9,3,15),Brass);
        }
        else if(Style%3==1)
            Town.Gem(Center,V(13,3,21),Gold,4);
        else
            for(int K=-1; K<=1; ++K) Town.Gem(Center+V(K*14,0,K?0:7),V(8,4,11),Sand,6);
    }
    Town.Plank(Sign,V(81,10,56),Oak);
    Town.Beam(P+V(0,119,220),P+V(-68,119,220),7,Iron);
    Lantern(P+V(-68,119,179),.47,375,27600);
}

// FBX fronts point along Blender -Y. Rotate them onto our local -X street
// axis. Collision stays separate from the bevels, projecting bays and tiles.
void FMarketBuilder::PlaceModel(UStaticMesh* Asset, V P, double Yaw, V Scale,
    UMaterialInterface* Surface, USceneComponent* Parent)
{
    if (!Asset) return;
    auto* Mesh=NewObject<UStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    Mesh->SetupAttachment(Parent ? Parent : Owner.GetRootComponent());
    Mesh->SetMobility(EComponentMobility::Static);
    Mesh->SetStaticMesh(Asset);
    Mesh->SetRelativeTransform(FTransform(FRotator(0,Yaw+90,0),P,Scale));
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    for (int I=0; I<Mesh->GetNumMaterials(); ++I) Mesh->SetMaterial(I,Owner.ClimateMaterial(Surface));
    Mesh->RegisterComponent();
}

void FMarketBuilder::House(V Pos, double Yaw, int Style, double Width, bool Inner)
{
    // Keep the gallery and twin dormers flanking the pottery. Gables break
    // up the longer rooflines along the outer walls and the cathedral bank.
    const int Type=Style==8 || Style==11 ? 3 : Style==4 || Style==9 ? 4 : Style%3;
    const bool Tall=Type==2 || Type==3;
    UStaticMesh* Homes[]={Owner.Guildhall,Owner.Weaver,Owner.Malthouse,Owner.CountingHouse,Owner.Dyers};
    const double H=Dice.FRandRange(.93f,1.08f);
    const double W=Width/660.;
    Frame(Pos,Yaw);
    const double Height=H*(Tall ? 794. : 571.);
    Solid(V(0,0,Height*.5),V(556,Width,Height));
    PlaceModel(Homes[Type],Pos,Yaw,V(W,1,H),Owner.CraftPaint);

    // The panes sit between the inset backing and the leadwork in the FBX.
    // Animate them with the existing staggered evening lights.
    Town.Frame.SetScale3D(V(1,W,H));
    auto Pane=[&](V Center, bool Side=false)
    {
        const int Room=Candle.RandRange(0,3);
        auto& Parts=Room==3 ? Town : Glass(EMarketGlow(Room));
        Parts.Box(Center,Side ? V(88,3,122) : V(3,88,122),
            Dye(0x354b4e)*Candle.FRandRange(.72f,1.23f));
    };
    for(int S : {-1,1})
    {
        Pane(V(-291,207*S,148));
        Pane(V(-10,359*S,420),true);
    }
    for(int Row=0;Row<=(Tall ? 1 : 0);++Row)
    {
        const double Z=420+Row*239;
        for(int X : {-214,0,214})
        {
            Pane(V(Type==4 && X==0 ? -447 : -335,X,Z));
            Pane(V(291,X,Z));
        }
    }
    if(Type==1)
        for(int S : {-1,1}) Pane(V(-320,S*154,625));
    else if(Type==3) Pane(V(-407,0,904));
    else Pane(V(-341,0,Type==2 ? 877 : 661));
    TradeSign(V(-287,0,0),Style);
    if(Inner)
    {
        Planter(V(-313,207,84),6,Style%2?Linen:Poppy);
        if (Type==0) Planter(V(-458,-132,370),8,Poppy);
        if (Style%2==1) Ivy(V(-344,321,Tall ? 745:519),10);
    }
    Flush();
}

void FMarketBuilder::Spire(V P, double Radius, double Height, C Slate)
{
    for (int K=0; K<12; ++K)
    {
        auto R = [Radius](double T){ return 7 + Radius*FMath::Pow(1.-T,1.45); };
        Town.Ring(P+V(0,0,K*Height/12),R(K/12.)+6,R((K+1)/12.),Height/12,12,Slate*Dice.FRandRange(.74f,1.1f));
    }
    Town.Ring(P+V(0,0,Height),9,4,75,8,Brass);
    Town.Gem(P+V(0,0,Height+21),V(19),Gold,8);
}

void FMarketBuilder::Tower(V P, double Radius, double Height, bool Belfry)
{
    Frame(P);
    Solid(V(0,0,Height*.5),V(Radius*1.77,Radius*1.77,Height));
    Town.Ring(V::ZeroVector,Radius*1.08,Radius,61,12,Stone);
    Town.Ring(V(0,0,61),Radius,Radius*.96,Height-61,12,Belfry?Light:Stone);
    for (int I=1; I<8; ++I)
        Town.Ring(V(0,0,I*Height/8),Radius+3,Radius,13,12,Stone*.81f);
    Town.Ring(V(0,0,Height-42),Radius,Radius*1.13,43,12,Oak);
    Town.Ring(V(0,0,Height),Radius*1.14,Radius*1.14,22,12,Sand);
    if (Belfry)
    {
        Frame(P,180);
        Entry(V(-Radius,0,0),Dye(0x72462c),1);
        for(int J=0;J<8;++J)
        {
            Frame(P,45.*J+22.5);
            Town.Box(V(-Radius+6,0,361),V(58,43,722),Stone);
            Town.Box(V(-Radius+6,0,74),V(84,73,148),Light);
            Town.Box(V(-Radius+6,0,718),V(69,58,31),Light);
            Frame(P,45.*J);
            const V Lancet(-Radius,0,450);
            Town.Plank(Lancet,V(11,85,212),Dark);
            Glass(EMarketGlow::Evening).Box(Lancet-V(7,0,0),V(8,74,193),Dye(0x385563));
            Town.Box(Lancet-V(13,0,0),V(9,7,201),Brass);
            Town.Box(Lancet-V(11,0,106),V(40,130,15),Light);
            Arch(Lancet+V(0,0,103),39,18,Stone,9);
        }
        Frame(P);
        // A bronze bell suspended in an open timber lantern.
        Town.Ring(V(0,0,Height+73),93,62,28,14,Brass);
        Town.Ring(V(0,0,Height+101),62,43,86,14,Gold);
        Town.Gem(V(0,0,Height+74),V(21),Iron,6);
        Town.Ring(V(0,0,Height+183),32,14,47,8,Brass);
        for(int J=0;J<8;++J)
        {
            const V N=V::ForwardVector.RotateAngleAxis(J*45.,V::UpVector);
            const V B=N*(Radius*.85)+V(0,0,Height+22);
            Town.Ring(B,16,14,203,8,Oak);
            Town.Ring(B,23,19,23,8,Bronze);
            Town.Ring(B+V(0,0,174),18,24,26,8,Brass);
        }
        for(int J=0; J<4; ++J)
        {
            Frame(P,J*90.);
            // Enamel faces, gilt chapter rings and a fine outer minute scale.
            const V Dial(-Radius-7,0,Height-163);
            auto Radial=[](int K){return V::UpVector.RotateAngleAxis(-6.*K,V::ForwardVector);};
            for(int K=0; K<60; ++K)
            {
                const V N=Radial(K), M=Radial(K+1);
                // A flat clock needs a deep seat where the round tower curves
                // away. Wrap the stone drum into the wall behind the brass rim.
                auto Band=[&](double X1,double R1,double X2,double R2,C Tint)
                {
                    const V A=Dial+V(X1,0,0), B=Dial+V(X2,0,0);
                    Town.Quad(A+N*R1,B+N*R2,B+M*R2,A+M*R1,Tint);
                };
                Band(-3,130,7,133,Brass);
                Band(7,133,15,129,Bronze);
                Band(15,129,24,136,Light);
                Band(24,136,92,136,Stone);
                Town.Face(Dial,Dial+N*129,Dial+M*129,Dye(0x102f42));
                for (int R : {84,123})
                {
                    const V P0=Dial-V(3,0,0);
                    const double Outer=R+(R==84 ? 2 : 7);
                    Town.Quad(P0+N*R,P0+N*Outer,P0+M*Outer,P0+M*R,Gold);
                }
                Town.Beam(Dial+N*(K%5?112:93)-V(5,0,0),Dial+N*118-V(5,0,0),K%5?2:7,Linen);
                if (K%15==0) Town.Gem(Dial+N*89-V(6,0,0),V(6,7,7),Gold,5);
            }
            Owner.AddDial(FTransform(Town.Frame.GetRotation(),Town.Frame.TransformPosition(Dial)));
        }
        Height += 224;
    }
    Town.Ring(V(0,0,Height+2),Radius*1.24,Radius*1.24,25,12,Oak);
    Spire(V(0,0,Height+26),Radius*1.32,Radius*(Belfry ? 3.1 : 2.),Dye(Belfry?0x327575:0x454650));
    Flush();
}

void FMarketBuilder::Ramparts()
{
    for (int Side=0; Side<4; ++Side)
    {
        Frame(V::ZeroVector,Side*90.);
        Solid(V(5850,0,271),V(120,11780,542));
        Town.Box(V(5850,0,270),V(120,11780,540),Stone);
        Town.Box(V(5850,0,531),V(172,11780,33),Sand);
        // Mortar lines and the occasional buttress break up the long curtain walls.
        FRandomStream Quarry(391+Side);
        for (int Course=0;Course<11;++Course)
        {
            for(int I=-57;I<=57;++I)
            {
                const int Y=I*101+50*(Course%2);
                const C Tint=Stone*Quarry.FRandRange(.77f,1.04f);
                Town.Box(V(5790,Y,Course*47+21),V(9,99,45),Tint);
            }
        }
        for (int J=-5;J<=5;++J)
        {
            if (Side==2 && J==0) continue;
            Town.Box(V(5774,J*1055,267),V(67,86,511),Stone);
            Town.Box(V(5771,J*1055,504),V(88,117,37),Light);
        }
        for (int J=-38; J<=38; ++J)
        {
            Town.Box(V(5850,J*151,585),V(154,87,80),Stone);
            Town.Box(V(5850,J*151,632),V(166,95,15),Light);
        }
        // Layered ridges with a continuous ground plane behind the parapets.
        Town.Box(V(10000,0,-127),V(8800,30000,135),Dye(0x455e43));
        Flush();
        Tower(V(5650,5650,0).RotateAngleAxis(Side*90.,V::UpVector),211,838,false);
    }
}

void FMarketBuilder::Landmarks()
{
    Frame(V(-5550,0,0),180);
    PlaceModel(Owner.SunGate,V(-5550,0,0),180,V::OneVector,Owner.Paint);
    for (int S : {-1,1}) Solid(V(0,S*405,410),V(354,365,820));
    Solid(V(0,0,320),V(174,476,640));
    for (int S : {-1,1})
    {
        for(int J=0; J<8; ++J)
        {
            Town.Box(V(219,S*(704+J*112),234),V(45,107,460),Stone);
            Town.Box(V(189,S*(704+J*112),471),V(71,113,33),Light);
        }
        Town.Beam(V(146,S*852,441),V(146,S*1058,441),13,Brass);
        Town.Box(V(141,S*955,300),V(12,163,281),Jade);
        Town.Face(V(135,S*955-82,160),V(135,S*955+82,160),V(135,S*955,91),Jade);
        for(int K : {-1,1})
        {
            Town.Beam(V(128,S*955,226),V(128,S*955+45*K,304),11,Gold);
            Town.Beam(V(128,S*955,382),V(128,S*955+45*K,304),11,Gold);
        }
    }
    Frame(V(3940,0,0));
    PlaceModel(Owner.Cathedral,V(3940,0,0),0,V::OneVector,Owner.Paint);
    Solid(V(813,0,731),V(1720,903,1462));
    for (int S : {-1,1})
    {
        Solid(V(129,S*663,734),V(526,479,1468));
        Solid(V(1005,S*677,322),V(1304,557,644));
        LightAt(V(-365,S*635,528),Dye(0xffbe79),858,77700,EMarketGlow::Lantern);
        Lantern(V(-109,S*268,214),.85,546,39000);
    }
    LightAt(V(-258,0,926),Dye(0x78cfff),650,80400,EMarketGlow::Lantern);
    Flush();
}
