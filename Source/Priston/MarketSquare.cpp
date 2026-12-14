#include "MarketSquare.h"
#include "Facets.h"
#include "Components/BoxComponent.h"
#include "Sound/SoundWaveProcedural.h"

using namespace MarketArt;

namespace
{
struct FMarketBuilder
{
    FFacets Town, Foam;
    AMarketSquare& Owner;
    FRandomStream Dice;
    const C Oak, Pool;
    const C Stone = Dye(0xbeb19d), Light = Dye(0xead9af), Sand = Dye(0xd0ad7a);
    const C Bronze = Dye(0x743c29), Dark = Dye(0x402832), Gold = Dye(0xffb640);
    const C Linen = Dye(0xffe5b6), Jade = Dye(0x19877a), Poppy = Dye(0xcf4839);
    const C Leaf = Dye(0x599247), Moss = Dye(0x427348);
    const bool bPlay;

    FMarketBuilder(AMarketSquare& InOwner, bool Play)
        : Owner(InOwner), Dice(Owner.Seed), Oak(Owner.Timber), Pool(Owner.Water), bPlay(Play) {}

    void Frame(V Location = V::ZeroVector, double Yaw = 0)
    {
        Town.Frame = FTransform(FRotator(0,Yaw,0),Location);
    }

    void Solid(V P, V Size, bool bCamera=true, bool bWalkable=false)
    {
        if (!bPlay) return;
        auto* Box=NewObject<UBoxComponent>(&Owner,NAME_None,RF_Transient);
        Box->SetupAttachment(Owner.GetRootComponent());
        Box->SetMobility(EComponentMobility::Static);
        Box->InitBoxExtent(Size*.5);
        Box->SetRelativeLocationAndRotation(Town.Frame.TransformPosition(P),Town.Frame.GetRotation());
        Box->SetCollisionProfileName(TEXT("BlockAll"));
        Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Box->SetCollisionResponseToChannel(ECC_Camera,bCamera?ECR_Block:ECR_Ignore);
        Box->SetGenerateOverlapEvents(false);
        Box->SetCanEverAffectNavigation(true);
        Box->SetWalkableSlopeOverride(FWalkableSlopeOverride(
            bWalkable ? WalkableSlope_Default : WalkableSlope_Unwalkable,0));
        Box->RegisterComponent();
    }

    void Paving()
    {
        Solid(V(0,0,-40),V(4600,4600,80),true,true);
        Town.Box(V(0,0,-10),V(4800,4800,16),Dye(0x91796a));
        // Staggered, clipped stone courses, pale roads and a compass mosaic.
        for (int X=-39; X<40; ++X)
        {
            for (int Y=-27; Y<28; ++Y)
            {
                V P(X*57,Y*84 + (X%2 ? 42 : 0),-.5);
                const double R=P.Size2D();
                const double Band=FMath::Min(FMath::Abs(P.X),FMath::Abs(P.Y));
                const C Base = R<485 || Band<275 ? Dye(0xddc498) :
                    (R<605 || Band<330 ? Dye(0xab8261) : Dye(0xc5ae95));
                const C Color=Base * Dice.FRandRange(.81f,1.1f);
                const double A=27, B=40, D=Dice.FRandRange(3,8);
                const V Edge[]={V(A,-B+D,0),V(A,B-D,0),V(A-D,B,0),V(-A+D,B,0),
                    V(-A,B-D,0),V(-A,-B+D,0),V(-A+D,-B,0),V(A-D,-B,0)};
                for(int I=1; I<7; ++I) Town.Face(P+Edge[0],P+Edge[I],P+Edge[I+1],Color);
            }
        }
        for (int I=0; I<64; ++I)
        {
            const V A=V::ForwardVector.RotateAngleAxis(I*5.625,V::UpVector);
            const V B=V::ForwardVector.RotateAngleAxis(I*5.625+5.35,V::UpVector);
            for (double R : {294.,465.})
            {
                const V Z(0,0,.2);
                Town.Quad(A*R+Z,A*(R+17)+Z,B*(R+17)+Z,B*R+Z,I%4?Bronze:Light);
            }
            if (I%4==0)
            {
                const V P(0,0,.4), Side = V::UpVector^A;
                Town.Quad(P+A*315,P+A*370-Side*28,P+A*(I%8 ? 402:459),P+A*370+Side*28,I%8?Light:Jade);
            }
        }
    }

