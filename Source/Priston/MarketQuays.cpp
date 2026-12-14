#include "MarketBuilder.h"

using namespace MarketArt;

void FMarketBuilder::Canal()
{
    // The banks end at X=2050 and X=2850. Only the three decks reconnect them.
    constexpr int Mid=2450, Half=400;
    Frame(V(Mid,0,0));
    FRandomStream River(784);
    const C Deep=Dye(0x205860), Shallow=Dye(0x529589);
    for(int I=-10; I<10; ++I)
    {
        for (int J=-73; J<73; ++J)
        {
            auto Wave=[](int A,int B)
            {
                return V(A*40,B*80,-173+3*FMath::Sin(A*.89+B*1.57)+2*FMath::Cos(B*.92-A*1.43));
            };
            const C Water=FMath::Lerp(Deep,Shallow,FMath::Abs(I)*.075f)*River.FRandRange(.91f,1.09f);
            Town.Quad(Wave(I,J),Wave(I+1,J),Wave(I+1,J+1),Wave(I,J+1),Water);
            if(River.FRand()<.16f)
            {
                const V P=Wave(I,J)+V(4,0,5);
                Town.Face(P,P+V(42,0,1),P+V(11,6,1),Dye(0x9acfc2));
            }
        }
    }
    // Leave the bridge mouths open, with a continuous curb and low iron rail elsewhere.
    auto Quay=[&](int A,int B)
    {
        const int N=FMath::RoundToInt((B-A)/170.);
        const double Step=double(B-A)/N;
        for(int S : {-1,1})
        {
            const double X=S*Half;
            Solid(V(X,(A+B)*.5,40),V(43,B-A,90),false);
            Town.Box(V(X,(A+B)*.5,-100),V(49,B-A,219),Stone*.68f);
            for(int J=0;J<=N;++J)
            {
                const double Y=A+Step*J;
                Town.Box(V(X,Y,43),V(42,38,93),Stone);
                Town.Box(V(X,Y,91),V(51,49,13),Light);
                if(J==N) continue;
                for(int Z : {44,79}) Town.Box(V(X,Y+Step/2,Z),V(8,Step,7),Iron);
                for(int I=0;I<2;++I)
                {
                    const V P(X,Y+Step*(I+.5)/2,8);
                    Town.Box(P,V(61,Step*.5-2,18),Light);
                    for(int K=0;K<4;++K)
                        Town.Box(P+V(-9*S,10*(K%2),-29-43*K),V(49,Step*.5-2,40),Stone*River.FRandRange(.6f,.95f));
                }
                if (J%3==1)
                    for(int K=0;K<14;++K)
                    {
                        const V P(X-S*River.FRandRange(39,68),Y+River.FRandRange(-81,87),-180);
                        Town.Beam(P,P+V(-S*River.FRandRange(4,26),12,River.FRandRange(34,103)),5,K%3?Leaf:Gold);
                    }
            }
        }
    };
    Quay(-5840,-3900);
    Quay(-3300,-416);
    Quay(416,3300);
    Quay(3900,5840);
    Flush();

    for(int Y : {-3600,0,3600})
    {
        const int W=Y==0 ? 416 : 300;
        Frame(V(Mid,Y,0));
        Solid(V(0,0,-20),V(802,W*2,40),true,true);
        Town.Box(V(0,0,-22),V(809,W*2,40),Stone);
        // Staggered paving between two inset bronze lines.
        for(int I=-8;I<8;++I)
            for(int J=-6;J<6;++J)
            {
                const V P(25+50*I,(J+.5)*W/6.,-5);
                Town.Box(P,V(49,W/6.-1,9),Light*River.FRandRange(.68f,.99f));
            }
        for(int S : {-1,1})
        {
            Town.Plank(V(0,S*(W-83),0),V(804,11,1),Bronze);
            Solid(V(0,W*S,40),V(812,46,88),false);
            for(int J=-8; J<8; ++J)
            {
                auto ArchPoint=[](double T,double Z){return V(400*T,0,Z-166*T*T);};
                const V A=ArchPoint(J/8.,-43),B=ArchPoint((J+1)/8.,-43);
                const V Edge(0,(W-4)*S,0);
                if (S>0) Town.Quad(A-Edge,A+Edge,B+Edge,B-Edge,Stone);
                Town.Quad(A+Edge,B+Edge,V(B.X,Edge.Y,-12),V(A.X,Edge.Y,-12),Stone);
                Town.Quad(B+Edge,A+Edge,V(A.X,Edge.Y,-12),V(B.X,Edge.Y,-12),Stone);
                Town.Beam(A+Edge,B+Edge,32,Light);
                Town.Box(V(25+50*J,W*S,28),V(49,45,64),Stone*River.FRandRange(.78f,1.15f));
                Town.Box(V(25+50*J,W*S,65),V(49,56,12),Light);
                if (J%4==0)
                {
                    Town.Box(V(50*J,W*S,41),V(65,67,93),Light);
                    Town.Plank(V(50*J,W*S,91),V(76,78,11),Bronze);
                }
            }
            for(int End : {-1,1}) Lamp(V(Mid+End*Half,Y+S*W,0));
            Frame(V(Mid,Y,0));
        }
        Flush();
    }
}

