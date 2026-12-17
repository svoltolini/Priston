#include "PristonPerf.h"
#include "MarketBuilder.h"
#include "SunwellSurvey.h"
#include "MarketRoutes.h"
#include "MarketShore.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace MarketArt;
using namespace MarketShore;

void FMarketBuilder::PaveBanks()
{
    PRISTON_PERF_SCOPE(PaveBanks);
    // The civic peninsula continues the west bank to the lake.
    Frame();
    const V Base(-3100,10025,-150);
    const V Block(5700,6250,300);
    Solid(Base,Block,true,true);
    Town.Box(Base-V(0,0,2),Block,Dye(0x64594d));
    Flush();
    Cobblestones(-5950,-250,6900,13150);
    for(const FBank& B : Banks)
    {
        Frame();
        const V Mid((B.Left+B.Right)*.5,(B.Inland+B.Shore)*.5,-150);
        const V Size(B.Right-B.Left,B.Shore-B.Inland,300);
        Solid(Mid,Size,true,true);
        Town.Box(Mid-V(0,0,2),Size,Dye(0x64594d));
        Flush();
        Cobblestones(B.Left,B.Right,B.Inland,B.Shore);
    }
}

void FMarketBuilder::Embankment(V A, V B, bool Lakeside)
{
    const double Length=(B-A).Size2D();
    if (Length<1) return;
    Frame((A+B)*.5,(B-A).Rotation().Yaw);
    const double H=Lakeside ? 60 : 295;
    Solid(V(0,0,H*.5),V(Length+10,54,H+44),!Lakeside);
    Town.Box(V(0,0,H*.5-151),V(Length,63,H+300),Stone*.72f);
    // Tie the lakeside coping and the perimeter into the canal ashlar.
    FRandomStream Masonry(1361+int(Length));
    for(int Course=Lakeside ? -4:0;Course<(Lakeside?1:7);++Course)
    {
        const int Count=FMath::Max(1,FMath::RoundToInt(Length/97.));
        const double Width=Length/Count;
        for(int J=0;J<Count+FMath::Abs(Course%2);++J)
        {
            const double L=FMath::Max(0.,J-.5*FMath::Abs(Course%2))*Width;
            const double R=FMath::Min(Length,L+Width-(J==0 && Course%2 ? Width*.5:0.));
            Town.Box(V((L+R-Length)*.5,0,21+42*Course),V(R-L-1.6,67,40),(Course<=-3 ? FMath::Lerp(Stone,Moss,Course==-4?.53f:.24f) : Stone)*Masonry.FRandRange(.68f,1.01f));
        }
    }
    Town.Box(V(0,0,H),V(Length,74,13),Light);
    const int N=FMath::Max(1,FMath::RoundToInt(Length/286.));
    const double Step=Length/N;
    for(int I=0;I<N;++I)
    {
        const double X=Step*(I+.5)-Length*.5;
        Town.Box(V(X,0,H+12),V(Step-3,85,15),Stone*Dice.FRandRange(.93f,1.23f));
        if (Lakeside)
        {
            Town.Box(V(X,0,H+43),V(12,12,54),Iron);
            Town.Box(V(X,0,H+68),V(Step,10,9),Iron);
            Town.Gem(V(X,0,H+76),V(10),Brass,5);
        }
        else
        {
            Town.Box(V(X,0,H+47),V(131,71,62),Stone);
            Town.Box(V(X,0,H+80),V(145,82,11),Light);
            if (I%3==0) Town.Box(V(X,0,H*.49),V(89,118,H),Stone);
        }
    }
    Flush();
}