    void Fountain()
    {
        Solid(V(0,0,46),V(424,424,92),false);
        Town.Ring(V(0,0,0),265,260,13,16,Stone);
        Town.Ring(V(0,0,13),239,231,17,16,Light);
        Town.Ring(V(0,0,30),213,216,44,16,Dye(0x898778));
        Town.Ring(V(0,0,74),206,206,2,32,Pool);
        for (int I=0; I<16; ++I)
        {
            const double A=I*22.5;
            const V Out=V::ForwardVector.RotateAngleAxis(A,V::UpVector);
            Town.Box(Out*208+V(0,0,80),V(37,81,20),I%2?Stone:Light,FRotator(0,A,0));
            if (I%2==0) Town.Gem(Out*215+V(0,0,52),V(12),Gold,5);
        }
        Town.Ring(V(0,0,76),70,48,23,10,Stone);
        Town.Ring(V(0,0,99),43,33,70,10,Light);
        Town.Ring(V(0,0,169),42,96,31,12,Stone);
        Town.Ring(V(0,0,200),100,100,9,12,Light);
        Town.Ring(V(0,0,209),93,93,3,16,Pool);
        Town.Ring(V(0,0,212),30,16,51,8,Sand);
        Town.Ring(V(0,0,263),24,20,10,8,Gold);
        Town.Gem(V(0,0,301),V(25,25,44),Jade,5);
        for (int I=0; I<8; ++I)
        {
            const V N=V::ForwardVector.RotateAngleAxis(I*45,V::UpVector);
            auto Flow=[N](double T){return N*(87+T*65)+V(0,0,212+24*T-158*T*T);};
            for(int J=0;J<9;++J) Town.Beam(Flow(J/9.),Flow((J+1)/9.),7,Dye(0x81e2dd));
            for(int J=0;J<9;++J)
            {
                const V P=N*153+V(Dice.FRandRange(-19,19),Dice.FRandRange(-19,19),78);
                Town.Gem(P,V(8,7,3),Dye(0xc7fff3),5);
            }
            for (int J=0;J<4;++J)
            {
                V P=N*Dice.FRandRange(65,183)+V(0,0,77);
                Foam.Box(P,V(4,Dice.FRandRange(7,26),1),Dye(0x98e9d8),FRotator(0,I*45,0));
            }
        }
    }

    void Window(V P, C Shutter)
    {
        Town.Box(P,V(16,109,144),Oak);
        Town.Box(P+V(-10,0,0),V(8,86,121),Dye(0x34515b));
        for (int Sign : {-1,1})
        {
            Town.Box(P+V(-16,Sign*75,0),V(9,38,118),Shutter);
            for (int J : {-1,1}) Town.Box(P+V(-23,Sign*75,J*40),V(5,38,8),Oak);
        }
        Town.Box(P+V(-16,0,0),V(6,6,127),Sand);
        Town.Box(P+V(-16,0,12),V(6,91,7),Sand);
        Town.Box(P+V(-19,0,-72),V(42,130,13),Bronze);
        for (int J=-3;J<=3;++J)
        {
            V Plant=P+V(-32,J*16,-53);
            Town.Gem(Plant,V(15,16,15),Leaf,5);
            Town.Gem(Plant+V(0,0,13),V(9),J%2 ? Poppy : Gold,5);
        }
    }

