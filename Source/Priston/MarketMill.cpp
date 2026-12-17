#include "MarketBuilder.h"
#include "MarketRoutes.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace MarketArt;

void FMarketBuilder::MillCrossing()
{
    const FRandomStream Previous=Dice;
    Dice.Initialize(1349);
    constexpr int Y=MarketRoutes::MillBridge;
    constexpr double Half=320.;
    const V Origin(2450,Y,0);
    const C Soot=Dye(0x625b56), Slate=Dye(0x27494f);
    // A shallow humpback with a continuous barrel vault under the deck.
    // Fit each collision slab to the same curve the pavers use.
    for(int I=-8;I<8;++I)
    {
        auto Deck=[](double X){return V(X,0,MarketRoutes::Crown(2450+X));};
        auto Vault=[](double X){return V(X,0,39.-245.*FMath::Square(X/400.));};
        const V A=Deck(I*50.), B=Deck((I+1)*50.);
        const V U=Vault(A.X), W=Vault(B.X);
        const FRotator Slope=(B-A).Rotation();
        Town.Frame=FTransform(Slope,Origin+(A+B)*.5);
        Solid(V(0,0,-17),V((B-A).Size()+1,Half*2,34),true,true);
        for(int S:{-1,1}) Solid(V(0,S*Half,49),V((B-A).Size()+2,46,108),false);
        Frame(Origin);
        const V Edge(0,Half,0), Lip(0,0,3);
        Town.Quad(A-Edge-Lip,B-Edge-Lip,B+Edge-Lip,A+Edge-Lip,Soot);
        Town.Quad(U+Edge,W+Edge,W-Edge,U-Edge,Soot);
        for(int S:{-1,1})
        {
            const V E=Edge*S;
            const C Block=Stone*Dice.FRandRange(.83f,1.14f);
            Town.Quad(U+E,W+E,B+E,A+E,Block);
            Town.Quad(W+E,U+E,A+E,B+E,Block);
            Town.Beam(U+E,W+E,36,Light);
            const V Mid=(A+B)*.5+E;
            Town.Box(Mid+V(0,0,31),V((B-A).Size()-.8,51,72),Block,Slope);
            Town.Box(Mid+V(0,0,69),V((B-A).Size()-.7,64,14),Light,Slope);
            Town.Beam(A+E*.78,B+E*.78,4,Brass);
            if(I%4==0)
            {
                const V Cap=A+E;
                Town.Box(Cap+V(0,0,45),V(68,67,110),Stone);
                Town.Box(Cap+V(0,0,102),V(84,83,13),Light);
                if(I==0)
                {
                    Town.Box(Cap+V(0,S*36,31),V(63,11,63),Slate,FRotator(45,0,0));
                    Town.Gem(Cap+V(0,S*45,31),V(20,9,20),Gold,12);
                }
            }
        }
    }
    Flush();
    Cobblestones(2050,2850,Y-Half,Y+Half,true);
    for(int S:{-1,1})
        Tree(V(1455,Y+S*649,0),1.16f,S<0?ETree::Linden:ETree::Poplar);
    // The mill's axle enters a timber hoist above the public towpath.
    const V Hub=MarketRoutes::WheelHub;
    Frame(Hub);
    Town.Beam(V(-128,0,0),V(180,0,0),39,Oak);
    for(int S:{-1,1})
    {
        const V Block(155,314*S,-177);
        for(int K=0;K<6;++K)
            Town.Box(Block+V(0,0,K*32),V(102-K*8,90-K*7,31),Stone*(.54f+.07f*K));
        for(int K=0;K<5;++K)
            Town.Plank(V(0,S*(36+K*66),338),V(26,64,23),K%2?Poppy:Sand);
        Town.Rafter(V(155,314*S,-200),V(155,314*S,282),26,Oak);
        Town.Rafter(V(155,314*S,231),V(40,314*S,341),18,Bronze);
        Town.Rafter(V(155,314*S,277),V(338,314*S,392),19,Oak);
        Town.Rafter(V(155,314*S,70),V(155,0,0),14,Oak);
        Town.Rafter(V(155,314*S,181),V(155,0,316),14,Oak);
        Town.Plank(V(175,S*163,366),V(379,332,24),Slate,FRotator(9,0,0));
        Lantern(V(91,317*S,219),.67,454,26100);
    }
    // Bearing blocks transfer the axle load into the knees, behind the paddles.
    for(int Side:{-1,1})
    {
        Town.Box(V(157,0,35*Side),V(76,125,29),Bronze);
        for(int Yoke:{-1,1})
            Town.Beam(V(117,44*Yoke,32*Side),V(194,44*Yoke,32*Side),10,Iron);
        Town.Rafter(V(153,314*Side,-77),V(155,39,-19),19,Bronze);
        Town.Rafter(V(155,Side*54,26),V(155,Side*155,264),17,Oak);
        Town.Box(V(143,288*Side,114),V(51,32,211),Jade);
    }
    Town.Plank(V(155,0,291),V(31,693,38),Oak);
    Town.Box(V(130,0,289),V(21,391,82),Bronze);
    Town.Box(V(118,0,289),V(6,369,67),Slate);
    Inscribe(V(111,0,289),TEXT("SUN MILL"),251,Linen);
    Planter(V(148,-202,71),9,Poppy);
    Planter(V(148,202,71),9,Linen);
    Flush();
    Frame();
    for(int I=0;I<24;++I)
    {
        auto Spoke=[](int K){return V(0,1,0).RotateAngleAxis(15.*K,V::ForwardVector);};
        const V A=Spoke(I),B=Spoke(I+1);
        for(int S:{-1,1})
        {
            const V Side(76*S,0,0);
            Town.Rafter(Side+A*211,Side+B*211,22,Bronze);
            Town.Beam(Side*1.13+A*214,Side*1.13+B*214,6,Iron);
            if(I%2==0) Town.Rafter(Side,Side+A*211,15,Oak);
            Town.Beam(Side+A*135,Side+B*135,11,Iron);
            Town.Beam(Side+A*67,Side+B*67,10,Brass);
            if(I%2==0) Town.Gem(Side*1.11+A*134,V(7),Gold);
            Town.Gem(Side*1.16+A*213,V(6),Brass);
        }
        Town.Plank(A*217,V(177,47,8),I%3?Bronze:Oak,FRotator(0,0,-15.*I));
    }
    Town.Gem(V(-95,0,0),V(17,41,41),Brass,12);
    auto* Wheel=NewObject<UProceduralMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    Wheel->SetupAttachment(Owner.GetRootComponent());
    Wheel->SetMobility(EComponentMobility::Movable);
    Wheel->SetRelativeLocation(Hub);
    Town.Upload(Wheel,Owner.ClimateMaterial(Owner.Paint),true,true);
    Wheel->RegisterComponent();
    Owner.MillWheel=Wheel;
    Town=FFacets();
    // Bread and grain on opposite sides of the cross street. Leave the
    // landing and the towpath clear for travel in both directions.
    Stall(V(3470,Y-635,0),-90,Dye(0xa84927),3);
    Frame(V(3420,Y+646,0));
    Solid(V(0,0,59),V(196,161,119),false);
    Barrel(V(-52,-26,0));
    Crate(V(37,12,0));
    for(int I=-1;I<=1;++I)
    {
        const V P(36,24*I,87);
        Town.Gem(P,V(29,21,27),Sand,10);
        Town.Ring(P+V(0,0,21),6,12,13,11,Linen);
        Town.Ring(P+V(0,0,23),9,9,4,11,Bronze);
        for(int K:{-1,1}) Town.Beam(P+V(28,-8,3*K),P+V(28,8,3*K),3,Poppy);
        Town.Beam(P+V(29,-9,-11),P+V(29,-9,11),2,Oak);
    }
    Cart(V(1117,Y-1020,0),39);
    Bench(V(1132,Y+541,0),90);
    Tree(V(4630,Y-610,0),1.03f,ETree::Orchard);
    Flush();
    Dice=Previous;
}
