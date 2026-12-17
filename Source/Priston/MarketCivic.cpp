#include "MarketBuilder.h"

using namespace MarketArt;
using namespace CivicSquare;

namespace
{
// Brass lettering made of strokes on a 5 by 7 grid. Looking at a local -X
// frontage, screen right is +Y. Keep the inscription in the stone mesh.
const TCHAR* Stroke(TCHAR Letter)
{
    switch (Letter)
    {
    case '&': return TEXT("46352302102031220105163643");
    case 'A': return TEXT("062046 1434");
    case 'B': return TEXT("060030414233032344453606");
    case 'C': return TEXT("4130100105163645");
    case 'E': return TEXT("40000646 0333");
    case 'G': return TEXT("41301001051636454323");
    case 'I': return TEXT("0040 2026 0646");
    case 'K': return TEXT("0006 4004 1346");
    case 'L': return TEXT("000646");
    case 'M': return TEXT("0600234046");
    case 'N': return TEXT("06004640");
    case 'O': return TEXT("103041453616050110");
    case 'P': return TEXT("06003041423303");
    case 'R': return TEXT("06003041423303 2346");
    case 'S': return TEXT("413010010213334445361605");
    case 'T': return TEXT("0040 2026");
    case 'U': return TEXT("000516364540");
    case 'V': return TEXT("002640");
    case 'Y': return TEXT("002326 4023");
    default: return TEXT("");
    }
}

}

void FMarketBuilder::Inscribe(V Centre, FString Text, double Width, C Color)
{
    const double Unit=Width/(6*Text.Len()-2);
    for(int I=0;I<Text.Len();++I)
    {
        V Last;
        bool First=true;
        for(const TCHAR* P=Stroke(FChar::ToUpper(Text[I]));*P;)
        {
            if(*P==' ') { First=true; ++P; continue; }
            const V Next=Centre+V(0,(6*I+P[0]-'0')*Unit-Width*.5,(3-P[1]+'0')*Unit);
            if(!First) Town.Beam(Last,Next,Unit*.72,Color);
            First=false;
            Last=Next;
            P+=2;
        }
    }
}

