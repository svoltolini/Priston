#include "MarketBuilder.h"

using namespace MarketArt;

void FMarketBuilder::Paving()
{
    for (const V Bank : {V(-1950,0,8000),V(4400,0,3100)})
    {
        Solid(V(Bank.X,0,-80),V(Bank.Z,11900,160),true,true);
        Town.Box(V(Bank.X,0,-81),V(Bank.Z,11900,158),Dye(0x64594d));
    }
    FRandomStream Stonework(Owner.Seed);
    // Courses of unequal length with clipped corners. Vertical colour variation
    // and darker edges keep the stones legible as the camera pulls back.
    for(int Row=-174;Row<=174;++Row)
    {
        const double X=Row*34;
        if (X>2050 && X<2850) continue;
        double Y=-5940-Stonework.FRandRange(0,38);
        while (Y<5920)
        {
            const double Len=Stonework.FRandRange(36,63);
            V P(X,Y+Len/2,-.64);
            Y+=Len;
            // An offset high street meanders from the gate to the bridge.
            const double Bend=FMath::Sin(P.X*.00113)*FMath::Sin(P.X*.00056)*316;
            const double Cross=P.X-328*FMath::Sin(P.Y*.00157);
            const double R=P.Size2D(), Axis=FMath::Min(FMath::Abs(Cross),FMath::Abs(P.Y-Bend));
            const double Lane=FMath::Min(FMath::Abs(FMath::Abs(P.Y)-3600.-175*FMath::Sin(P.X*.002)),
                FMath::Abs(FMath::Abs(P.X+557.)-2380.+182*FMath::Cos(P.Y*.0017)));
            C Tint=R<514 ? Dye(0xb8a58b) : Axis<391 ? Dye(0xb8a992) : Lane<258 ? Dye(0xb2a18b) : Dye(0x928879);
            if (R>510 && R<563) Tint=Dye(0x736150);
            if (R>560 && ((Axis>391 && Axis<436) || (Axis>436 && Lane>258 && Lane<298))) Tint=Dye(0x786b5f);
            if (R>1240 && Stonework.FRand()<.085f) Tint=Dye(0x817a5c);
            Tint*=Stonework.FRandRange(.72f,1.14f);
            const double A=16.3,B=Len*.5-.8,D=Stonework.FRandRange(2.1,6.3);
            const V Edge[]={V(A,-B+D,0),V(A,B-D,0),V(A-D,B,0),V(-A+D,B,0),
                V(-A,B-D,0),V(-A,-B+D,0),V(-A+D,-B,0),V(A-D,-B,0)};
            const int32 Base=Town.Points.Num();
            Town.Vertex(P+V(0,0,.56),V::UpVector,Tint*1.15f);
            for(int I=0;I<8;++I)
            {
                Town.Vertex(P+Edge[I],(V::UpVector+Edge[I]*.0025).GetSafeNormal(),Tint*(I<4?.87f:.79f));
                Town.Indices.Append({Base,Base+1+(I+1)%8,Base+1+I});
            }
        }
        if (Row%20==0) Flush();
    }
    // Interlocking sun rays in the original compass mosaic.
    for(int I=0;I<96;++I)
    {
        auto Radial = [](double Angle){return V::ForwardVector.RotateAngleAxis(Angle,V::UpVector);};
        const V A=Radial(3.75*I),B=Radial(3.75*I+3.62), Z(0,0,.15);
        for (double R : {282.,301.,476.,504.})
        {
            const double T=R==476?23:8;
            Town.Quad(Z+A*R,Z+A*(R+T),Z+B*(R+T),Z+B*R,I%6==0 ? Sand : R==476 ? Jade : Dark);
        }
        if (I%3==0)
        {
            const double Reach=I%12==0 ? 467 : I%6==0 ? 422 : 366;
            const V L=Z+Radial(3.75*I-5)*325, H=Z+Radial(3.75*I+5)*325;
            Town.Face(L,Z+A*Reach,Z+A*313,I%6 ? Sand : Jade);
            Town.Face(Z+A*313,Z+A*Reach,H,I%6 ? Bronze : Dye(0x324d4a));
        }
    }
    Flush();
}

