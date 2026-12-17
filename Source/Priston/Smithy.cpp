#include "MarketBuilder.h"
#include "TradeArt.h"

using namespace MarketArt;

void FMarketBuilder::Smithy()
{
    Flush();
    Frame(V(-4850,850,0),90);
    Solid(V(0,0,144),V(342,460,288));
    const C Slate=Dye(0x394754), Soot=Dye(0x493b36), Steel=Dye(0x536171);
    Town.RoundedBox(V(0,0,9),V(352,466,22),Stone,4);
    for(int Side:{-1,1})
    {
        for(int End:{-1,1})
        {
            const V P(End*149,Side*211,0);
            Town.Plank(P+V(0,0,146),V(21,21,292),Oak);
            Town.RoundedBox(P+V(0,0,37),V(39,39,52),Stone,3);
            Town.Beam(P+V(0,0,206),P+V(0,-Side*69,274),13,Bronze);
            Town.Beam(P+V(0,0,206),P+V(-End*69,0,274),13,Bronze);
            Town.Beam(V(End*189,0,389),V(End*189,Side*255,261),15,Bronze);
        }
        Town.Plank(V(0,Side*211,275),V(383,18,21),Oak);
        Town.Plank(V(Side*149,0,273),V(21,464,20),Oak);
        for(int K=0;K<9;++K)
        {
            const V P(0,Side*(15+28*K),389-14*K);
            Town.RoundedBox(P,V(380,38,9),Slate*(K%2?1.08f:.91f),2,FRotator(0,0,Side*26.56));
        }
    }
    Town.Plank(V(0,0,402),V(397,21,18),Dark);
    for(int K=-9;K<=9;++K) Town.Plank(V(154,K*21,144),V(12,20,267),K%2?Dark:Bronze);
    // Soot-darkened flue, sandstone jambs and a bed of coals.
    for(int K=0;K<17;++K)
    {
        V P(65,103,31+K*28);
        Town.RoundedBox(P,K>=8?V(101,102,28):V(121,161,28),K%2?Soot:Bronze,2);
        if(K<3 || K==7) Town.RoundedBox(P-V(107,0,0),V(114,161,28),Stone,2);
        if(K>=3 && K<7)
            for(int J:{-1,1}) Town.RoundedBox(P+V(-99,J*63,0),V(103,35,28),Stone*.76f,2);
    }
    Town.RoundedBox(V(65,103,493),V(124,126,16),Stone,3);
    Town.Ring(V(65,103,501),56,38,67,10,Soot);
    Town.Ring(V(65,103,568),48,46,17,10,Steel);
    Town.Ring(V(65,103,585),37,37,1,10,Iron);
    for(int S:{-1,1})
    {
        Town.Rafter(V(-158,S*164,277),V(-158,0,375),13,Dark);
        for(int I=0;I<3;++I) Town.Plank(V(-167,S*(52+33*I),309),V(12,18,53-10*I),Bronze);
    }
    // Horseshoe on the workshop lintel.
    auto Shoe=[](int I){return V(-176,32*FMath::Sin(.32*I),326-32*FMath::Cos(.32*I));};
    Town.Box(V(-161,0,326),V(12,87,97),Slate);
    for(int I=-7;I<7;++I) Town.Beam(Shoe(I),Shoe(I+1),10,Gold);
    Town.RoundedBox(V(-6,103,152),V(18,105,111),Iron,3);
    for(int K=-3;K<=3;++K)
        Town.Gem(V(-59+K%2*15,103+K*12,104),V(21,11,10),Dye(K%2?0xc62d11:0xff8017),10);
    LightAt(V(-69,103,133),Dye(0xff8426),498,64600,EMarketGlow::Fire);
    // Hooped stump, stepped anvil and a row of ingots on the bench.
    const V Stump(-112,-31,20);
    Town.Ring(Stump,37,32,56,24,Bronze);
    for(int J:{0,1}) Town.Ring(Stump+V(0,0,5+39*J),38-J*3,37-J*3,6,24,Iron);
    Town.RoundedBox(Stump+V(0,0,62),V(42,70,14),Iron,3);
    Town.RoundedBox(Stump+V(0,0,77),V(28,41,22),Iron,4);
    Town.RoundedBox(Stump+V(0,0,91),V(37,86,13),Steel,3);
    Town.Gem(Stump+V(0,-41,91),V(15,34,6),Steel,14);
    Town.Plank(V(42,-103,97),V(87,180,12),Oak);
    for(int J:{-1,1}) Town.Plank(V(42,-103+J*76,57),V(71,16,81),Bronze);
    for(int J=0;J<5;++J) Town.RoundedBox(V(35,-166+J*28,110),V(44,21,14),J%2?Brass:Steel,3);
    Town.RoundedBox(V(-169,-162,228),V(10,76,71),Brass,4);
    Town.RoundedBox(V(-176,-162,228),V(6,69,64),Jade,2);
    SunPin(Town,V(-182,-162,228),2.95);
    for(int J:{-1,1}) Town.Beam(V(-168,-162+J*26,260),V(-168,-162+J*26,283),4,Iron);
    Flush();
    Frame();
}