void FMarketBuilder::Office(const FOffice& Site)
{
    const bool BankHouse=Site.Kind==EOffice::Bank, Hall=Site.Kind==EOffice::Assembly;
    const bool Registry=Site.Kind==EOffice::Registry, Grand=BankHouse || Hall;
    const double D=Site.Depth,W=Site.HalfWidth,H=Site.Height;
    const C Ashlar=BankHouse ? Dye(0xd2c3a7) : Hall ? Dye(0xb9a783) :
        Registry ? Dye(0xe5b678) : Dye(0x92887b);
    const C Slate=Dye(Registry?0x994932:Hall?0x336e68:BankHouse?0x444751:0x384452);
    const C Enamel=Dye(BankHouse?0x103833:Hall?0x522424:Registry?0x483123:0x152c42);
    Frame(Site.Centre,Site.Yaw);
    // Only the silhouette and the stepped portico affect pathfinding.
    Solid(V(0,0,H*.5),V(2*D+68,2*W+48,H),true,false,Site.Id);
    Solid(V(-D-98,0,132),V(199,Grand?850:514,264),true,false,Site.Id);
    Town.Box(V(0,0,H*.5),V(2*D-8,2*W-8,H),Ashlar*.73f);
    const int Bays=BankHouse?11:Hall?9:7;
    const double Spring=Grand?267:221;
    const double Sill=Grand?452:360;
    const int Floors=BankHouse?3:Hall?2:1;
    auto Belt=[&](double Z,double Thickness,double Over,C Tint)
    {
        Town.Box(V(0,0,Z),V(2*(D+Over),2*(W+Over),Thickness),Tint);
    };
    Belt(31,62,28,Stone*.86f);
    Belt(68,15,32,Light);
    Belt(Sill-23,23,29,Stone);
    Belt(Sill,22,42,Light);
    Belt(H-77,25,27,Stone);
    Belt(H-32,44,48,Light);
    Belt(H,21,61,Dark);
    // Wrap all four façades with offset block courses. Full-height piers
    // pick up the weight of the lintels between the arched ground-floor bays.
    for(int Face=0;Face<4;++Face)
    {
        Frame(Site.Centre,Site.Yaw+90*Face);
        const double Extent=Face%2 ? D:W, X=Face%2 ? -W:-D;
        const int Count=Face%2 ? (Grand?5:3):Bays;
        const double Pitch=2*Extent/Count;
        const int Rows=FMath::RoundToInt(H/51.);
        const double Course=H/Rows;
        for(int R=0;R<Rows;++R)
        {
            double Left=-Extent;
            while(Left<Extent)
            {
                const double Right=FMath::Min(Extent,Left+(Left==-Extent && R%2?67.:132.));
                const C Tint=Ashlar*Dice.FRandRange(.87f,1.09f);
                Town.Box(V(X+6,(Left+Right)*.5,(R+.5)*Course),V(16,Right-Left-1.1,Course-1.5),Tint);
                Left=Right;
            }
        }
        for(int K=0;K<Count;++K)
        {
            const double Y=(K-Count/2)*Pitch;
            const double Radius=Grand?82.:62.;
            const V P(X-8,Y,Spring);
            if(Face || K!=Count/2)
            {
                const int Group=Candle.RandRange(0,3);
                auto& Panes=Group==3?Town:Glass(EMarketGlow(Group));
                const C Pane=Dye(0x39505a)*Candle.FRandRange(.65f,1.15f);
                Panes.Box(P+V(0,0,(78-Spring)*.5),V(8,2*Radius,Spring-77),Pane);
                for(int J=0;J<12;++J)
                {
                    auto Radial=[&](int N){return V(-4,Radius*FMath::Cos(N*UE_DOUBLE_PI/12),Radius*FMath::Sin(N*UE_DOUBLE_PI/12));};
                    Panes.Face(P-V(4,0,0),P+Radial(J+1),P+Radial(J),Pane);
                    if(J%2==0) Town.Beam(P-V(10,0,0),P+Radial(J)-V(6,0,0),5,Iron);
                }
                Arch(P,Radius,Grand?29:22,Light,13);
                for(int S : {-1,1})
                    Town.Box(P+V(-11,S*(Radius+13),(75-Spring)*.5),V(29,24,Spring-75),Stone);
                for(int J=-1;J<=1;++J)
                    Town.Box(V(X-17,Y+J*Radius*.53,(Spring+77)*.5),V(8,6,Spring-75),Iron);
                Town.Box(P-V(9,0,0),V(9,Radius*2,10),Brass);
                Town.Box(P-V(9,0,69),V(9,Radius*2,6),Iron);
            }
            for(int Row=0;Row<Floors;++Row)
            {
                const double Level=(H-Sill-55)/Floors;
                const V Casement(X-14,Y,Sill+(Row+.5)*Level);
                const double Width=Grand?113:95,Height=FMath::Min(Level*.64,181.);
                Town.Box(Casement,V(23,Width+32,Height+26),Ashlar*.66f);
                auto& Room=Glass(EMarketGlow(Candle.RandRange(0,2)));
                Room.Box(Casement-V(14,0,0),V(7,Width,Height),Dye(0x334b57)*Candle.FRandRange(.48f,1.09f));
                Town.Box(Casement-V(20,0,0),V(9,7,Height),Dark);
                Town.Box(Casement+V(-20,0,Height*.19),V(8,Width,7),Dark);
                for(int S : {-1,1})
                {
                    Town.Box(Casement+V(-10,S*(Width*.5+6),0),V(25,12,Height+14),Light);
                    Town.Box(Casement+V(-10,0,S*(Height*.5+11)),V(41,Width+51,15),Light);
                    if(Registry) Town.Plank(Casement+V(-7,S*81,0),V(15,31,Height),Jade);
                }
            }
            for(int S : {-1,1})
            {
                const V Post(X-9,Y+S*(Pitch*.5-6),Sill);
                if(K>0 && S<0) continue;
                Town.Box(Post+V(0,0,(H-Sill)*.5),V(48,Grand?48:27,H-Sill-55),Registry?Oak:Stone);
                Town.Box(Post+V(0,0,H-Sill-96),V(63,72,30),Light);
            }
        }
    }
    Frame(Site.Centre,Site.Yaw);
    // Low hipped roof, lapped slate, copper hips and recessed dormers.
    const double Rise=Registry?343:245;
    const int Courses=14;
    auto Corner=[&](double T,int A,int B)
    {
        return V(A*FMath::Lerp(D+62.,36.,T),B*(W+62.-(D+26)*T),H+9+Rise*T);
    };
    for(int K=0;K<Courses;++K)
    {
        const double A=K/double(Courses), B=(K+1.)/Courses;
        for(int S : {-1,1})
        {
            auto Slope=[&](V L,V R,V U,V T)
            {
                const V Over=(L-U).GetSafeNormal()*9+V(0,0,3);
                Town.Quad(L+Over,R+Over,T,U,Slate*Dice.FRandRange(.81f,1.13f));
                Town.Quad(L,R,R+Over,L+Over,Dark);
            };
            Slope(Corner(A,S,-S),Corner(A,S,S),Corner(B,S,-S),Corner(B,S,S));
            Slope(Corner(A,S,S),Corner(A,-S,S),Corner(B,S,S),Corner(B,-S,S));
        }
    }
    for(int A : {-1,1}) for(int B : {-1,1})
        Town.Beam(Corner(0,A,B),Corner(1,A,B),18,Bronze);
    Town.Box(V(0,0,H+Rise+7),V(79,(W-D)*2+85,19),Slate);
    if(BankHouse || Registry)
        for(int Side : {-1,1}) for(int K=-2;K<=2;++K)
        {
            if (BankHouse && K==0) continue;
            const V P(Side*(D-91),K*W*.32,H+108);
            Town.Box(P,V(205,133,156),Stone);
            Town.Box(P+V(Side*105,0,10),V(10,96,85),Iron);
            Town.Box(P+V(Side*111,0,10),V(7,6,85),Brass);
            Town.Box(P+V(0,0,84),V(239,164,21),Slate);
        }
    // The gilded names sit on the lintels. Repeated cornices and steps
    // continue around the sides of each portico.
    const double Front=-D-135, Port=Grand?428:260;
    for(int K=0;K<4;++K)
        Town.Box(V(-D-94+K*15,0,6+K*12),V(228-K*31,2*Port+88-K*19,12),K%2?Light:Stone);
    const V Door(-D-25,0,174);
    Town.Box(Door,V(31,219,272),Dark);
    for(int K=-5;K<=5;++K) Town.Plank(Door+V(-16,K*18,0),V(13,17,259),Oak*Dice.FRandRange(.72f,1.04f));
    for(int S : {-1,1})
    {
        for(int Z : {-96,0,96}) Town.Box(Door+V(-24,S*52,Z),V(13,91,9),Brass);
        Town.Gem(Door+V(-37,S*24,-21),V(8,9,12),Gold);
        Town.Box(V(Front+47,S*(Port-27),180),V(115,54,296),Ashlar);
        Town.Beam(V(-D-22,S*169,282),V(Front,S*169,282),9,Iron);
        Lantern(V(Front,S*169,238),.58,492,34900);
    }
    const double Lintel=Grand?376:320;
    for(int S : {-1,1}) for(int I : {0,1})
    {
        if(I && !Grand) continue;
        const V Base(Front,S*(Port-32-I*159),43);
        Town.Box(Base+V(0,0,15),V(84,84,31),Stone);
        Town.Ring(Base+V(0,0,29),42,33,22,12,Light);
        Town.Ring(Base+V(0,0,51),30,24,Lintel-163,16,Light);
        Town.Ring(Base+V(0,0,Lintel-112),24,42,24,12,Stone);
        Town.Box(Base+V(0,0,Lintel-85),V(90,90,13),Light);
    }
    const double Inscription=Grand?801:470;
    Town.Box(V(Front+55,0,Lintel),V(223,2*Port+66,86),Light);
    Town.Box(V(Front-59,0,Lintel),V(12,2*Port+38,77),Enamel);
    for(int S : {-1,1}) Town.Box(V(Front-62,0,Lintel+S*38),V(9,2*Port+54,6),Gold);
    Inscribe(V(Front-71,0,Lintel),Site.Name,Inscription,Linen);
    if(Grand)
    {
        // A triangular pediment over the Assembly, a stone balcony at the bank.
        const double Top=Hall?H+6:457;
        Town.Box(V(Front+46,0,Top),V(264,936,39),Light);
        if(Hall)
        {
            for(int S : {-1,1}) for(int I : {0,1})
            {
                const V Base(Front,S*(392-I*151),413);
                Town.Ring(Base,37,26,H-464,16,Light);
                Town.Ring(Base+V(0,0,H-464),27,47,35,16,Stone);
            }
            const V Peak(Front-83,0,Top+224);
            const V L(Front-83,-472,Top+18),R(Front-83,472,Top+18);
            Town.Face(L,Peak,R,Ashlar);
            for(int S : {-1,1})
            {
                const V Side=S<0?L:R;
                Town.Beam(Side,Peak,31,Light);
                Town.Quad(Side,Peak,Peak+V(357,0,0),Side+V(357,0,0),Slate);
                Town.Quad(Side,Peak,Peak+V(0,0,-30),Side+V(0,0,-30),Light);
            }
            const V Sun=Peak-V(12,0,131);
            Town.Gem(Sun,V(22,48,48),Gold,12);
            for(int K=0;K<12;++K)
            {
                const V Ray=V::UpVector.RotateAngleAxis(K*30,V::ForwardVector);
                Town.Beam(Sun+Ray*48,Sun+Ray*72,10,Brass);
            }
        }
        else
        {
            for(int I=-14;I<=14;++I)
                Town.Ring(V(Front-43,I*30,Top+14),10,7,75,8,Light);
            Town.Box(V(Front-43,0,Top+91),V(49,911,15),Stone);
            for(int I=-5;I<=5;++I)
                Town.Box(V(-D-48,I*272,H-56),V(72,96,77),Light);
        }
    }
    if(BankHouse)
    {
        Town.Ring(V(0,0,H+255),32,15,53,12,Brass);
        Town.Ring(V(0,0,H+306),10,6,442,10,Dark);
        Town.Gem(V(0,0,H+752),V(16),Gold);
        // Pools of amber light graze the stone piers and wash the lettering.
        for(int S : {-1,1})
        {
            for(int I : {1,2})
            {
                const V Base(-D-39,S*(I==1?680:1224),97);
                Town.Box(Base,V(77,60,55),Bronze);
                Glass(EMarketGlow::Lantern).Box(Base+V(0,0,28),V(50,40,7),Sand);
                LightAt(Base+V(-89,0,156),Dye(0xffc686),775,58400,EMarketGlow::Lantern);
            }
            LightAt(V(Front-151,S*235,Lintel+49),Dye(0xffd598),541,45500,EMarketGlow::Lantern);
            LightAt(V(-D-154,S*813,H-180),Dye(0xffcb92),689,39500,EMarketGlow::Lantern);
        }
        // Leave the roof standard in the same ambient light as the cathedral flags.
    }
    else
    {
        LightAt(V(Front-146,0,Lintel+93),Dye(0xffc584),594,53500,EMarketGlow::Lantern);
    }
    if(Hall)
    {
        for(int S : {-1,1})
            LightAt(V(-D-139,S*463,H-156),Dye(0xffc991),815,54200,EMarketGlow::Lantern);
        // Ribbed patinated copper dome on a clerestory, crowned by a lantern.
        const double Drum=H+141;
        Town.Ring(V(0,0,Drum),556,531,244,24,Stone);
        Town.Ring(V(0,0,Drum+215),571,566,43,24,Light);
        for(int K=0;K<24;++K)
        {
            const double A=K*15;
            const V P=V(541,0,Drum+123).RotateAngleAxis(A,V::UpVector);
            const FRotator Turn(0,A,0);
            Town.Box(P,V(28,96,152),Dark,Turn);
            Glass(EMarketGlow::Evening).Box(P+Turn.RotateVector(V(18,0,0)),V(9,69,130),Dye(0x304650),Turn);
            Town.Box(P+Turn.RotateVector(V(23,0,0)),V(12,8,132),Brass,Turn);
        }
        const double Base=Drum+258;
        const C Patina=Dye(0x32837c);
        for(int I=0;I<12;++I)
        {
            auto Radius=[](double T){return 106+452*FMath::Cos(T*1.50);};
            auto Z=[&](double T){return Base+525*FMath::Sin(T*1.45);};
            const double T0=I/12.,T1=(I+1)/12.;
            Town.Ring(V(0,0,Z(T0)),Radius(T0),Radius(T1),Z(T1)-Z(T0),32,Patina*(I%2?.91f:1.f));
            for(int K=0;K<16;++K)
            {
                auto Rib=[&](double T){return V(Radius(T)+2,0,Z(T)).RotateAngleAxis(K*22.5,V::UpVector);};
                Town.Beam(Rib(T0),Rib(T1),16,Brass);
            }
        }
        const V Cap(0,0,Base+515);
        Town.Ring(Cap,149,143,30,16,Light);
        Glass(EMarketGlow::Evening).Ring(Cap+V(0,0,31),108,108,153,12,Dye(0x504332));
        for(int K=0;K<8;++K)
            Town.Ring(Cap+V(109,0,30).RotateAngleAxis(K*45,V::UpVector),16,14,155,8,Stone);
        Spire(Cap+V(0,0,182),159,232,Patina);
    }
    else if(Site.Kind==EOffice::Treasury)
    {
        for(int S : {-1,1})
        {
            const V P(-D+33,S*(W-81),0);
            Town.Ring(P,132,124,H+98,12,Stone);
            for(int I=0;I<10;++I) Town.Ring(P+V(0,0,I*81),134-I,133-I,7,12,Ashlar);
            Town.Ring(P+V(0,0,H+86),125,152,61,12,Light);
            Spire(P+V(0,0,H+147),160,316,Slate);
            Solid(P+V(0,0,H*.5),V(234,234,H),true,false,Site.Id);
        }
    }
    // Each office has a different roof edge, visible also from the lake.
    // Keep the centre of the bank ridge free for the original standard.
    for(int Side:{-1,1})
    {
        const V Plinth(-D-58,Side*(W-46),H);
        if(BankHouse)
        {
            for(int J:{-1,1})
            {
                const V Cap(J*(D-43),Side*(W-53),H+19);
                Town.Box(Cap,V(149,149,64),Light);
                Town.Ring(Cap+V(0,0,32),69,47,84,12,Stone);
                Town.Ring(Cap+V(0,0,116),59,53,17,12,Gold);
                Town.Ring(Cap+V(0,0,133),45,4,122,8,Jade);
                Town.Gem(Cap+V(0,0,256),V(12),Gold,8);
            }
            for(int J=-9;J<=9;++J)
            {
                const V Base(Side*(D+9),J*(W-136)/9.,H);
                Town.Box(Base+V(0,0,56),V(33,31,106),Light);
                Town.Box(Base+V(0,0,58),V(39,39,17),Stone);
            }
            Town.Box(V(Side*(D+9),0,H+108),V(47,W*2-177,27),Light);
        }
        else if(Hall)
        {
            for(int J=-3;J<=3;++J)
            {
                const V Baluster(Side*(D+8),J*361,H+37);
                Town.Ring(Baluster,65,51,86,10,Ashlar);
                Town.Ring(Baluster+V(0,0,85),54,68,13,10,Light);
                Town.Gem(Baluster+V(0,0,119),V(34,34,52),Gold,10);
            }
            Town.Box(V(Side*(D+8),0,H+21),V(76,W*2+60,55),Stone);
        }
        else if(Registry)
        {
            for(int J=0;J<5;++J)
            {
                const V Step(-D-11,Side*(43+J*86),H);
                const int High=467-J*82;
                Town.Box(Step+V(0,0,High*.5),V(93,86,High),Poppy);
                Town.Box(Step+V(0,0,High),V(115,92,17),Light);
                Town.Box(Step+V(-51,0,High-66),V(11,32,76),Enamel);
            }
            Town.Box(Plinth,V(61,84,153),Light);
        }
        else
        {
            const V Guard(0,Side*(W-D-55),H+Rise-59);
            Town.Ring(Guard,99,89,162,8,Ashlar);
            Town.Ring(Guard+V(0,0,158),106,106,23,8,Brass);
            Spire(Guard+V(0,0,181),116,215,Slate);
        }
        // Carved imposts, broad ribs and diagonal bronze door strapping.
        Town.Rafter(Door+V(-26,Side*17,-83),Door+V(-26,Side*88,-10),8,Brass);
        Town.Rafter(Door+V(-26,Side*88,14),Door+V(-26,Side*17,92),8,Brass);
        for(int I=-8;I<=8;++I)
        {
            const V Tooth(Side*(D+26),I*W*.114,H-91);
            Town.Box(Tooth,V(48,32,51),Light);
            Town.Box(Tooth+V(4*Side,0,-23),V(48,23,32),Ashlar);
        }
    }
    if(Registry)
    {
        // The keeper's seal, a quill cutting across a round field of enamel.
        const V Seal(-D-70,0,H+164);
        for(int K=0;K<24;++K)
        {
            const V A=V::UpVector.RotateAngleAxis(-15.*K,V::ForwardVector);
            const V B=V::UpVector.RotateAngleAxis(-15.*(K+1),V::ForwardVector);
            Town.Face(Seal,Seal+A*105,Seal+B*105,Jade);
            Town.Quad(Seal+A*104,Seal+A*122,Seal+B*122,Seal+B*104,Brass);
            if(K%3==0) Town.Gem(Seal+A*113,V(8),Light,7);
        }
        const V Nib=Seal-V(12,55,78);
        Town.Beam(Nib,Nib+V(0,107,151),9,Gold);
        for(int I=0;I<7;++I)
        {
            const V Stem=Nib+V(0,34+9*I,48+13*I);
            for(int S:{-1,1})
                Town.Beam(Stem,Stem+V(0,14+S*(31-I*3),21-S*(21-I*2)),10,Light);
        }
    }
    if (Registry || BankHouse)
    {
        const V Pot(119,-W*.55,H+Rise-103);
        Town.Box(Pot,V(88,93,332),Dye(0x955846));
        for(int I=0;I<4;++I) Town.Box(Pot+V(0,0,101+21*I),V(102,107,13),Stone);
        Town.Ring(Pot+V(0,0,161),26,21,63,10,Bronze);
        Flues.Add(Town.Frame.TransformPosition(Pot+V(0,0,221)));
    }
    Flush();
}

