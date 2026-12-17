#include "MarketPortal.h"
#include "MarketBuilder.h"
#include "PristonEffects.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace MarketArt;

// The same tiled arcade flanks both sides of the court. Its middle is
// walkable and the lake end is open to the mountains beyond the quay.
void FMarketBuilder::Court()
{
    const FRandomStream Previous=Dice;
    Dice.Initialize(986);
    const C Enamel=Dye(0x214851), Slate=Dye(0x374b5e);
    for(int S:{-1,1})
    {
        const V Origin=MarketPortal::Base+V(1005*S,0,0);
        Frame(Origin,S>0?0:180);
        for(int I=-2;I<=2;++I)
        {
            for(int Edge:{-1,1})
            {
                const V P(Edge*155,I*394,0);
                Solid(P+V(0,0,164),V(94,94,328));
                Town.Box(P+V(0,0,19),V(112,112,40),Stone);
                Town.Ring(P+V(0,0,39),55,43,17,12,Light);
                Town.Ring(P+V(0,0,56),40,32,232,16,Stone);
                for(int H:{62,78,247,269}) Town.Ring(P+V(0,0,H),43,43,7,12,H==247?Brass:Light);
                Town.Ring(P+V(0,0,288),33,59,30,12,Light);
                Town.Box(P+V(0,0,322),V(114,114,12),Sand);
                if(Edge<0)
                {
                    Town.Box(P+V(-40,0,169),V(8,52,141),Enamel);
                    for(int W:{-1,1})
                    {
                        Town.Beam(P+V(-46,0,222),P+V(-46,W*20,169),4,Gold);
                        Town.Beam(P+V(-46,0,116),P+V(-46,W*20,169),4,Gold);
                    }
                    Town.Gem(P+V(-47,0,169),V(6,9,19),Gold);
                }
                if(I<2)
                {
                    const V Key=P+V(-26,197,489);
                    Town.Box(Key,V(21,55,55),Enamel,FRotator(0,0,45));
                    Town.Gem(Key-V(13,0,0),V(8,12,26),Gold);
                    if(Edge<0)
                    {
                        Town.Beam(Key-V(0,0,4),Key-V(0,0,74),3,Brass);
                        Glass(EMarketGlow::Evening).Gem(Key-V(0,0,88),V(17,17,27),Jade);
                        for(int K:{-1,1})
                            Town.Beam(Key+V(0,K*18,-87),Key+V(0,0,-122),3,Gold);
                    }
                }
                if(I<2) Arch(P+V(17,197,328),157,35,I%2?Light:Sand,17);
            }
            Town.Plank(V(0,I*394,516),V(442,22,23),Oak);
            if(I%2==0)
            {
                Town.Beam(V(0,I*394,513),V(0,I*394,348),4,Iron);
                Lantern(V(0,I*394,292),.85,655,44800);
            }
        }
        Solid(V(0,0,544),V(467,1690,64));
        for(int Edge:{-1,1})
        {
            Town.Plank(V(Edge*155,0,521),V(81,1690,35),Bronze);
            Town.Box(V(Edge*158,0,546),V(99,1694,16),Sand);
            for(int I=-2;I<=2;++I)
                Town.Rafter(V(0,I*394,712),V(Edge*239,I*394,521),19,Oak);
            const V Ridge(0,0,722), Eave(Edge*257,0,521);
            const FRotator Pitch=(Eave-Ridge).Rotation();
            Town.Box((Ridge+Eave)*.5,V(329,1710,18),Slate,Pitch);
            for(int Row=0;Row<12;++Row)
            for(int J=0;J<68;++J)
            {
                const V Centre=FMath::Lerp(Ridge,Eave,(Row+.5)/12.)+V(0,(J-33.5)*25,17);
                Town.Box(Centre,V(30,24,7),Slate*Dice.FRandRange(.73,1.31),Pitch);
            }
            const V Peak=Ridge+V(0,Edge*847,0);
            Town.Face(Peak,Peak+V(-211*Edge,0,-173),Peak+V(211*Edge,0,-173),Sand);
            Town.Beam(Peak+V(-219,0,-173),Peak+V(219,0,-173),17,Oak);
            Town.Ring(Peak,21,5,88,12,Brass);
            Town.Gem(Peak+V(0,0,90),V(13,13,24),Gold);
        }
        Town.Beam(V(0,-866,740),V(0,866,740),19,Bronze);
        for(int J:{-1,1}) Planter(V(156,J*196,24),15,Poppy);
        Flush();
        Bench(Origin+V(S*112,585,0),S>0?0:180);
        Bench(Origin+V(S*112,-585,0),S>0?0:180);
        Torch(MarketPortal::Local(-1050,S*510,0));
        Torch(MarketPortal::Local(1050,S*510,0));
        Tree(MarketPortal::Local(1044,S*872,0),1.15f,ETree::Pine);
        Flush();
    }
    Dice=Previous;
}