    // Local +X points away from the plaza. Each roof has an exposed gable.
    void House(V Pos, double Yaw, C Roof, C Plaster, int H)
    {
        Frame(Pos,Yaw);
        Solid(V(0,0,H*.5),V(618,626,H));
        Town.Box(V(0,0,H*.5),V(610,620,H),Plaster);
        Town.Box(V(0,0,43),V(639,648,86),Stone);
        for(int Z : {91,277,H-18}) Town.Box(V(0,0,Z),V(639,640,24),Oak);
        for(int U : {-300,-99,99,300})
            Town.Box(V(-314,U,H*.5),V(25,21,H),Oak);
        for(int S : {-1,1})
        {
            Window(V(-316,S*201,171),Roof);
            Window(V(-316,S*201,H-135),Roof);
            Town.Beam(V(-324,S*78,285),V(-324,S*298,H-18),16,Oak);
            Town.Box(V(0,S*311,H*.5),V(21,20,H),Oak);
            Town.Beam(V(-300,S*316,287),V(0,S*316,H-12),19,Oak);
            Town.Beam(V(300,S*316,287),V(0,S*316,H-12),19,Oak);
        }
        Window(V(-316,0,H-135),Roof);
        Town.Box(V(-322,0,115),V(26,156,230),Dark);
        for(int J=-3; J<=3; ++J)
            Town.Box(V(-339,J*19,106),V(12,17,212),Bronze);
        Town.Gem(V(-351,42,113),V(8),Gold);
        Town.Box(V(-350,0,11),V(74,187,22),Stone);
        Town.Box(V(-365,0,248),V(135,220,22),Roof,FRotator(17,0,0));
        for (int S : {-1,1})
        {
            const V Tip(S*306,0,H+244);
            Town.Face(V(S*306,-S*310,H),V(S*306,S*310,H),Tip,Plaster);
            Town.Beam(V(S*310,0,H),Tip,20,Oak);
            const FRotator Tilt(0,0,S*38);
            Town.Box(V(0,S*182,H+111),V(747,470,32),Roof,Tilt);
            for (int J=0;J<8;++J)
            {
                V P(0,S*(24+J*45),H+257-(J*35));
                Town.Box(P,V(755,62,10),Roof*Dice.FRandRange(.79f,1.14f),Tilt);
            }
            Town.Beam(V(-378,0,H+275),V(-378,S*373,H-16),28,Oak);
            Town.Box(V(0,S*367,H-21),V(765,26,28),Oak);
        }
        Town.Box(V(0,0,H+266),V(781,32,25),Bronze);
        Town.Box(V(159,171,H+217),V(84,79,244),Stone);
        Town.Box(V(159,171,H+347),V(106,102,29),Bronze);
    }

    void Stall(V P, double Yaw, C Canvas)
    {
        Frame(P,Yaw);
        Solid(V(0,0,117),V(204,395,234));
        for(int S:{-1,1})
        {
            Town.Box(V(-88,S*183,114),V(13,13,228),Oak);
            Town.Box(V(88,S*183,143),V(13,13,286),Oak);
            Town.Beam(V(-89,S*183,217),V(89,S*183,281),12,Oak);
        }
        Town.Box(V(-64,0,46),V(94,372,92),Bronze);
        for (int I=-9;I<=9;++I) Town.Box(V(-114,I*19,46),V(6,17,84),Sand*.74f);
        Town.Box(V(-57,0,94),V(134,388,12),Sand);
        for(int I=-4;I<=4;++I)
        {
            C Stripe = I%2?Linen:Canvas;
            Town.Box(V(-23,I*48,248),V(288,48,8),Stripe,FRotator(19,0,0));
            Town.Box(V(-157,I*48,186),V(7,48,30),Stripe);
            Town.Gem(V(-157,I*48,172),V(4,24,15),Stripe,8);
        }
        for(int K=-1;K<=1;++K)
        {
            const V B(-68,K*118,101);
            Town.Box(B,V(88,106,15),Bronze);
            for(int I=-2;I<=2; ++I)
                for(int J=-2;J<=2; ++J)
                {
                    V Fruit = B + V(I*15,J*18,17+(4-FMath::Abs(I)-FMath::Abs(J))*3);
                    Town.Gem(Fruit,V(10),K==0 ? Gold : K>0 ? Poppy : Leaf,5);
                }
        }
    }

