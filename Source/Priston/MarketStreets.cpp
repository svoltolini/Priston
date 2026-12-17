#include "PristonPerf.h"
#include "MarketBuilder.h"
#include "MarketPlaces.h"
#include "MarketRoutes.h"
#include "Apothecary.h"
#include "TradeArt.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace MarketArt;

// One stone cutter for the entire town. The same section spans the old
// boundary across Y. Split into small patches to cull off-camera streets.
void FMarketBuilder::Cobblestones(int Left, int Right, int Inland, int Shore, bool Bridge)
{
    PRISTON_PERF_SCOPE(Cobblestones);
    Frame();
    auto* Pavers=Owner.ClimateMaterial(Owner.Cobbles);
    FRandomStream Field(Owner.Seed+Left*7+Inland*31);
    const int Rows=FMath::RoundToInt((Right-Left)/34.);
    const double Pitch=double(Right-Left)/Rows;
    constexpr int PatchRows=48;
    for(int First=0; First<Rows; First+=PatchRows)
    {
        TArray<FFacets> Patches;
        Patches.SetNum(FMath::DivideAndRoundUp(Shore-Inland,1800));
        for(int Row=First;Row<FMath::Min(First+PatchRows,Rows);++Row)
        {
            const double X=Left+Pitch*(Row+.5);
            FRandomStream Cut(Owner.Seed+int(X*17)+Inland);
            for(double Start=Inland;Start<Shore-.01;)
            {
                const double Remaining=Shore-Start;
                const double Len=Remaining<72 ? Remaining : FMath::Min(Remaining-32.,double(Cut.FRandRange(32,59)));
                const double Y=Start+Len*.5;
                Start+=Len;
                FFacets& Stones=Patches[int((Y-Inland)/1800.)];
                const V P(X,Y,-.64);
                const double Distance=MarketRoutes::Verge(X,Y);
                const double R=P.Size2D();
                const float Wear=FMath::PerlinNoise2D(FVector2D(X,Y)*.0031);
                C Tint=Distance<0 ? Dye(0xb8a992) : Distance<39 ? Dye(0x5e5854) :
                    Distance<81 ? Dye(0xb4a38a) : Dye(0x887e71);
                if (R<514) Tint=Dye(0xb8a58b);
                else if (R<565) Tint=Dye(0x655043);
                if (Distance>80 && Wear>.26f) Tint=FMath::Lerp(Tint,Dye(0x646137),Wear);
                // Fade to planted verges only in deep, outlying yards.
                // There is no town boundary switch in the surface shader.
                const double Outskirts=FMath::Max(FMath::Abs(X),FMath::Abs(Y));
                const float Lawn=Bridge ? 0.f : FMath::SmoothStep(5250.,7300.,Outskirts)*
                    FMath::SmoothStep(385.,560.,Distance+Wear*91.)*FMath::SmoothStep(385.,635.,Shore-Y);
                if(Lawn>.21f && Field.FRand()<(1.08f+.31f*Wear)*Lawn)
                {
                    const float H=Field.FRandRange(.65f,1.44f)+Wear*.61;
                    Tuft(P,H,Field);
                    if(Wear>-.19f) Tuft(P+V(14,-12,0),H*.84,Field);
                }
                if(Lawn>0)
                {
                    const C Grass=FMath::Lerp(Dye(0x415833),Dye(0x859656),.51f+Wear*.7f);
                    Tint=FMath::Lerp(Tint,Grass,Lawn);
                    if (Lawn>.85f)
                    {
                        // Flush turf between the buildings, without joints.
                        const V A(Pitch*.5,0,0),B(0,Len*.5,0);
                        Stones.Quad(P-A-B,P+A-B,P+A+B,P-A+B,Grass);
                        continue;
                    }
                }
                Tint*=Cut.FRandRange(.73f,1.12f)*(1.f+Wear*.22f);
                const double A=Pitch*.5-.6, B=Len*.5-.64, D=Cut.FRandRange(2.6,7.8);
                const V Edge[]={V(A,-B+D,0),V(A,B-D,0),V(A-D,B,0),V(-A+D,B,0),
                    V(-A,B-D,0),V(-A,-B+D,0),V(-A+D,-B,0),V(A-D,-B,0)};
                const int32 Base=Stones.Points.Num();
                Stones.Vertex(P+V(0,0,Cut.FRandRange(.24f,.66f)),V::UpVector,Tint*1.12f);
                for(int I=0;I<8;++I)
                {
                    const V Chip(Cut.FRandRange(-.55,.55),Cut.FRandRange(-.56,.56),-.47);
                    Stones.Vertex(P+Edge[I]+Chip,(V::UpVector+Edge[I]*.0062).GetSafeNormal(),Tint*(I<4?.79f:.75f));
                    Stones.Indices.Append({Base,Base+1+(I+1)%8,Base+1+I});
                }
            }
        }
        FlushMeadow();
        for(FFacets& Patch : Patches)
        {
            if(Bridge && Inland<MarketRoutes::MillBridge && Shore>MarketRoutes::MillBridge)
            {
                for(int I=0;I<Patch.Points.Num();++I)
                {
                    V& Q=Patch.Points[I];
                    Q.Z+=MarketRoutes::Crown(Q.X);
                    Patch.Normals[I]=(Patch.Normals[I]+V(184.*(Q.X-2450.)/160000.,0,0)).GetSafeNormal();
                }
            }
            Town=MoveTemp(Patch);
            // These flush stones receive building shadows but have less
            // than a centimetre of relief. Keep them out of the shadow pass.
            Flush(Pavers,nullptr,false);
        }
    }
}