void FMarketBuilder::Starwater()
{
    Flush();
    Court();
    Frame(MarketPortal::Base,MarketPortal::Yaw);
    // The existing cobbles supply the floor collision and navmesh. All
    // detail lies flat, with a chamfer down to the road at the outer edge.
    const C Slate=Dye(0x303f49), Patina=Dye(0x294f50), Etch=Dye(0x756246);
    FRandomStream Chisel(343);
    FFacets Sectors[MarketPortal::Sectors];
    for(auto& Sector:Sectors) Sector.Frame=Town.Frame;
    const auto Dir=[](double A){return V::ForwardVector.RotateAngleAxis(A,V::UpVector);};
    auto Band=[&](double A,double B,double Inner,double Outer,double Z,double Edge,C Colour)
    {
        const V U=Dir(A), W=Dir(B);
        const V L=U*Inner+V(0,0,Z), R=U*Outer+V(0,0,Edge);
        const V H=W*Outer+V(0,0,Edge), G=W*Inner+V(0,0,Z);
        Town.Quad(L,R,H,G,Colour);
        Town.Quad(R,H,H-V(0,0,Edge),R-V(0,0,Edge),Colour*.64f);
    };
    // Broken enamel compass extending into the court. Keep the triggered
    // glyph sectors independent and the player's hit surface perfectly flat.
    for(int N=0;N<64;++N)
    {
        const double A=N*5.625;
        Band(A+.18,A+5.44,317,333,.82,.7,N%4?Patina:Brass);
        if(N%8==0)
        {
            const V Z(0,0,.87);
            Town.Face(Dir(A-3)*334+Z,Dir(A)*(N%16?383:426)+Z,Dir(A+3)*334+Z,Brass);
            Town.Box(Dir(A)*300+Z,V(22,22,.2),Jade,FRotator(0,A+45,0));
        }
    }
    Town.Ring(V(0,0,-1),262,262,2.2,48,Slate);
    for(int I=0;I<48;++I)
    {
        FFacets& Inlays=Sectors[I/6];
        const double A=7.5*I;
        // Extend the eight wind points onto the street beyond the seal.
        Band(A+.06,A+7.44,316,324,.45,.45,Patina);
        Band(A+.1,A+7.4,528,546,.45,.45,Slate);
        if(I%6==0)
        {
            const V Foot=Dir(A)*320+V(0,0,.8);
            const V Wing=(V::UpVector^Dir(A))*40;
            const V Tip=Dir(A)*(I%12?442:512)+V(0,0,.8);
            Town.Face(Foot,Tip,Foot+Wing,Brass);
            Town.Face(Foot,Foot-Wing,Tip,Gold);
        }
        Band(A,A+7.5,169,179,3,4,Gold);
        Band(A,A+7.5,179,211,3,3,Patina);
        Band(A,A+7.5,211,216,4,4,Brass);
        Band(A+.12,A+7.38,216,254,3,3,(I%2 ? Light:Stone)*Chisel.FRandRange(.81,1.07));
        Band(A,A+7.5,254,259,3,3,Gold);
        Band(A,A+7.5,259,MarketPortal::Radius,3,0,Slate);
        const V N=Dir(A+3.75), Tangent=V::UpVector^N;
        const V P=N*195+V(0,0,3.6);
        // The thin outer thread carries the same travelling light as
        // the letters. Recess the unlit bronze against the patinated band.
        const V Thread(0,0,4.55);
        Inlays.Quad(Dir(A+.12)*211+Thread,Dir(A+.12)*215+Thread,
                    Dir(A+7.38)*215+Thread,Dir(A+7.38)*211+Thread,Etch);
        if(I%3==0) Inlays.Gem(P,V(4.6,4.6,1.5),Etch,6);
        else
        {
            const V High=P+N*9,Low=P-N*9;
            Inlays.Beam(Low,High,2.75,Etch);
            Inlays.Beam(I%2?High:Low,P+Tangent*8,2.75,Etch);
            if(I%4!=1) Inlays.Beam(P,P-Tangent*6+N*6,2.75,Etch);
        }
        if(I%6) Town.Gem(N*235+V(0,0,3),V(4,4,2),Brass,6);
        else
        {
            const V Hub=Dir(A)*234+V(0,0,4.1);
            Band(A-4.4,A+4.4,213,258,4,4,Slate);
            for(int J=0;J<8;++J)
            {
                const V Apex=Hub+Dir(A+J*45)*(J%2?11:21);
                Town.Face(Hub+Dir(A+J*45-22.5)*6,Apex,Hub+Dir(A+J*45+22.5)*6,Gold);
            }
            Inlays.Gem(Hub,V(7,7,2),Etch,8);
        }
    }
    LightAt(V(0,0,98),Dye(0x64cfee),480,21300,EMarketGlow::Fountain);
    Flush();
    for(auto& Sector:Sectors)
    {
        auto* Glow=UMaterialInstanceDynamic::Create(Owner.Paint,&Owner);
        Glow->SetVectorParameterValue(TEXT("Radiance"),C(3400,6900,7500));
        if(bPlay) Owner.AddInlay(Glow);
        Town=MoveTemp(Sector);
        Flush(Glow,nullptr,false);
    }
    if(!Owner.PortalPaint) return;
    Frame(MarketPortal::Base,MarketPortal::Yaw);
    const V Heart(0,0,2.8);
    TArray<FVector2D> UV;
    for(int I=0;I<64;++I)
    {
        const V A=Dir(I*360./64.),B=Dir((I+1)*360./64.);
        Town.Face(Heart,Heart+A*171,Heart+B*171,C::White);
        UV.Emplace(0,0);
        UV.Emplace(A.Y,A.X);
        UV.Emplace(B.Y,B.X);
    }
    Flush(Owner.ClimateMaterial(Owner.PortalPaint),&UV,false);
}

