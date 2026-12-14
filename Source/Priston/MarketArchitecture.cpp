#include "MarketBuilder.h"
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

void FMarketBuilder::Gallery(double X, double Level, double Width)
{
    const V Front(X-99,0,Level);
    Town.Plank(Front+V(43,0,0),V(115,Width*2+32,16),Bronze);
    for(int Z : {18,88}) Town.Plank(Front+V(0,0,Z),V(12,Width*2+20,10),Oak);
    for(int I=-6; I<=6; ++I)
    {
        const V P=Front+V(0,I*Width/6,0);
        Town.Plank(P+V(0,0,48),V(9,9,84),Bronze);
        if(I%3==0)
        {
            Town.Rafter(P,P+V(135,0,-73),14,Oak);
            Town.Gem(P+V(0,0,96),V(9,9,13),Brass,5);
        }
    }
    for(int S : {-1,1}) Town.Plank(Front+V(50,S*Width,88),V(105,10,10),Oak);
    Planter(Front+V(-14,0,68),8,Poppy);
}

// Ridge runs along local X. Each tile overlaps the course below it.
void FMarketBuilder::Roof(V Origin, double HalfWidth, double HalfDepth, double Rise, C Tile, bool Detailed)
{
    const int Rows=Detailed ? 14 : 9, Columns=Detailed ? 20 : 12;
    const V Ridge=Origin+V(0,0,Rise);
    for(int S : {-1,1})
    {
        const V Down(0,S*HalfWidth,-Rise), Across(S*HalfDepth,0,0);
        Town.Quad(Ridge-Across,Ridge+Across,Ridge+Across+Down,Ridge-Across+Down,Tile*.5f);
        Town.Quad(Ridge-Across+Down,Ridge+Across+Down,Ridge+Across,Ridge-Across,Oak);
        const V N = (Across^Down).GetSafeNormal();
        for (int I=0; I<Rows; ++I)
        {
            const V Start = Ridge-Across+Down*(double(I)/Rows);
            for(int K=0; K<Columns+(I%2); ++K)
            {
                const double X0=FMath::Max(0.,K-.5*(I%2)), X1=FMath::Min(double(Columns),K+1-.5*(I%2));
                const V A=Start+Across*((2*X0+.018)/Columns)+N*1.4;
                const V B=Start+Across*((2*X1-.018)/Columns)+N*1.4;
                const V Lap=Down*(1.04/Rows)+N*Dice.FRandRange(2.3f,5.5f);
                const C Glaze=Tile*Dice.FRandRange(.69f,1.23f);
                Town.Quad(A,B,B+Lap,A+Lap,Glaze);
                Town.Quad(A+Lap,B+Lap,B+Lap-N*6,A+Lap-N*6,Glaze*.58f);
            }
        }
        for(int End : {-1,1})
            Town.Rafter(Ridge+Across*End+V(0,0,3),Ridge+Down+Across*End,19,Oak);
        Town.Rafter(Ridge+Down-Across,Ridge+Down+Across,17,Oak);
    }
    for(int I=0;I<12;++I)
        Town.Box(Ridge+V(HalfDepth*(I-5.5)/6,0,7),V(HalfDepth/6+1,33,18),Tile*Dice.FRandRange(.7f,1.f));
}