void FMarketBuilder::Planter(V P, int Count, C Bloom)
{
    Town.Plank(P,V(34,Count*18,23),Bronze);
    Town.Plank(P+V(0,0,11),V(38,Count*18+4,6),Oak);
    for (int I=0;I<Count;++I)
    {
        V Sprig=P+V(Dice.FRandRange(-15,5),(I-(Count-1)*.5)*18,21);
        Town.Gem(Sprig,V(18,16,12),I%2 ? Leaf:Moss,4);
        Town.Gem(Sprig+V(-6,0,Dice.FRandRange(8,19)),V(7,8,7),I%3 ? Bloom:Gold,4);
    }
}

void FMarketBuilder::Ivy(V P, int Length)
{
    for(int K=0;K<Length;++K)
    {
        V Shoot=P-V(0,K*15,0);
        for(int J=0; J<1+(Length-K)*Dice.FRandRange(.18,.87);++J)
        {
            Shoot+=V(0,Dice.FRandRange(-8,8),-13);
            Town.Gem(Shoot,V(10,16,17),J%3 ? Leaf:Moss,4);
        }
    }
}

void FMarketBuilder::Tree(V P, float Size)
{
    Frame(P);
    Solid(V(0,0,125),V(144,144,250),false);
    Town.Ring(V(0,0,0),105,100,20,12,Stone);
    Town.Ring(V(0,0,19),91,90,7,12,Moss);
    Town.Ring(V(0,0,26),35,16,284*Size,9,Oak);
    for(int J=0;J<12;++J)
    {
        const V D=V::ForwardVector.RotateAngleAxis(30*J,V::UpVector);
        Town.Box(D*95+V(0,0,23),V(26,47,17),Stone*Dice.FRandRange(.79f,1.15f),FRotator(0,J*30,0));
        Town.Gem(D*63+V(0,0,43),V(33,27,23),J%2 ? Leaf:Moss,5);
        Town.Gem(D*72+V(0,0,63),V(8),J%2?Linen:Gold,4);
    }
    // A softly shaded inner crown with individual sprays on its silhouette.
    const float Season=Dice.FRand();
    for(int I=0; I<14; ++I)
    {
        V D=V::ForwardVector.RotateAngleAxis(I*137.5,V::UpVector);
        V Fork=(D*68+V(0,0,220+I*12))*Size;
        V Tip=(D*(154-I*7)+V(0,0,285+I*19+Dice.FRandRange(-20,27)))*Size;
        Town.Rafter(V(0,0,(130+I*7)*Size),Fork,18,Oak);
        Town.Rafter(Fork,Tip,11,Bronze);
        for (int K=0; K<8; ++K)
        {
            const V Offset=Dice.VRand()*Dice.FRandRange(24,82);
            const V Cluster=Tip+Offset*Size;
            const C Green=FMath::Lerp(Dye(0x31523b),Dye(0x829749),float(.56+Offset.Z/202));
            const C Tint=FMath::Lerp(Green,Dye(0xcb813d),Season>.87f?.67f:.04f)*Dice.FRandRange(.73f,1.07f);
            Town.Crown(Cluster,V(66,63,54)*Size,Tint);
            for(int J=0;J<26;++J)
            {
                const V Radial=Dice.VRand();
                const V Q=Cluster+Radial*(62*Size);
                const V R=(Radial^V::UpVector)*Dice.FRandRange(7,13)*Size;
                const V End=Q+Radial*(17*Size)+V(0,0,10);
                // Both faces share the canopy normal to avoid black backs in silhouette.
                const V N=(Radial+V(0,0,.48)).GetSafeNormal();
                const int Base=Town.Points.Num();
                Town.Vertex(Q-R,N,Tint);
                Town.Vertex(Q+R,N,Tint);
                Town.Vertex(End,N,Tint*1.51f);
                Town.Indices.Append({Base,Base+1,Base+2,Base+2,Base+1,Base});
            }
        }
    }
    Flush();
}

