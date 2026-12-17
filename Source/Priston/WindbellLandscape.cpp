#include "PristonPerf.h"
#include "MarketBuilder.h"
#include "Windbell.h"
#include "Engine/StaticMesh.h"
#include "WindbellRim.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace MarketArt;
namespace
{
V Ground(double X,double Y) { return V(X,Y,Windbell::Height(X,Y)); }

// Distance to the mown loops, link paths and crossings in survey metres.
double Trail(V P)
{
    const V Here=P/100.+V(270,200,0);
    const FVector2D Q(Here.X,Here.Y);
    double Nearest=1.e9;
    auto Segment=[&](FVector2D A,FVector2D B)
    {
        const FVector2D D=B-A;
        const FVector2D Offset=Q-A-D*FMath::Clamp(((Q-A)|D)/D.SizeSquared(),0.,1.);
        Nearest=FMath::Min(Nearest,Offset.SizeSquared());
    };
    for(const auto& Lap:Windbell::Laps())
        for(int I=0;I<Lap.Points.Num();++I)
            Segment(Lap.Points[I],Lap.Points[(I+1)%Lap.Points.Num()]);
    for(int S:{-1,1}) Segment({510,200},{475,200+35.*S});
    Segment({413,164},{395,200}); Segment({414,235},{395,200});
    Segment({390,118},{355,111}); Segment({383,272},{352,286});
    Segment({316,160},{316,240}); Segment({236,104},{168,104});
    Segment({232,298},{161,301}); Segment({134,156},{134,200});
    Segment({134,200},{148,243}); Segment({41,207},{86,205});
    Segment({74,98},{79,56}); Segment({79,56},{132,57});
    return FMath::Sqrt(Nearest)*100.;
}

double Road(V P)
{
    return FVector::Dist2D(P,V(FMath::Clamp(P.X,-13600.,24600.),0,0));
}

// Only the two metre grid near players contributes collision. Continue its
// outer vertices up the hills with coarser, scenery-only triangles.
double Hillside(double X,double Y,double Margin)
{
    const double Z=Windbell::Height(X,Y);
    if(Margin>=0) return Z;
    const double N=FMath::PerlinNoise2D(FVector2D(X,Y)/3700.);
    return Z-Margin*(.31+.17*N);
}

// The authored meshes contain no collision. Retain the original blockers and walkable surfaces.
template<typename T> T* Scenery(const TCHAR* Name)
{
    const FString Path=FString::Printf(TEXT("/Game/Vale/Scenery/%s.%s"),Name,Name);
    return LoadObject<T>(nullptr,*Path);
}

void Joinery(FMarketBuilder& B,const TCHAR* Name,V P,double Yaw=0)
{
    B.PlaceModel(Scenery<UStaticMesh>(Name),P,Yaw-90,V::OneVector,Scenery<UMaterialInterface>(TEXT("M_Joinery")));
}

bool InYard(V P)
{
    return V::DistSquared2D(P,V(24420,735,0))<540*540 || V::DistSquared2D(P,V(23960,-765,0))<387*387;
}

#include "WindbellDressing.inl"

void Pasture(FMarketBuilder& B)
{
    FFacets Land;
    TArray<bool> Inside;
    TArray<FVector2D> UV,FarUV;
    constexpr int Step=200, FarRows=20;
    constexpr int Width=136+FarRows, Depth=102+FarRows, Rows=2*Depth+1;
    auto Grid=[](int I,int Limit)
    {
        const int Near=FMath::Clamp(I,-Limit,Limit);
        return Near*Step+(I-Near)*800;
    };
    for(int Col=-Width;Col<=Width;++Col)
    for(int Row=-Depth;Row<=Depth;++Row)
    {
        // Warp the inner columns to meet each bank. Only the three decks span the gap.
        const int X=Grid(Col,Width-FarRows), Y=Grid(Row,Depth-FarRows);
        const double Blend=1.-FMath::SmoothStep(800.,5400.,FMath::Abs(X+6000.));
        const double PX=X+Blend*(Windbell::Brook(Y)+6000.);
        const double Margin=Windbell::Rim::Margin(PX,Y);
        const V P(PX,Y,Hillside(PX,Y,Margin));
        const double Bank=FMath::Abs(P.X-Windbell::Brook(Y));
        auto Elevation=[Margin](double A,double B)
        {
            if(Margin>240) return Windbell::Height(A,B);
            return Hillside(A,B,Windbell::Rim::Margin(A,B));
        };
        const V N=V(Elevation(P.X-50,Y)-Elevation(P.X+50,Y),
                    Elevation(P.X,Y-50)-Elevation(P.X,Y+50),100).GetSafeNormal();
        const float Noise=FMath::PerlinNoise2D(FVector2D(P.X,Y)/1520.);
        const float Edge=FMath::PerlinNoise2D(FVector2D(P.X,Y)/425.);
        const float Mix=FMath::Clamp(.48f+Noise*.86f+Edge*.24f,0.f,1.f);
        const float Scar=1.-FMath::SmoothStep(-11800.,-7100.,P.X);
        const float Orchard=FMath::SmoothStep(8400.,14400.,P.X)*(1.-FMath::SmoothStep(-4200.,1700.,P.Y));
        C Base=FMath::Lerp(Dye(0x486237),Dye(0x9ca957),Mix);
        Base=FMath::Lerp(Base,FMath::Lerp(Dye(0x315543),Dye(0x899459),Mix),Scar);
        Base=FMath::Lerp(Base,FMath::Lerp(Dye(0x6a813e),Dye(0xb5b865),Mix),Orchard);
        Base=FMath::Lerp(Dye(0x62623c),Base,FMath::SmoothStep(610.,1320.,Bank+128*Noise));
        const C Woods=FMath::Lerp(Dye(0x254833),Dye(0x648346),.45f+Noise*.57f);
        const int I=Land.Points.Num();
        Land.Vertex(P,N,FMath::Lerp(Woods,Base,FMath::SmoothStep(-300.,760.,Margin)));
        Inside.Add(Margin>=-70);
        // Widen the landing fans where the sloping south link meets the deck.
        const double Bridge=FMath::Min(FMath::Abs(Y+9600.),FMath::Abs(Y-9800.));
        const double Fan=FMath::Max(0.,Bridge-137.)+FMath::Max(0.,Bank-946.)*.31;
        UV.Emplace(FMath::Min3(640.,Trail(P),Fan),Bank);
        if(Col==-Width || Row==-Depth) continue;
        if(X>-6600 && X<=-5400 && Y>-20400 && Y<=20400)
        {
            // Close the non-playable headwaters beyond the original bank barrier.
            if(Margin<-1030. && !Inside[I-1] && !Inside[I-Rows] && !Inside[I-Rows-1])
            {
                const int K=B.Town.Points.Num();
                for(int J:{I-Rows-1,I-1,I,I-Rows})
                {
                    B.Town.Vertex(Land.Points[J],Land.Normals[J],Land.Colors[J]);
                    FarUV.Emplace(640.,0.);
                }
                B.Town.Indices.Append({K,K+2,K+1,K,K+3,K+2});
            }
            continue;
        }
        // The ground underlaps the barrier by a cell so players cannot step through a seam.
        if(Inside[I] || Inside[I-1] || Inside[I-Rows] || Inside[I-Rows-1])
            Land.Indices.Append({I-Rows-1,I,I-1,I-Rows-1,I-Rows,I});
        else
        {
            // Continue the shading across the join without adding navigation on the ridge.
            const int K=B.Town.Points.Num();
            for(int J:{I-Rows-1,I-1,I,I-Rows})
            {
                B.Town.Vertex(Land.Points[J],Land.Normals[J],Land.Colors[J]);
                FarUV.Emplace(640.,0.);
            }
            B.Town.Indices.Append({K,K+2,K+1,K,K+3,K+2});
        }
    }
    auto* Meadow=Scenery<UMaterialInterface>(TEXT("M_Headland"));
    B.Flush(B.Owner.ClimateMaterial(Meadow),&FarUV,false);
    auto* Floor=NewObject<UProceduralMeshComponent>(&B.Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    Floor->SetupAttachment(B.Owner.GetRootComponent());
    Floor->SetMobility(EComponentMobility::Static);
    Floor->SetCollisionProfileName(TEXT("BlockAll"));
    Floor->SetCanEverAffectNavigation(B.bPlay);
    Floor->CreateMeshSection_LinearColor(0,Land.Points,Land.Indices,Land.Normals,UV,Land.Colors,{},B.bPlay,false);
    Floor->SetMaterial(0,B.Owner.ClimateMaterial(Meadow?Meadow:B.Owner.Cobbles.Get()));
    Floor->RegisterComponent();
}
}

void FMarketBuilder::BellPost(V P)
{
    Frame(P);
    Solid(V(0,0,140),V(45,45,280),false);
    if(Windbell::InVale(Owner.GetWorld()))
    {
        Joinery(*this,TEXT("SM_Waybell"),P);
        return;
    }
    Town.Ring(V(0,0,-25),43,34,72,8,Stone);
    Town.Plank(V(0,0,159),V(24,24,240),Oak);
    Town.Plank(V(39,0,263),V(139,22,17),Bronze);
    Town.Beam(V(0,0,182),V(56,0,257),14,Oak);
    Town.Ring(V(77,0,184),32,23,16,20,Gold);
    Town.Ring(V(77,0,200),23,16,32,20,Brass);
    Town.Gem(V(77,0,232),V(16,16,15),Gold,12);
    Town.Gem(V(77,0,181),V(8),Dark,10);
    Town.Ring(V(77,0,245),4,4,12,10,Iron);
    Town.Ring(V(0,0,271),53,9,46,4,Jade);
    Lantern(V(0,0,340),.52,970,85000);
}

void FMarketBuilder::Vale()
{
    PRISTON_PERF_SCOPE(Vale);
    using Windbell::Brook;
    if(bPlay)
    {
        // Keep the map and its Blueprint defaults unchanged. Scope all three
        // overrides to this runtime instance and this footprint.
        if(auto* BrookPaint=Scenery<UMaterialInterface>(TEXT("M_Spate"))) Owner.RiverPaint=BrookPaint;
        for(auto* Weather:{Owner.RainPaint.Get(),Owner.SnowPaint.Get()})
            Owner.ClimateMaterial(Weather)->SetVectorParameterValue(TEXT("Shelter"),C(24420,735,349));
    }
    Skyline(*this);
    Pasture(*this);
    // Follow the same curve with overlapping short blockers, mossy outcrops
    // and uneven ranks of firs. Their random stream is independent of the trails.
    using namespace Windbell::Rim;
    FRandomStream Forest(1846);
    for(int Sector=0;Sector<8;++Sector)
    {
        const int Start=Sector*Sections/8, End=(Sector+1)*Sections/8;
        for(int I=Start;I<End;++I)
        {
            const FVector2D A=Point(I), B=Point(I+1);
            const V D(B-A,0), Mid((A+B)*.5,0);
            Frame(Ground(Mid.X,Mid.Y),D.Rotation().Yaw);
            Solid(V(0,-50,0),V(D.Size()+46,110,7000),false);
            const bool Bank=FMath::Abs(Mid.X-Brook(Mid.Y))<820;
            if(!Bank && Forest.FRand()<.55f) continue;
            const double H=Forest.FRandRange(Bank?247:87,Bank?439:299);
            const double L=Forest.FRandRange(.42,.78)*D.Size();
            Shale(Town,V(0,-163,-36),V(L,240,H),Stone*Forest.FRandRange(.57,.91),41.*I);
            Shale(Town,V(-.42*L,-119,-15),V(.77*L,159,H*.57),Dye(0x73746a),17.*I);
            if(I%3) Shale(Town,V(.32*L,-114,H*.42),V(.57*L,131,H*.32),Dye(0x4e5e38),I*13.);
            if(Bank)
            {
                // Completely overlap the bank walls with a dark, recessive apron.
                Shale(Town,V(0,-423,35),V(D.Size(),476,H*1.18),Dye(0x646558),36.*I);
                Shale(Town,V(-.23*L,-293,H*.56),V(.87*L,211,H*.83),Stone*.77f,23.*I);
                for(int J=0;J<6;++J)
                    Shale(Town,V(Forest.FRandRange(-L,L),24,-77),V(91,103,107),Stone*.83f,J*27.);
            }
        }
        Flush();
        TArray<FVector2D> FirUV;
        FFacets Backdrop;
        for(int I=Start;I<End;++I)
        for(int K=0;K<14;++K)
        {
            const FVector2D Root=Point(I+Forest.FRand());
            const double Offset=Forest.FRandRange(125,6400)+
                (K%4==0 ? Forest.FRandRange(2300,7200) : 0);
            const FVector2D Base=Root+Root.GetSafeNormal()*Offset;
            const double Clearance=Margin(Base.X,Base.Y);
            const float Grove=FMath::PerlinNoise2D(Base/1820.);
            const double Z=Hillside(Base.X,Base.Y,Clearance);
            const float H=Forest.FRandRange(527,1630)*(1.f+Grove*.54f);
            // Submerge the root by the local grid error. Open views in bands, especially above the road.
            if(Grove<-.23 || (Offset<1450 && K%3) || (Base.X>24100 && FMath::Abs(Base.Y)<1700 && K%4)) continue;
            const V P(Base,Z-171);
            if(K%5==0 && Offset<4250)
            {
                const double Foot=Forest.FRandRange(141,427);
                Shale(Backdrop,P-V(0,0,124),V(Foot*1.4,Foot*1.23,Foot*1.27),Dye(0x62665c),I*49.+K);
                // Opaque rock islands are batched separately from cutout crowns.
            }
            const V Top=P+V(Forest.FRandRange(-35,35),0,H);
            const double U=K%2?10.:10.5;
            const C Pine=FMath::Lerp(Dye(0x123931),Dye(0x597965),Forest.FRand());
            const double Breadth=H*Forest.FRandRange(.172,.293);
            for(int J=0;J<3;++J)
            {
                const V Axis=V::ForwardVector.RotateAngleAxis(60.*J+I,V::UpVector);
                const V Side=Axis*Breadth;
                Town.RoundQuad(P-Side,P+Side,Top+Side,Top-Side,Pine,
                    (V::UpVector-Axis*.72).GetSafeNormal(),(V::UpVector+Axis*.72).GetSafeNormal());
                FirUV.Append({FVector2D(U+.001,.998),FVector2D(U+.499,.998),
                    FVector2D(U+.499,.002),FVector2D(U+.001,.002)});
            }
        }
        Flush(Owner.ClimateMaterial(Owner.LeafPaint),&FirUV,false);
        Swap(Town,Backdrop);
        Flush(nullptr,nullptr,false);
    }
    FRandomStream R(1846), BankRng(89571);
    Current(Waterways);
    for(int Y=-20400;Y<20400;Y+=200)
    {
        const V A(Brook(Y),Y,-96), B(Brook(Y+200),Y+200,-96);
        for(int S:{-1,1})
        {
            const V Edge(S*600,0,96);
            V P=A+Edge,Q=B+Edge;
            P.Z=Hillside(P.X,P.Y,Margin(P.X,P.Y));
            Q.Z=Hillside(Q.X,Q.Y,Margin(Q.X,Q.Y));
            Frame();
            if(S==1) Town.Quad(P,Q,V(Q.X,Q.Y,-151),V(P.X,P.Y,-151),Stone);
            else Town.Quad(Q,P,V(P.X,P.Y,-151),V(Q.X,Q.Y,-151),Stone);
            if(Margin(P.X,P.Y)<-350) continue;
            if(FMath::Abs(Y+100)<400 || FMath::Abs(Y+9700)<410 || FMath::Abs(Y-9700)<410) continue;
            const V D=Q-P;
            Frame((P+Q)*.5,D.Rotation().Yaw);
            Solid(V(0,-S*12,114),V(D.Size()+14,42,280),false);
            Frame();
            Shelves(*this,P,Q,S,BankRng);
            // The original stream also locates the solid tree trunks. Consume the
            // same stone and rush samples, shaping only the visual clusters.
            R.FRand(); R.FRand();
            const double Growth=Bar(P.Y,S);
            for(int T=0;T<5;++T)
            {
                const double X=-S*(54+89*FMath::Abs(Growth));
                const V RushRoot=P+V(X,R.FRandRange(0,165),-93-P.Z);
                Tuft(RushRoot,Growth<-.24?.18:(P.Y>2200?3.8:2.3)+Growth,R,true);
            }
            if(Y%2400==0) { Flush(); FlushMeadow(); }
        }
    }
    Flush(); FlushMeadow();
    for(int Y:{-9600,0,9800})
    {
        const double W=Y?240:348;
        const V Centre(Brook(Y),Y,0);
        Frame(Centre);
        Solid(V(0,0,-11),V(1440,W*2,38),false,true);
        Joinery(*this,Y==0?TEXT("SM_Cartspan"):Y<0?TEXT("SM_Hazelspan"):TEXT("SM_Rushspan"),Centre);
        for(int I=0;I<45;++I) R.FRand();
        for(int S:{-1,1}) Solid(V(0,S*W,49),V(1410,19,97),false);
        BellPost(Centre+V(795,W+95,0));
        BellPost(Centre-V(795,W+95,0));
        Flush();
    }
    auto InClearing=[](V P)
    {
        for(const auto& Site:Windbell::Clearings)
            if(V::Dist2D(P,Site.Centre())<945) return true;
        return false;
    };
    // Short, irregular drifts of flowers and grass, divided into cullable plots.
    for(int I=-27500;I<27500;I+=2500)
    for(int J=-20000;J<20000;J+=2500)
    {
        for(int K=0;K<36;++K)
        {
            const V Root(I+R.FRandRange(0,2500),J+R.FRandRange(0,2500),0);
            if(Margin(Root.X,Root.Y)<270 || FMath::Abs(Root.X-Brook(Root.Y))<950 || Road(Root)<570 || Trail(Root)<235) continue;
            // Keep the layout stream unchanged when shortening grass at a den.
            const float Short=InYard(Root)?.03f:InClearing(Root)?.26f:1.f;
            for(int L=0;L<8;++L)
                Tuft(Ground(Root.X+R.FRandRange(-182,182),Root.Y+R.FRandRange(-155,155)),Short*R.FRandRange(.74,1.49),R);
        }
        FlushMeadow();
    }
    // Patches of white clover, cornflowers and buttercups flank the trails.
    FRandomStream Flowers(240);
    for(const auto& Site:Windbell::Sites())
    {
        if(Site.Pack!=INDEX_NONE) continue;
        Frame();
        Sward.Frame=FTransform::Identity;
        for(int K=0;K<8;++K)
        {
            const V Centre=Site.P+V::ForwardVector.RotateAngleAxis(Flowers.FRandRange(0,360),V::UpVector)*Flowers.FRandRange(324,1110);
            if(Margin(Centre.X,Centre.Y)<270 || FMath::Abs(Centre.X-Brook(Centre.Y))<970 || Road(Centre)<655 || InClearing(Centre)) continue;
            const C Petal=K%3==0?Dye(0x7566de):K%3==1?Linen:Dye(0xffbd2f);
            for(int T=0;T<50;++T)
            {
                V P=Ground(Centre.X+Flowers.FRandRange(-219,219),Centre.Y+Flowers.FRandRange(-125,125));
                if(V::Dist2D(P,Site.P)<225) continue;
                Tuft(P,Flowers.FRandRange(.75f,1.33f),Flowers);
                const V Bud=P+V(4,3,Flowers.FRandRange(26,53));
                Sward.Beam(P,Bud,1.3,Moss);
                while(BladeUV.Num()<Sward.Points.Num()) BladeUV.Emplace(4,1);
                for(int J=0;J<5;++J)
                {
                    const V Axis=V::ForwardVector.RotateAngleAxis(72*J,V::UpVector);
                    const V Tip=Bud+Axis*7+V(0,0,2), Wing=(Axis^V::UpVector)*3.4;
                    Sward.Face(Bud,Tip+Wing,Tip-Wing,Petal);
                }
                while(BladeUV.Num()<Sward.Points.Num()) BladeUV.Emplace(6,0);
            }
        }
        FlushMeadow();
    }
    // Full crown trees, undergrowth and fallen stones gather off the hunting trails.
    for(int I=0;I<812;++I)
    {
        V P=Ground(R.FRandRange(-26700,26700),R.FRandRange(-19800,19800));
        if(Margin(P.X,P.Y)<300 || Road(P)<740 || Trail(P)<470 || FMath::Abs(P.X-Brook(P.Y))<980 ||
            Windbell::Sites().ContainsByPredicate([&](const Windbell::FSite& Site){return V::Dist2D(P,Site.P)<570;})) continue;
        // Keep a clear chase radius and a buffer for the return to the den.
        bool InRun=false;
        for(const auto& Site:Windbell::Clearings) InRun|=V::Dist2D(P,Site.Centre())<2130;
        for(const auto& Camp:Windbell::Camps) InRun|=V::Dist2D(P,V(Camp,0))<480;
        if(InRun) continue;
        if(I%2==0)
        {
            const auto Type=P.X<-8900?ETree::Pine:P.X>10400 && P.Y<0?ETree::Orchard:I%6?ETree::Linden:ETree::Poplar;
            const float Size=R.FRandRange(1.14,1.92);
            // Leave room behind a solo fight for the orbit camera and a ranged
            // approach. Keep the trunk footprint and the rest of the planting.
            const bool NearDen=Windbell::Sites().ContainsByPredicate([&](const Windbell::FSite& Site)
            {
                if(Site.Plant() || Site.Pack!=INDEX_NONE) return false;
                const double Radius=Site.Kind==Windbell::Rare ? 1740. : Site.Species().Caster ? 1470. : 1280.;
                return V::DistSquared2D(P,Site.P)<Radius*Radius;
            });
            if(InYard(P))
            {
                // Replace the intrusive trunk with a low grouping on the same footprint.
                Frame(P-V(0,0,31));
                Solid(V(0,0,125),V(78,78,300),false);
                Town.Ring(V(0,0,19),52,45,74,12,Oak);
                Town.Ring(V(0,0,92),46,43,6,13,Sand);
                for(int Z:{48,76}) Town.Ring(V(0,0,Z),50,50,5,12,Iron);
            }
            else if(NearDen)
            {
                Frame(P);
                Solid(V(0,0,35),V(78,78,130),false);
                Town.Gem(V(0,0,30),V(64,56,49*Size),Stone*.78f,9);
                Town.Crown(V(-11,4,38*Size),V(51,46,23),Moss*.82f);
            }
            else if(Type==ETree::Orchard) PearTree(*this,P-V(0,0,31),Size,true);
            else Tree(P-V(0,0,31),Size,Type);
        }
        Frame(P);
        for(int K=0;K<8;++K)
        {
            const V Offset(R.FRandRange(-207,207),R.FRandRange(-153,153),R.FRandRange(8,45));
            const C Tint=FMath::Lerp(Dye(0x24582e),Dye(0x75a445),R.FRand());
            const double Radius=R.FRandRange(.45,1.42);
            if(!InYard(P) && K%2)
            {
                Shale(Town,Offset*.87-V(0,0,18),V(74,66,45)*Radius,Stone*.67f,Offset.X);
                Town.Crown(Offset*.87+V(0,0,6),V(67,62,25)*Radius,Tint*.71f);
            }
            if(I%3==0)
            {
                const C TintStone=Stone*R.FRandRange(.61,.92);
                if(!InYard(P)) Town.Gem(Offset+V(112,96,-32),V(74,69,42),TintStone);
            }
        }
        Flush();
    }
    // Split rails frame the first two trails without blocking a turn towards town.
    for(int S:{-1,1})
    {
        for(int I=0;I<10;++I)
        {
            const V A=Ground(19600+I*260,S*540), B=Ground(A.X+260,S*540);
            Frame();
            const auto Stile=[&](V Root,int J)
            {
                const double Height=117+(J*13+S*3)%11;
                Town.Ring(Root-V(0,0,15),16,12,Height+15,7,J%3?Bronze:Oak);
                Town.Ring(Root+V(0,0,Height),12,3,9,7,Sand*.84f);
                if(J==0 || J==10)
                {
                    Town.Ring(Root+V(0,0,Height-8),15,15,10,7,Jade);
                    Town.Ring(Root+V(0,0,Height),20,4,17,7,Jade*1.25f);
                }
                for(int Z:{49,92})
                {
                    Town.Beam(Root+V(0,-18,Z),Root+V(0,18,Z),3,Sand);
                    Town.Ring(Root+V(0,0,Z-13),16,16,4,7,Iron);
                }
            };
            Stile(A,I);
            if(I==9) Stile(B,I+1);
            for(int Z:{49,92})
            {
                const double J=I%2?6.:-6.;
                Town.Rafter(A+V(-6,J,Z),B+V(6,J,Z+3),13,Dye(0x88482d));
                Town.Rafter(A+V(-6,J,Z+6),B+V(6,J,Z+9),4,Dye(0xbf8349));
            }
            if((I+S)%4==0) Town.Rafter(A+V(2,S*10,18),B+V(0,S*10,91),10,Bronze);
            Solid((A+B)*.5+V(0,0,41),V(260,19,105),false);
            for(int K=0;K<12;++K) Tuft(Ground(A.X+R.FRandRange(0,260),A.Y+R.FRandRange(-157,157)),1.2,R);
        }
        for(int I=0;I<11;++I)
        {
            V P=Ground(20100-I*3100,S*(880+R.FRandRange(0,180)));
            if(FMath::Abs(P.X-Brook(P.Y))>1400)
            {
                const double Size=R.FRandRange(1.28,1.64);
                if(I%3) PearTree(*this,P-V(0,0,30),Size*(I%4==1?.67:1.),true);
                else Tree(P-V(0,0,30),Size,ETree::Linden);
            }
        }
        FlushMeadow();
    }
    // Marks at the clearings read as a change of habitat, even without floating names.
    FRandomStream Den(7041);
    for(const auto& Site:Windbell::Clearings)
    {
        const V Centre=Site.Centre();
        for(int J=0;J<11;++J)
        {
            const V Base=Centre+V(Den.FRandRange(1040,1220),0,0).RotateAngleAxis(32.73*J,V::UpVector);
            Frame(Ground(Base.X,Base.Y));
            for(int I=0;I<19;++I)
            {
                V P(Den.FRandRange(-135,135),Den.FRandRange(-125,125),-6);
                const double Length=Den.FRandRange(23,73);
                const V D=V(Length*.76,0,Length).RotateAngleAxis(I*137.5,V::UpVector);
                const V Side=(D^V::UpVector)*.21;
                const C Tint=FMath::Lerp(Dye(0x284524),Dye(0x8da936),Den.FRand());
                Town.Quad(P,P+D*.51+Side,P+D,P+D*.51-Side,Tint);
                Town.Quad(P,P+D*.51-Side,P+D,P+D*.51+Side,Tint);
            }
            for(int I=0;I<5;++I)
            {
                V P(Den.FRandRange(-95,95),Den.FRandRange(-60,60),-7);
                const double Size=Den.FRandRange(.53,1.2);
                Town.Ring(P,6*Size,4*Size,31*Size,7,Linen);
                Town.Gem(P+V(0,0,31*Size),V(16,16,10)*Size,Dye(I%2?0xd6682a:0xb53e19),9);
            }
        }
        for(int J=-2;J<=2;++J)
        {
            const V Base=Centre+V(-2200-Den.FRandRange(0,192),0,0).RotateAngleAxis(J*10.,V::UpVector);
            Frame(Ground(Base.X,Base.Y));
            const double H=J==0?335.:Den.FRandRange(125,302);
            Town.Crown(V::ZeroVector,V(257,282,H),Stone*Den.FRandRange(.54,.87));
            if(!J)
            {
                Town.Gem(V(239,0,24),V(34,72,62),Dye(0x271e14),12);
                for(int L=0;L<7;++L)
                    Town.Gem(V(255,85*FMath::Cos(L*.524),19+79*FMath::Sin(L*.524)),V(31,26,26),Stone*.66f,7);
            }
            Solid(V(0,0,87),V(316,300,213),false);
            for(int K=0;K<5;++K)
                Town.Crown(V(95,Den.FRandRange(-140,140),H*.73),V(139,147,H*.32),Moss*Den.FRandRange(.66,1.27));
        }
        Flush();
    }
    Verge(*this);
    Habitats(*this);
    // The only three local light sources.
    for(int I=0;I<UE_ARRAY_COUNT(Windbell::Camps);++I)
    {
        const auto& Fire=Windbell::Camps[I];
        Hearth(*this,Ground(Fire.X,Fire.Y),I);
    }
    BellPost(Ground(23520,-465));
    const V Wagon=Ground(23960,-765);
    Joinery(*this,TEXT("SM_Haycart"),Wagon,-25);
    Frame(Wagon,-25);
    Solid(V(0,0,66),V(221,173,132),false);
    const V Refuge=Ground(24420,735);
    Joinery(*this,TEXT("SM_Refuge"),Refuge);
    Frame(Refuge);
    for(int S:{-1,1})
    for(int T:{-1,1}) Solid(V(S*270,T*216,167),V(25,25,335),false);
    Flush();
    const V Fork=Ground(-13600,490);
    Joinery(*this,TEXT("SM_PaleFork"),Fork,-65);
    Frame(Fork);
    Solid(V(0,0,190),V(90,90,400),false);
    const V Fallen=Ground(-20100,-14800);
    Joinery(*this,TEXT("SM_GreatBell"),Fallen);
    Frame(Fallen);
    Town.Frame.SetRotation(FRotator(0,32,17).Quaternion());
    Solid(V(0,0,105),V(385,385,490),false);
    Flush();
}

bool Windbell::OnTrack(FVector P)
{
    return Road(P)<358. || Trail(P)<146.;
}