void FMarketBuilder::Pier(V P)
{
    Frame(P);
    // Moored on the side opposite the large sailing boat.
    const V Mooring(-426,669,WaterZ);
    const FRotator Hull(0,3,0);
    PlaceModel(Owner.FishingSkiff,P+Mooring,Hull.Yaw-90,V(1),Owner.CraftPaint);
    // Dry floorboards sit above the water shader inside the hollow hull.
    for(int J=-8;J<=8;++J)
    {
        const double T=J/9.;
        Town.Plank(Mooring+Hull.RotateVector(V(0,J*23.6,5+28*T*T)),V(108-77*T*T,24,6),Bronze,Hull);
    }
    for(int K : {-1,1})
    {
        V Start(-249,630+K*210,73), End=Mooring+Hull.RotateVector(V(0,K*245,85));
        V Prev=Start;
        for(int J=1;J<=10;++J)
        {
            const V Next=FMath::Lerp(Start,End,J*.1)-V(0,0,26*FMath::Sin(UE_DOUBLE_PI*J/10));
            Town.Beam(Prev,Next,3,Sand);
            Prev=Next;
        }
    }
    // A line of cork floats and a folded diamond-mesh net on the rail.
    for(int K=0;K<10;++K)
    {
        const V A(-248,1050+K*21,73);
        Town.Gem(A,V(6,10,8),K%3?Sand:Poppy,6);
        for(int J=0;J<4;++J)
        {
            const V Q=A+V(-3,0,-16*J);
            Town.Beam(Q,Q+V(0,21,-16),1.7,Bronze);
            Town.Beam(Q-V(0,0,16),Q+V(0,21,0),1.7,Sand);
        }
    }
    Solid(V(0,735,-24),V(512,1470,48),true,true);
    for (int J=0;J<49;++J)
        Town.Plank(V(0,15+30*J,-6),V(515,29,12),Bronze*Dice.FRandRange(.91f,1.55f));
    for(int S : {-1,1})
    {
        Town.Plank(V(S*197,735,-26),V(29,1470,32),Oak);
        Solid(V(S*249,735,51),V(24,1470,102),false);
        for(int K=0;K<=7;++K)
        {
            const V Post(S*249,210*K,0);
            Town.Ring(Post-V(0,0,230),18,17,328,10,Oak);
            for(int Z : {7,82}) Town.Ring(Post+V(0,0,Z),19,19,9,10,Iron);
            Town.Ring(Post+V(0,0,WaterZ-12),19,18,56,10,Dye(0x424234));
            Town.Ring(Post+V(0,0,97),20,16,6,10,Sand);
            if(K<7 && K%2)
            {
                for(int J=0;J<4;++J)
                    Town.Ring(Post+V(0,0,53+J*6),20,20,5,12,Sand);
                Town.Beam(Post+V(0,-37,90),Post+V(0,37,90),9,Bronze);
                Town.Rafter(Post+V(0,0,-94),Post+V(-S*85,0,-15),14,Dark);
            }
            if(K==7) continue;
            V Last=Post+V(0,0,81);
            for(int M=1;M<=6;++M)
            {
                const V Next=Post+V(0,35*M,81-31*FMath::Sin(UE_DOUBLE_PI*M/6));
                Town.Beam(Last,Next,7,Sand);
                Last=Next;
            }
        }
        Lantern(V(S*249,1470,128),.76,488,33700);
    }
    Solid(V(0,1469,49),V(512,20,98),false);
    Town.Plank(V(0,1469,81),V(498,17,13),Oak);
    Flush();
}

void FMarketBuilder::Sailboat(V P, double Yaw, C Stripe)
{
    Frame(P,Yaw);
    // Clinker strakes converge on a high stem. Each canvas panel curves
    // toward the leeward side and shares its seams with its neighbours.
    for (int S : {-1,1})
    {
        auto Hull=[&](double T,double Z)
        {
            return V(T*(354+48*Z),S*(58+62*Z)*(1-T*T),-41+Z*119+43*T*T);
        };
        for(int I=-9;I<9;++I)
        {
            for (int J=0;J<6;++J)
            {
                const V A=Hull(I/9.,J/6.), B=Hull((I+1)/9.,J/6.);
                const V D=Hull((I+1)/9.,(J+1)/6.), E=Hull(I/9.,(J+1)/6.);
                const C Tint=J==4 ? Stripe : J==5 ? Linen : Bronze*(1+.13f*J);
                Town.Quad(A,B,D,E,Tint);
                Town.Quad(E,D,B,A,Tint);
            }
            Town.Rafter(Hull(I/9.,1.),Hull((I+1)/9.,1.),14,Oak);
            Town.Quad(Hull(I/9.,.76),Hull((I+1)/9.,.76),V((I+1)*43,0,50),V(I*43,0,50),Bronze);
        }
        Town.Beam(V(0,0,699),Hull(S*.89,1),3,Sand);
        auto Sail=[&](double T,double H)
        {
            return V(S*(14+T*(S>0 ? 287:326)*(1-.985*H)),67*FMath::Sin(T*UE_DOUBLE_PI)*(1-H),
                143+T*33+(S>0 ? 489:531)*H);
        };
        for(int I=0;I<9;++I)
        for(int J=0;J<8;++J)
        {
            const V A=Sail(I/9.,J/8.),B=Sail((I+1)/9.,J/8.);
            const V D=Sail((I+1)/9.,(J+1)/8.),E=Sail(I/9.,(J+1)/8.);
            const C Tint=J==1 || I==0 ? Stripe : Linen*(I%2?.94f:1.05f);
            Town.Quad(A,B,D,E,Tint);
            Town.Quad(E,D,B,A,Tint);
        }
        Town.Rafter(Sail(0,0),Sail(1,0),9,Bronze);
        Town.Beam(Hull(.26,1.),V(0,0,536),4,Sand);
        Town.Beam(Hull(-.29,1.),V(0,0,536),4,Sand);
        for(int K=0;K<6;++K)
        {
            const V Hook=Hull((K-2.5)/4.,.73);
            Town.Gem(Hook,V(9,9,12),K%2?Brass:Stripe);
            Town.Beam(Sail(1,K/6.),Sail(1,(K+1)/6.),3,Bronze);
        }
        for(int J=0;J<4;++J)
            Town.Plank(V(S*(114+32*J),0,67),V(30,143-J*10,9),J%2?Oak:Bronze);
        Town.Plank(V(S*247,0,84),V(14,114,48),Stripe);
    }
    Town.Ring(V(0,0,12),12,6,706,9,Oak);
    Town.Gem(V(0,0,719),V(10),Gold);
    Flush();
}