void FMarketBuilder::Barrel(V P,double Scale)
{
    const int N=14;
    for(int J=0;J<N;++J)
    {
        V A=V::ForwardVector.RotateAngleAxis(J*360./N,V::UpVector);
        V B=V::ForwardVector.RotateAngleAxis((J+.97)*360./N,V::UpVector);
        const C Stave=Bronze*Dice.FRandRange(.81f,1.49f);
        for(int K=0;K<2;++K)
        {
            V Q=P+V(0,0,48*K*Scale), T=Q+V(0,0,48*Scale);
            double R=(K?42:36)*Scale, S=(K?36:42)*Scale;
            Town.Quad(Q+A*R,Q+B*R,T+B*S,T+A*S,Stave);
        }
    }
    for(int Z : {5,27,66,88})
    {
        double R=(Z==5||Z==88 ? 38:41.5)*Scale;
        Town.Ring(P+V(0,0,Z*Scale),R,R,5*Scale,N,Iron);
    }
    Town.Ring(P+V(0,0,94*Scale),36*Scale,36*Scale,3*Scale,N,Dye(0x956a44));
    for(int I=-2;I<=2;++I) Town.Plank(P+V(0,I*12,97)*Scale,V(2*FMath::Sqrt(1225.-144*I*I),1,1)*Scale,Oak);
}

void FMarketBuilder::Crate(V P)
{
    Town.Plank(P+V(0,0,32),V(72,72,64),Bronze);
    for(int S : {-1,1})
    {
        for(int J : {-1,1}) Town.Plank(P+V(36*S,36*J,33),V(8,8,70),Oak);
        for (int H : {7,56}) Town.Box(P+V(0,0,H),V(79,79,8),Dye(0xb28252));
        Town.Beam(P+V(40*S,-30,6),P+V(40*S,30,57),8,Sand*.64f);
    }
    for(int J=-2;J<=2;++J) Town.Box(P+V(0,15*J,65),V(76,14,6),Dye(0xa47747));
}

void FMarketBuilder::Cart(V P, double Yaw)
{
    Frame(P,Yaw);
    Solid(V(0,0,66),V(221,173,132),false);
    Town.Plank(V(0,0,59),V(215,142,15),Oak);
    for(int S : {-1,1})
    {
        Town.Plank(V(89,S*51,51),V(342,11,12),Bronze,FRotator(-5,0,0));
        for(int J=0;J<3;++J)
        {
            Town.Box(V(0,S*70,77+J*18),V(214,9,16),J%2 ? Bronze:Oak);
            Town.Plank(V(103*S,0,77+J*18),V(8,141,16),Bronze);
        }
        V Hub(-16,S*84,53);
        for(int K=0;K<16;++K)
        {
            const V A=V::UpVector.RotateAngleAxis(K*22.5,V::RightVector);
            const V B=V::UpVector.RotateAngleAxis((K+1)*22.5,V::RightVector);
            Town.Rafter(Hub+A*47,Hub+B*47,10,Bronze);
            Town.Beam(Hub+A*53,Hub+B*53,4,Iron);
            if (K%2) Town.Beam(Hub,Hub+A*46,6,Sand*.65f);
        }
        Town.Gem(Hub,V(11,15,11),Iron,6);
    }
    Barrel(V(-53,0,68));
    Crate(V(37,0,68));
    Town.Gem(V(74,-24,137),V(28,29,33),Sand,8);
}