void FMarketBuilder::House(V Pos, double Yaw, int Style, double Width, bool Inner)
{
    Frame(Pos,Yaw);
    const C Tiles[]={Dye(0x763b2d),Dye(0x45505c),Dye(0x984c32),Dye(0x4c5650),Dye(0x633938)};
    const C Wash[]={Dye(0xd8bd91),Dye(0xcba270),Dye(0xe0ceb2),Dye(0xb07855),Dye(0xb3aea0)};
    const C Shutters[]={Dye(0x3b5850),Dye(0x80402c),Dye(0x605241),Dye(0x425459)};
    const C Tile=Tiles[Style%5], Plaster=Wash[(Style*3+1)%5], Paint=Shutters[Style%4];
    const double W=Width*.5, D=272, Front=-D-40;
    const bool Tall=Style%4==1, Balcony=Style%3==0;
    const double Floor=287, H=Floor+(Tall?466:246)+Dice.RandRange(-10,20);
    const bool CrossRoof=Style%4==2 || Style%4==3;
    const double Rise=(CrossRoof ? D+20 : W)*(Style%2 ? 1.11 : .85);
    Solid(V(0,0,H/2),V(2*D+10,Width,H));
    // The upper storeys project over the shop on exposed floor joists.
    Town.Box(V(0,0,Floor*.5),V(2*D,Width,Floor),Plaster*.8f);
    Town.Box(V(-20,0,(H+Floor)/2),V(2*D+40,Width,H-Floor),Plaster);
    for(int Z : {22,65})
    {
        const int Count=FMath::CeilToInt(Width/76);
        for(int J=0; J<Count; ++J)
            Town.Box(V(-D-7,-W+(J+.5)*Width/Count,Z),V(23,Width/Count-1,41),Stone*Dice.FRandRange(.68f,1.06f));
    }
    for(double Z : {Floor-12,Floor+10,H-8})
        Town.Plank(V(-25,0,Z),V(2*D+92,Width+39,17),Oak);
    for(int K=-5; K<=5; ++K)
        Town.Plank(V(-D-18,K*(W-21)/5,Floor-31),V(103,16,22),Bronze);
    if (Tall) Town.Plank(V(-22,0,Floor+222),V(2*D+73,Width+28,23),Oak);
    for(int S : {-1,1})
    {
        for (double Y : {W-10,109.})
        {
            Town.Plank(V(-D-5,S*Y,138),V(22,19,276),Oak);
            Town.Plank(V(Front-7,S*Y,(Floor+H)/2),V(24,19,H-Floor),Oak);
        }
        for(double X : {-D+4,0.,D-6})
            Town.Plank(V(X,S*W,H*.5),V(23,23,H),Oak);
        for(int J : {-1,1})
        {
            Town.Rafter(V(J*D,S*W,Floor+7),V(0,S*W,Floor+211),18,Oak);
            Town.Box(V(J*D*.5,S*W,57),V(D,22,114),Stone);
        }
        Town.Rafter(V(Front-9,S*112,Floor+8),V(Front-9,S*(W-15),Floor+182),14,Oak);
        Window(V(-D-9,S*(W-98),167),Paint,Inner && S<0);
        Window(V(Front-17,S*(W-99),Floor+117),Paint,Inner && !Balcony);
        if (Tall) Window(V(Front-6,S*(W-97),H-111),Paint,false);

        // Gable end infill and radiating braces.
        const FTransform Block=Town.Frame;
        if (CrossRoof) Frame(Block.TransformPosition(V(-20,0,0)),Yaw+90);
        const double Span=CrossRoof ? D+20 : W;
        const double X=CrossRoof ? S*W : (S==1 ? D : Front);
        const V Peak(X,0,H+Rise);
        Town.Face(V(X,-S*Span,H),V(X,S*Span,H),Peak,Plaster);
        Town.Rafter(V(X,0,H),Peak,17,Oak);
        for(int Sign : {-1,1})
        {
            Town.Rafter(Peak,V(X,Sign*Span,H),19,Oak);
            Town.Rafter(V(X,Sign*Span*.68,H),V(X,0,H+Rise*.65),14,Oak);
            Town.Plank(V(X,Sign*Span*.37,H+Rise*.29),V(14,13,Rise*.57),Oak);
        }
        Town.Plank(V(X,0,H+Rise*.41),V(18,Span*1.21,13),Oak);
        Town.Frame=Block;
        // Alternate the direction of the side casements on the winding lanes.
        const FTransform Previous=Town.Frame;
        Frame(Previous.TransformPosition(V(0,S*W,0)),Yaw-S*90);
        Window(V(0,0,Floor+120),Paint,false);
        if(Inner) Window(V(0,S*139,181),Paint,false);
        Town.Frame=Previous;
    }
    Window(V(Front-9,0,Floor+117),Paint,false);
    if(Tall) Window(V(Front-6,0,H-111),Paint,false);
    if (Inner)
    {
        // Back alleys see a working facade too, with service doors, braces and vines.
        Frame(Pos,Yaw+180);
        for(int S : {-1,1})
        {
            Window(V(-D-10,158*S,Floor+115),Paint,S<0);
            Town.Plank(V(-D-5,55*S,Floor*.5),V(17,17,Floor),Oak);
            Town.Rafter(V(-D-8,68*S,93),V(-D-8,(W-15)*S,Floor-15),16,Oak);
            if (Tall) Window(V(-D-6,S*160,H-109),Paint,false);
        }
        for(int I=-2; I<=2; ++I)
            Town.Plank(V(-D-11,I*19,101),V(14,18,202),Bronze);
        for(int Z : {35,159}) Town.Box(V(-D-19,0,Z),V(7,98,10),Iron);
        Ivy(V(-D-31,W-22,Floor-25),9);
        Frame(Pos,Yaw);
    }
    Entry(V(-D,0,0),Paint,Style);
    if (Inner && Style==6)
    {
        // The Sun & Bell inn has a supported gallery and a sheltered tap bench.
        Gallery(Front,Floor+9,W*.9);
        for(int S : {-1,1})
        {
            const V Foot(Front-95,S*W*.87,0);
            Solid(Foot+V(0,0,141),V(39,39,282),false);
            Town.Ring(Foot,28,25,53,8,Stone);
            Town.Ring(Foot+V(0,0,53),15,13,231,8,Oak);
            Town.Rafter(Foot+V(0,0,196),Foot+V(0,-96*S,283),13,Oak);
            Town.Rafter(Foot+V(0,0,196),Foot+V(114,0,283),13,Oak);
        }
        const V Cask(Front-28,-W*.58,0);
        Barrel(Cask);
        Solid(Cask+V(0,0,49),V(80,80,98),false);
        Town.Plank(V(Front-46,W*.58,54),V(102,118,15),Bronze);
        Solid(V(Front-46,W*.58,29),V(102,118,58),false);
        for (int S : {-1,1}) Town.Plank(V(Front-46,W*.58+S*44,25),V(84,12,50),Oak);
    }
    else if (Balcony) Gallery(Front,Floor+9,W*.71);
    else
    {
        for (int S : {-1,1})
            Town.Rafter(V(-D-10,S*97,234),V(-D-144,S*97,254),9,Oak);
        for (int I=-4; I<=4; ++I)
            Town.Box(V(-D-78,I*28,264),V(151,27,10),Tile*Dice.FRandRange(.73f,1.04f),FRotator(10,0,0));
    }
    if(Inner && Style%2) Ivy(V(Front-31,W-37,H-31),14);
    const double Over=46;
    if (CrossRoof)
    {
        Frame(Town.Frame.TransformPosition(V(-20,0,0)),Yaw+90);
        const double Span=D+20;
        Roof(V(0,0,H-Over*Rise/Span),Span+Over,W+32,Rise*(1+Over/Span),Tile,Inner);
        Frame(Pos,Yaw);
        // Projecting dormer set into the long street-facing roof.
        const double Y=Style%2 ? -82:62;
        const V Eave(-D+15,Y,H+63);
        Town.Box(Eave+V(67,0,10),V(152,147,180),Plaster);
        Window(Eave-V(12,0,-18),Paint,false);
        for (int S : {-1,1}) Town.Plank(Eave+V(-17,75*S,0),V(14,13,196),Oak);
        Town.Face(Eave+V(-10,74,99),Eave+V(-10,-74,99),Eave+V(-10,0,178),Plaster);
        Roof(Eave+V(72,0,91),96,115,93,Tile,false);
    }
    else Roof(V(-25,0,H-Over*Rise/W),W+Over,D+97,Rise*(1+Over/W),Tile,Inner);
    // Twin chimney pots, capstones and alternating exposed brickwork.
    const V Chimney(119,(Style%2 ? 1 : -1)*W*.51,H+Rise*.34);
    Town.Box(Chimney+V(0,0,132),V(104,76,264),Stone);
    for(int J=0;J<7;++J)
        Town.Plank(Chimney+V(-53,J%2?21:-17,115+21*J),V(5,32,13),Bronze);
    Town.Box(Chimney+V(0,0,266),V(125,94,25),Light);
    for(int X : {-27,27})
    {
        Town.Ring(Chimney+V(X,0,277),21,17,42,8,Bronze);
        Town.Ring(Chimney+V(X,0,319),22,22,10,8,Dark);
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
            const V Dial(-Radius*.995,0,Height-163);
            Town.Gem(Dial,V(14,121,121),Brass,20);
            Town.Gem(Dial-V(9,0,0),V(13,109,109),Dye(0x203735),20);
            for(int K=0; K<12; ++K)
            {
                V N=V::UpVector.RotateAngleAxis(K*30.,V::ForwardVector);
                Town.Beam(Dial+N*83-V(24,0,0),Dial+N*99-V(24,0,0),8,Gold);
            }
            Town.Beam(Dial-V(26,0,0),Dial+V(-26,-44,38),8,Gold);
            Town.Beam(Dial-V(26,0,0),Dial+V(-26,37,71),7,Linen);
        }
        Height += 224;
    }
    Town.Ring(V(0,0,Height+2),Radius*1.24,Radius*1.24,25,12,Oak);
    Spire(V(0,0,Height+26),Radius*1.32,Radius*2,Dye(Belfry?0x446358:0x454650));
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
        FRandomStream Hills(226+Side);
        for (int Layer=0; Layer<3; ++Layer)
        {
            const C Tint=Dye(Layer==0 ? 0x4b6458 : Layer==1 ? 0x617b80 : 0x94a1ac);
            // Rounded ridgelines, with normals shared by neighbouring slopes.
            auto Peak=[Layer,Side](int I)
            {
                const double Wave=FMath::Sin(I*.34+Side*13.+Layer*5.)*193+
                    FMath::Sin(I*.17)*217+FMath::Sin(I*.8+Side*3.)*67;
                return V(9000+Layer*3250+Wave*.5,I*263,996+Layer*661+Wave);
            };
            for(int I=-70; I<=70; ++I)
            {
                const V Ridge=Peak(I);
                const V Foot(6145+Layer*2710,Ridge.Y,-143);
                const V N=((Ridge-Foot)^(Peak(I+1)-Peak(I-1))).GetSafeNormal();
                const int Base=Town.Points.Num();
                Town.Vertex(Foot,V::UpVector,Tint*.47f);
                Town.Vertex(Ridge,N,Tint);
                if (I>-70) Town.Indices.Append({Base-2,Base+1,Base-1,Base-2,Base,Base+1});
            }
        }
        for(int I=-99; I<=99; ++I)
        {
            const double Ht=Hills.FRandRange(550,1190);
            const V Trunk(Hills.FRandRange(6280,8010),I*88,0);
            for(int K=0; K<3; ++K)
                Town.Ring(Trunk+V(0,0,Ht*(.32+.16*K)),Ht*(.18-K*.03),0,Ht*.39,7,Dye(0x34574e)*Hills.FRandRange(.72f,1.25f));
        }
        Flush();
        Tower(V(5650,5650,0).RotateAngleAxis(Side*90.,V::UpVector),211,838,false);
    }
}

void FMarketBuilder::Landmarks()
{
    // Both Blender fronts face -Y. Collision remains independent of ornament.
    auto Place = [&](UStaticMesh* Asset, V Origin, double Yaw)
    {
        Frame(Origin,Yaw);
        if (!Asset) return;
        auto* Mesh=NewObject<UStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
        Mesh->SetupAttachment(Owner.GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Static);
        Mesh->SetStaticMesh(Asset);
        Mesh->SetRelativeLocationAndRotation(Origin,FRotator(0,Yaw+90,0));
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        for(int I=0; I<Mesh->GetNumMaterials(); ++I) Mesh->SetMaterial(I,Owner.Paint);
        Mesh->RegisterComponent();
    };
    Place(Owner.SunGate,V(-5550,0,0),180);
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
    Place(Owner.Cathedral,V(3940,0,0),0);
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
