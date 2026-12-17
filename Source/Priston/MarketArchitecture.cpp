#include "MarketBuilder.h"
#include "SunwellSurvey.h"
#include "MarketPlaces.h"
#include "MarketRoutes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace MarketArt;

// A semicircle of individual voussoirs with projecting keystone. Faces local -X.
void FMarketBuilder::Arch(V P, double Radius, double Thickness, C Tint, int Stones)
{
    for (int I=0; I<Stones; ++I)
    {
        const double Depth = Thickness*(I==Stones/2 ? 1.35 : 1);
        const V X(Depth,0,0);
        const C Block=Tint*Dice.FRandRange(.77f,1.1f);
        // Sample inside each stone so the course and keystone stay in place.
        constexpr int Cuts=3;
        auto Radial=[&](int J)
        {
            const double A=(I+.018+.964*J/Cuts)*UE_DOUBLE_PI/Stones;
            return V(0,FMath::Cos(A),FMath::Sin(A));
        };
        for(int J=0;J<Cuts;++J)
        {
            const V R=Radial(J), S=Radial(J+1);
            const V A0=P+R*Radius-X, B0=P+S*Radius-X;
            const V A1=A0+R*Depth, B1=B0+S*Depth;
            Town.Quad(A0,B0,B1,A1,Block);
            Town.RoundQuad(A1,B1,B1+X,A1+X,Block,R,S);
            Town.RoundQuad(B0,A0,A0+X,B0+X,Block,-S,-R);
            if(J==0) Town.Quad(A0,A1,A1+X,A0+X,Block);
            if(J==Cuts-1) Town.Quad(B1,B0,B0+X,B1+X,Block);
        }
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
    Town.Gem(P+V(-26,14,107),V(7,6,8),Gold,14);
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
        Town.RoundedBox(Sign+V(0,6*S,0),V(70,3,49),Style%2 ? Jade : Dye(0x803d30),1.0);
        Town.RoundedBox(Sign+V(0,0,S*28),V(84,14,6),Brass,1.0);
        const V Center=Sign+V(0,S*9,0);
        if(Style%3==0) // tankard
        {
            Town.RoundedBox(Center,V(24,4,29),Gold,1.0);
            Town.RoundedBox(Center+V(0,0,14),V(27,5,6),Linen,1.0);
            Town.RoundedBox(Center+V(14,0,0),V(9,3,15),Brass,1.0);
        }
        else if(Style%3==1)
            Town.Gem(Center,V(13,3,21),Gold,10);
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
    const bool Tavern=Pos.Equals(MarketPlaces::Tavern,1.);
#if !UE_BUILD_SHIPPING
    if(bPlay) SunwellSurvey::Register(Pos,Yaw,Tavern?5:Type,Style);
#endif
    Solid(V(0,0,Height*.5),V(556,Width,Height),true,false,Tavern?MarketPlaces::InnTag:NAME_None);
    PlaceModel(Tavern ? Owner.SunBell.Get():Homes[Type],Pos,Yaw,V(W,1,H),Owner.CraftPaint);

    // The panes sit between the inset backing and the leadwork in the FBX.
    // Animate them with the existing staggered evening lights.
    Town.Frame.SetScale3D(V(1,W,H));
    // Match the clay pot mouth in Scripts/craft_models.py (Blender X,Y are
    // local Y,X). Select occupied homes without perturbing the layout seed.
    if(Style==8 || Style==2 || (Inner && Style==6))
    {
        constexpr double Eaves[]={578,554,794,794,578};
        constexpr double Rise[]={379,338,406,370,289};
        Flues.Add(Town.Frame.TransformPosition(V(109,235,Eaves[Type]+Rise[Type]*.35+338)));
    }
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
    if(Tavern)
    {
        Town.RoundedBox(V(-463,0,293),V(24,359,51),Jade,3.8);
        for(int S : {-1,1}) Town.RoundedBox(V(-466,0,293+S*27),V(27,379,6),Brass,2.0);
        Inscribe(V(-478,0,293),TEXT("SUN & BELL"),313,Linen);
        // Shielded porch light on the same dusk schedule as the street.
        LightAt(V(-436,47,176),Dye(0xffcd91),364,56000,EMarketGlow::Lantern);
        for(int S:{-1,1})
        {
            Town.RoundedBox(V(-466,S*178,293),V(30,12,55),Brass,2);
            Town.Gem(V(-483,S*169,293),V(4,6,7),Gold);
            Town.Plank(V(-418,S*163,266),V(102,9,12),Oak);
            Town.Rafter(V(-335,S*163,206),V(-421,S*163,267),9,Bronze);
            Town.RoundedBox(V(-319,S*108,103),V(41,22,207),Jade,3);
            for(int Z:{12,181,197}) Town.Plank(V(-319,S*108,Z),V(47,30,8),Brass);
        }
    }
    TradeSign(V(-287,0,0),Style);
    if(Tavern) CellarRack();
    else
    {
        // The lot, not the generation order, determines the owner's trim.
        const int Lot=Style+FMath::Abs(FMath::RoundToInt(Pos.X/67+Pos.Y/41));
        const C Paint=Lot%3==0?Poppy:Lot%3==1?Jade:Dye(0x395879);
        for(int S:{-1,1})
        {
            const V Lintel(-310,207*S,234);
            Town.Box(Lintel,V(26,174,14),Paint);
            for(int J:{-1,1})
                Town.Rafter(Lintel+V(16,J*75,-42),Lintel+V(-7,J*62,-4),9,Bronze);
            if(Lot%3==1)
                for(int K=-2;K<=2;++K)
                    Town.Box(V(-342,S*212+K*29,520),V(14,17,17),Paint,FRotator(0,0,45));
        }
        if(Lot%4==0 || Lot%4==2)
        {
            const int Y=Lot%4==0 ? -205:205;
            Town.Plank(V(319,Y,293),V(99,222,15),Oak);
            Town.Plank(V(365,Y,371),V(11,231,9),Paint);
            for(int J=-3;J<=3;++J) Town.Box(V(365,Y+J*35,333),V(9,10,77),Paint);
            for(int J:{-1,1}) Town.Rafter(V(282,Y+J*87,226),V(359,Y+J*87,289),13,Bronze);
        }
    }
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
        Town.Ring(P+V(0,0,K*Height/12),R(K/12.)+6,R((K+1)/12.),Height/12,36,Slate*Dice.FRandRange(.74f,1.1f));
    }
    Town.Ring(P+V(0,0,Height),9,4,75,8,Brass);
    Town.Gem(P+V(0,0,Height+21),V(19),Gold,14);
}