void FMarketBuilder::Stall(V P, double Yaw, C Canvas, int Ware)
{
    Frame(P,Yaw);
    Solid(V(0,0,117),V(222,395,234));
    for(int S : {-1,1})
    {
        Town.Plank(V(-122,S*183,114),V(13,13,228),Oak);
        Town.Plank(V(88,S*183,143),V(13,13,286),Oak);
        Town.Rafter(V(-122,S*183,217),V(89,S*183,281),12,Oak);
        Town.Rafter(V(-122,S*183,168),V(-48,S*183,239),9,Bronze);
    }
    Town.Rafter(V(-125,-191,218),V(-125,191,218),11,Oak);
    Town.Beam(V(-123,-183,200),V(-150,-183,187),6,Iron);
    Lantern(V(-150,-183,151),.42,362,24200);
    Town.Plank(V(-64,0,46),V(94,372,92),Bronze);
    for (int I=-9;I<=9;++I) Town.Box(V(-114,I*19,46),V(6,17,84),Sand*.68f);
    Town.Box(V(-57,0,94),V(134,388,12),Sand*.73f);
    // A suspended canvas between the two rails, with a scalloped valance.
    for(int I=-4;I<=4;++I)
    {
        const C Stripe=I%2 ? Canvas : (Ware%2 ? Linen*.78f : Canvas*1.27f);
        auto Edge=[I](double T,int Side) {
            return V(-158+268*T,48*I+24*Side,214+81*T-20*FMath::Sin(T*UE_DOUBLE_PI)); };
        for(int J=0; J<8; ++J)
        {
            const V A=Edge(J/8.,-1),B=Edge((J+1)/8.,-1),D=Edge((J+1)/8.,1),E=Edge(J/8.,1);
            Town.Quad(A,B,D,E,Stripe);
            Town.Quad(E,D,B,A,Stripe);
        }
        Town.Box(V(-158,I*48,202),V(6,48,26),Stripe);
        Town.Gem(V(-158,I*48,188),V(4,25,13),Stripe,7);
        Town.Beam(V(-163,I*48-24,193),V(-163,I*48+24,193),3,Gold);
    }
    for(int K=-1;K<=1;++K)
    {
        const V B(-68,K*118,101);
        Town.Plank(B,V(88,106,15),Bronze);
        if(Ware%3==0)
        {
            for(int I=-2; I<=2; ++I)
                Town.Gem(B+V(I*14,0,20),V(10,42,12),I%2?Light:Sand,7);
        }
        else if(Ware%3==1)
        {
            for(int I=-2;I<=2;++I)
                for(int J=-2;J<=2;++J)
                    Town.Gem(B+V(I*15,J*18,17+(4-FMath::Abs(I)-FMath::Abs(J))*3),
                        V(10),K==0 ? Gold : K>0 ? Poppy : Leaf,5);
        }
        else for (int I : {-1,1})
        {
            V Q=B+V(0,25*I,7);
            C Clay=K==0 ? Jade : Dye(0xbb6e43);
            Town.Ring(Q,12,22,22,9,Clay);
            Town.Ring(Q+V(0,0,22),22,9,14,9,Clay);
            Town.Ring(Q+V(0,0,36),9,11,12,9,Clay);
            Town.Ring(Q+V(0,0,48),13,13,3,9,Gold);
        }
    }
    Flush();
}