void FMarketBuilder::LakesideHouse(V P, double Yaw, int Style)
{
#if !UE_BUILD_SHIPPING
    if(bPlay) SunwellSurvey::Register(P,Yaw,6,Style);
#endif
    // Painted render above ashlar, a projecting oriel, and a ridge parallel
    // to the street. Narrow lots vary in floor count, roof pitch and shutters.
    Flush();
    Frame(P,Yaw);
    // Match the four padded quadrants and projection densities of the
    // Blender craft houses. Dimensions here are centimetres, not metres.
    TArray<FVector2D> UV;
    enum class EFinish { Timber, Limestone, Render, Tile };
    auto Finish=[&](EFinish Material, int Corners=4)
    {
        constexpr double Density[]={.00089,.002,.00085,.0025};
        const int Index=int(Material);
        const FVector2D Offset(.25+.5*(Index%2),.25+.5*(Index/2));
        for(int I=UV.Num();I<Town.Points.Num();I+=Corners)
        {
            V Mid(0),Axis(0);
            for(int K=0;K<Corners;++K)
            {
                const V Q=Town.Points[I+K];
                Mid+=Q;
                const V Edge=Q-Town.Points[I+(K+1)%Corners];
                if(Edge.SizeSquared()>Axis.SizeSquared()) Axis=Edge;
            }
            Mid/=Corners;
            Axis.Normalize();
            const V Across=Town.Normals[I]^Axis;
            FVector2D Local[4];
            double Radius=.01;
            for(int K=0;K<Corners;++K)
            {
                const V Q=Town.Points[I+K]-Mid;
                Local[K]=FVector2D(Q|Axis,Q|Across);
                Radius=FMath::Max3(Radius,FMath::Abs(Local[K].X),FMath::Abs(Local[K].Y));
            }
            const double DensityScale=FMath::Min(Density[Index],.237/Radius);
            const FVector2D Jitter=FVector2D(FMath::Sin(.37*(Mid.X+Mid.Y)),FMath::Cos(.37*(Mid.Y+Mid.Z)))*
                (.24-Radius*DensityScale);
            for(int K=0;K<Corners;++K) UV.Add(Offset+Jitter+Local[K]*DensityScale);
        }
    };
    FRandomStream Kiln(Owner.Seed+Style*119);
    constexpr uint32 Render[]={0xd6c4a4,0xcd8d6b,0xdab265,0xa9bec1,0xffe4be,0xaabba2,0xdfaaa0};
    constexpr uint32 Joinery[]={0x266956,0x375c75,0x873633,0x36615d,0x573f38};
    constexpr uint32 Tiles[]={0x984f37,0x494f59,0xa56946,0x7f3b31,0x434c54};
    const C Plaster=Dye(Render[Style%7]), Shutter=Dye(Joinery[(Style/2)%5]);
    const C Tile=Dye(Tiles[Style%5]);
    const double Half=349+Style%3*24;
    const int Floors=2+(Style%4==0 ? 0 : Style%4==2 ? 2 : 1);
    const double H=242*Floors+59, Peak=H+329+Style%3*43;
    Solid(V(0,0,H/2),V(616,2*Half,H));
    Town.Box(V(0,0,H/2),V(610,2*Half,H),Plaster);
    Finish(EFinish::Render);
    Town.Box(V(0,0,45),V(630,2*Half+16,90),Stone*.59f);
    for(int Course=0;Course<3;++Course)
    for(int S : {-1,1})
    {
        for(int J=0;J<10;++J)
            Town.Box(V(313*S,Half*((J+.5)/5-1),15+Course*30),V(20,Half/5-1,28),Stone*Kiln.FRandRange(.74f,1.15f));
        for(int J=0;J<8;++J)
            Town.Box(V((J-3.5)*78,S*(Half+6),15+Course*30),V(77,18,28),Stone*Kiln.FRandRange(.74f,1.15f));
    }
    for (double Z : {267.,H-23,H})
        Town.Box(V(0,0,Z),V(642,Half*2+32,19),Z==H ? Bronze : Light);
    Finish(EFinish::Limestone);
    for(int S : {-1,1})
    {
        // Gable ends and flat stones at the corners.
        const V A(-305*S,Half*S,H),B(305*S,Half*S,H),Crest(0,Half*S,Peak);
        Town.Face(B,A,Crest,Plaster*.91f);
        Finish(EFinish::Render,3);
        for(int R=0;R<8;++R)
            Town.Box(V(-304,S*(Half-25),18+32*R),V(25,60+(R%2)*22,29),Stone);
        Finish(EFinish::Limestone);
        // Lapped tiles on a continuous backing. Stagger the joints and
        // vary the kiln colour and height of each exposed lip.
        auto TileAt=[&](int Course,int End)
        {
            const double T=Course/17.;
            return V(S*358*(1-T),End*(Half+27),H-35+(Peak-H+48)*T);
        };
        for(int K=0;K<17;++K)
        {
            const V L=TileAt(K,-S),R=TileAt(K,S);
            const V TopL=TileAt(K+1,-S),TopR=TileAt(K+1,S);
            const C Fired=Tile*Dice.FRandRange(.88f,1.14f);
            Town.Quad(L,R,TopR,TopL,Fired*.54f);
            const int Columns=FMath::RoundToInt((R-L).Size()/17.);
            const double Shift=K%2*.5;
            for(int J=0;J<Columns+K%2;++J)
            {
                const double A0=(FMath::Max(0.,J-Shift)+.022)/Columns;
                const double A1=(FMath::Min(double(Columns),J+1.-Shift)-.022)/Columns;
                const V Lip(0,0,Kiln.FRandRange(3.6,6.5));
                const V Low=FMath::Lerp(L,R,A0),High=FMath::Lerp(L,R,A1);
                Town.Quad(Low+Lip,High+Lip,FMath::Lerp(TopL,TopR,A1)+V(0,0,1),
                    FMath::Lerp(TopL,TopR,A0)+V(0,0,1),Fired*Kiln.FRandRange(.72f,1.28f));
                Town.Quad(Low,High,High+Lip,Low+Lip,Fired*.62f);
            }
        }
        Finish(EFinish::Tile);
        Town.Rafter(TileAt(0,-1),TileAt(0,1),26,Oak);
        for(int E : {-1,1})
            Town.Rafter(TileAt(0,E),TileAt(17,E),19,Tile*.8f);
        Finish(EFinish::Timber);
    }
    Town.Beam(V(0,-Half-33,Peak+16),V(0,Half+33,Peak+16),28,Tile*1.3f);
    Finish(EFinish::Tile);
    Town.Box(V(101,Half-106,Peak-85),V(95,81,414),Stone);
    Town.Box(V(101,Half-106,Peak+125),V(111,96,24),Light);
    Town.Box(V(101,Half-106,Peak+141),V(96,80,11),Iron);
    Finish(EFinish::Limestone);
    Flush(Owner.ClimateMaterial(Owner.CraftPaint),&UV);
    Frame(P,Yaw);
    Entry(V(-306,0,0),Shutter,Style%12);
    for(int S : {-1,1})
    {
        Window(V(-308,S*221,153),Shutter,true);
        Arch(V(-309,S*221,224),54,12,Light,9);
    }

    // Corbelled galleries, carved timber balusters and projecting flower
    // boxes alternate with the enclosed oriels on the lake streets.
    if(Style%3!=1)
    {
        const double Z=Style%3==0 ? 283 : H-256;
        const double Span=Style%3==0 ? 292 : 174;
        for(int I=0;I<7;++I)
            Town.Plank(V(-316-I*15,0,Z),V(14,Span*2+24,12),Bronze);
        for(int S : {-1,1})
        {
            Town.Rafter(V(-314,S*(Span-22),Z-91),V(-419,S*(Span-22),Z-5),13,Dark);
            Town.Plank(V(-372,S*Span,Z+85),V(117,11,12),Oak);
            for(int K=0;K<4;++K)
                Town.Plank(V(-330-K*26,S*Span,Z+44),V(7,7,84),Shutter);
        }
        for(int K=0;K<=16;++K)
        {
            const V Post(-421,(K/8.-1.)*Span,Z);
            Town.Plank(Post+V(0,0,43),V(9,9,85),Shutter);
            Town.Ring(Post+V(0,0,31),10,6,27,6,Light);
            if(K%4==0) Town.Gem(Post+V(0,0,96),V(9,9,14),Brass,6);
        }
        for(int R : {9,86})
            Town.Plank(V(-421,0,Z+R),V(18,Span*2+24,13),Oak);
        for(int S : {-1,1})
        {
            Town.Plank(V(-445,S*Span*.58,Z+67),V(33,123,28),Bronze);
            for(int J=-4;J<=4;++J)
            {
                const V Shoot(-451,S*Span*.58+J*13,Z+87);
                Town.Gem(Shoot,V(16,15,14),Moss,5);
                Town.Gem(Shoot+V(-6,0,10+6*(J%2)),V(10,9,8),Style%2 ? Poppy:Linen,5);
            }
        }
    }
    for(int S : {-1,1})
    {
        const V Pipe(-339,S*(Half-11),0);
        Town.Beam(Pipe+V(0,0,26),Pipe+V(0,0,H-38),11,Dye(0x58756c));
        for(int K=0;K<Floors;++K) Town.Ring(Pipe+V(0,0,114+K*242),10,10,8,8,Brass);
    }
    // A small repeated casement. Give the rear and gable walls windows too.
    auto Casement=[&](V Center,bool Louvers)
    {
        const int Room=Candle.RandRange(0,3);
        auto& Pane=Room==3 ? Town : Glass(EMarketGlow(Room));
        Town.Box(Center,V(17,107,145),Dark);
        Pane.Box(Center-V(10,0,0),V(5,88,125),Dye(0x345565));
        Town.Box(Center-V(16,0,0),V(7,6,131),Light);
        Town.Box(Center+V(-16,0,17),V(7,93,6),Light);
        Town.Box(Center-V(12,0,74),V(31,125,11),Light);
        Town.Box(Center+V(-8,0,76),V(20,121,11),Stone);
        if(Louvers)
        {
            for(int S : {-1,1})
            {
                const V Slat=Center+V(-6,S*77,0);
                Town.Plank(Slat,V(9,42,130),Shutter);
                for(int K=-3;K<=3;++K)
                    Town.Box(Slat+V(-6,0,16*K),V(5,35,8),Shutter*1.35f,FRotator(23,0,0));
            }
        }
    };
    // Ground-floor casements, painted corner stones and carved verge boards
    // give the lanes between the houses inhabited faces as well.
    for(int Side:{-1,1})
    {
        Frame(P,Yaw+Side*90);
        for(int K:{-1,1})
        {
            Casement(V(-Half-3,K*131,157),Style%3!=1);
            const V Edge(-Half-11,K*281,0);
            for(int J=0;J<((H-101)/44);++J)
            {
                const int Width=J%2 ? 45 : 73;
                Town.Box(Edge+V(0,K*(23-Width*.5),112+44*J),V(14,Width,41),
                    (Style%4==2 ? Sand:Light)*Kiln.FRandRange(.83f,1.08f));
            }
            const V Gable(-Half-21,0,Peak-28);
            const V Foot(-Half-21,K*308,H+3);
            Town.Rafter(Gable,Foot,17,Dark);
            for(int J=1;J<10;++J)
            {
                const V Dentil=FMath::Lerp(Gable,Foot,J*.1);
                Town.Plank(Dentil-V(0,0,16),V(18,9,29),Shutter);
                Town.Gem(Dentil-V(0,0,31),V(7,7,10),Brass,4);
            }
        }
        const V Rose(-Half-15,0,H+(Peak-H)*.74);
        for(int I=0;I<8;++I)
        {
            const V D=V::RightVector.RotateAngleAxis(45.*I,V::ForwardVector);
            Town.Beam(Rose+D*11,Rose+D*36,8,Shutter);
        }
        Town.Gem(Rose,V(12,16,16),Gold,6);
    }
    Frame(P,Yaw+180);
    for(int K:{-1,1}) Casement(V(-307,K*151,153),true);
    for(int J=1;J<Floors;++J)
    {
        const double Z=J*242+153;
        Frame(P,Yaw);
        for(int K=-1;K<=1;++K)
        {
            const bool Bay=K==0 && Style%3==1;
            if(Bay)
            {
                Town.Box(V(-361,0,Z),V(127,205,236),Shutter);
                Town.Box(V(-363,0,Z-112),V(149,227,18),Light);
                for(int S : {-1,1})
                    Town.Rafter(V(-310,S*80,Z-208),V(-419,S*80,Z-110),17,Dark);
                if(J==Floors-1) Town.Ring(V(-358,0,Z+118),146,12,101,8,Tile,.7);
            }
            Casement(V(Bay ? -426:-307,K*221,Z),true);
        }
        Frame(P,Yaw+180);
        for(int S : {-1,1}) Casement(V(-307,S*146,Z),false);
        for(int S : {-1,1})
        {
            Frame(P,Yaw+S*90);
            for(int K : {-1,1}) Casement(V(-Half-2,K*128,Z),Style%2==0);
            if(J==Floors-1) Casement(V(-Half-2,0,H+117),false);
        }
    }
    Frame(P,Yaw);
    for(int S : {-1,1})
    {
        const V Eave(-238,Style%2 ? S*171:0,H+106);
        Town.Box(Eave,V(169,136,133),Plaster);
        Town.Box(Eave+V(0,0,74),V(183,155,17),Tile);
        Casement(Eave-V(85,0,2),false);
        // Stepped, peaked and bellcast dormer hoods. The pane stays at its
        // original address so the family's night schedule still lines up.
        for(int Side:{-1,1})
        {
            const V Foot=Eave+V(-89,74*Side,78);
            const V Tip=Eave+V(-89,0,Style%5==2 ? 160 : 129);
            Town.Rafter(Foot,Tip,14,Shutter);
            Town.Rafter(Foot,Foot+V(157,0,0),13,Bronze);
            for(int J=0;J<5;++J)
            {
                const V L=FMath::Lerp(Foot,Tip,J*.2),R=FMath::Lerp(Foot,Tip,J*.2+.2);
                const V Mid=(L+R)*.5+V(83,0,0);
                Town.Box(Mid,V(175,(R-L).Size()+3,9),Tile*(1.f+.07f*(J%2)),
                    FRotator(0,0,Side*(Style%5==2?48:34)));
            }
            Town.Rafter(Eave+V(-91,Side*67,-70),Foot,9,Bronze);
        }
        if(Style%2==0) break;
    }
    const int Lot=FMath::Abs(FMath::RoundToInt(P.X*.031+P.Y*.071))+Style;
    // Sun-baked pots set in real flashing. Vary the stack along a row.
    for(int I=-1;I<=1;I+=2)
    {
        const V Pot(101+I*23,Half-106,Peak+147);
        const int Neck=36+(Lot%3)*11+I*8;
        Town.Ring(Pot,19,14,Neck,8,Lot%2?Bronze:Poppy);
        Town.Ring(Pot+V(0,0,Neck),19,19,9,8,Light);
        Town.Ring(Pot+V(0,0,Neck+9),13,13,1,8,Dark);
    }
    for(int S:{-1,1})
    {
        const V Crest(0,S*(Half+22),Peak);
        if(Lot%3!=1)
        {
            Town.Rafter(Crest,V(197,S*(Half+22),H+18),14,Shutter);
            Town.Rafter(Crest,V(-197,S*(Half+22),H+18),14,Shutter);
            Town.Box(Crest-V(0,0,46),V(14,15,108),Bronze);
        }
        if(Lot%2)
        {
            Town.Box(V(315,S*282,H*.5+45),V(22,23,H-90),Shutter);
            Town.Box(V(317,S*154,H-52),V(24,282,18),Shutter);
            Town.Rafter(V(318,S*284,H-198),V(318,S*212,H-55),16,Bronze);
        }
    }
    // Rear laundry balcony and an inset service door at the yard.
    Town.Box(V(310,0,111),V(15,107,222),Bronze);
    for(int I=-2;I<=2;++I)
        Town.Box(V(320,20*I,109),V(7,18,211),Lot%2?Oak:Shutter);
    Town.Box(V(326,0,226),V(48,144,18),Light);
    for(int Z:{42,154}) Town.Box(V(324,0,Z),V(5,97,7),Dark);
    if(Lot%4<2)
    {
        Town.Box(V(347,0,304),V(92,526,19),Oak);
        Town.Box(V(391,0,384),V(15,527,15),Shutter);
        for(int K=-5;K<=5;++K)
        {
            Town.Box(V(391,50*K,348),V(9,11,73),Bronze);
            if(K%2==0) Town.Rafter(V(311,50*K,221),V(379,50*K,300),14,Oak);
        }
        if(Lot%3) Town.Box(V(400,93,355),V(6,116,62),Lot%2?Jade:Linen);
    }
    Flush();
}