void FMarketBuilder::Tower(V P, double Radius, double Height, bool Belfry)
{
    Frame(P);
    Solid(V(0,0,Height*.5),V(Radius*1.77,Radius*1.77,Height));
    Town.Ring(V::ZeroVector,Radius*1.08,Radius,61,36,Stone);
    Town.Ring(V(0,0,61),Radius,Radius*.96,Height-61,36,Belfry?Light:Stone);
    for (int I=1; I<8; ++I)
        Town.Ring(V(0,0,I*Height/8),Radius+3,Radius,13,36,Stone*.81f);
    Town.Ring(V(0,0,Height-42),Radius,Radius*1.13,43,36,Oak);
    Town.Ring(V(0,0,Height),Radius*1.14,Radius*1.14,22,36,Sand);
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
            const V Crown(-Radius+26,0,Height+202);
            Town.Rafter(Crown+V(0,-76,-71),Crown+V(0,-22,7),14,Jade);
            Town.Rafter(Crown+V(0,76,-71),Crown+V(0,22,7),14,Jade);
            Town.Beam(Crown,Crown-V(0,0,38),6,Gold);
            Town.Gem(Crown-V(0,0,44),V(12,12,21),Gold,8);
            Town.Box(V(-Radius,0,823),V(14,88,118),Jade);
            for(int Q:{-1,1})
                Town.Box(V(-Radius-10,0,823+Q*40),V(9,66,7),Gold);
            Town.Box(V(-Radius-9,0,823),V(12,41,41),Sand,FRotator(0,0,45));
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
                if (K%15==0)
                {
                    Town.Gem(Dial+N*89-V(6,0,0),V(6,7,7),Gold,5);
                    // Riveted quarter plates sit outside the hands' sweep.
                    const V Tip=Dial+N*133, Tangent=Radial(K+15);
                    for(int S:{-1,1})
                        Town.Beam(Tip+N*14,Tip+Tangent*(S*24)-N*7,7,Brass);
                    Town.Gem(Tip-V(4,0,0),V(8,9,9),Linen,8);
                }
            }
            Owner.AddDial(FTransform(Town.Frame.GetRotation(),Town.Frame.TransformPosition(Dial)));
        }
        Height += 224;
    }
    Town.Ring(V(0,0,Height+2),Radius*1.24,Radius*1.24,25,12,Oak);
    Spire(V(0,0,Height+26),Radius*1.32,Radius*(Belfry ? 3.1 : 2.),Dye(Belfry?0x327575:0x454650));
    Flush();
}