void FMarketBuilder::Paving()
{
    PaveBanks();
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
        Town.Gem(Sprig,V(18,16,12),I%2 ? Leaf:Moss,10);
        Town.Gem(Sprig+V(-6,0,Dice.FRandRange(8,19)),V(7,8,7),I%3 ? Bloom:Gold,8);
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

// A wind-sculpted bank at the foot of a tree or street post. Build once,
// then raise the whole non-colliding section as the fresh snow accumulates.
void FMarketBuilder::Drift(V P, double Radius)
{
    if (!bPlay) return;
    // Skip posts on bridge parapets and the lip of the open channel.
    if (P.X>1850 && P.X<3050) return;
    const int Sides=16;
    const double Phase=P.X*.018+P.Y*.009;
    const double Height=Radius*(.18+.035*FMath::Sin(Phase));
    const C Powder(.87f,.92f,.99f);
    const int Centre=Drifts.Points.Num();
    Drifts.Vertex(P+V(0,0,Height),V::UpVector,Powder);
    for(int Ring=1;Ring<=5;++Ring)
    {
        const double R=Ring/5.;
        const double Falloff=1.-R*R;
        const int Row=Drifts.Points.Num();
        for(int I=0;I<Sides;++I)
        {
            const double A=2.*UE_DOUBLE_PI*I/Sides;
            const V Out(FMath::Cos(A),FMath::Sin(A),0);
            const double Reach=Radius*(1.+.22*Out.X+.11*FMath::Sin(3*A+Phase)+.07*FMath::Sin(5*A-Phase));
            const V N=(V::UpVector+Out*(4.*Height*R*Falloff/Reach)).GetSafeNormal();
            Drifts.Vertex(P+Out*(Reach*R)+V(0,0,Height*Falloff*Falloff),N,Powder*(1.f-.12f*R));
            const int J=Row+I, K=Row+(I+1)%Sides;
            if(Ring==1) Drifts.Indices.Append({Centre,K,J});
            else Drifts.Indices.Append({J-Sides,K,J,J-Sides,K-Sides,K});
        }
    }
}

void FMarketBuilder::Tree(V P, float Size, ETree Kind)
{
    // Planting uses its own seed. A new sapling must not reshuffle the
    // houses, awnings or window lights elsewhere in the town.
    FRandomStream Habit(Owner.Seed+FMath::RoundToInt(3*P.X-31*P.Y));
    if(Kind==ETree::Mixed)
    {
        const float Pick=Habit.FRand();
        Kind=Pick<.26f ? ETree::Pine : Pick<.48f ? ETree::Poplar :
            Pick<.67f ? ETree::Linden : ETree::Orchard;
    }
    const bool Broad=Kind==ETree::Linden, Tall=Kind==ETree::Poplar;
    Size*=Habit.FRandRange(.92f,1.08f);
    Drift(P,194.);
    Frame(P);
    Solid(V(0,0,125),Owner.IsVale()?V(78,78,300):V(144,144,250),false);
    if(!Owner.IsVale())
    {
        Town.Ring(V(0,0,0),105,100,20,16,Stone);
        Town.Ring(V(0,0,19),91,90,7,16,Moss);
    }
    FRandomStream Growth(Owner.Seed+int(P.X*13+P.Y*7));
    for(int J=0;!Owner.IsVale() && J<16;++J)
    {
        const V D=V::ForwardVector.RotateAngleAxis(22.5*J,V::UpVector);
        Town.Box(D*95+V(0,0,23),V(24,36,17),Stone*Growth.FRandRange(.79f,1.15f),FRotator(0,J*22.5,0));
        const double Rise=13+6*FMath::Sin(J*2.4+P.X*.01);
        Town.Crown(D*64+V(0,0,34),V(25,25,Rise),J%2 ? Leaf:Moss);
        if(J%3) Town.Gem(D*69+V(0,0,33+Rise),V(7,7,5),J%2?Linen:Gold,5);
        else Town.Gem(D*51+V(0,0,31+Rise),V(9,7,6),Poppy,6);
    }
    // Taper each section into its successor. Extend the ends just enough to
    // conceal the joint where a branch changes direction.
    const C Bark=Dye(Tall?0x766959:Broad?0x48382c:0x554133);
    auto Limb=[&](V A,V B,double R,double Tip,int Sides)
    {
        const V Axis=(B-A).GetSafeNormal();
        V U,W;
        Axis.FindBestAxisVectors(U,W);
        if (((U^W)|Axis)<0) W=-W;
        auto Radial=[&](int J) {const double T=2*UE_DOUBLE_PI*J/Sides;
            return U*FMath::Cos(T)+W*FMath::Sin(T);};
        for(int J=0;J<Sides;++J)
        {
            const V E=Radial(J),F=Radial(J+1);
            Town.RoundQuad(A-Axis*R*.33+E*R,A-Axis*R*.33+F*R,B+F*Tip,B+E*Tip,
                Bark*Growth.FRandRange(.91f,1.09f),E,F);
        }
    };
    const V Foot(0,0,26);
    if(Kind==ETree::Pine)
    {
        // Evergreen boughs are overlapping, forked sprays. Use the town
        // surface for snow on the upper needles and no autumn leaf drop.
        const V Peak(Habit.FRandRange(-33,33),Habit.FRandRange(-25,25),Size*Habit.FRandRange(645,817));
        const C Needles=FMath::Lerp(Dye(0x184537),Dye(0x325e51),Habit.FRand());
        Limb(Foot,Peak,23*Size,3,14);
        FFacets Sprays;
        Sprays.Frame=Town.Frame;
        TArray<FVector2D> NeedleUV;
        if(!Owner.Needles)
        {
            Owner.Needles=UMaterialInstanceDynamic::Create(Owner.LeafPaint,&Owner);
            Owner.Needles->SetVectorParameterValue(TEXT("Season"),C::Black);
        }
        for(int Layer=0;Layer<14;++Layer)
        {
            const double T=Layer/14.;
            const int Count=10-Layer/3;
            const V Stem=FMath::Lerp(Foot,Peak,.28+.70*T);
            const double Reach=(24+143*FMath::Pow(1.-T,.83))*Size;
            for(int I=0;I<Count;++I)
            {
                const V Along=V::ForwardVector.RotateAngleAxis(360.*I/Count+Layer*137.51+Habit.FRandRange(-11,11),V::UpVector);
                const V Across=V::UpVector^Along;
                const V End=Stem+Along*Reach*Habit.FRandRange(.74,1.18)+V(0,0,Reach*(T*.74-Habit.FRandRange(.12,.42)));
                Limb(Stem,End,5*Size,1,5);
                for(int J=0;J<6;++J)
                {
                    const double U=J/6.;
                    const V Base=FMath::Lerp(Stem,End,U);
                    const double Width=(1.-U*.6)*(.21*Reach+16*Size);
                    for(int S:{-1,1})
                    {
                        const V Spur=Base+Across*(Width*S*.68)+Along*(Width*.55)+V(0,0,-Width*.49);
                        const V Tip=Base+Along*(Width*Habit.FRandRange(.68,1.23))+V(0,0,Width*(-.21+T*.94));
                        const V N=(V::UpVector+Along*.43+Across*S*.45).GetSafeNormal();
                        const C Tint=Needles*Habit.FRandRange(.72f,1.38f)*float(.68+.46*U+.34*T);
                        const int K=Town.Points.Num();
                        Town.Vertex(Base,N,Tint*.49f);
                        Town.Vertex(FMath::Lerp(Base,Spur,.37)+V(0,0,Width*.63),N,Tint);
                        Town.Vertex(Spur,N,Tint*.91f);
                        Town.Vertex(Tip,N,Tint*1.36f);
                        for(int Branch=0;Branch<2;++Branch)
                        {
                            const V Start=FMath::Lerp(Base,Branch?Tip:Spur,.45);
                            const V Axis=(Along+Across*(S*Habit.FRandRange(.14,.93))+
                                V(0,0,Habit.FRandRange(-.74,.32)+T*.86)).GetSafeNormal();
                            const double Length=(.36*Width+36*Size)*Habit.FRandRange(.62,1.38);
                            const V Fan=(Axis^V::UpVector).GetSafeNormal().RotateAngleAxis(
                                Habit.FRandRange(-68,68),Axis)*Length*.32;
                            const V EndSpray=Start+Axis*Length;
                            const int At=Sprays.Points.Num();
                            const C Green=Tint*2.6f;
                            Sprays.Vertex(Start-Fan,N,Green*.6f);
                            Sprays.Vertex(Start+Fan,N,Green*.6f);
                            Sprays.Vertex(EndSpray+Fan,N,Green*1.3f);
                            Sprays.Vertex(EndSpray-Fan,N,Green*1.3f);
                            Sprays.Indices.Append({At,At+1,At+2,At,At+2,At+3});
                            NeedleUV.Append({FVector2D(0,1),FVector2D(1,1),FVector2D(1,0),FVector2D(0,0)});
                        }
                        Town.Indices.Append({K,K+1,K+2,K+1,K+3,K+2,K,K+2,K+1,K+1,K+2,K+3});
                    }
                }
            }
        }
        Flush();
        Town=MoveTemp(Sprays);
        Flush(Owner.Needles,&NeedleUV,true,7200);
        return;
    }
    const V Lean(Growth.FRandRange(-17,17),Growth.FRandRange(-19,19),(Broad?192:122)*Size);
    const V Fork=Lean+V(13,-12,87*Size);
    const V Leader=Fork+V(-18,17,(Tall?427:146)*Size);
    const V Crown=Leader+V(21,6,98*Size);
    for(int K=0;K<7;++K)
    {
        const V Footing=V::ForwardVector.RotateAngleAxis(K*51.43,V::UpVector);
        Limb(Foot+Footing*61-V(0,0,6),Foot+Footing*12+V(0,0,46),11,17,6);
    }
    Limb(Foot,Lean,Broad?51:33,Broad?38:22,16);
    Limb(Lean,Fork,Broad?39:23,Broad?28:18,14);
    Limb(Fork,Leader,19,13,8);
    Limb(Leader,Crown,13,4,7);
    FFacets Leaves;
    Leaves.Frame=Town.Frame;
    TArray<FVector2D> UV;
    const float Season=Growth.FRand();
    const C TipColor=Dye(Broad?0x719148:Tall?0x93af77:Season>.84f ? 0x83b867 : Season>.44f ? 0x9eaf62:0x81aa66);
    const C Interior=Dye(Season>.84f ? 0x305e44:0x456339);
    // Pink cherries, white pears and a few non-flowering shade trees.
    FRandomStream Orchard(Owner.Seed+int(P.X*19-P.Y*31));
    const int Species=Broad || Tall ? 4:Orchard.RandRange(0,3);
    const C Blossom=!Owner.IsVale() && ((int(FMath::Abs(P.X+P.Y))/311)%3==1) && Species<4
        ? Dye(0xffbaa5) : Dye(Species==0 ? 0xfff7df : Species<3 ? 0xff99b2 : 0xffd2db);
    const double Spread=Species==0 ? .80 : Species==4 ? .97 : 1.16;
    const int Count=Broad?28:Tall?21:15;
    for(int I=0; I<Count; ++I)
    {
        const double T=I/double(Count-1);
        const V D=V::ForwardVector.RotateAngleAxis(I*137.51+Season*360,V::UpVector);
        const V Root=T<.67 ? FMath::Lerp(Lean,Fork,.36+.64*T/.67) :
            FMath::Lerp(Fork,Leader,(T-.67)/.33);
        const double Width=Broad?1.87:Tall?.34:1.;
        const V Elbow=Root+(D*Growth.FRandRange(45,90)*Width+V(0,0,Tall?130:82))*Size;
        const V Tip=Elbow+(D*((1-T)*127*Spread*Width)+V(0,0,Growth.FRandRange(44,106)))*Size;
        Limb(Root,Elbow,12*Size,8*Size,7);
        Limb(Elbow,Tip,8*Size,4*Size,6);
        for(int J=0;J<8;++J)
        {
            const V Reach=V::ForwardVector.RotateAngleAxis(J*137.51+I*38,V::UpVector);
            const V Start=FMath::Lerp(Elbow,Tip,Growth.FRandRange(.22,1.));
            const V Twig=Start+(Reach*Growth.FRandRange(31,83)*(Tall?.52:1.)+V(0,0,Growth.FRandRange(-14,94)))*Size;
            Limb(Start,Twig,4.7*Size,1.2*Size,4);
            for(int K=0;K<5;++K)
            {
                const V Out=Reach.RotateAngleAxis(72.*K,V::UpVector);
                const V Shoot=(Out+V(0,0,Growth.FRandRange(Tall?.42:-.82,1.28))).GetSafeNormal();
                const double Span=Growth.FRandRange(72,127)*Size*(Tall?.78:1.);
                const V Side=(Shoot^V::UpVector).GetSafeNormal().RotateAngleAxis(
                    Growth.FRandRange(-72,72),Shoot)*Span*.46;
                const V Base=Twig-Shoot*(Span*.24);
                const V End=Base+Shoot*Span;
                const V N=(Out*.61+V(0,0,.81)).GetSafeNormal();
                const C Tint=FMath::Lerp(Interior,TipColor,Growth.FRandRange(.12f,.89f));
                const int Index=Leaves.Points.Num();
                Leaves.Vertex(Base-Side,N,Tint*.68f);
                Leaves.Vertex(Base+Side,N,Tint*.68f);
                Leaves.Vertex(End+Side,N,Tint*1.32f);
                Leaves.Vertex(End-Side,N,Tint*1.32f);
                Leaves.Indices.Append({Index,Index+1,Index+2,Index,Index+2,Index+3});
                UV.Append({FVector2D(0,1),FVector2D(1,1),FVector2D(1,0),FVector2D(0,0)});
                if(Species==4 || Orchard.FRand()>.78f) continue;
                // Sit the flower sprays in the foliage, slightly above each
                // terminal twig, and rotate clusters independently of the leaves.
                const V Fan=Side.RotateAngleAxis(Orchard.FRandRange(-29,29),Shoot)*Orchard.FRandRange(.59,.84);
                const V Stem=End-Shoot*(Span*Orchard.FRandRange(.54,.75))+N*6;
                const V Branch=Shoot*Span*(Owner.IsVale()?.72:.74+.16*FMath::Sin(End.X*.019));
                const C Petals=Blossom*Orchard.FRandRange(.76f,1.13f);
                const int Bud=Leaves.Points.Num();
                for (V Q : {Stem-Fan,Stem+Fan,Stem+Fan+Branch,Stem-Fan+Branch})
                    Leaves.Vertex(Q,N,Petals);
                Leaves.Indices.Append({Bud,Bud+1,Bud+2,Bud,Bud+2,Bud+3});
                UV.Append({FVector2D(2,1),FVector2D(3,1),FVector2D(3,0),FVector2D(2,0)});
            }
        }
    }
    Flush();
    auto* Mesh=NewObject<UProceduralMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    Mesh->SetupAttachment(Owner.GetRootComponent());
    Mesh->SetMobility(EComponentMobility::Static);
    Leaves.Upload(Mesh,Owner.ClimateMaterial(Owner.LeafPaint),true,false,&UV);
    Mesh->RegisterComponent();
}

void FMarketBuilder::Barrel(V P,double Scale)
{
    // Individual bowed oak staves with recessed seams. Keep the same
    // number of shared dice rolls as the previous barrel for shop layouts.
    FRandomStream Cooper(Dice.GetCurrentSeed());
    for(int J=0;J<14;++J) Dice.FRand();
    constexpr int N=22;
    auto Radius=[](double Z){return 35.+6.8*(1.-FMath::Square((Z-48.)/48.));};
    // A recessed core keeps daylight out of the gaps between the staves.
    Town.Ring(P+V(0,0,2*Scale),34*Scale,34*Scale,91*Scale,N,Dark*.53f);
    for(int J=0;J<N;++J)
    {
        V A=V::ForwardVector.RotateAngleAxis(J*360./N,V::UpVector);
        V B=V::ForwardVector.RotateAngleAxis((J+.974)*360./N,V::UpVector);
        const C Stave=FMath::Lerp(Dye(0x674c35),Dye(0x987956),Cooper.FRand());
        const int Start=Town.Points.Num();
        for(int K=0;K<6;++K)
        {
            const V Q=P+V(0,0,16*K*Scale), T=Q+V(0,0,16*Scale);
            const double R=Radius(16*K)*Scale, S=Radius(16*K+16)*Scale;
            // The stave normal follows the derivative of the bowed profile.
            auto Normal=[](V D,double Z) {return (D+V(0,0,13.6*(Z-48.)/(48.*48.))).GetSafeNormal();};
            const double Z=16.*K;
            Town.RoundQuad(Q+A*R,Q+B*R,T+B*S,T+A*S,Stave,
                Normal(A,Z),Normal(B,Z),Normal(B,Z+16),Normal(A,Z+16));
            // Unroll each curved stave independently of its shading normals.
            const int I=Town.Points.Num()-4;
            const FVector2D From(J*31+K*16,J*13);
            Town.Strips.Add({I,From,FVector2D(16,11)});
        }
        Town.FinishSince(Start,FFacets::EFinish::Timber);
    }
    const int Hardware=Town.Points.Num();
    for(int Z : {4,26,66,88})
    {
        const double R=Radius(Z+2)+1.1;
        Town.Ring(P+V(0,0,Z*Scale),R*Scale,R*Scale,4.5*Scale,N*2,Iron);
        for(int K=0;K<8;++K)
        {
            const V D=V::ForwardVector.RotateAngleAxis(K*45.,V::UpVector);
            Town.Gem(P+(D*R+V(0,0,Z+2.2))*Scale,V(1.18*Scale),Dye(0x696660),5);
        }
    }
    Town.FinishSince(Hardware,FFacets::EFinish::Iron);
    Town.Ring(P+V(0,0,93*Scale),35*Scale,35*Scale,2*Scale,N,Dark);
    for(int I=-3;I<=3;++I)
    {
        const double A=I*9.6-4.57, B=A+9.14;
        const double L=FMath::Sqrt(1170.-A*A), R=FMath::Sqrt(1170.-B*B);
        const V Mid=P+V(0,0,96)*Scale;
        const int Base=Town.Points.Num();
        Town.Quad(Mid+V(-L,A,0)*Scale,Mid+V(L,A,0)*Scale,Mid+V(R,B,0)*Scale,Mid+V(-R,B,0)*Scale,
            Dye(0x8a694b)*Cooper.FRandRange(.81,1.13));
        Town.FinishSince(Base,FFacets::EFinish::Timber);
        Town.Strips.Add({Base,FVector2D(I*17,I*10),FVector2D(2*L,9.)});
    }
    Town.Ring(P+V(0,15,96.3)*Scale,5*Scale,4.7*Scale,2*Scale,12,Oak);
}

void FMarketBuilder::Crate(V P)
{
    Town.Plank(P+V(0,0,32),V(72,72,64),Bronze);
    for(int S : {-1,1})
    {
        for(int J : {-1,1}) Town.Plank(P+V(36*S,36*J,33),V(8,8,70),Oak);
        for (int H : {7,56}) Town.RoundedBox(P+V(0,0,H),V(79,79,8),Dye(0xb28252),1.2);
        Town.Beam(P+V(40*S,-30,6),P+V(40*S,30,57),8,Sand*.64f);
    }
    for(int J=-2;J<=2;++J) Town.RoundedBox(P+V(0,15*J,65),V(76,14,6),Dye(0xa47747),1.2);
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
            Town.RoundedBox(V(0,S*70,77+J*18),V(214,9,16),J%2 ? Bronze:Oak,1.2);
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
    // Luggage bows and the westbound coach's painted weather cloth.
    if(P.X < -12000)
    {
        auto Bend=[](int I,double X)
        {
            const double A=I*UE_DOUBLE_PI/12;
            return V(X,76*FMath::Cos(A),126+83*FMath::Sin(A));
        };
        for(int I=0;I<12;++I)
        {
            for(double X:{-91.,0.,91.}) Town.Beam(Bend(I,X),Bend(I+1,X),6,Bronze);
            for(int J=-4;J<4;++J)
            {
                const double X=22.*J;
                const V A=Bend(I,X),B=Bend(I+1,X),D=Bend(I+1,X+22),E=Bend(I,X+22);
                Town.Quad(A,B,D,E,J%2?Jade:Linen);
                Town.Quad(E,D,B,A,J%2?Jade:Linen);
            }
        }
    }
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
    for (int I=-9;I<=9;++I) Town.RoundedBox(V(-114,I*19,46),V(6,17,84),Sand*.68f,1.2);
    Town.RoundedBox(V(-57,0,94),V(134,388,12),Sand*.73f,2.4);
    // A suspended canvas between the two rails, with a scalloped valance.
    for(int I=-4;I<=4;++I)
    {
        const C Stripe=I%2 ? Canvas : (Ware%2 ? Linen*.78f : Canvas*1.27f);
        auto Edge=[I](double T,int Side) {
            return V(-158+268*T,48*I+24*Side,214+81*T-20*FMath::Sin(T*UE_DOUBLE_PI)); };
        for(int J=0; J<16; ++J)
        {
            const V A=Edge(J/16.,-1),B=Edge((J+1)/16.,-1),D=Edge((J+1)/16.,1),E=Edge(J/16.,1);
            auto Weave=[](double T){return V(-81.+20.*UE_DOUBLE_PI*FMath::Cos(T*UE_DOUBLE_PI),0,268).GetSafeNormal();};
            const V Left=Weave(J/16.),Right=Weave((J+1)/16.);
            Town.RoundQuad(A,B,D,E,Stripe,Left,Right);
            Town.RoundQuad(E,D,B,A,Stripe,-Left,-Right);
        }
        Town.RoundedBox(V(-158,I*48,202),V(6,48,26),Stripe,1.2);
        Town.Gem(V(-158,I*48,188),V(4,25,13),Stripe,14);
        Town.Beam(V(-163,I*48-24,193),V(-163,I*48+24,193),3,Gold);
    }
    // Each pitch has its own stock hung from the rear beam, clear of
    // residents at the front. Stock colours repeat on the panelled counter.
    Town.Plank(V(83,0,230),V(13,382,12),Oak);
    for(int S:{-1,1})
    {
        Town.Rafter(V(98,183*S,158),V(83,119*S,230),10,Bronze);
        Town.Rafter(V(-102,183*S,142),V(-102,123*S,214),9,Bronze);
        Town.Plank(V(-119,0,47+32*S),V(7,370,8),Oak);
        for(int Y:{59,175}) Town.Plank(V(-121,Y*S,46),V(7,10,87),Bronze);
    }
    for(int I=-2;I<=2;++I)
    {
        const V Hook(81,I*65,230);
        Town.Beam(Hook,Hook-V(0,0,29),2,Brass);
        const C Cloth=I%2?Canvas:Linen;
        if(Ware==5)
        {
            for(int J=-2;J<=2;++J)
            {
                const V Root=Hook-V(0,0,24);
                const V Tip=Root+V(-7,7*J,-44-8*(J%2));
                Town.Beam(Root,Tip,3,Leaf);
                Town.Gem(Tip,V(8,7,18),I%2?Dye(0x887393):Moss);
            }
        }
        else if(Ware==9 || Ware==2)
        {
            Town.Plank(Hook-V(0,0,28),V(8,56,7),Oak);
            Town.Box(Hook-V(5,0,69),V(6,46,86),Cloth);
            for(int J:{68,97,105}) Town.Box(Hook-V(9,0,J),V(4,46,3),Gold);
        }
        else
        {
            const V Basket=Hook-V(0,0,74);
            Town.Ring(Basket,16,26,33,12,Sand);
            for(int Z:{2,10,18,26,31}) Town.Ring(Basket+V(0,0,Z),17+Z*.32,18+Z*.32,3,12,Bronze);
            for(int S:{-1,1}) Town.Beam(Hook-V(0,0,16),Basket+V(0,S*24,34),2,Oak);
        }
    }
    for(int K=-1;K<=1;++K)
    {
        const V B(-68,K*118,101);
        // Scuffed trays with separate staves, pegged corners and raised lips.
        Town.Plank(B,V(88,106,8),Bronze);
        for(int S : {-1,1})
        {
            Town.Plank(B+V(43*S,0,7),V(4,108,13),Oak);
            Town.Plank(B+V(0,51*S,7),V(90,4,13),Oak);
            for(int J : {-1,1}) Town.Gem(B+V(-45,S*44,8+J*3),V(1.6),Brass,5);
        }
        if(Ware==9 && K)
        {
            for(int J:{-1,1})
            {
                TrailBoot(Town,B+V(12,J*24,4),1.38);
                const V Coil=B+V(-21,J*23,4);
                Town.Ring(Coil,15,15,11,24,Bronze);
                Town.Ring(Coil+V(0,0,11),10,10,1,24,Dark);
                Town.RoundedBox(Coil+V(-15,0,5),V(3,12,9),Gold,1);
            }
        }
        else if(Ware==5)
        {
            // Graduated shelves below the valance. Leave the front row
            // low enough to see the blue bottles from the square.
            Town.RoundedBox(B+V(17,0,13),V(39,96,18),Oak,2);
            for(int J=-1;J<=1;++J)
            {
                PotionFlask(Town,B+V(16,J*31,22),J==0?2.1:1.72,K,Dye(K<0?0xc82019:K>0?0x0f9447:0x1a72cc));
                PotionFlask(Town,B+V(-21,J*28,4),1.32,K,Dye(K<0?0xdb312c:K>0?0x158e51:0x2ca4da));
            }
        }
        else if(Ware%3==0)
        {
            for(int I=-2;I<=2;++I)
            {
                const V Loaf=B+V(I*15,0,13);
                Town.Gem(Loaf,V(9,39,10),I%2?Dye(0xb4692d):Dye(0xcf853a),9);
                for(int J=-2;J<=2;++J)
                    Town.Beam(Loaf+V(-4,J*11-2,8),Loaf+V(4,J*11+2,8),1.9,Linen);
            }
        }
        else if(Ware%3==1)
        {
            FRandomStream Orchard(283+K);
            for(int I=-2;I<=2;++I)
                for(int J=-2;J<=2;++J)
                {
                    V Q=B+V(I*15,J*18,11+(4-FMath::Abs(I)-FMath::Abs(J))*1.6);
                    const C Fruit=(K==0?Dye(0xd7a445):K>0?Poppy:Dye(0x8c983e))*Orchard.FRandRange(.71,1.18);
                    Town.Gem(Q,V(8,9,8),Fruit,7);
                    if(K<=0) Town.Gem(Q+V(0,0,6),V(5,5,6),Fruit,7);
                    Town.Beam(Q+V(0,0,7),Q+V(1,-2,15),1.3,Oak);
                    if(Orchard.FRand()<.39) Town.Gem(Q+V(1,-5,12),V(2,5,1),Leaf,5);
                }
        }
        else for (int I : {-1,1})
        {
            V Q=B+V(0,24*I,4);
            const double R=I>0 ? 1.0:.77;
            auto Turn=[&](int Z,int From,int To,int Height,C Colour)
            {
                Town.Ring(Q+V(0,0,Z*R),From*R,To*R,Height*R,16,Colour);
            };
            const C Clay=K==0 ? Jade : K>0?Dye(0x9d4d2b):Dye(0xdbb57b);
            Turn(0,13,19,12,Clay);
            Turn(12,19,19,11,Clay);
            Turn(23,19,8,12,Clay);
            Turn(35,8,9,9,Clay);
            Turn(44,11,11,3,Clay);
            Turn(47,8,8,1,Dark);
            for(int Z : {13,16,21}) Turn(Z,20,20,1,Linen);
            // Thumbed strap handle on each jug.
            V Prev=Q+V(-8,0,39)*R;
            for(int J=1;J<=9;++J)
            {
                const double A=J*UE_DOUBLE_PI/18.;
                const V Tip=Q+V(-8-8*J/9.-17*FMath::Sin(A),0,30+10*FMath::Cos(A))*R;
                Town.Beam(Prev,Tip,3.8*R,Clay);
                Prev=Tip;
            }
        }
    }
    if(Ware==5)
    {
        // Double-sided enamel sign. The matching hit box belongs to Silvan.
        const V Sign=Apothecary::Plaque;
        Town.Beam(V(-125,175,226),V(-125,308,226),7,Iron);
        Town.Beam(V(-125,181,182),V(-125,219,226),5,Iron);
        for(int I:{-1,1}) Town.Beam(Sign+V(0,24*I,32),Sign+V(0,24*I,51),3,Gold);
        Town.RoundedBox(Sign,V(9,78,77),Gold,4);
        Town.RoundedBox(Sign,V(11,71,70),Dye(0x143c58),3);
        for(int I:{-1,1})
        {
            const V Face=Sign+V(I*6,0,0);
            Town.Gem(Face-V(0,0,8),V(3,21,19),Linen,24);
            Town.Gem(Face+V(I*2,0,-10),V(3,17,14),Dye(0x33b4f5),24);
            Town.RoundedBox(Face+V(0,0,13),V(3,15,19),Linen,1.3);
            Town.RoundedBox(Face+V(0,0,24),V(5,22,6),Gold,2);
            for(int J:{-1,1}) Town.Gem(Face+V(0,22*J,15),V(2,3,5),Gold,8);
        }
    }
    if(Ware==1)
    {
        // An equal-arm balance suspended from the front beam. The pan
        // loaded with fruit hangs slightly lower than the brass weights.
        const V Pivot(-132,110,173);
        Town.Beam(Pivot,Pivot+V(7,0,45),2.3,Iron);
        Town.Gem(Pivot,V(4),Gold,8);
        for(int Side : {-1,1})
        {
            const V End=Pivot+V(0,Side*37,Side*3);
            Town.Beam(Pivot,End,2.5,Brass);
            V Pan=End-V(0,0,40);
            Town.Ring(Pan,9,18,6,14,Brass);
            Town.Ring(Pan+V(0,0,6),18,18,1,14,Gold);
            for(int J=0;J<3;++J)
            {
                const V Arm=V(1,0,0).RotateAngleAxis(120*J,V::UpVector);
                Town.Beam(End,Pan+Arm*17+V(0,0,6),.88,Iron);
                if(Side<0) Town.Gem(Pan+Arm*6+V(0,0,12),V(6,6,6),Poppy,7);
                else Town.Ring(Pan+Arm*6+V(0,0,7),4,3,6+J*2,8,Brass);
            }
        }
    }
    Flush();
}

void FMarketBuilder::Build()
{
    Paving();
    Fountain();
    Flush();
    Highlands();
    Landmarks();
    Canal();
    Pottery();
    // The quays and inn yards break up the paving with planted islands.
    for (int S : {-1,1})
    {
        Garden(V(1694,1050*S,0),S*90,7);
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
        if(S>0) House(V(1260,2680,0),105,7,712);
        else House(MarketPlaces::Tavern,MarketPlaces::InnYaw,6,712);
        House(V(-812,2550*S,0),Yaw-S*9,S>0?3:1,767);
        House(V(-1630,2770*S,0),Yaw-S*14,S>0?1:8,681);
        House(V(-2460,1760*S,0),180-S*26,S>0?6:4,752);
        House(V(-2840,948*S,0),180-S*15,S>0?11:9,613);
        House(V(-4020,1690*S,0),156+S*23,S>0?0:7,658);
        House(V(-4070,2590*S,0),179+S*13,S>0?8:4,675);
        House(V(4080,2150*S,0),-S*23,S>0?8:9,688);
        House(V(4440,2880*S,0),-S*16,S>0?4:7,647);
        for(int J : {-4,-3,-1,0,1,4})
        {
            const V P(J*861+128,(4350+143*FMath::Sin(J*1.1))*S,0);
            House(P,Yaw-S*9*FMath::Cos(J*1.1),J+5+(S>0?3:0),692,false);
        }
        for(int K=-6;K<=6;++K)
        {
            const V P(788*K,S*Dice.FRandRange(5320,5410),0);
            if(K!=3 && K!=-2 && K!=2 && K!=4 && K!=0) House(P,Yaw+Dice.FRandRange(-6,6),(K+6+S*3+12)%12,653,false);
            // The western frontage is the inner curtain. Keep both
            // carriageways through the former eastern perimeter open.
            if(S<0 || FMath::Abs(K)<2 || FMath::Abs(K)==3 || FMath::Abs(K)==4 || FMath::Abs(K)==5) continue;
            House(V(S*5370,K*794,0),S==1?0.:180.,(K+10)%12,667,false);
        }
    }
    House(V(109,-2630,0),-96,2,816);
    Tower(V(-3780,-615,0),249,1290,true);
    Stall(V(913,-1610,0),-70,Poppy,1);
    Stall(V(250,-1770,0),-90,Jade,2);
    Stall(Apothecary::Stall,Apothecary::Yaw,Dye(0x9b603b),5);
    Stall(V(1080,1640,0),73,Dye(0xb57e34),9);
    Smithy();
    Stall(V(-704,1610,0),106,Dye(0x8b4351),1);
    Starwater();
    Cart(V(3490,-1334,0),-73);
    for(int S : {-1,1})
    {
        Tree(V(1368,S*987,0),1.21f,ETree::Orchard);
        Tree(V(-1038,S*1283,0),1.39f,S>0?ETree::Linden:ETree::Orchard);
        if(S>0) Tree(V(-2260,694,0),.72f);
        else Tree(V(-2140,-810,0),.97f);
        Tree(V(3374,S*856,0),1.13f,ETree::Poplar);
        Bench(V(1172,S*803,0), S*26.);
        Bench(V(-838,S*1128,0), S*128.);
        // Torch pairs mark thresholds. Lamps continue the two verges at
        // regular intervals. Each bridge has one lamp per landing.
        for(int X : {-3860,-2760,-760,760,1440,3450})
        {
            const V Edge(X,MarketRoutes::Bend(X)+S*(MarketRoutes::Width(X)+88.),0);
            if (X==-2760 || X==-760 || X==1440 || X==3450) Torch(Edge);
            else Lamp(Edge);
        }
        Frame(V(1428,S*1718,0));
        Solid(V(0,0,52),V(139,163,104),false);
        Barrel(V(14,32,0));
        Barrel(V(-51,-16,0),.74);
        Crate(V(32,-51,0));
        Flush();
        for (int Bank : {1703,3187})
        {
            Tree(V(Bank,S*2780,0),1.24f,ETree::Linden);
            Tree(V(Bank,S*4650,0),1.27f,ETree::Pine);
            Lamp(V(Bank==1703?2047:2853,S*1840,0));
            Torch(V(Bank==1703?2047:2853,S*4680,0));
            Bench(V(Bank,S*2440,0),Bank==1703 ? 180.:0.);
        }
        Tree(V(-3082,S*2469,0),1.42f);
        Tree(V(-1264,S*3110,0),1.38f);
        Tree(V(-4341,S*3990,0),1.33f);
        Tree(V(4616,S*4060,0),1.33f);
        for (int X : {-4110,-2810,-1510,-210,1090,4000})
        {
            const V Post(X,S*(3600-224-82),0);
            if(X==-4110 || X==-1510 || X==4000) Torch(Post);
            else if(X!=-210) Lamp(Post);
        }
        Torch(V(-4832,S*1120,0));
        Stall(V(-2270,4070*S,0),S*85,Jade,S==1?1:3);
        Cart(V(-3376,1690*S,0),S*88);
        // Bunting on each side frames the view along the water.
        Frame();
        auto Cord=[S](double T){return MarketRoutes::Bunting(S,T);};
        Town.Plank(Cord(1.)-V(0,0,214.5),V(15,15,429),Oak);
        Solid(Cord(1.)-V(0,0,214.5),V(18,18,429),false);
        for(int I=0; I<14; ++I)
        {
            V A=Cord(I/14.),B=Cord((I+1)/14.);
            Town.Rafter(A,B,3,Oak);
            // The movable pennants use these same endpoints in UpdateBunting.
        }
        Flush();
    }
    LakeWard();
    FireCourt();
    CivicWard();
    College();
    FlushMeadow();
}