void FMarketBuilder::CivicWard()
{
    // Preserve the central pier, open a second promenade around the peninsula.
    const V West(-5950,13150,0), East(-250,13150,0);
    Embankment(V(-5950,9150,0),West,true);
    Embankment(West,East,true);
    Embankment(East,V(-250,6900,0),true);
    for(const auto& Site:Offices) Office(Site);

    Frame(V(-3100,10350,.8));
    for(int I:{-1,1}) for(int J:{-1,1})
        for(int K=0;K<11;++K)
        {
            const V Mosaic(437*I,(527+61*K)*J,.1);
            Town.Box(Mosaic,V(32,32,.8),K%2?Jade:Brass,FRotator(0,45,0));
        }
    // Walkable inlaid compass with no obstruction on the square's main axis.
    for(int I=0;I<64;++I)
    {
        auto Dir=[](double N){return V::ForwardVector.RotateAngleAxis(N*360/64,V::UpVector);};
        const V L=Dir(I), R=Dir(I+1);
        for(double Radius:{309.,343.,474.})
            Town.Quad(L*Radius,L*(Radius+18),R*(Radius+18),R*Radius,I%2 ? Brass:Dark);
        if(I%4==0)
        {
            const V Point=L*(I%8==0?472:266);
            Town.Face(Dir(I-1)*96,Point,L*96,Brass);
            Town.Face(L*96,Point,Dir(I+1)*96,Dye(0x234956));
        }
    }
    Flush();
    for(int S : {-1,1})
    {
        const double Edge=-3100+S*693;
        for(int Y:{9260,11440})
        {
            Tree(V(Edge,Y,0),1.21f,ETree::Poplar);
            Bench(V(Edge-S*184,Y,0),S>0?0:180);
        }
        for(int K : {0,1,2})
        {
            const V P(-3100+S*(799+K*719),12971,0);
            Bench(P,-90);
            if(K!=1) Torch(P+V(S*230,0,0));
        }
        Tree(V(-3100+S*1950,12160,0),1.52f,ETree::Linden);
        Torch(V(-3100+S*474,7230,0));
    }
    Flush();
}