void FMarketBuilder::Landmarks()
{
    PlaceModel(Owner.SunGate,V(MarketRoutes::GateX,0,0),180,V::OneVector,Owner.Paint);
    CurtainWall();
    Owner.BuildDoors(bPlay);
    Frame(V(3940,0,0));
    PlaceModel(Owner.Cathedral,V(3940,0,0),0,V::OneVector,Owner.Paint);
    // Five pointed clerestory bays per aisle. Gold mullions separate
    // coloured glass, with carved springers between bays.
    const C Sapphire=Dye(0x285e83);
    for(int S:{-1,1})
    {
        // Crest the nave with folded copper leaves. The lower arcades
        // carry two enamel pendants either side of the mariners' rose.
        const V Ridge(-49,0,1456), Footing(-49,S*429,985);
        Town.Rafter(Ridge,Footing,26,Jade);
        for(int I=1;I<=5;++I)
        {
            const V Tip=FMath::Lerp(Ridge,Footing,I/6.);
            Town.Ring(Tip,18,10,43,8,Jade);
            Town.Ring(Tip+V(0,0,41),15,1,30,8,Brass);
            Town.Gem(Tip-V(12,0,0),V(14),Gold,8);
        }
        const V Crest(-44,S*313,982);
        Town.Box(Crest,V(56,117,24),Light);
        for(int J:{-1,1})
        {
            Town.Rafter(Crest+V(0,J*49,-10),Crest-V(0,0,178),14,Brass);
            Town.Rafter(Crest+V(0,J*49,-10),Crest+V(0,J*49,-123),14,Light);
            Town.Rafter(Crest+V(0,J*49,-123),Crest-V(0,0,178),14,Light);
        }
        Town.Box(Crest+V(18,0,-71),V(54,94,125),Sapphire);
        Town.Gem(Crest-V(20,0,70),V(14,22,37),Gold,8);
        Town.Gem(Crest-V(0,0,189),V(15,17,27),Jade,8);
        for(int I=1;I<=5;++I)
        {
            const V Pane(243+248*I,S*893,350);
            for(int J:{-1,1})
            {
                const V Foot=Pane+V(J*22,S*3,0);
                Glass(EMarketGlow::Evening).Box(Foot,V(35,9,240),J==S?Jade:Sapphire);
                Town.Box(Foot+V(J*25,S*8,0),V(10,22,256),Light);
                Town.Rafter(Foot+V(J*24,S*8,119),Pane+V(0,S*8,177),13,Light);
                Town.Rafter(Foot+V(J*18,S*11,22),Pane+V(0,S*11,88),6,Brass);
            }
            Town.Box(Pane+V(0,11*S,-131),V(137,43,19),Stone);
            Town.Box(Pane+V(0,S*9,0),V(8,8,259),Gold);
            Town.Gem(Pane+V(0,S*12,126),V(22,7,23),Jade,10);
        }
        // Recessed rose on the east wall faces the far approach.
        const V End(1644,622*S,327);
        Town.Box(End,V(26,202,386),Dark);
        for(int J=-1;J<=1;++J)
        {
            const V R=End+V(15,J*57,0);
            Glass(EMarketGlow::Late).Box(R,V(10,46,338),J==0?Sapphire:Jade);
            Town.Box(R+V(8,0,31),V(15,53,8),Gold);
        }
        for(int J:{-1,1})
        {
            Town.Box(End+V(9,J*119,0),V(54,26,431),Light);
            Town.Rafter(End+V(9,J*121,201),End+V(9,0,289),28,Light);
        }
    }
    for(int K=-2;K<=2;++K)
    {
        const V Pier(1646,K*173,484);
        Town.Box(Pier,V(71,41,968),Stone);
        for(int Z:{130,449,855,967})
            Town.Box(Pier+V(0,0,Z-484),V(93,67,26),Light);
        Town.Ring(Pier+V(0,0,495),47,4,120,8,Jade);
    }
    Solid(V(813,0,731),V(1720,903,1462));
    for (int S : {-1,1})
    {
        Town.Ring(V(128,S*658,2150),4,3,81,10,Brass);
        Town.Gem(V(128,S*658,2235),V(7),Gold);
        Solid(V(129,S*663,734),V(526,479,1468));
        Solid(V(1005,S*677,322),V(1304,557,644));
        LightAt(V(-365,S*635,528),Dye(0xffbe79),858,77700,EMarketGlow::Lantern);
        Lantern(V(-109,S*268,214),.85,546,39000);
    }
    LightAt(V(-258,0,926),Dye(0x78cfff),650,80400,EMarketGlow::Lantern);
    Flush();
}