    void Tree(V P, float Size)
    {
        Frame(P);
        Solid(V(0,0,193),V(112,112,386));
        Town.Ring(V(0,0,0),116,107,28,9,Stone);
        Town.Ring(V(0,0,28),103,103,8,9,Moss);
        Town.Ring(V(0,0,31),47,20,400*Size,8,Oak);
        for (int I=0;I<6;++I)
        {
            V D = V::ForwardVector.RotateAngleAxis(60*I,V::UpVector);
            V Branch=(D*123+V(0,0,Dice.FRandRange(325.f,421.f)))*Size;
            Town.Beam(V(0,0,203*Size), Branch,27,Oak);
            Town.Gem(Branch,V(140,139,132)*Size,I%2?Leaf:Moss,7);
            Town.Gem(Branch+V(0,0,86*Size),V(123,127,94)*Size,Dye(0x8ab745),6);
            Town.Gem(D*67+V(0,0,48),V(35,35,30),Leaf,6);
            Town.Gem(D*71+V(0,0,71),V(14),I%2?Linen:Gold,5);
        }
        Town.Gem(V(0,0,502*Size), V(192,193,143)*Size,Dye(0x9bc452),8);
    }

    void Bench(V P, double Yaw)
    {
        Frame(P,Yaw);
        Solid(V(0,0,42),V(68,208,84),false);
        for (int S:{-1,1})
        {
            Town.Box(V(0,S*80,21),V(61,20,42),Stone);
            Town.Box(V(26,S*80,60),V(9,10,80),Dark);
        }
        for(int I=-1;I<2;++I) Town.Box(V(I*21,0,46),V(19,207,9),Bronze);
        for(int H:{73,93}) Town.Box(V(20,0,H),V(7,207,17),Oak);
    }

    void Lamp(V P)
    {
        Frame(P);
        Solid(V(0,0,150),V(41,41,300),false);
        Town.Ring(V(0,0,0),33,23,29,6,Stone);
        Town.Ring(V(0,0,29),13,7,215,8,Dark);
        Town.Ring(V(0,0,244),21,34,17,6,Bronze);
        Town.Ring(V(0,0,261),25,33,57,6,Dye(0xffda72));
        for(int I=0; I<6; ++I)
        {
            V D=V::ForwardVector.RotateAngleAxis(30+I*60,V::UpVector);
            Town.Beam(D*25+V(0,0,261),D*33+V(0,0,318),4,Dark);
        }
        Town.Ring(V(0,0,318),43,8,37,6,Dark);
        Town.Gem(V(0,0,356),V(8),Gold,6);
    }

    void Gate()
    {
        Frame(V(1800,0,0));
        for (int S:{-1,1})
        {
            V Base(0,354*S,0);
            Solid(Base+V(0,0,380),V(308,315,760));
            Town.Ring(Base,225,209,56,8,Stone);
            Town.Ring(Base+V(0,0,56),199,183,575,8,Light);
            for(int I=0;I<6;++I)
                Town.Ring(Base+V(0,0,111+I*94),202-I*3,201-I*3,12,8,Stone);
            Town.Ring(Base+V(0,0,632),194,232,41,8,Oak);
            Town.Ring(Base+V(0,0,673),251,0,336,8,Dye(0x255067));
            Town.Gem(Base+V(0,0,1010),V(18),Gold);
            Town.Box(Base+V(-183,0,420),V(12,115,247),Jade);
            Town.Gem(Base+V(-194,0,431),V(8,44,73),Gold,4);
            Town.Box(Base+V(0,0,1070),V(7,7,180),Oak);
            Town.Box(Base+V(0,58,1123),V(5,118,65),Poppy);
        }
        Town.Box(V(0,0,535),V(217,567,153),Stone);
        Town.Box(V(0,0,619),V(250,640,37),Light);
        Town.Gem(V(-116,0,539),V(26,63,65),Gold,8);
        for(int I=-5; I<=5; ++I)
            Town.Box(V(0,I*35,223),V(26,14,473),Oak);
        for(int H:{100,211,390}) Town.Box(V(0,0,H),V(51,398,23),Bronze);
        Solid(V(0,0,254),V(46,411,508));
    }

