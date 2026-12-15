#include "MarketBuilder.h"
#include "MarketPlaces.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace MarketArt;

void AMarketSquare::AddHall(UProceduralMeshComponent* Hall,UPointLightComponent* HearthLight)
{
    if(HearthLight) TaproomLight=HearthLight;
    Halls.Add(Hall);
    Hall->SetVisibility(false,true);
}

void AMarketSquare::SetRoom(int Room)
{
    // The rooms are cutaways. Suppress the outdoor scenery behind them,
    // without changing collision, weather state or the pottery roof toggle.
    if(Room && !ActiveRoom)
    {
        TInlineComponentArray<UMeshComponent*> Parts(this);
        for(auto* Part:Parts)
        {
            // AdvanceWeather owns all three visibility flags and continues
            // tracking accumulation while the player is indoors.
            if(Part==Snowbanks || Part==Showers || Part==Flurries || Part==InnFlames) continue;
            if(Part->bHiddenInGame || Halls.Contains(Part) || Halls.Contains(Part->GetAttachParent())) continue;
            StreetParts.Add(Part);
            Part->SetHiddenInGame(true);
        }
    }
    else if(!Room)
    {
        for(auto& Part:StreetParts) if(Part.IsValid()) Part->SetHiddenInGame(false);
        StreetParts.Reset();
    }
    ActiveRoom=Room;
    if(InnFlames) InnFlames->SetVisibility(Room==MarketPlaces::Inn);
    for(int I=0;I<Halls.Num();++I) Halls[I]->SetVisibility(I+1==Room,true);
    AdvanceWeather(0);
}

