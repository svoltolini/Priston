#include "MarketBuilder.h"
#include "MarketRoutes.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace MarketArt;

void FMarketBuilder::Canal()
{
    // The banks end at X=2050 and X=2850. Only the five decks reconnect them.
    constexpr int Mid=2450, Half=400;
    Frame(V(Mid,0,0));
    FRandomStream River(784);
    // Shared normal field across the channel. Darken the retaining walls
    // and the underside of each span. The material adds animated refraction.
    constexpr int First=-163, Last=87, Stride=Last-First+1;
    for(int I=-12; I<=12; ++I)
    {
        for(int J=First;J<=Last;++J)
        {
            const double X=I*Half/12., Y=FMath::Clamp(J*80.,-13000.,6900.);
            const double Edge=FMath::Abs(X)/Half;
            const double Deck=3600*FMath::Clamp(FMath::RoundToDouble(Y/3600.),-3.,1.);
            const float Arch=FMath::SmoothStep(281.,678.,FMath::Min(FMath::Abs(Y-Deck),FMath::Abs(Y-6230.)));
            const C Tint=FMath::Lerp(Dye(0x0c3941),Dye(0x458676),float(Edge*Edge))*
                float((.35+.65*Arch)*(1-.72*FMath::SmoothStep(.81,1.,Edge)));
            const int K=Waterways.Points.Num();
            Waterways.Vertex(V(Mid+X,Y,-168),V::UpVector,Tint);
            if (I>-12 && J>First)
                Waterways.Indices.Append({K-Stride-1,K,K-1,K-Stride-1,K-Stride,K});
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
                Town.RoundedBox(V(X,Y,43),V(42,38,93),Stone,1.55);
                Town.RoundedBox(V(X,Y,91),V(51,49,13),Light,2.5);
                if(J==N) continue;
                for(int Z : {44,79}) Town.RoundedBox(V(X,Y+Step/2,Z),V(8,Step,7),Iron,1.1);
                for(int I=0;I<2;++I)
                {
                    const V P(X,Y+Step*(I+.5)/2,8);
                    Town.RoundedBox(P,V(61,Step*.5-2,18),Light,1.55);
                    for(int K=0;K<4;++K)
                        Town.Box(P+V(-9*S,10*(K%2),-29-43*K),V(49,Step*.5-2,40),(K==3?FMath::Lerp(Stone,Moss,.47f):Stone)*River.FRandRange(.6f,.95f));
                }
                if(J%4==2)
                {
                    Town.Box(V(X-23*S,Y,43),V(10,21,27),Jade);
                    Town.Gem(V(X-31*S,Y,43),V(5,7,7),Brass);
                    for(int K=0;K<3;++K)
                        Town.Box(V(X-35*S,Y+K*7,-128-K*15),V(5,28-K*6,29),Moss*.61f);
                }
                if (J%3==1)
                    for(int K=0;K<46;++K)
                    {
                        const V P(X-S*River.FRandRange(42,89),Y+River.FRandRange(-99,99),-180);
                        const double H=River.FRandRange(48,131);
                        const V Lean(-S*River.FRandRange(-8,38),River.FRandRange(-21,21),0);
                        const V Tip=P+Lean+V(0,0,H);
                        const V Joint=P+Lean*.24+V(0,0,H*.65);
                        const V Blade=V::RightVector.RotateAngleAxis(138*K,V::UpVector)*River.FRandRange(1.5,4.3);
                        const C Grass=FMath::Lerp(Dye(0x325539),Dye(0xa4a350),River.FRand());
                        for(int Side : {-1,1})
                        {
                            Town.Quad(P-Blade*Side,P+Blade*Side,Joint+Blade*Side,Joint-Blade*Side,Grass*.7f);
                            Town.Face(Joint-Blade*Side,Joint+Blade*Side,Tip,Grass);
                        }
                        if (K%11==0) Town.Gem(Tip,V(2,2,10),Bronze,5);
                    }
            }
        }
    };
    Quay(-13000,MarketRoutes::MillBridge-320);
    Quay(MarketRoutes::MillBridge+320,-7500);
    Quay(-6900,-3900);
    Quay(-3300,-416);
    Quay(416,3300);
    Quay(3900,5930);
    Quay(6530,6900);
    Flush();

    MillCrossing();
    for(int Y : {-7200,-3600,0,3600,6230})
    {
        const int W=Y==0 ? 416 : 300;
        Frame(V(Mid,Y,0));
        Solid(V(0,0,-20),V(802,W*2,40),true,true);
        Town.Box(V(0,0,-22),V(800,W*2,40),Dye(0x64594d));
        Flush();
        Cobblestones(Mid-Half,Mid+Half,Y-W,Y+W,true);
        Frame(V(Mid,Y,0));
        for(int S : {-1,1})
        {
            const C Badge=Y<0?Jade:Y>0?Poppy:Brass;
            for(int K=-3;K<=3;++K)
            {
                const V P(100*K,S*(W+32),38);
                if(K || Y)
                {
                    Town.Box(P,V(34,8,34),Badge,FRotator(45,0,0));
                    Town.Gem(P+V(0,6*S,0),V(8,3,8),Gold,6);
                }
                Town.Box(V(100*K,S*(W-59),.7),V(19,19,.9),Badge,FRotator(0,45,0));
            }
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
                Town.RoundedBox(V(25+50*J,W*S,28),V(49,45,64),Stone*River.FRandRange(.78f,1.15f),1.55);
                Town.RoundedBox(V(25+50*J,W*S,65),V(49,56,12),Light,2.5);
                if (J%4==0)
                {
                    Town.RoundedBox(V(50*J,W*S,41),V(65,67,93),Light,2.5);
                    Town.Plank(V(50*J,W*S,91),V(76,78,11),Bronze);
                }
            }
            if (Y==0)
            {
                // A gold sun in a blue enamel lozenge above the river arch.
                const V Shield(0,S*(W+30),28);
                Town.Box(Shield,V(64,12,64),Brass,FRotator(45,0,0));
                Town.Box(Shield+V(0,S*7,0),V(54,6,54),Dye(0x1a5176),FRotator(45,0,0));
                Town.Gem(Shield+V(0,S*12,0),V(15,6,15),Gold,10);
                Frame();
                for (int Bank : {-1,1})
                {
                    const V Pole=MarketRoutes::Standard(Bank,S);
                    const V Bar=MarketRoutes::Crossbar(Bank,S);
                    Town.Ring(Pole-V(0,0,262),10,6,278,10,Oak);
                    Town.Ring(Pole-V(0,0,262),18,13,26,10,Brass);
                    Town.Ring(Pole+V(0,0,12),10,3,26,8,Gold);
                    Town.Gem(Pole+V(0,0,42),V(9,9,14),Gold,8);
                    Town.Beam(Pole-Bar*13,Pole+Bar*106,7,Brass);
                    Town.Gem(Pole+Bar*107,V(7),Gold,8);
                }
            }
            // One post per landing, on opposite corners across the deck.
            Lamp(V(Mid+S*Half,Y+S*W,0));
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
        Course(11,14,16,3,Celadon);
        Town.Beam(P+V(0,8,33)*Size,P+V(0,21,29)*Size,2*Size,Glaze);
        Town.Beam(P+V(0,21,29)*Size,P+V(0,14,17)*Size,2*Size,Glaze);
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
    for(int I=-4;I<=4;++I)
    {
        Town.Box(V(128,I*33,54),V(6,22,22),I%2?Celadon:Gold,FRotator(0,0,45));
        Town.Ring(V(284,I*59,220),22,20,7,14,Clay);
        Town.Gem(V(287,I*59,227),V(6,22,22),I%2?Celadon:Light,10);
        Town.Gem(V(281,I*59,227),V(3,12,12),Gold,10);
    }
    Town.Plank(V(284,0,202),V(62,570,11),Bronze);
    for(int S:{-1,1})
    {
        Town.Plank(V(-333,290*S,281),V(72,261,17),Jade);
        Town.Rafter(V(-337,163*S,188),V(-337,227*S,274),15,Bronze);
        Town.Plank(V(0,321*S,242),V(585,16,19),Celadon);
        for(int K=-2;K<=2;++K) Town.Plank(V(K*133,327*S,137),V(9,11,214),Bronze);
    }
    Lantern(V(241,0,218),.85,551,24400);
    LightAt(V(-29,0,230),Dye(0xffd599),623,74600,EMarketGlow::Interior);
    Town.Beam(V(241,0,274),V(299,0,278),7,Iron);
    Flush(Owner.Paint); // Sheltered shelves and floor stay dry.

    Frame(Origin,90);
    Town.Plank(V(-386,0,305),V(39,242,77),Oak);
    for(int J : {-1,0,1}) Jug(V(-418,68*J,269),J==0?Gold:Celadon,1.53);
    Owner.ShopRoof=Flush();
    PlaceModel(Owner.KilnRoof,Origin,90,V::OneVector,Owner.CraftPaint,Owner.ShopRoof);
}