void FMarketBuilder::LakeWard()
{
    // The lake shares the river's level and material. Its shallow turquoise
    // shelf grades into a deeper blue before it meets the far pine shore.
    Frame();
    for(int I=-100;I<100;++I)
    for(int J=0;J<75;++J)
    {
        const double X=I*250, Y=6900+J*250;
        const float Depth=FMath::SmoothStep(0.,7800.,Y-6900.-.22*FMath::Abs(X));
        // Overlapping gravel beds read through the shallows. Leave the
        // offshore blue and the fish splash plane at the original level.
        const float Ripple=FMath::PerlinNoise2D(FVector2D(X/1170.,Y/769.));
        const C Water=FMath::Lerp(Dye(0x237c7b),Dye(0x143f61),Depth)*(1.f+.19f*Ripple*(1.f-Depth));
        const V P(X,Y,-168);
        Waterways.Quad(P,P+V(250,0,0),P+V(250,250,0),P+V(0,250,0),Water);
    }

    // Reed shelves and stones bridge the cut quay edge to the open lake.
    FRandomStream Rush(227);
    for(const auto& B:Banks)
    {
        for(int X=B.Left+210;X<B.Right-130;X+=437)
        {
            if((B.Left==-5950 && X<0) || (B.Jetty && FMath::Abs(X-B.Jetty)<666)) continue;
            if(Rush.FRand()<.28f && B.Jetty!=830) continue;
            for(int K=0;K<6;++K)
            {
                const V Boulder(X-112+45*K,B.Shore+49+27*(K%3),WaterZ-9);
                const V R(44+7*(K%4),61,42+(K%3)*13);
                Town.Gem(Boulder,R,Stone*(.51f+.055f*K),7);
                if(K%2==0) Town.Gem(Boulder+V(4,-5,R.Z*.69),R*.44,Moss,6);
            }
            for(int K=0;K<21;++K)
            {
                V Root(X+Rush.FRandRange(-154,154),B.Shore+Rush.FRandRange(31,142),WaterZ-14);
                Town.Gem(Root,V(41,53,Rush.FRandRange(19,54)),Stone*Rush.FRandRange(.38,.72),6);
                Tuft(Root,Rush.FRandRange(2.8,4.9),Rush,true);
                Tuft(Root+V(0,34,0),Rush.FRandRange(2.2,3.4),Rush,true);
            }
        }
        Flush();
        FlushMeadow();
    }
    int LastX=0, LastBank=0, LastShore=0;
    for(const FBank& B : Banks)
    {
        // Only the exposed edges have walls. Neighbouring plots remain one
        // continuous walkable surface, including the former city boundary.
        if (LastX==B.Left)
        {
            Embankment(V(B.Left,LastBank,0),V(B.Left,B.Inland,0),false);
            if (B.Left!=-5950) Embankment(V(B.Left,LastShore,0),V(B.Left,B.Shore,0),true);
        }
        LastX=B.Right;
        LastBank=B.Inland;
        LastShore=B.Shore;
        Embankment(V(B.Left,B.Inland,0),V(B.Right,B.Inland,0),false);
        const V West(B.Left==-5950 ? -250:B.Left,B.Shore,0),East(B.Right,B.Shore,0);
        if(B.Jetty)
        {
            const V Root(B.Jetty,B.Shore,0);
            Embankment(West,Root-V(250,0,0),true);
            Embankment(Root+V(250,0,0),East,true);
            Pier(Root);
            Sailboat(Root+V(479,802,-168),84,B.Left<0 ? Poppy : Jade);
        }
        else Embankment(West,East,true);
        for(int X=B.Left+458; X<B.Right-229; X+=1037)
        {
            if(B.Left==-5950 && X<0) continue;
            if(B.Jetty && FMath::Abs(X-B.Jetty)<384) continue;
            if(FMath::Abs(X-MarketRoutes::GateX)<320) continue;
            const V P(X,B.Shore-147,0);
            if(MarketRoutes::Verge(P.X,P.Y)>64 && ((X-B.Left)/1037)%3!=1) Lamp(P);
            if((X-B.Left)/1037%2==0) Bench(P-V(182,0,0),-90);
        }
        Flush();
    }
    // The canal ends at the old shoreline. Continue its east parapet
    // around the new stone terrace with no barrier across the approach.
    Embankment(V(2850,6900,0),V(2850,MarketPortal::QuayEnd,0),true);
    Embankment(V(-18500,-9900,0),V(-18500,9600,0),false);
    Embankment(V(18100,-15000,0),V(18100,13900,0),false);
    Embankment(V(2050,-13000,0),V(2850,-13000,0),false);
    Sailboat(V(-2370,15180,-168),-34,Jade);
    Sailboat(V(5050,13975,-168),32,Dye(0x335782));
    Sailboat(V(-9340,16200,-168),12,Poppy);
    Sailboat(V(1230,18300,-168),-15,Sand);

    // Frontages are placed in short runs along the curved streets. Leave
    // orchards, broad cross streets and courtyards between the runs.
    FRandomStream Lots(30156);
    int Style=0;
    auto Home=[&](V P,double Angle)
    {
        ++Style;
        if(Style%4==0) House(P,Angle,Lots.RandRange(0,11),696,false);
        else LakesideHouse(P,Angle,Lots.RandRange(1,143));
    };
    for(int S : {-1,1})
    for(int Lane=0;Lane<3;++Lane)
    {
        const int South=Lane==0 ? -13000 : Lane==1 ? -11000 : -8000;
        const int North=Lane==0 ? 8500 : Lane==1 ? 11800 : S<0 ? 9350:13700;
        for(int Y : {-12100,-9520,-8540,-5950,-4930,-2290,-1290,1280,2280,4780,7520,8560,9740,11050,12100})
        {
            if(Y<South+650 || Y>North-900) continue;
            const double X=S*MarketRoutes::LakeLane(Lane,Y);
            const double Slope=S*(MarketRoutes::LakeLane(Lane,Y+10)-MarketRoutes::LakeLane(Lane,Y-10))*.05;
            const double Yaw=FMath::RadiansToDegrees(-FMath::Atan(Slope));
            for(int Edge : {-1,1})
            {
                const V P(X+Edge*864,Y,0);
                if(Lane==1 && (Y>10300 || (Y>6800 && S==1))) continue;
                if(Y>9600 && S==1 && Lane==2 && Edge>0) continue;
                if((Y==1280 || Y==2280) && Lane==1 && Edge*S<0) continue;
                if(Lots.FRand()<.72f) Home(P,Yaw+(Edge==1?0:180));
                else Tree(P,Lots.FRandRange(1.08f,1.64f));
            }
        }
        for(int Y=South+680;Y<North-410;Y+=1150)
        {
            const double X=S*MarketRoutes::LakeLane(Lane,Y);
            const int Side=Lots.RandRange(0,1) ? 1 : -1;
            V P(X+Side*367,Y,0);
            if(MarketRoutes::Verge(P.X,P.Y)<58) continue;
            const int Lot=(Y-South-680)/1150;
            if(Lot%4==0) Torch(P);
            else if(Lot%4!=2) Lamp(P);
        }
        Flush();
    }
    // The fruit market occupies the space between two long lanes. Set
    // back the stalls from the crossings, with a clear path up the middle.
    for(int S : {-1,1})
    {
        for(int K=0;K<3;++K)
        {
            const V Pitch(S*14320,940+K*683,0);
            Stall(Pitch,S>0?180:0,K==0 ? Poppy : K==1 ? Jade : Sand,K+1);
            Garden(Pitch-V(S*285,0,0),90,6);
        }
        Cart(V(S*14310,2740,0),S*47);
        Cart(V(S*9650,6880,0),S*68);
        for(int Y : {-9560,-8620,-5870,-4800})
        {
            const V Shop(S*(Y<-7900 ? 10330:14410),Y,0);
            if(Y<-7900) Home(Shop,S>0 ? 0:180);
            else Tree(Shop,1.41f);
        }
        for(int Y : {-6420,-1810,1820,4210})
        {
            Garden(V(9760*S,Y,0),90,6);
            if(Y<0) Garden(V(14300*S,Y-300,0),90,6);
        }
    }
    // A small cargo yard on the east headland, opposite the fruit quay.
    for(int K=0;K<3;++K)
    {
        Home(V(17396,9970+K*1037,0),-6);
        Garden(V(16860,9790+K*1037,0),90,6);
    }
    for(int S : {-1,1})
    {
        const V Wharf(16150+S*928,13210,0);
        Cart(Wharf,S*118);
        Frame(Wharf+V(306,0,0));
        Solid(V(0,0,51),V(206,178,105),false);
        Crate(V(26,26,0));
        Barrel(V(-58,-66,0));
        Barrel(V(-58,41,0));
    }
    // River merchants, sheltered greens and a pair of former defence towers.
    for(int X : {-3490,-2450,-770,865,4030})
    {
        for(int Y : {-12090,-9650,-8520})
        {
            if(X==-770 || (X==865 && Y==-9650)) Tree(V(X,Y,0),1.38f);
            else Home(V(X,Y,0),Y==-9650 ? 90 : -90);
        }
    }
    // Alternate banks along the upper towpath. Leave the east bank by the
    // wheel to the mill's own lanterns, and the nearest bridge corner clear.
    Lamp(V(2850,-12350,0));
    Lamp(V(2050,-9890,0));
    Lamp(V(2850,-8620,0));
    Lamp(V(2050,-6460,0));
    for(int S : {-1,1})
    {
        Tower(V(S*10750,-5750,0),274,983,false);
        for(int Y : {-4460,-2580,-1150,1000,2430,4450,5190})
        {
            double X=S*(10360+Lots.RandRange(-225,155));
            Tree(V(X,Y,0),Lots.FRandRange(1.12f,1.67f));
            Bench(V(X-S*186,Y,0),S>0?0:180);
            if (Y<0) Garden(V(X+S*247,Y+194,0),S*80,6);
        }
        for(int X : {6850,9260,10860,12100,13750,15400,17100})
            for(int Y : {-3290,3280})
                if(MarketRoutes::Verge(X*S,Y)>53)
                {
                    if(X==6850 || X==13400) Torch(V(X*S,Y,0));
                    else Lamp(V(X*S,Y,0));
                }
    }
    for(int X : {-5040,-1390,236,3690,5220})
        Garden(V(X,6595,0),0,6);
    Tower(V(10725,9450,0),289,1580,true);
    for(int X : {10400,11200,13600})
        for(int Y : {7190,8240,10600})
            Tree(V(X,Y,0),Lots.FRandRange(1.09f,1.52f));
    for(int X : {-13790,-12780,-11770,11100,12210,13320})
        Home(V(X,X<0?11450:11420,0),-90);
    for(int S : {-1,1})
    {
        for(int X : {6900,8220,9460,11200,13400,15400,17100})
        {
            const V P(X*S,5540+Lots.FRandRange(-90,90),0);
            if(MarketRoutes::Verge(P.X,P.Y)>348) Tree(P,1.34f);
        }
    }
    Flush();
}
