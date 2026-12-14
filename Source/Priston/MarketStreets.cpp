#include "MarketBuilder.h"

using namespace MarketArt;

void FMarketBuilder::Paving()
{
    Solid(V(0,0,-40),V(7200,7200,80),true,true);
    Town.Box(V(0,0,-8),V(7200,7200,12),Dye(0x64594d));
    FRandomStream Stonework(Owner.Seed);
    // Courses of unequal length with clipped corners. Vertical colour variation
    // and darker edges keep the stones legible as the camera pulls back.
    for(int Row=-104;Row<=104;++Row)
    {
        const double X=Row*34;
        double Y=-3570-Stonework.FRandRange(0,38);
        while (Y<3540)
        {
            const double Len=Stonework.FRandRange(36,63);
            V P(X,Y+Len/2,-.64);
            Y+=Len;
            const double R=P.Size2D(), Axis=FMath::Min(FMath::Abs(P.X),FMath::Abs(P.Y));
            C Tint=R<514 ? Dye(0xb8a58b) : Axis<268 ? Dye(0xb8a992) : Dye(0x958978);
            if (R>510 && R<563) Tint=Dye(0x736150);
            if (R>560 && Axis>258 && Axis<306) Tint=Dye(0x786b5f);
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
    Town.Box(P,V(34,Count*18,23),Bronze);
    Town.Box(P+V(0,0,11),V(38,Count*18+4,6),Oak);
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
    // Crown clusters branch twice, with finer leaves on the sunlit edges.
    for(int I=0; I<14; ++I)
    {
        V D=V::ForwardVector.RotateAngleAxis(I*137.5,V::UpVector);
        V Fork=(D*68+V(0,0,220+I*12))*Size;
        V Tip=(D*(154-I*7)+V(0,0,285+I*19+Dice.FRandRange(-20,27)))*Size;
        Town.Beam(V(0,0,(130+I*7)*Size),Fork,18,Oak);
        Town.Beam(Fork,Tip,11,Bronze);
        for (int K=0; K<8; ++K)
        {
            const V Offset=Dice.VRand()*Dice.FRandRange(24,82);
            const V Cluster=Tip+Offset*Size;
            const C Tint=Dye(Offset.Z>22 ? 0x859244 : Offset.Z<0 ? 0x465c31 : 0x667f3d)*Dice.FRandRange(.72f,1.21f);
            Town.Gem(Cluster,V(70,63,50)*Size,Tint,5);
            for(int J=0;J<9;++J)
            {
                V Q=Cluster+Dice.VRand()*62*Size;
                V R=Dice.VRand()*18;
                V End=Q+V(5,4,23);
                Town.Face(Q-R,Q+R,End,Tint*1.27f);
                Town.Face(Q+R,Q-R,End,Tint*.79f);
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
    for(int I=-2;I<=2;++I) Town.Box(P+V(0,I*12,97)*Scale,V(2*FMath::Sqrt(1225.-144*I*I),1,1)*Scale,Oak);
}

void FMarketBuilder::Crate(V P)
{
    Town.Box(P+V(0,0,32),V(72,72,64),Bronze);
    for(int S : {-1,1})
    {
        for(int J : {-1,1}) Town.Box(P+V(36*S,36*J,33),V(8,8,70),Oak);
        for (int H : {7,56}) Town.Box(P+V(0,0,H),V(79,79,8),Dye(0xb28252));
        Town.Beam(P+V(40*S,-30,6),P+V(40*S,30,57),8,Sand*.64f);
    }
    for(int J=-2;J<=2;++J) Town.Box(P+V(0,15*J,65),V(76,14,6),Dye(0xa47747));
}

void FMarketBuilder::Cart(V P, double Yaw)
{
    Frame(P,Yaw);
    Solid(V(0,0,66),V(221,173,132),false);
    Town.Box(V(0,0,59),V(215,142,15),Oak);
    for(int S : {-1,1})
    {
        Town.Box(V(89,S*51,51),V(342,11,12),Bronze,FRotator(-5,0,0));
        for(int J=0;J<3;++J)
        {
            Town.Box(V(0,S*70,77+J*18),V(214,9,16),J%2 ? Bronze:Oak);
            Town.Box(V(103*S,0,77+J*18),V(8,141,16),Bronze);
        }
        V Hub(-16,S*84,53);
        for(int K=0;K<16;++K)
        {
            const V A=V::UpVector.RotateAngleAxis(K*22.5,V::RightVector);
            const V B=V::UpVector.RotateAngleAxis((K+1)*22.5,V::RightVector);
            Town.Beam(Hub+A*47,Hub+B*47,10,Bronze);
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
        Town.Box(V(-122,S*183,114),V(13,13,228),Oak);
        Town.Box(V(88,S*183,143),V(13,13,286),Oak);
        Town.Beam(V(-122,S*183,217),V(89,S*183,281),12,Oak);
        Town.Beam(V(-122,S*183,168),V(-48,S*183,239),9,Bronze);
    }
    Town.Beam(V(-125,-191,218),V(-125,191,218),11,Oak);
    Town.Beam(V(-123,-183,200),V(-150,-183,187),6,Iron);
    Lantern(V(-150,-183,151),.42,362,24200);
    Town.Box(V(-64,0,46),V(94,372,92),Bronze);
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
        Town.Box(B,V(88,106,15),Bronze);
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
    Gate();
    // Keep both sides of each block accessible. The cross lanes lead to a
    // continuous cart road between the shops and the outer row of homes.
    for(int S : {-1,1})
    {
        House(V(1840,955*S,0),S*3,S>0?6:5,661);
        House(V(-1840,944*S,0),180-S*4,S>0?7:3,700);
        const double Yaw=S*90.;
        House(V(1190,S*1840,0),Yaw+S*3,S>0?9:0,630);
        House(V(506,S*1890,0),Yaw,S>0?2:7,661);
        House(V(-679,S*1820,0),Yaw-S*4,S>0?3:1,642);
        House(V(-1350,S*1860,0),Yaw,S>0?4:6,616);
    }
    for(int Side=0; Side<4; ++Side)
    {
        const double Angle=90.*Side;
        for(int K=-4;K<=4;++K)
        {
            if(Side==2 && K==0) continue;
            const V P(Dice.FRandRange(3115,3190),K*657,0);
            House(P.RotateAngleAxis(Angle,V::UpVector),Angle,(K+4+Side*5)%12,614,false);
        }
    }
    Tower(V(-3200,0,0),233,1055,true);
    Stall(V(743,-1080,0),-83,Poppy,1);
    Stall(V(186,-1130,0),-90,Jade,2);
    Stall(V(830,1126,0),81,Dye(0xb97b32),3);
    Stall(V(251,1110,0),90,Dye(0x80404b),1);
    Stall(V(-1166,912,0),158,Dye(0x966332),2);
    Cart(V(-1143,-822,0),62);
    for(int S : {-1,1})
    {
        Tree(V(1160,S*681,0),.86f);
        Tree(V(-568,S*1122,0),1.02f);
        Bench(V(856,S*504,0), S*28.);
        Bench(V(-594,S*804,0), S*113.);
        Lamp(V(562,S*608,0));
        Lamp(V(-394,S*733,0));
        Brazier(V(1388,S*207,0));
        Brazier(V(-630,S*370,0));
        Frame(V(1281,S*1126,0));
        Solid(V(0,0,52),V(139,163,104),false);
        Barrel(V(14,32,0));
        Barrel(V(-51,-16,0),.74);
        Crate(V(32,-51,0));
    }
    Frame();
    auto Cord=[](double T){return V(1124,681*T,328+87*T*T);};
    for(int I=-9; I<9; ++I)
    {
        V A=Cord(I/9.),B=Cord((I+1)/9.);
        Town.Beam(A,B,3,Oak);
        const C Cloth=I%3==0?Sand:(I%2?Jade:Poppy);
        V Tip=(A+B)*.5 - V(0,0,I%3 ? 64:83);
        Town.Face(A,B,Tip,Cloth);
        Town.Face(B,A,Tip,Cloth);
    }
    Flush();
    for(int Side=0; Side<4; ++Side)
    {
        const double Angle=Side*90.;
        auto Street=[Angle](double X,double Y){return V(X,Y,0).RotateAngleAxis(Angle,V::UpVector);};
        Lamp(Street(2300,510));
        Lamp(Street(2380,-1510));
        Tree(Street(2520,2290),1.18f);
        Tree(Street(1640,1570),.88f);
        Bench(Street(2260,2130),Angle+127);
        Cart(Street(2670,-1035),Angle+86);
        if (Side==0 || Side==3)
            Stall(Street(2650,1360),Angle,Side==0 ? Jade:Poppy,Side+2);
        else
            Brazier(Street(2380,1570));
        Flush();
    }
}