void FMarketBuilder::Interiors()
{
    FRandomStream Wood(5947);
    const C Walnut=Dye(0x613b25), Cherry=Dye(0x984e2d), Plum=Dye(0x793342), Ink=Dye(0x272531);
    const C Blue=Dye(0x284462), Chalk=Dye(0xe3d9bc);
    const C Covers[]={Poppy,Blue,Jade,Bronze,Plum,Moss,Sand};
    for(int Room=MarketPlaces::Bank;Room<MarketPlaces::Count;++Room)
    {
        const bool Bank=Room==MarketPlaces::Bank, Library=Room==MarketPlaces::Library;
        const V Floor=MarketPlaces::Floor(Room);
        Frame(Floor);
        FFacets Flame;
        Flame.Frame=Town.Frame;
        // Backing and sill frame the walkable floor even at full zoom.
        Town.Box(V(0,0,-106),V(18000,18000,50),Dye(0x14121b));
        Solid(V(0,0,-30),V(1600,1700,60),false,true);
        Town.Box(V(0,0,-20),V(1620,1720,36),Dark);
        for(int S:{-1,1})
        {
            Solid(V(S*800,0,200),V(46,1700,400),false);
            Solid(V(0,S*850,200),V(1600,46,400),false);
            Town.Box(V(0,846*S,75),V(1620,46,150),Bank?Stone:Walnut);
            Town.Plank(V(0,846*S,154),V(1620,54,10),Bank?Light:Cherry);
            for(int I=-3;I<=3;++I)
            {
                Town.Box(V(221*I,820*S,74),V(195,10,116),Bank?Light:Bronze);
                Town.Box(V(221*I,814*S,75),V(175,4,98),Bank?Sand:Walnut);
            }
            Town.Box(V(-800,S*510,24),V(37,680,52),Dark);
            Town.Plank(V(-800,S*510,52),V(42,686,7),Brass);
        }
        Town.Box(V(806,0,336),V(58,1740,672),Bank?Sand:Walnut);
        for(int I=-3;I<=3;++I)
        {
            Town.Box(V(768,I*232,337),V(14,222,601),Bank?Light:Library?Bronze:Sand);
            if(I==0) for(int H:{32,606,653})
                Town.Plank(V(742,0,H),V(64,1760,24),H==606 ? Brass : Bank ? Stone : Dark);
            Town.Plank(V(744,232*I+116,335),V(39,29,625),Bank?Stone:Dark);
        }
        if(Bank)
        {
            for(int X=-9;X<=9;++X) for(int Y=-10;Y<=10;++Y)
                Town.Box(V(84*X,80*Y,-3),V(82,78,6),((X+Y)%2?Chalk:Stone)*Wood.FRandRange(.85f,1.f));
        }
        else
        {
            for(int I=-22;I<=22;++I)
            {
                const double Split=Wood.FRandRange(-530,530);
                for(int S:{-1,1})
                {
                    const double Edge=801*S;
                    Town.Plank(V((Split+Edge)*.5,I*37,-4),V(FMath::Abs(Edge-Split)-1,36,8),
                        (Library ? Bronze : Cherry)*Wood.FRandRange(.66f,1.12f));
                }
            }
        }
        const C Carpet=Bank?Blue:Library?Jade:Plum;
        Town.Box(V(-135,0,1),V(1305,304,2),Carpet);
        for(int S:{-1,1})
        {
            for(int Y:{118,142}) Town.Box(V(-135,Y*S,2),V(1300,6,1),Gold);
            for(int I=-8;I<=5;++I)
                Town.Box(V(89*I,S*93,2),V(16,16,1),Brass,FRotator(0,45,0));
        }
        // Sunwell compass in the runner.
        Town.Ring(V(0,0,2),94,94,1,32,Brass);
        Town.Ring(V(0,0,3),88,88,1,32,Carpet);
        for(int I=0;I<16;++I)
        {
            const V D=V::ForwardVector.RotateAngleAxis(I*22.5,V::UpVector);
            const V A=V(0,0,5), B=(D^V::UpVector)*14;
            Town.Face(A+B,D*(I%2?55:85)+A,A-B,I%2?Brass:Gold);
        }
        auto CandleAt=[&](V P)
        {
            Town.Ring(P,13,8,6,10,Brass);
            Town.Ring(P+V(0,0,6),4,4,23,8,Chalk);
            Flame.Gem(P+V(0,0,35),V(3,3,9),Linen,5);
        };
        auto Ledger=[&](V P)
        {
            for(int S:{-1,1})
            {
                Town.Box(P+V(0,S*14,2),V(38,28,4),Poppy);
                Town.Box(P+V(0,S*13,5),V(36,26,4),Linen,FRotator(0,0,S*7));
                for(int J=-3;J<=3;++J)
                    Town.Box(P+V(4*J,S*13,7.3),V(1,17,.5),Bronze,FRotator(0,0,S*7));
            }
        };
        auto Desk=[&](V P,double Width)
        {
            Solid(P+V(0,0,48),V(116,Width,96),false);
            for(int X:{-1,1}) for(int Y:{-1,1})
                Town.Plank(P+V(X*44,Y*(Width/2-20),44),V(17,17,88),Dark);
            Town.Plank(P+V(0,0,80),V(99,Width-10,21),Walnut);
            Town.Plank(P+V(0,0,94),V(120,Width,8),Bronze);
            CandleAt(P+V(23,Width*.36,98));
        };
        auto Wheel=[&](V P,double R)
        {
            for(int I=0;I<32;++I)
            {
                const V D=V::RightVector.RotateAngleAxis(11.25*I,V::ForwardVector);
                const V E=D.RotateAngleAxis(11.25,V::ForwardVector);
                Town.Face(P,P+E*R,P+D*R,Bank?Iron:Blue);
                Town.Beam(P+D*R,P+E*R,16,Brass);
                if(I%4==0) Town.Beam(P-V(6,0,0),P+D*R-V(6,0,0),8,Gold);
                if(I%2==0) Town.Gem(P+D*(R*.82)-V(8,0,0),V(6),Gold,5);
            }
            Town.Gem(P-V(16,0,0),V(18,39,39),Gold,10);
        };
        if(Bank)
        {
            const V Vault(707,0,310);
            Wheel(Vault,235);
            for(int K=0;K<48;++K)
            {
                const V D=V::RightVector.RotateAngleAxis(K*7.5,V::ForwardVector);
                const V E=D.RotateAngleAxis(7.5,V::ForwardVector);
                Town.Beam(Vault+D*261,Vault+E*261,38,Stone*(K%2?.86f:1.f));
                Town.Beam(Vault+D*199,Vault+E*199,11,Bronze);
                if(K%2==0) Town.Gem(Vault+D*259-V(20,0,0),V(9),Brass,6);
                const V Handle=Vault-V(54,0,0);
                Town.Beam(Handle+D*82,Handle+E*82,11,Gold);
                if(K%6==0) Town.Beam(Handle,Handle+D*89,12,Brass);
            }
            Town.Gem(Vault-V(45,0,0),V(28,22,22),Brass,9);
            for(int S:{-1,1})
            {
                for(int Z:{160,422})
                {
                    Town.Box(V(678,S*236,Z),V(68,174,49),Iron);
                    Town.Ring(V(634,S*234,Z-44),21,21,88,10,Brass);
                }
                for(int H:{110,283,456})
                {
                    Town.Box(V(718,S*485,H),V(79,264,147),Bronze);
                    for(int Y=-2;Y<=2;++Y) for(int J=-1;J<=1;++J)
                    {
                        const V Drawer(674,S*485+Y*51,H+J*46);
                        Town.Box(Drawer,V(12,47,42),Dark);
                        Town.Box(Drawer-V(9,0,0),V(6,17,9),Brass);
                    }
                }
            }
            for(int S:{-1,1})
            {
                const V Counter(337,426*S,0);
                Desk(Counter,510);
                Town.Plank(Counter+V(-49,0,49),V(22,489,89),Walnut);
                for(int J=-2;J<=2;++J)
                {
                    Town.Box(Counter+V(-61,93*J,48),V(6,76,61),Brass);
                    Town.Box(Counter+V(-65,93*J,48),V(3,66,51),Cherry);
                }
                for(int J=-12;J<=12;++J)
                    if(FMath::Abs(J)>2) Town.Ring(Counter+V(6,J*20,98),3,3,149,8,Brass);
                Town.Plank(Counter+V(6,0,250),V(26,511,16),Dark);
                Ledger(Counter+V(-31,0,98));
                for(int J=0;J<14;++J)
                    Town.Ring(Counter+V(-18-12*(J%3),-65-J*9,98),6,6,Wood.FRandRange(4,27),9,Gold);
                for(int Y:{-1,1})
                {
                    const V A(-29,S*704,0);
                    const V P=A+V(477*Y,0,0);
                    Solid(P+V(0,0,275),V(104,104,550),false);
                    Town.Ring(P,67,56,49,12,Stone);
                    Town.Ring(P+V(0,0,49),45,38,442,12,Chalk);
                    for(int H:{55,78,462,481}) Town.Ring(P+V(0,0,H),51,51,12,12,Brass);
                    Town.Ring(P+V(0,0,491),45,72,49,12,Light);
                }
            }
        }
        else if(Library)
        {
            // Enamel rosette with eight teardrop panes and a gilt reveal.
            const V Rose(699,0,366);
            Wheel(Rose,173);
            for(int I=0;I<8;++I)
            {
                const V D=V::RightVector.RotateAngleAxis(45*I+22.5,V::ForwardVector);
                const V Edge=V::ForwardVector^D;
                const V P=Rose+D*101-V(14,0,0);
                auto Petal=[&](int K)
                {
                    const double T=K*UE_DOUBLE_PI/16.;
                    return P+D*(FMath::Cos(T)*59)+Edge*((27+FMath::Cos(T)*10)*FMath::Sin(T));
                };
                for(int K=0;K<16;++K)
                {
                    const V A=Petal(K), B=Petal(K+1);
                    Town.Face(P,B,A,I%2?Jade:Plum);
                    Town.Beam(A,B,5,Gold);
                }
                Flame.Gem(P-V(3,0,0),V(4,9,9),Gold,6);
            }
            auto Shelves=[&](V Base,double Yaw)
            {
                Frame(Floor+Base,Yaw);
                Solid(V(0,0,251),V(79,444,502),false);
                Town.Plank(V(33,0,250),V(10,440,500),Dark);
                for(int J:{-1,1}) Town.Plank(V(0,J*217,256),V(80,20,512),Bronze);
                for(int Row=0;Row<8;++Row)
                {
                    const double H=Row*69+12;
                    Town.Plank(V(0,0,H),V(82,437,10),Walnut);
                    if(Row==7) break;
                    for(double Y=-201;Y<189;)
                    {
                        const C Cover=Covers[Wood.RandRange(0,6)];
                        const double W=Wood.FRandRange(10,24), Height=Wood.FRandRange(36,58);
                        const V P(-6,Y+W*.5,H+5);
                        Town.Box(P+V(0,0,Height*.5),V(46,W,Height),Cover);
                        for(double K:{7.,Height-8}) Town.Box(P+V(-24,0,K),V(2,W,2),Gold);
                        Y+=W+Wood.FRandRange(.25,2);
                    }
                }
                Frame(Floor);
            };
            for(int S:{-1,1})
            {
                Shelves(V(680,511*S,0),0);
                Shelves(V(317,779*S,0),90*S);
                for(int X:{-317,230})
                {
                    const V P(X,398*S,0);
                    Desk(P,310);
                    Ledger(P+V(-21,-31,98));
                    for(int J=0;J<5;++J) Town.Box(P+V(10,-99,103+10*J),V(42,62,9),Covers[J],FRotator(0,J*8,0));
                }
            }
            Desk(V(468,0,0),298);
            Ledger(V(449,0,98));
        }
        else
        {
            // Stone chimney breast, fire dogs and a glowing open hearth.
            const V Hearth(626,270,0);
            Solid(Hearth+V(0,0,300),V(260,473,600),false);
            Town.Box(Hearth+V(61,0,314),V(106,453,628),Stone);
            Town.Box(Hearth+V(-4,0,101),V(130,312,202),Ink);
            for(int S:{-1,1}) for(int J=0;J<6;++J)
                Town.Box(Hearth+V(-27,S*185,17+35*J),V(154,82,34),Stone*Wood.FRandRange(.71f,1.04f));
            Town.Plank(Hearth+V(-19,0,222),V(209,485,32),Dark);
            // The same bell as the one in the gable over the street door.
            const V Sign=Hearth+V(0,0,421);
            Town.Box(Sign,V(22,268,245),Jade);
            for(int S:{-1,1})
            {
                Town.Plank(Sign+V(-13,127*S,0),V(19,15,252),Gold);
                Town.Plank(Sign+V(-13,0,117*S),V(19,260,14),Brass);
                CandleAt(Hearth+V(-75,158*S,238));
            }
            Town.Ring(Sign+V(-43,0,-43),64,41,44,16,Gold,.69);
            Town.Ring(Sign+V(-43,0,1),41,36,51,16,Brass,.69);
            Town.Gem(Sign+V(-43,0,49),V(25,36,31),Gold,9);
            Town.Gem(Sign+V(-43,0,-54),V(17),Brass,8);
            for(int Shelf:{192,298,404})
            {
                Town.Plank(V(688,-402,Shelf),V(90,576,16),Dark);
                for(int J=0;J<14;++J)
                {
                    if(Wood.FRand()<.22f) continue;
                    const V Jar(672,-637+J*37,Shelf+9);
                    C Colour=Covers[Wood.RandRange(0,6)];
                    Town.Ring(Jar,12,16,31,9,Colour);
                    Town.Ring(Jar+V(0,0,31),16,7,10,9,Colour);
                    Town.Ring(Jar+V(0,0,41),7,7,16,9,Colour);
                    Town.Ring(Jar+V(0,0,57),8,8,4,9,Brass);
                }
            }
            for(int I=-6;I<=6;++I)
            {
                Town.Plank(Hearth+V(-118,21*I,21),V(111,21,23),Dark,FRotator(17,2*I,0));
                Flame.Gem(Hearth+V(-114,19*I,27),V(17,16,10),Dye(0xc85731),5);
            }
            const V Bar(485,-375,0);
            Desk(Bar,613);
            Town.Plank(Bar+V(-42,0,47),V(35,592,91),Walnut);
            for(int J=-5;J<=5;++J)
            {
                const V P=Bar+V(-21,49*J,98);
                Town.Ring(P,8,8,19,9,Stone);
                Town.Ring(P+V(0,0,19),7,7,2,9,Gold);
                const V Bottle=P+V(49,-14,0);
                Town.Ring(Bottle,8,8,24,8,Jade);
                Town.Ring(Bottle+V(0,0,24),8,3,7,8,Jade);
                Town.Ring(Bottle+V(0,0,31),3,3,12,8,Jade);
            }
            for(int I=0;I<4;++I) Barrel(V(646,-176-I*138,0),1.36);
            for(int S:{-1,1})
            {
                const V Table(-141,427*S,0);
                Desk(Table,430);
                for(int Y:{-1,1}) for(int X:{-1,1})
                {
                    Town.Ring(Table+V(32*X,103*Y,98),19,22,5,16,Linen);
                    const V Stool=Table+V(115*X,103*Y,0);
                    Town.Ring(Stool,26,18,43,9,Walnut);
                    Town.Ring(Stool+V(0,0,43),36,36,9,12,Bronze);
                    Solid(Stool+V(0,0,26),V(62,62,52),false);
                }
            }
        }
        auto* Hall=Flush(Owner.Paint);
        auto* Glow=UMaterialInstanceDynamic::Create(Owner.Paint,&Owner);
        Glow->SetVectorParameterValue(TEXT("Radiance"),C(245000,89400,21000));
        auto* Candles=NewObject<UProceduralMeshComponent>(&Owner,NAME_None,RF_Transient);
        Candles->SetupAttachment(Hall);
        Flame.Upload(Candles,Glow,false);
        Candles->RegisterComponent();
        auto LightAtPoint=[&](V P,C Tint,float Power,float Reach)
        {
            auto* Lamp=NewObject<UPointLightComponent>(&Owner,NAME_None,RF_Transient);
            Lamp->SetupAttachment(Hall);
            Lamp->SetRelativeLocation(Floor+P);
            Lamp->SetMobility(EComponentMobility::Movable);
            Lamp->SetCastShadows(false);
            Lamp->SetUseInverseSquaredFalloff(false);
            Lamp->SetLightFalloffExponent(2.3f);
            Lamp->SetAttenuationRadius(Reach);
            Lamp->SetLightColor(Tint);
            Lamp->SetIntensity(Power);
            Lamp->RegisterComponent();
            return Lamp;
        };
        LightAtPoint(V(-287,0,515),Bank?Chalk:Linen,54000,1250);
        for(int S:{-1,1}) LightAtPoint(V(176,S*424,406),Linen,62600,937);
        auto* CentreLight=LightAtPoint(V(366,Room==MarketPlaces::Inn?270:0,227),
            Room==MarketPlaces::Inn?Dye(0xff8228):Dye(0xb2dffa),74500,786);
        Owner.AddHall(Hall,Room==MarketPlaces::Inn ? CentreLight : nullptr);
    }
}