void FMarketBuilder::Garden(V P, double Yaw, int Count)
{
    FRandomStream Field(Owner.Seed+int(P.X*19-P.Y));
    for(int J=0;J<Count*4;++J)
        Tuft(P+V(Field.FRandRange(-32*Count,32*Count),Field.FRandRange(-53,53),30).RotateAngleAxis(Yaw,V::UpVector),
            Field.FRandRange(.74f,1.44f),Field);
    FRandomStream GardenSeed(Owner.Seed+int(P.X+P.Y));
    Frame(P,Yaw);
    const double Length=68*Count;
    Solid(V(0,0,32),V(Length,148,64),false);
    Town.Box(V(0,0,16),V(Length-8,124,32),Moss);
    for (int S : {-1,1})
    {
        for(int K=0;K<Count;++K)
        {
            const V Edge((K+.5)*68-Length*.5,S*68,16);
            Town.RoundedBox(Edge,V(66,19,37),Stone*GardenSeed.FRandRange(.68f,1.09f),1.55);
            Town.RoundedBox(Edge+V(0,0,21),V(66,23,8),Light,1.55);
        }
        Town.Box(V(S*(Length*.5-10),0,19),V(20,115,39),Stone);
    }
    FFacets Sprays;
    Sprays.Frame=Town.Frame;
    TArray<FVector2D> UV;
    for(int I=0;I<Count*16;++I)
    {
        const V Root(GardenSeed.FRandRange(24-Length*.5,Length*.5-24),GardenSeed.FRandRange(-44,44),30);
        const V Dir=V::ForwardVector.RotateAngleAxis(137.5*I,V::UpVector);
        const V Tip=Root+Dir*GardenSeed.FRandRange(14,48)+V(0,0,GardenSeed.FRandRange(41,99));
        const V Side=(Dir^V::UpVector)*GardenSeed.FRandRange(22,41);
        const C Tint=FMath::Lerp(Dye(0x32572a),Dye(0xb5ce65),GardenSeed.FRand());
        const V N=(Dir+V::UpVector).GetSafeNormal();
        const int K=Sprays.Points.Num();
        Sprays.Vertex(Root-Side,N,Tint*.56f);
        Sprays.Vertex(Root+Side,N,Tint*.56f);
        Sprays.Vertex(Tip+Side,N,Tint*1.23f);
        Sprays.Vertex(Tip-Side,N,Tint*1.23f);
        Sprays.Indices.Append({K,K+1,K+2,K,K+2,K+3});
        UV.Append({FVector2D(0,1),FVector2D(1,1),FVector2D(1,0),FVector2D(0,0)});
        if (I%3) continue;
        const V Bloom=Root+V(0,0,GardenSeed.FRandRange(48,86))+Dir*12;
        Town.Beam(Root,Bloom,1.5,Leaf);
        const C Petal=I%4==0 ? Gold : I%5==0 ? Poppy : Linen;
        Town.Gem(Bloom,V(3,3,4),Gold,4);
        for(int J=0;J<6;++J)
        {
            const V Ray=Dir.RotateAngleAxis(60*J,V::UpVector);
            const V Edge=(Ray^V::UpVector)*3.5;
            const V End=Bloom+Ray*7+V(0,0,3);
            Town.Quad(Bloom,End-Edge,End+Ray*3,End+Edge,Petal);
            Town.Quad(Bloom,End+Edge,End+Ray*3,End-Edge,Petal);
        }
    }
    auto* Border=NewObject<UProceduralMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    Border->SetupAttachment(Owner.GetRootComponent());
    Border->SetMobility(EComponentMobility::Static);
    Sprays.Upload(Border,Owner.ClimateMaterial(Owner.LeafPaint),true,false,&UV);
    Border->RegisterComponent();
    Flush();
}