void FMarketBuilder::Pottery()
{
    // Shelves, wheel-thrown pots, kiln brick and floor stay when the roof lifts.
    const V Origin=Owner.PotteryOrigin();
    Frame(Origin,90);
    const C Clay=Dye(0xac5d39), Celadon=Dye(0x529287);
    for(int I=-16; I<=16; ++I)
        Town.Plank(V(0,26*I,0),V(707,25,5),Bronze*Dice.FRandRange(1.05f,1.68f));
    Solid(V(333,0,152),V(33,869,304),false);
    Town.Box(V(333,0,152),V(33,869,304),Sand);
    for(int J=-5;J<=5;++J)
    {
        Town.Plank(V(303,77*J,162),V(24,19,324),Oak);
        for(int K=0;K<5;++K)
            Town.Box(V(301,77*J,19+35*K),V(23,74,32),Clay*Dice.FRandRange(.58f,1.07f));
    }
    auto Jug = [&](V P,C Glaze,double Size)
    {
        auto Course=[&](double Z,double A,double B,double H,C Tint)
            {Town.Ring(P+V(0,0,Z*Size),A*Size,B*Size,H*Size,12,Tint);};
        Course(0,9,16,18,Glaze);
        Course(18,16,14,4,Gold);
        Course(22,14,8,9,Glaze);
        Course(31,8,9,8,Glaze);
        Course(39,10,10,3,Gold);
        Course(42,7,7,.2,Dark);
    };
    for(int S : {-1,1})
    {
        Solid(V(0,S*374,157),V(706,117,314),false);
        Town.Box(V(0,S*417,154),V(693,27,308),Light);
        Solid(V(-330,S*296,136),V(42,259,272),false);
        Town.Box(V(-330,S*296,136),V(42,259,272),Sand);
        for(int Y : {164,412})
            Town.Plank(V(-332,S*Y,162),V(51,33,324),Oak);
        Window(V(-356,S*291,146),Jade,true);
        Lantern(V(-398,S*171,196),.62,488,31900);
        for(int J=0;J<4;++J)
        {
            Town.Plank(V(0,S*366,33+61*J),V(558,73,8),Oak);
            for(int K=-5; K<=5; ++K)
                Jug(V(K*49,S*356,37+61*J),J%2?Celadon:K%2?Clay:Light,Dice.FRandRange(.64f,1.14f));
        }
        for(int I : {-1,1}) Town.Plank(V(I*282,S*366,116),V(18,75,232),Oak);
        Barrel(V(236,S*236,0));
        Solid(V(236,S*236,47),V(78,78,94),false);
    }
    Solid(V(179,0,49),V(85,326,98),false);
    Town.Plank(V(179,0,47),V(85,326,94),Oak);
    Town.Box(V(179,0,96),V(103,343,10),Sand);
    for(int I=-6;I<=6;++I) Town.Plank(V(135,I*24,46),V(9,22,78),Bronze);
    for(int I=-2;I<=2;++I) Jug(V(178,60*I,101), I%2?Celadon:Light,1.2);
    Lantern(V(241,0,218),.85,551,24400);
    LightAt(V(-29,0,230),Dye(0xffd599),532,33100,EMarketGlow::Interior);
    Town.Beam(V(241,0,274),V(299,0,278),7,Iron);
    Flush();

    Frame(Origin,90);
    Town.Plank(V(0,0,309),V(734,903,24),Oak);
    for(int S : {-1,1})
    {
        const V Ridge(355*S,0,588);
        Town.Face(V(355*S,-432*S,316),V(355*S,432*S,316),Ridge,Light);
        Town.Rafter(Ridge,V(355*S,0,316),24,Oak);
        for(int K : {-1,1}) Town.Rafter(Ridge,V(355*S,K*434,316),26,Oak);
        Town.Rafter(V(-344,S*164,221),V(-344,S*66,313),26,Oak);
    }
    Roof(V(0,0,316),479,400,282,Dye(0x41635e),true);
    Town.Plank(V(-386,0,305),V(39,242,77),Oak);
    for(int J : {-1,0,1}) Jug(V(-418,68*J,269),J==0?Gold:Celadon,1.53);
    Owner.ShopRoof=Flush();
}

void FMarketBuilder::Garden(V P, double Yaw, int Count)
{
    FRandomStream GardenSeed(Owner.Seed+int(P.X+P.Y));
    Frame(P,Yaw);
    const double Length=68*Count;
    Solid(V(0,0,32),V(Length,148,64),false);
    Town.Box(V(0,0,16),V(Length,142,32),Moss);
    for (int S : {-1,1})
    {
        for(int K=0;K<Count;++K)
        {
            const V Edge((K+.5)*68-Length*.5,S*68,16);
            Town.Box(Edge,V(66,19,37),Stone*GardenSeed.FRandRange(.68f,1.09f));
            Town.Box(Edge+V(0,0,21),V(66,23,8),Light);
        }
        Town.Box(V(S*(Length*.5-10),0,19),V(20,115,39),Stone);
    }
    for(int I=0;I<Count*6;++I)
    {
        const V Sprig(GardenSeed.FRandRange(32-Length*.5,Length*.5-32),GardenSeed.FRandRange(-39,39),
            GardenSeed.FRandRange(33,56));
        const C Tint=FMath::Lerp(Moss,Leaf,GardenSeed.FRand());
        Town.Crown(Sprig,V(39,33,GardenSeed.FRandRange(22,44)),Tint);
        const C Bloom=I%4==0 ? Gold : I%3==0 ? Poppy : Linen;
        for(int J=0;J<3;++J)
        {
            const V Tip=Sprig+V(GardenSeed.FRandRange(-21,21),GardenSeed.FRandRange(-16,16),32);
            Town.Gem(Tip,V(9,9,7),Bloom,4);
        }
    }
    Flush();
}