    void Build()
    {
        Paving();
        Fountain();
        const C Roof[]={Dye(0xb14e33),Dye(0x326476),Dye(0x713749),Dye(0x277169)};
        for(int Side=0;Side<4;++Side)
        {
            const double A=Side*90.;
            Frame(V::ZeroVector,A);
            Solid(V(2040,0,360),V(140,4200,720));
            Town.Box(V(2051,0,200),V(93,4230,400),Stone);
            for(int I=-2; I<=2; ++I)
            {
                if (Side==0 && I==0) continue;
                const double X=1750+Dice.FRandRange(-32,73);
                const double Y=I*685+(Side==0 ? FMath::Sign(I)*162 : 0);
                House(V(X,Y,0).RotateAngleAxis(A,V::UpVector),A,
                    Roof[(Side*3+I+4)%4],I%2?Light:Sand, Dice.RandRange(488,645));
            }
            for(int K=-2;K<=2;++K)
            {
                Frame();
                V P(3700+Dice.FRandRange(0,900),K*1814,-30);
                P=P.RotateAngleAxis(A,V::UpVector);
                Town.Ring(P,1800,0,Dice.FRandRange(1250,2400),8,Dye(0x719282));
            }
        }
        Gate();
        Stall(V(743,-1080,0),-83,Poppy);
        Stall(V(186,-1130,0),-90,Jade);
        Stall(V(830,1126,0),81,Gold);
        Stall(V(251,1110,0),90,Dye(0x725082));
        Stall(V(-1166,912,0),158,Poppy);
        for(int S:{-1,1})
        {
            Tree(V(1143,S*631,0),1.15f);
            Tree(V(-568,S*1122,0),1.04f);
            Bench(V(856,S*504,0), S*28.);
            Bench(V(-594,S*804,0), S*113.);
            Lamp(V(562,S*608,0));
            Lamp(V(-394,S*733,0));
        }
        Frame();
        for(int S:{-1,1})
        {
            auto Point=[S](double A) {return V(1110,S*741*A,348+120*A*A);};
            for(int I=-11; I<11; ++I)
            {
                V A=Point(I/11.), B=Point((I+1)/11.);
                if (S==1) Town.Beam(A,B,4,Oak);
                if (S==-1) continue;
                C Color=I%3==0?Linen:(I%2?Jade:Poppy);
                V Tail = (A+B)*.5 - V(0,0,84);
                Town.Face(A,B,Tail,Color);
                Town.Face(B,A,Tail,Color);
            }
        }
    }
};
}

AMarketSquare::AMarketSquare()
{
    PrimaryActorTick.bCanEverTick=true;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
    RootComponent->SetMobility(EComponentMobility::Static);
    Water=Dye(0x33b6bb);
    Timber=Dye(0x59372b);
}

void AMarketSquare::Assemble(bool bPlay)
{
    FMarketBuilder Layout(*this,bPlay);
    Layout.Build();
    auto Upload=[this](FFacets& Parts, bool Moving)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Mesh->SetupAttachment(GetRootComponent());
        Mesh->SetMobility(Moving ? EComponentMobility::Movable : EComponentMobility::Static);
        Parts.Upload(Mesh,Paint,!Moving);
        Mesh->RegisterComponent();
        return Mesh;
    };
    Upload(Layout.Town,false);
    Ripples=Upload(Layout.Foam,true);
}

void AMarketSquare::BeginPlay()
{
    Super::BeginPlay();
    Assemble(true);
    StartAmbience();
}

void AMarketSquare::Tick(float Dt)
{
    Super::Tick(Dt);
#if WITH_EDITOR
    if (!GetWorld()->IsGameWorld() && !Ripples && Paint && !IsTemplate()) Assemble(false);
#endif
    if (Ripples) Ripples->AddLocalRotation(FRotator(0,12*Dt,0));
    if (Air && Air->GetAvailableAudioByteCount()<48000)
        Air->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
}

