#include "MarketBuilder.h"

using namespace MarketArt;

void FMarketBuilder::College()
{
    const auto& Site=CivicSquare::University;
    const C Slate=Dye(0x344663), Sandstone=Dye(0xc5aa84), Ink=Dye(0x202443);
    const C Paper=Dye(0xffe5a8), Binding=Dye(0x8b3931);
    const auto Court=[&](V P){ return Site.Centre+FRotator(0,Site.Yaw,0).RotateVector(P); };
    auto Wing=[&](V P,double Yaw){ Frame(Court(P),Site.Yaw+Yaw); };
    auto Block=[&](V P,V Size){Solid(P,Size,true,false,Site.Id);};
    // Parallel gables with projecting eaves, overlapping slate courses
    // and a ridge of copper over the reading galleries.
    auto Roof=[&](double Width,double HalfSpan,double Base,double Rise)
    {
        for(int S : {-1,1})
        {
            const V Ridge(0,0,Base+Rise), Edge(S*HalfSpan,0,Base);
            const V Side(0,S*Width,0);
            for(int K=0;K<19;++K)
            {
                const V A=FMath::Lerp(Edge,Ridge,K/19.), B=FMath::Lerp(Edge,Ridge,(K+1)/19.);
                const V Over(S*8,0,1);
                Town.Quad(A-Side+Over,A+Side+Over,B+Side,B-Side,Slate*Dice.FRandRange(.82f,1.21f));
                Town.Quad(A-Side,A+Side,A+Side+Over,A-Side+Over,Dark);
            }
            Town.Face(Side-V(HalfSpan*S,0,-Base),Side+Ridge,Side+Edge,Stone);
            for(int T : {-1,1})
                Town.Rafter(Edge+Side*T,Ridge+Side*T,28,Oak);
        }
        Town.Box(V(0,0,Base+Rise),V(36,Width*2+24,25),Brass);
    };
    auto Lancet=[&](V Base,double Tall)
    {
        auto& Pane=Glass(EMarketGlow(Candle.RandRange(0,2)));
        const V Back=Base+V(-12,0,Tall*.5);
        Town.Box(Back,V(22,136,Tall+12),Dark);
        Pane.Box(Back-V(13,0,0),V(9,115,Tall),Dye(0x33485a)*Candle.FRandRange(.55f,.97f));
        const V Top=Base+V(-31,0,Tall),Peak=Top+V(0,0,101);
        Town.Face(Top+V(0,-64,0),Peak,Top+V(0,64,0),Ink);
        for(int S : {-1,1})
        {
            Town.Box(Back+V(-24,S*75,0),V(44,22,Tall+21),Light);
            Town.Beam(Top+V(-6,S*72,0),Peak-V(6,0,0),22,Light);
            Town.Beam(Top+V(-7,S*49,-2),Top+V(-7,-S*49,-126),5,Brass);
            Town.Box(Back+V(-19,S*25,0),V(7,6,Tall),Iron);
        }
        Town.Gem(Top+V(-7,0,34),V(8,17,17),Gold,8);
        Town.Box(Base+V(-33,0,-6),V(68,196,17),Light);
        Town.Box(Top,V(31,148,11),Stone);
    };

    Wing(V::ZeroVector,0);
    const double D=Site.Depth,W=Site.HalfWidth,H=Site.Height;
    Block(V(0,0,H*.5),V(2*D+44,2*W,H));
    Town.Box(V(0,0,H*.5),V(2*D,2*W,H),Sandstone);
    Town.Box(V(0,0,61),V(2*D+88,2*W+41,122),Stone);
    for(int Z : {132,478,503,1065,1110})
        Town.Box(V(0,0,Z),V(2*D+86,2*W+64,21),Z==1065?Oak:Light);
    Roof(W+45,D+82,H-14,616);
    for(int S : {-1,1})
    {
        Wing(V::ZeroVector,S<0?0:180);
        for(int K=-6;K<=6;++K)
        {
            if(S<0 && (FMath::Abs(K)<2 || FMath::Abs(K)>=5)) continue;
            Lancet(V(-D,301*K,579),308);
            Lancet(V(-D,301*K,160),166);
            V Pier(-D-23,301*K+148,547);
            Town.Box(Pier,V(77,56,1061),Stone);
            Town.Box(Pier+V(0,0,487),V(101,83,88),Light);
        }
        // The end walls face the side lanes. Recessed reading lights,
        // a timber fan truss and copper finial finish the two long gables.
        Wing(V::ZeroVector,0);
        const V Centre(0,S*W,0);
        for(int J=-2;J<=2;++J)
        {
            const V Base=Centre+V(206*J,0,0);
            for(int Z:{294,766})
            {
                const V Pane=Base+V(0,16*S,Z);
                Glass(EMarketGlow::Evening).Box(Pane,V(108,19,237),Ink);
                for(int T:{-1,1})
                    Town.Box(Pane+V(T*59,0,0),V(14,43,258),Light);
                Town.Box(Pane+V(0,10*S,-124),V(158,63,20),Stone);
                Town.Box(Pane+V(0,13*S,126),V(153,47,22),Light);
                Town.Box(Pane+V(0,S*12,0),V(9,12,237),Brass);
                Town.Box(Pane+V(0,S*12,31),V(105,12,9),Brass);
            }
            Town.Rafter(Centre+V(261*J,55*S,H),Centre+V(0,55*S,H+459),18,Oak);
        }
        Town.Box(Centre+V(0,43*S,H),V(1290,59,36),Oak);
        Town.Gem(Centre+V(0,75*S,H+295),V(47,22,68),Brass,8);
        Town.Ring(Centre+V(0,31*S,H+594),24,4,125,8,Brass);
        // Two stone stair towers flank the entrance bay.
        const V TowerBase(-D+38,S*514,0);
        Block(TowerBase+V(0,0,717),V(266,275,1434));
        Town.Ring(TowerBase,186,158,95,12,Stone);
        Town.Ring(TowerBase+V(0,0,95),163,149,1385,12,Light);
        for(int I=0;I<=12;++I) Town.Ring(TowerBase+V(0,0,113+I*108),167-I,166-I,12,12,Stone);
        for(int I=0;I<5;++I) Town.Box(TowerBase+V(-163,0,218+I*271),V(16,23,88),Ink);
        Town.Ring(TowerBase+V(0,0,1457),167,204,61,12,Stone);
        Spire(TowerBase+V(0,0,1517),238,556,Slate);
    }
    // Stepped central gable, a circular tracery window and double oak doors.
    Wing(V::ZeroVector,0);
    Block(V(-D-115,0,541),V(246,747,1082));
    for(int I=0;I<10;++I)
    {
        const double Width=864-85*I;
        const double Z=I?1040+76*(I-1):0;
        const double Rise=I?76:1040;
        Town.Box(V(-281,0,Z+Rise*.5),V(1032,Width,Rise),Sandstone);
        Town.Box(V(-281,0,Z+Rise),V(1066,Width+21,15),Light);
    }
    for(int I=0;I<6;++I)
        Town.Box(V(-879+I*9,0,7+14*I),V(183-17*I,597-I*36,14),I%2?Light:Stone);
    for(int I=-7;I<=7;++I)
    {
        const double Height=199+FMath::Sqrt(126*126.-I*I*289.);
        Town.Plank(V(-807,17*I,81+Height*.5),V(21,16.6,Height),Oak*Dice.FRandRange(.65f,1.f));
    }
    Arch(V(-807,0,280),128,44,Light,17);
    for(int S : {-1,1})
    {
        Town.Box(V(-826,S*148,172),V(51,42,224),Stone);
        for(int Z:{126,241,295}) Town.Box(V(-822,S*68,Z),V(11,105,13),Iron);
        Town.Gem(V(-837,S*21,197),V(10,11,11),Brass);
        Town.Beam(V(-804,S*244,350),V(-927,S*244,350),9,Iron);
        Lantern(V(-927,S*244,291),.7,576,46500);
    }
    Town.Box(V(-820,0,511),V(64,873,109),Ink);
    for(int S : {-1,1}) Town.Box(V(-843,0,511+S*56),V(36,891,10),Brass);
    Inscribe(V(-861,0,511),Site.Name,792,Paper);
    LightAt(V(-1017,0,576),Dye(0xffd19b),676,54900,EMarketGlow::Lantern);
    const V Rose(-822,0,866);
    for(int I=0;I<32;++I)
    {
        auto Ray=[](int K){return V::UpVector.RotateAngleAxis(-11.25*K,V::ForwardVector);};
        const V A=Ray(I), B=Ray(I+1);
        Glass(EMarketGlow::Evening).Face(Rose,Rose+A*207,Rose+B*207,I%4<2?Dye(0x1d384e):Dye(0x543a32));
        Town.Quad(Rose+A*207,Rose+A*241,Rose+B*241,Rose+B*207,Light);
        if(I%2==0) Town.Beam(Rose-A*5,Rose+A*207,14,Brass);
        Town.Beam(Rose+A*136,Rose+B*136,11,Stone);
    }
    Town.Gem(Rose-V(12,0,0),V(13,61,61),Gold,16);
    // Twin inkwell pinnacles frame the open folio.
    for(int S:{-1,1})
    {
        const V Post(-795,362*S,580);
        Town.Box(Post,V(69,77,484),Light);
        for(int Z:{0,293,477}) Town.Box(Post+V(0,0,Z),V(95,103,22),Stone);
        Town.Ring(Post+V(0,0,479),61,41,143,8,Ink);
        Town.Ring(Post+V(0,0,622),52,52,18,8,Brass);
        Town.Ring(Post+V(0,0,640),58,3,196,8,Slate);
        Town.Gem(Post+V(0,0,838),V(11),Gold,10);
        Town.Box(V(-813,S*43,1409),V(20,48,27),Ink);
        Town.Rafter(V(-849,0,1146),V(-849,S*159,1184),13,Brass);
        for(int K=0;K<5;++K)
            Town.Box(V(-844,32*S,1170+K*26),V(10,9,19),Gold);
    }
    Town.Beam(V(-844,0,1148),V(-844,0,1341),14,Binding);
    // An open book carved above the rose window.
    for(int S : {-1,1})
    {
        const V LeafCentre(-814,S*83,1246);
        Town.Box(LeafCentre,V(28,165,176),Ink,FRotator(0,0,S*-14));
        Town.Box(LeafCentre-V(19,0,0),V(14,149,156),Paper,FRotator(0,0,S*-14));
        for(int J=-2;J<=2;++J)
            Town.Beam(LeafCentre+V(-27,-55,J*22-S*13),LeafCentre+V(-27,55,J*22+S*13),6,Bronze);
    }
    Flush();

    for(int S : {-1,1})
    {
        // Sheltered cloisters on either side of the walkable quadrangle.
        Wing(V(-1440,S*1680,0),S*90);
        Block(V(0,0,383),V(747,1700,766));
        Town.Box(V(0,0,388),V(724,1700,776),Stone);
        Town.Box(V(-93,0,584),V(922,1711,412),Light);
        Town.Box(V(-121,0,385),V(979,1770,32),Oak);
        for(int I=-2;I<=2;++I)
        {
            const V N(-369,I*334,0);
            for(int J:{-1,1})
            {
                Town.Rafter(N+V(-204,J*157,208),N+V(-204,J*58,354),24,Oak);
                Town.Box(N+V(-214,J*163,229),V(84,80,23),Brass);
            }
            Town.Gem(N+V(-244,0,385),V(18,28,29),Gold,9);
            Town.Beam(N+V(-202,0,304),N+V(-202,0,366),4,Brass);
            Glass(EMarketGlow::Evening).Gem(N+V(-202,0,294),V(18,18,28),Paper,9);
            Town.Plank(N+V(0,0,139),V(28,293,278),Dark);
            for(int Row=0;Row<4;++Row)
            {
                const V Shelf=N+V(-42,0,53+Row*48);
                Town.Plank(Shelf,V(82,270,11),Oak);
                const C Spines[]={Poppy,Jade,Bronze,Ink,Sand,Dye(0x60404a)};
                for(int K=0;K<21;++K)
                {
                    if((K+Row+I)%13==0) continue;
                    const int Size=Dice.RandRange(25,41);
                    const V Spine=Shelf+V(-18,12*(K-10),6+Size*.5);
                    Town.Box(Spine,V(33,11,Size),Spines[Dice.RandRange(0,5)]);
                    Town.Box(Spine+V(-17,0,Size*.26),V(3,11,3),Brass);
                }
            }
            Lancet(V(-559,I*334,457),166);
            Arch(V(-555,I*334,214),132,32,Light,15);
        }
        for(int I=-3;I<=2;++I)
        {
            const V Foot(-572,I*334+167,0);
            Block(Foot+V(0,0,112),V(71,71,224));
            Town.Ring(Foot,55,47,41,8,Stone);
            Town.Ring(Foot+V(0,0,41),34,30,148,10,Light);
            Town.Ring(Foot+V(0,0,189),30,54,30,8,Stone);
        }
        Block(V(-411,0,103),V(112,1700,206));
        Roof(906,612,774,338);
        // Stone end walls and carved vents close the gallery gables.
        Wing(V(-1440,S*1680,0),0);
        Town.Box(V(-858,0,386),V(27,735,772),Sandstone);
        for(int J : {-1,1})
        {
            Lancet(V(-877,J*165,92),181);
            Lancet(V(-877,J*165,456),164);
            Town.Rafter(V(-914,J*570,784),V(-914,0,1090),22,Dark);
        }
        Town.Box(V(-878,0,390),V(48,766,33),Stone);
        Town.Box(V(-878,0,756),V(46,774,41),Dark);
        Town.Box(V(-911,0,902),V(24,101,118),Oak);
        for(int J : {-1,0,1}) Town.Box(V(-925,J*27,902),V(6,14,84),Iron);
        for(int J : {-1,1}) LightAt(V(520,-S*923,J*14+238)+V(J*465,0,0),
            Dye(0xffbf78),742,28200,EMarketGlow::Lantern);
        Flush();
        // Paired reading desks, with gilt-edged folios, stacked volumes,
        // ribbons and quills. Keep the central path to the stairs open.
        Wing(V(-1660,S*612,0),S*20.);
        Block(V(0,0,65),V(155,288,130));
        Town.Plank(V(0,0,104),V(164,291,16),Oak);
        for(int T : {-1,1})
        {
            for(int J : {-1,1}) Town.Plank(V(T*53,J*115,50),V(17,17,100),Bronze);
            Town.Box(V(0,T*41,123),V(115,85,14),Binding,FRotator(0,0,T*8));
            Town.Box(V(0,T*41,134),V(109,78,11),Paper,FRotator(0,0,T*8));
            // Thin, broken lines of ink and a coloured initial on each leaf.
            auto Page=[&](double X,double Y)
            {
                return V(X,T*Y,140.1+(41-Y)*.14054);
            };
            for(int J=-5;J<=5;++J)
            {
                const double X=J*8;
                const double Start=(J>=3?29:13);
                for(double Y=Start;Y<64;)
                {
                    const double End=FMath::Min(67.,Y+Dice.FRandRange(6,15));
                    Town.Beam(Page(X,Y),Page(X,End),.83,J==5 ? Binding:Ink);
                    Y=End+Dice.FRandRange(2,5);
                }
            }
            Town.Box(Page(32,19),V(20,13,1),T>0?Jade:Binding,FRotator(0,0,T*8));
            for(int X : {-47,47}) Town.Beam(Page(X,10),Page(X,72),1.5,Brass);
            Town.Box(V(0,T*112,124),V(76,42,13),T>0?Jade:Ink,FRotator(0,T*11,0));
            Town.Box(V(0,T*112,136),V(58,41,10),Bronze);
            Town.Beam(V(-56,T*3,136),V(-56,T*79,125),3,Gold);
            Town.Box(V(-77,T*113,99),V(18,25,23),Brass);
            Town.Box(V(-53,T*115,26),V(23,23,15),Oak);
        }
        Town.Box(V(-10,0,146),V(132,4,2),Poppy);
        Town.Beam(V(-75,0,146),V(-83,0,99),4,Poppy);
        Town.Beam(V(-83,0,99),V(-83,0,87),6,Gold);
        Lantern(V(56,111,169),.38,337,15300);
        Town.Ring(V(58,-111,112),13,9,25,8,Ink);
        Town.Beam(V(58,-111,133),V(86,-133,198),4,Paper);
        Town.Gem(V(81,-128,188),V(7,6,23),Linen);
        Flush();
        Bench(Court(V(-2105,S*585,0)),90);
        Tree(Court(V(-2689,S*1038,0)),1.5f,ETree::Linden);
        Torch(Court(V(-2189,S*1143,0)));
        Torch(Court(V(-1268,S*1120,0)));
        for(int X : {-1756,-726,728,1150})
            Tree(Court(V(X,S*3090,0)),1.22f);
        for(int X : {-1200,258,883}) Bench(Court(V(X,S*2504,0)),S*90);
    }
    Flush();
}