// A quick crossing still starts the sweep. Leaving drains it backwards.
// No destination or automatic travel is attached to this effect.
void AMarketSquare::UpdatePortal(float Dt)
{
    const auto* PC=GetWorld()->GetFirstPlayerController();
    const APawn* Player=PC ? PC->GetPawn():nullptr;
    if(!Player || Inlays.Num()!=MarketPortal::Sectors) return;
    const bool OnStone=MarketPortal::OnSeal(GetActorTransform().InverseTransformPosition(Player->GetNavAgentLocation()));
    if(!OnStone && SealTime==0) return;
    SealTime=FMath::Clamp(SealTime+Dt*(OnStone?1.f:-1.35f),0.f,1.3f);
    const bool Quiet=PristonEffects::Reduced(GetWorld());
    const C Dormant(3400,6900,7500);
    for(int I=0;I<Inlays.Num();++I)
    {
        const float T=SealTime-.13f*I;
        const float Rise=FMath::SmoothStep(0.f,.21f,T);
        const float Crest=1.f-FMath::SmoothStep(.14f,.37f,T);
        const float Pulse=Quiet?.66f:.86f+.14f*FMath::Cos(WeatherTime*3.6f-I*.7854f);
        const C Colour=FMath::Lerp(C(52000,492000,958000)*Pulse,C(817000,528000,163000)*(Quiet?.58f:1.f),Crest);
        Inlays[I]->SetVectorParameterValue(TEXT("Radiance"),FMath::Lerp(Dormant,Colour,Rise));
    }
}