// The west bay is set back from the tavern door and its approach.
// Work in rigid local centimetres, independent of the facade's scale.
void FMarketBuilder::CellarRack()
{
    const FTransform Facade=Town.Frame;
    const FRandomStream SavedDice=Dice;
    Town.Frame.SetScale3D(V::OneVector);
    const FTransform Wall=Town.Frame;
    Solid(V(-391,-224,96),V(135,210,192),false);
    Solid(V(-487,-127,40),V(68,71,80),false);
    const C Ash=Dye(0x91704f);
    const C Rivet=Dye(0x756b57);
    for(int X:{-444,-352})
    {
        for(int Side:{-1,1})
        {
            const V Foot(X,-224+Side*98,0), Beam(X,-224+Side*90,110);
            Town.Plank(Foot+V(0,0,22),V(15,16,44),Oak);
            Town.Rafter(Foot+V(0,0,32),Beam,11,Ash);
            for(double T:{.1,.87})
                Town.Gem(FMath::Lerp(Foot+V(0,0,32),Beam,T)-V(6,0,0),V(2,3,3),Rivet,7);
        }
        Town.Plank(V(X,-224,42),V(19,211,13),Ash);
    }
    for(int Side:{-1,1})
    {
        Town.Rafter(V(-445,-224+98*Side,35),V(-354,-224+91*Side,105),8,Ash);
        Town.Plank(V(-400,-224+90*Side,107),V(105,11,9),Oak);
    }
    for(int Y:{-311,-227,-137}) Town.Plank(V(-397,Y,28),V(120,14,12),Bronze);
    for(const V Centre : {V(-350,-268,87),V(-350,-181,87),V(-355,-225,161)})
    {
        Town.Frame=FTransform(FQuat::FindBetweenNormals(V::UpVector,-V::ForwardVector),Centre)*Wall;
        Barrel(V::ZeroVector,.98);
        Town.Frame=Wall;
        // The cooper's chalk marks, chocks and oak bungs.
        Town.Beam(Centre-V(96,0,-12),Centre-V(99,0,-12),6,Sand);
        for(int I:{-1,1}) Town.Beam(Centre+V(-98,10*I,2),Centre+V(-98,15*I,9),1.1,Linen);
        const V Tap=Centre-V(96,0,17);
        Town.Beam(Tap+V(4,0,0),Tap-V(17,0,0),6,Brass);
        Town.Ring(Tap-V(16,0,10),2.1,3.2,10,10,Brass);
        Town.Ring(Tap-V(13,0,0),1.5,1.5,8,9,Iron);
        Town.Plank(Tap+V(-13,0,8),V(3,13,3),Ash);
    }
    Barrel(V(-487,-127,0),.82);
    // A climbing vine with folded leaves tucked under the jetty.
    FRandomStream Vine(3741);
    for(int J=0;J<15;++J)
    {
        V P(-309.,-335.+J*7,304.);
        int Length=Vine.RandRange(6,25);
        for(int K=0;K<Length;++K)
        {
            const V Step=P+V(Vine.FRandRange(-3,3),Vine.FRandRange(-5,5),-9);
            Town.Beam(P,Step,1.2,Bronze);
            V Axis(-3,K%2 ? 8. : -8.,-11.);
            const V Side=(Axis^V::ForwardVector)*.43;
            const V Mid=Step+Axis*.55;
            const C Blade=FMath::Lerp(Dye(0x20391d),Dye(0x678143),Vine.FRand());
            for(int S:{-1,1})
            {
                const V A=Mid+Side*S+V(2,0,0);
                Town.Face(Step,A,Step+Axis,Blade);
                Town.Face(Step,Step+Axis,A,Blade);
            }
            P=Step;
        }
    }
    Town.Frame=Facade;
    Dice=SavedDice;
}