void FMarketBuilder::Build()
{
    Paving();
    Fountain();
    Flush();
    Ramparts();
    Landmarks();
    Canal();
    Pottery();
    // The quays and inn yards break up the paving with planted islands.
    for (int S : {-1,1})
    {
        Garden(V(1808,1050*S,0),S*90,7);
        Garden(V(3652,1107*S,0),S*75,5);
        Garden(V(-2309,2546*S,0),S*29,6);
        Garden(V(-4266,970*S,0),S*92,7);
        Garden(V(-1548,4230*S,0),S*13,6);
        Garden(V(4276,4263*S,0),S*24,8);
        Garden(V(-922,2061*S,0),S*13,5);
    }
    // Separate neighbourhoods leave a processional route through the square,
    // smaller tradesmen's yards and a continuous path around both banks.
    for(int S : {-1,1})
    {
        const double Yaw=S*90.;
        House(V(1260,2680*S,0),Yaw+S*15, S>0?7:6,712);
        House(V(-812,2550*S,0),Yaw-S*9,S>0?3:1,767);
        House(V(-1630,2770*S,0),Yaw-S*14,S>0?1:8,681);
        House(V(-2460,1760*S,0),180-S*26,S>0?6:0,752);
        House(V(-2840,948*S,0),180-S*15,S>0?7:9,613);
        House(V(-4020,1690*S,0),156+S*23,S>0?0:7,658);
        House(V(-4070,2590*S,0),179+S*13,S>0?8:4,675);
        House(V(4080,2150*S,0),-S*23,S>0?2:9,688);
        House(V(4440,2880*S,0),-S*16,S>0?4:7,647);
        for(int J : {-4,-3,-1,0,1,4})
        {
            const V P(J*861+128,(4350+143*FMath::Sin(J*1.1))*S,0);
            House(P,Yaw-S*9*FMath::Cos(J*1.1),J+5+(S>0?3:0),692,false);
        }
        for(int K=-6;K<=6;++K)
        {
            const V P(788*K,S*Dice.FRandRange(5320,5410),0);
            if(K!=3 && K!=-2) House(P,Yaw+Dice.FRandRange(-6,6),(K+6+S*3+12)%12,653,false);
            if(FMath::Abs(K)<2 || FMath::Abs(K)==3) continue;
            House(V(S*5370,K*794,0),S==1?0.:180.,(K+10)%12,667,false);
        }
    }
    House(V(109,-2630,0),-96,2,816);
    Tower(V(-3780,-615,0),249,1290,true);
    Stall(V(913,-1610,0),-70,Poppy,1);
    Stall(V(250,-1770,0),-90,Jade,2);
    Stall(V(-460,-1730,0),-104,Dye(0x9b603b),3);
    Stall(V(1080,1640,0),73,Dye(0xb57e34),3);
    Stall(V(-704,1610,0),106,Dye(0x8b4351),1);
    Cart(V(-1620,1020,0),48);
    Cart(V(3490,-1334,0),-73);
    for(int S : {-1,1})
    {
        Tree(V(1368,S*987,0),1.21f);
        Tree(V(-1038,S*1283,0),1.39f);
        Tree(V(-2140,S*810,0),.97f);
        Tree(V(3374,S*856,0),1.13f);
        Bench(V(1172,S*803,0), S*26.);
        Bench(V(-838,S*1128,0), S*128.);
        Lamp(V(692,S*921,0));
        Lamp(V(-534,S*849,0));
        Brazier(V(1533,S*408,0));
        Brazier(V(-833,S*421,0));
        Brazier(V(3618,S*394,0));
        Brazier(V(-5040,S*386,0));
        Frame(V(1428,S*1718,0));
        Solid(V(0,0,52),V(139,163,104),false);
        Barrel(V(14,32,0));
        Barrel(V(-51,-16,0),.74);
        Crate(V(32,-51,0));
        Flush();
        for (int Bank : {1703,3187})
        {
            Tree(V(Bank,S*2780,0),1.24f);
            Tree(V(Bank,S*4650,0),1.57f);
            Lamp(V(Bank,S*1980,0));
            Lamp(V(Bank,S*4150,0));
            Bench(V(Bank,S*2440,0),Bank==1703 ? 180.:0.);
        }
        Tree(V(-3082,S*2469,0),1.42f);
        Tree(V(-1293,S*3706,0),1.56f);
        Tree(V(-4341,S*3990,0),1.33f);
        Tree(V(4616,S*4060,0),1.33f);
        Lamp(V(-4826,S*1560,0));
        Lamp(V(-2958,S*3468,0));
        Lamp(V(-2866,S*527,0));
        Lamp(V(-1208,S*3192,0));
        Lamp(V(473,S*3907,0));
        Lamp(V(4530,S*3560,0));
        Lamp(V(3602,S*1672,0));
        Stall(V(-2270,4070*S,0),S*85,Jade,S==1?1:3);
        Cart(V(-3376,1690*S,0),S*88);
        // Bunting on each side frames the view along the water.
        Frame();
        auto Cord=[S](double T){return V(1236+182*T,S*(1036+1180*T),429-82*FMath::Sin(T*UE_DOUBLE_PI));};
        Town.Plank(Cord(1.)-V(0,0,214.5),V(15,15,429),Oak);
        Solid(Cord(1.)-V(0,0,214.5),V(18,18,429),false);
        for(int I=0; I<14; ++I)
        {
            V A=Cord(I/14.),B=Cord((I+1)/14.);
            Town.Rafter(A,B,3,Oak);
            const C Cloth=I%3==0?Sand:(I%2?Jade:Poppy);
            V Tip=(A+B)*.5-V(0,0,I%3 ? 64:83);
            Town.Face(A,B,Tip,Cloth);
            Town.Face(B,A,Tip,Cloth);
        }
        Flush();
    }
}
