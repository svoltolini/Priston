// Included inside the Vale landscape's anonymous namespace. All dressing is
// visual only. The underlying survey, bank barriers and nav floor remain authoritative.
V Radial(double Angle,double Length=1)
{
    return V(Length,0,0).RotateAngleAxis(Angle,V::UpVector);
}

void Shale(FFacets& Mesh,V Base,V Size,C Tint,double Spin)
{
    const int Start=Mesh.Points.Num();
    // Rounded, chipped bedding planes. Keep the gradient normals of the
    // underlying stone, interrupted by a few weathered facets.
    const double Pitch=.17*FMath::Sin(Spin*.83);
    const V Centre=Mesh.Frame.TransformPosition(Base);
    const int Sides=Size.Z>96?10:7;
    Mesh.Gem(Base,Size,Tint,Sides);
    for(int I=Start;I<Mesh.Points.Num();++I)
    {
        V U=Mesh.Frame.InverseTransformVectorNoScale(Mesh.Points[I]-Centre)/Size;
        const double Scar=FMath::Sin(U.X*3.91+U.Y*4.3+Spin);
        const double Chip=.079*Scar+.038*FMath::Sin(U.Z*11.4-Spin*1.4);
        const double Plate=FMath::Min(U.Z,.75+.08*Scar);
        V Q(U.X*(1.+Chip)+Pitch*U.Z,U.Y*(1.+Chip),Plate+Pitch*U.X+Chip);
        Mesh.Points[I]=Mesh.Frame.TransformPosition(Base+Q*Size);
        Mesh.Normals[I]=(Mesh.Normals[I]+V(.06*Scar,Pitch,.21)).GetSafeNormal();
        Mesh.Colors[I]=Tint*float(.88+.14*U.Z+Chip);
    }
    Mesh.FinishSince(Start,FFacets::EFinish::Cliffs);
}

// Shared samples on the water grid blend between shallow gravel and deeper blue.
// The green channel follows boulder wakes and the lee of each trestle.
double Bar(double Y,int Side)
{
    return FMath::PerlinNoise2D(FVector2D(Y/493.,Side*16.2))+.21*FMath::Sin(.034*Y+Side);
}

void Current(FFacets& Water)
{
    constexpr int Step=50,Across=24;
    for(int Y=-20400;Y<=20400;Y+=Step)
    {
        const double Brook=Windbell::Brook(Y);
        const double Near=FMath::Min3(FMath::Abs(Y+9600.),FMath::Abs(double(Y)),FMath::Abs(Y-9800.));
        for(int J=0;J<=Across;++J)
        {
            const int X=Step*J-600;
            const double Channel=FMath::Abs(double(X)), Width=Near<580?(FMath::Abs(Y)<510?328.:220.):0;
            const double Stone=FMath::Abs(Bar(Y-70,X<0?-1:1));
            const double Bank=FMath::SmoothStep(321.,563.,Channel+Stone*126.);
            const double Pier=Width>0 ? 1.-FMath::SmoothStep(25.,123.,
                FVector2D(Channel-229,Near-Width).Size()):0.;
            const int I=Water.Points.Num();
            Water.Vertex(V(Brook+X,Y,-96),V::UpVector,C(Channel/600.,FMath::Max(Pier,Bank*Stone*1.4),0));
            if(Y>-20400 && J>0)
                Water.Indices.Append({I-Across-2,I,I-Across-1,I-Across-2,I-1,I});
        }
    }
}

void Shelves(FMarketBuilder& B, V P,V Q,int S,FRandomStream& Bank)
{
    const double N=Bar(P.Y,S), H=FMath::Max(.03,FMath::Abs(N));
    const bool Wetland=P.Y>3200;
    const V In(-S,0,0);
    const C Silt=Dye(Wetland?0x7b654a:0x87775f);
    // The visible shelf slopes down to meet the water, concealing the retaining face.
    auto Toe=[&](V A)
    {
        return A+In*(83+158*FMath::Abs(Bar(A.Y,S)))+V(0,0,-123-A.Z);
    };
    if(S==1) B.Town.Quad(P,Q,Toe(Q),Toe(P),Silt);
    else B.Town.Quad(Q,P,Toe(P),Toe(Q),Silt);
    // Break the hard top line with slumped sod and a damp gravel fan.
    const V Shoulder=FMath::Lerp(P,Q,Bank.FRandRange(.26,.78));
    const double Lip=Bank.FRandRange(31,83);
    Shale(B.Town,Shoulder+In*(Lip*.42)-V(0,0,23),
        V(Lip,96+H*95,39+H*31),N>0?Dye(0x6c7040):Dye(0x837153),P.Y);
    for(int J=0;J<4;++J)
    {
        const V Root=Shoulder-In*Bank.FRandRange(1,74)+V(0,Bank.FRandRange(-69,79),-2);
        B.Tuft(Root,Bank.FRandRange(.91,1.97),Bank);
    }
    if(H>.19)
    {
        const V Root=P+In*(49+80*H)-V(0,0,75+P.Z);
        Shale(B.Town,Root,V(56+82*H,76+47*H,44+51*H),Dye(0x716e62),P.Y*.08);
        if(N>.31) B.Town.Crown(Root+V(-S*12,0,36+26*H),V(58,71,18),Dye(0x526535));
    }
    for(int K=0;K<7;++K)
    {
        const V A=FMath::Lerp(P,Q,Bank.FRand());
        const double F=Bank.FRandRange(.11,.91);
        const V Point=FMath::Lerp(A,Toe(A),F);
        const C Pebble=FMath::Lerp(Dye(0x584f49),Dye(0xbaa181),Bank.FRand());
        B.Town.Gem(Point,V(23,31,19)*Bank.FRandRange(.38,1.39),Pebble,5);
    }
    if(N<-.32)
    {
        const V Foot=P+V(S*16,0,-2);
        for(int J=-2;J<=2;++J)
        {
            const V Knee=Foot+V(-S*49,34*J,-19);
            B.Town.Rafter(Foot,Knee,10,B.Oak);
            B.Town.Rafter(Knee,Knee+V(-S*37,26*J,-65),6,B.Bronze);
        }
    }
}

void Hearth(FMarketBuilder& B,V Centre,int Camp)
{
    FRandomStream R(4609+Camp*310);
    auto& T=B.Town;
    B.Frame(Centre,Camp*53);
    const C Char=Dye(0x2d2220), Ash=Dye(0x807268), Burn=Dye(0x46291d);
    T.Ring(V(0,0,-23),134,117,24,21,Dye(0x4b3227),1.04);
    T.Ring(V(0,0,1),117,83,6,19,Char);
    for(int I=0;I<16;++I)
    {
        const V D=Radial(22.5*I+R.FRandRange(-4,4));
        const V P=D*R.FRandRange(95,109)+V(0,0,7);
        const C Rock=FMath::Lerp(Dye(0x504643),Dye(Camp==2?0x89796d:0xbd9e82),R.FRand());
        Shale(T,P,V(R.FRandRange(21,34),R.FRandRange(21,33),R.FRandRange(17,36)),Rock,17.*I);
    }
    for(int I=0;I<92;++I)
    {
        const V P=Radial(I*137.51,R.FRandRange(12,86))+V(0,0,R.FRandRange(10,18));
        T.Gem(P,V(13,10,7)*R.FRandRange(.62,1.42),I%5?Char:Ash,6);
        if(I%3==0) B.Glass(EMarketGlow::Hearth).Gem(P+V(0,0,6),V(9,7,5),Dye(0xd6350c)*R.FRandRange(.32,.74),6);
        const V Scatter=Radial(I*137.51,R.FRandRange(113,199));
        T.Gem(Scatter+V(0,0,2),V(10,6,3)*R.FRandRange(.22,1.09),I%7?Burn:Ash,5);
    }
    for(int I=0;I<6;++I)
    {
        V D=Radial(I*60.+R.FRandRange(-7,7)), Side=V::UpVector^D;
        const V End=D*R.FRandRange(64,83)+V(0,0,21+I%3*5);
        const V Tip=D*-22.+Side*(I%2?8:-8)+V(0,0,46+Camp*4);
        T.Rafter(End,Tip,18,Burn);
        T.Rafter(End+D*2,End-D*2,16,Dye(0xb47645));
        T.Rafter(End+D*2.6,End,10,Dye(0x865034));
        for(int J=1;J<6;++J)
        {
            const V P=FMath::Lerp(End,Tip,J/6.);
            T.Rafter(P-D*6+V(0,0,8),P+D*4+V(0,0,7),10,J==1?Burn:Char);
        }
    }
    B.Frame(Centre);
    B.Solid(V(0,0,31),V(180,180,81),false);
    B.LightAt(V(0,0,175),Dye(0xff882e),1120,120000,EMarketGlow::Hearth);
    // Spare kindling behind the fire, flat shale at the brook, a broken trunk under the firs.
    const int S=Camp==1?1:-1;
    for(int I=0;I<5;++I)
    {
        V A(-98+32*I,S*(181+9*(I%2)),9+4*(I%2));
        if(Camp==1) Shale(T,A,V(35,35,28),B.Stone*.78f,11*I);
        else
        {
            const V D=Radial(Camp==0?76.+I*3:27.-I*7,Camp==0?77:128);
            T.Rafter(A,A+D,18+4*Camp,I%2?B.Oak:B.Bronze);
            T.Rafter(A,A-D*.04,14+4*Camp,B.Sand);
            if(Camp==2) T.Rafter(A+D*.47,A+D*.55+V(3,-11,29),8,B.Bronze);
        }
    }
    B.Flush();
}

void ScatterFlower(FMarketBuilder& B,V P,V D,double Size,C Tint,bool Spring=false)
{
    const V Side=(V::UpVector^D)*Size;
    const V End=P+D*(Size*1.87)+V(0,0,Size*.24);
    B.Sward.RoundQuad(P-Side,P+Side,End+Side,End-Side,Tint,V::UpVector,V::UpVector);
    const double U=Spring?2.:0.;
    B.BladeUV.Append({FVector2D(U,1),FVector2D(U+1,1),FVector2D(U+1,0),FVector2D(U,0)});
}

void Frond(FMarketBuilder& B,V P,double Angle,double Len,C Tip)
{
    const V D=Radial(Angle), Side=V::UpVector^D;
    const V Bend=P+(D*.34+V(0,0,.46))*Len;
    const V End=P+(D*.86+V(0,0,.24))*Len;
    B.Sward.Face(P,Bend+Side,Bend-Side,B.Moss);
    B.Sward.Face(End,Bend-Side,Bend+Side,Tip);
    for(int J=1;J<=6;++J)
    {
        const double U=J/7.;
        const V A=U<.5 ? FMath::Lerp(P,Bend,U*2) : FMath::Lerp(Bend,End,U*2-1);
        for(int S:{-1,1})
        {
            const V Q=A+(Side*(S*.24)+D*.16+V(0,0,.11))*(Len*(1-.72*U));
            B.Sward.Quad(A-D*2,Q-D*3,Q+D*2.6,A+D*2,Tip*(.6f+.51f*U));
        }
    }
    while(B.BladeUV.Num()<B.Sward.Points.Num()) B.BladeUV.Emplace(4,.44);
}

void CloverPatch(FMarketBuilder& B,V P,FRandomStream& Field,bool Flowers)
{
    for(int I=0;I<18;++I)
    {
        const V Base=P+Radial(I*137.,Field.FRandRange(8,79));
        const V A=Ground(Base.X,Base.Y)+V(0,0,Field.FRandRange(9,24));
        const C Green=FMath::Lerp(Dye(0x33592e),Dye(0x8eb341),Field.FRand());
        B.Sward.Face(A+V(-1,0,0),A+V(0,0,-22),A+V(1,0,0),Green);
        for(int J=0;J<3;++J)
        {
            const V D=Radial(120*J+31*I,Field.FRandRange(7,12)), W=(D^V::UpVector)*.61;
            B.Sward.Quad(A,A+D*.6+W,A+D+V(0,0,2),A+D*.6-W,Green);
        }
        while(B.BladeUV.Num()<B.Sward.Points.Num()) B.BladeUV.Emplace(4,.56);
        if(Flowers && I%3==0)
        {
            const V Bud=A+V(0,0,6);
            for(int K=0;K<5;++K)
            {
                const V D=Radial(72*K,6.6), W=(D^V::UpVector)*.6;
                B.Sward.Face(Bud,Bud+D+W+V(0,0,3),Bud+D-W+V(0,0,3),I%2?B.Linen:Dye(0xffbf12));
            }
            while(B.BladeUV.Num()<B.Sward.Points.Num()) B.BladeUV.Emplace(6,.32);
        }
    }
}

void Verge(FMarketBuilder& B)
{
    FRandomStream Field(77614);
    // The cart strays out of the grooves at each stopping place.
    for(int X=-13700;X<24600;X+=1700)
    {
        B.Frame();
        for(int K=0;K<129;++K)
        {
            const double U=X+Field.FRandRange(0,1690);
            const double Offset=K%5?Field.FRandRange(177,369):Field.FRandRange(15,164);
            const double Y=Offset*(K%2?1:-1)-27*FMath::Sin(U*.0017);
            if(FMath::Abs(U-Windbell::Brook(Y))<732 || U>24920) continue;
            const V A=Ground(U,Y);
            if(K%6==0)
            {
                const C Tint=FMath::Lerp(Dye(0x8c693d),Dye(0xc99547),Field.FRand());
                const V D=Radial(K*52.,9), W=(D^V::UpVector)*.54;
                B.Sward.Quad(A+V(0,0,3),A+D+W+V(0,0,5),A+D*2+V(0,0,3),A+D-W+V(0,0,4),Tint);
                while(B.BladeUV.Num()<B.Sward.Points.Num()) B.BladeUV.Emplace(4,.97);
            }
            else
            {
                const C Tint=FMath::Lerp(Dye(0x77563a),Dye(0xd6b57d),Field.FRand());
                B.Town.Gem(A,V(9,7,4)*Field.FRandRange(.5,1.74),Tint,5);
            }
            if(Offset>239 && K%4==0)
            {
                for(int I=0;I<5;++I)
                    B.Tuft(Ground(U+Field.FRandRange(-68,90),Y+Field.FRandRange(-28,37)),Field.FRandRange(.41,1.18),Field);
            }
        }
        B.Flush(nullptr,nullptr,false,5300);
        B.FlushMeadow();
    }
    for(int S:{-1,1})
    for(int T:{-1,1})
    {
        const V Corner=Ground(24420+S*270,735+T*216);
        for(int K=0;K<11;++K)
        {
            const V Root=Corner+V(S*Field.FRandRange(26,76),T*Field.FRandRange(9,51),0);
            B.Tuft(Root,Field.FRandRange(.47,1.09),Field);
        }
        for(int I=0;I<6;++I)
            B.Town.Gem(Corner+V(S*Field.FRandRange(30,53),T*Field.FRandRange(14,52),2),V(12,9,7),B.Stone*.78f);
    }
    for(int I=0;I<7;++I)
        Shale(B.Town,Ground(24050+I*92,447+Field.FRandRange(-19,24)),V(52,41,6),B.Stone*Field.FRandRange(.77,1.12),I*13);
    B.Flush(); B.FlushMeadow();
}

// Old trees have open centres, pruned limbs and a low, spreading habit.
// Young stock has an intact leader. A second planting runs along the contours.
void PearTree(FMarketBuilder& B,V Root,double Size,bool Established)
{
    FRandomStream R(5909+FMath::RoundToInt(Root.X*5+Root.Y));
    B.Frame(Root);
    if(Established) B.Solid(V(0,0,125),V(78,78,300),false);
    B.Drift(Root,141.);
    const double Turn=R.FRandRange(-180,180);
    const V Lean=Radial(Turn,19*Size);
    const V Knee=Lean+V(0,0,105*Size);
    const V Fork=Knee-Lean*1.53+V(0,0,69*Size);
    const C Bark=Dye(0x68432f);
    auto Limb=[&](V A,V D,double W,double Tip)
    {
        const V Axis=(D-A).GetSafeNormal();
        V X,Y; Axis.FindBestAxisVectors(X,Y);
        if(((X^Y)|Axis)<0) X=-X;
        for(int J=0;J<7;++J)
        {
            auto At=[&](int K){ return X*FMath::Cos(K*2.*UE_DOUBLE_PI/7)+Y*FMath::Sin(K*2.*UE_DOUBLE_PI/7); };
            const V U=At(J),Z=At(J+1);
            B.Town.RoundQuad(A+U*W,A+Z*W,D+Z*Tip,D+U*Tip,Bark*(.79f+.07f*J),U,Z);
        }
    };
    Limb(V(0,0,11),Knee,23*Size,16*Size);
    Limb(Knee-V(0,0,12),Fork,17*Size,13*Size);
    for(int J=0;J<6;++J)
        Limb(V(0,0,72),Radial(Turn+J*60,69*Size)+V(0,0,24),12*Size,6);
    const int Leaders=Size<1.12?5:8;
    const C Leaf=FMath::Lerp(Dye(0x3a6732),Dye(0x809a36),R.FRand());
    const C Blossom=FMath::Lerp(Dye(0xffd5d2),Dye(0xfff6da),R.FRand());
    FFacets Spray;
    Spray.Frame=B.Town.Frame;
    TArray<FVector2D> UV;
    auto Fan=[&](V A,V D,V W,C DyeColor,double Offset)
    {
        const V Normal=(D.GetSafeNormal()*.47+V::UpVector).GetSafeNormal();
        Spray.RoundQuad(A-W,A+W,A+D+W,A+D-W,DyeColor,Normal,Normal);
        UV.Append({FVector2D(Offset,1),FVector2D(Offset+1,1),FVector2D(Offset+1,0),FVector2D(Offset,0)});
    };
    for(int J=0;J<Leaders;++J)
    {
        const V D=Radial(Turn+J*137.5);
        const V A=FMath::Lerp(Knee,Fork,.49+.065*J);
        const V Elbow=A+(D*R.FRandRange(38,87)+V(0,0,R.FRandRange(38,71)))*Size;
        const V Tip=Elbow+(D*(J?R.FRandRange(56,111):15)+V(0,0,J?R.FRandRange(36,109):155))*Size;
        Limb(A,Elbow,12*Size,8*Size);
        Limb(Elbow,Tip,8.7*Size,4*Size);
        if(J%3==0)
        {
            const V Scar=Elbow+D*19+V(0,0,11);
            Limb(Elbow,Scar,10,7);
            B.Town.Gem(Scar,V(7,6,6),B.Sand*.79f);
        }
        for(int I=0;I<7;++I)
        {
            const V E=Radial(I*137.51+J*91.);
            const V Start=FMath::Lerp(Elbow,Tip,R.FRandRange(.38,.92));
            const V Shoot=Start+(E*R.FRandRange(25,70)+V(0,0,R.FRandRange(13,82)))*Size;
            Limb(Start,Shoot,4.7*Size,1.62);
            for(int K=0;K<5;++K)
            {
                const V Dir=(Radial(K*72.+I*32.)+V(0,0,R.FRandRange(-.87,1.42))).GetSafeNormal();
                const V Span=Dir*Size*R.FRandRange(72,139);
                const V Width=(Dir^V::UpVector).GetSafeNormal().RotateAngleAxis(R.FRandRange(-63,63),Dir)*Span.Size()*.48;
                Fan(Shoot-Span*.28,Span,Width,Leaf*R.FRandRange(.62,1.22),0.);
                if(R.FRand()<.65f) Fan(Shoot+Span*.19,Span*.68,Width*.86,Blossom,2.);
            }
        }
    }
    B.Flush();
    Swap(B.Town,Spray);
    B.Flush(B.Owner.ClimateMaterial(B.Owner.LeafPaint),&UV);
    for(int I=0;I<19;++I)
    {
        const V P=Root+Radial(114*I,Size*R.FRandRange(72,222));
        ScatterFlower(B,Ground(P.X,P.Y)+V(0,0,4),Radial(Turn+21*I),23,Blossom,true);
    }
    B.FlushMeadow();
}

// Habitat edges are deliberately discontinuous. Keep hunting circles and plant approaches open.
bool OpenGround(V P,double Radius)
{
    if(InYard(P) || Road(P)<820 || Trail(P)<Radius || Windbell::Rim::Margin(P.X,P.Y)<262 ||
        FMath::Abs(P.X-Windbell::Brook(P.Y))<864) return false;
    for(const auto& Site:Windbell::Sites())
        if(V::DistSquared2D(P,Site.P)<FMath::Square(Radius+295.)) return false;
    for(const auto& Site:Windbell::Clearings)
        if(V::DistSquared2D(P,Site.Centre())<FMath::Square(Radius+1030.)) return false;
    return true;
}

void Coppice(FMarketBuilder& B,V Root,FRandomStream& R)
{
    for(int J=0;J<8;++J)
    {
        const V D=Radial(137.5*J);
        const V Start=Root+D*R.FRandRange(4,19)-V(0,0,9);
        const V Bend=Start+D*37+V(0,0,R.FRandRange(44,89));
        const V End=Bend+D*R.FRandRange(26,84)+V(0,0,R.FRandRange(38,127));
        B.Town.Rafter(Start,Bend,6,Dye(0x59452c));
        B.Town.Rafter(Bend,End,4,B.Bronze);
        for(int S:{-1,1})
        {
            const V Off=D.RotateAngleAxis(S*63.,V::UpVector);
            const V Tip=End+Off*43-V(0,0,21);
            B.Town.Rafter(Bend,Tip,3,B.Oak);
            // Layered pairs of folded leaves leave russet stems visible after leaf fall.
            for(int L=0;L<7;++L)
            {
                const V Node=FMath::Lerp(Bend,Tip,.29+L*.11);
                const V Reach=Off.RotateAngleAxis((L%2?-43.:47.),V::UpVector)*R.FRandRange(27,50);
                const V Flank=(Reach^V::UpVector)*.31;
                const V Last=Node+Reach+V(0,0,(L-2)*5.);
                const V Fold=(Node+Last)*.5+V(0,0,9);
                const C Tint=Dye(0x83a13e)*R.FRandRange(.52,1.14);
                B.Sward.Quad(Node,Fold+Flank,Last,Fold-Flank,Tint);
                while(B.BladeUV.Num()<B.Sward.Points.Num()) B.BladeUV.Emplace(4,.29);
            }
            for(int I=0;I<5;++I)
            {
                const V Dir=Radial(I*72.+21*J);
                const V A=Tip-Dir*18;
                const V Q=Tip+Dir*49+V(0,0,R.FRandRange(-49,63));
                const V W=(Dir^V::UpVector)*41.+V(0,0,I%2?23.:-18.);
                B.Sward.RoundQuad(A-W,A+W,Q+W,Q-W,Dye(0x69843f)*R.FRandRange(.66,1.26),V::UpVector,V::UpVector);
                B.BladeUV.Append({FVector2D(0,1),FVector2D(1,1),FVector2D(1,0),FVector2D(0,0)});
            }
        }
    }
}

void Habitats(FMarketBuilder& B)
{
    FRandomStream Plants(714240);
    // Contour planting above Pear Rows. Offset age groups and leave breaks for access.
    for(int Row=0;Row<5;++Row)
    for(int I=0;I<9;++I)
    {
        const double X=12200+1170*I+Row*174+Plants.FRandRange(-137,133);
        const double Y=-2050-2070*Row-219*FMath::Sin(I*.83+Row)+I*82;
        const V P=Ground(X,Y);
        if(!OpenGround(P,840) || Plants.FRand()<.18f) continue;
        PearTree(B,P-V(0,0,31),Plants.FRandRange(.88,1.48),false);
    }
    B.Frame();
    for(int I=-22500;I<22500;I+=3000)
    for(int J=-15000;J<15000;J+=3000)
    {
        for(int K=0;K<21;++K)
        {
            const V A=Ground(I+Plants.FRandRange(0,3000),J+Plants.FRandRange(0,3000));
            if(!OpenGround(A,286)) continue;
            if(A.X>8700 && A.Y>0)
            {
                for(int L=0;L<5;++L)
                    CloverPatch(B,A+Radial(23*L+I,89.*L),Plants,K%3);
                if(K%5==0) Shale(B.Town,A,V(53,47,34),B.Stone*.73f,K*16);
            }
            else if(A.X<-8460)
            {
                const bool North=A.Y<2400;
                const C Rock=Dye(North?0x6c7178:0x897567);
                const V Unit=Radial(North?-38:61);
                if((North && K%3==0) || (!North && K%7==0))
                for(int M=0;M<3;++M)
                {
                    const V Q=A+Unit*(85.*M)+Radial(K*38.,Plants.FRandRange(-62,84));
                    const V P=Ground(Q.X,Q.Y);
                    const double Size=Plants.FRandRange(.52,1.12);
                    Shale(B.Town,P,V(115,103,North?105.:63.)*Size,Rock*Plants.FRandRange(.76,1.09),K*21);
                    if(M%2==0) Shale(B.Town,P+V(17,16,(North?61.:36.)*Size),
                        V(64,58,29)*Size,Dye(0x536037),K*21);
                }
                for(int M=0;M<5;++M)
                {
                    const V Q=A+Radial(58*M,117);
                    B.Tuft(Ground(Q.X,Q.Y),Plants.FRandRange(.92,1.85),Plants);
                }
                if(!North && K%2) CloverPatch(B,A,Plants,true);
            }
            else if(A.X<8660 && A.Y<-675)
            {
                if(K%5==0) Coppice(B,A,Plants);
                if(K%4==0)
                {
                    Shale(B.Town,A,V(102,103,79),Dye(0x746f60),K);
                    B.Town.Crown(A+V(0,0,52),V(79,86,25),Dye(0x5c723e));
                }
                for(int L=0;L<9;++L)
                    Frond(B,A+V(67,28,-3),L*137.5,Plants.FRandRange(57,112),Dye(0x71952f));
            }
            else if(A.X<8100 && A.Y>0)
            {
                const bool Marsh=A.X-Windbell::Brook(A.Y)<3710;
                for(int L=0;L<9;++L)
                {
                    V Q=A+Radial(37*L,28*L);
                    B.Tuft(Ground(Q.X,Q.Y),Plants.FRandRange(1.12,Marsh?2.67:1.86),Plants,Marsh && L%3==0);
                }
                if(K%3==0) Shale(B.Town,A,V(92,71,39),Dye(0x756957),K*23.);
            }
            if(B.BladeUV.Num()>20000) B.FlushMeadow();
        }
        B.Flush(nullptr,nullptr,false,11400);
        B.FlushMeadow();
    }
    // Sinuous bands of low clover skirt the grazed lanes.
    for(int I=0;I<7;++I)
    {
        for(int J=0;J<27;++J)
        {
            V A=Ground(12400+I*1390+J*94,3410+I*962+235*FMath::Sin(J*.38+I));
            if(!OpenGround(A,121)) continue;
            for(int K=0;K<3;++K) CloverPatch(B,A+Radial(80*K,73*K),Plants,J%4);
            if(B.BladeUV.Num()>15200) B.FlushMeadow();
        }
        B.FlushMeadow();
    }
    // Follow the shallow drainage lines of Clover Fold and the grazed
    // southern pasture. Break up the edges with small gaps and shorter flowers.
    for(V Origin:{V(16600,9720,0),V(18800,6210,0),V(14100,8530,0),V(17300,11700,0),
                  V(19750,4720,0),V(-16600,9100,0),V(-13700,10100,0)})
    {
        for(int I=-28;I<=28;++I)
        {
            const V Q=Origin+V(I*55,134*FMath::Sin(I*.38)+Plants.FRandRange(-155,155),0);
            if(Road(Q)<778 || Trail(Q)<152 || Plants.FRand()<.13f) continue;
            CloverPatch(B,Q,Plants,true);
            if(B.BladeUV.Num()>20000) B.FlushMeadow();
        }
        B.FlushMeadow();
    }
    // Paired sedge spits on the wheel-free southern reach.
    for(int Side:{-1,1})
    for(int Y0:{4930,6730,8760,10770,12300,14100})
    {
        for(int J=0;J<44;++J)
        {
            const double Y=Y0+Plants.FRandRange(-304,297);
            const double X=Windbell::Brook(Y)+Side*Plants.FRandRange(621,994);
            const V A=Ground(X,Y);
            if(Trail(A)<217) continue;
            B.Tuft(A,Plants.FRandRange(1.15,2.8),Plants,J%4==0);
            if(J%5==0) Frond(B,A,31*J,74,Dye(0x829237));
        }
        B.FlushMeadow();
    }
    // Taper the coppice out beside the high trail. Leave the sightline over the brook open.
    for(V Anchor:{V(4600,-11100,0),V(3290,-13200,0),V(870,-13100,0),
                  V(-1470,-10600,0),V(-1090,-13500,0),V(6200,-6120,0)})
    {
        for(int J=0;J<8;++J)
        {
            const V Q=Anchor+Radial(31*J,Plants.FRandRange(170,640));
            if(!OpenGround(Q,435)) continue;
            V A=Ground(Q.X,Q.Y);
            if(J%2) Coppice(B,A,Plants);
            else Shale(B.Town,A,V(148,98,77),Dye(0x65655a),J);
            for(int I=0;I<13;++I)
                Frond(B,A+Radial(I*137.,112),I*75.,Plants.FRandRange(72,127),Dye(0x88a846));
        }
        B.Flush(); B.FlushMeadow();
    }
    // Old field boundaries break off before the loop or an approach.
    for(const V Anchor:{V(15300,7200,12),V(20900,4550,84),V(12600,10200,-42),
                        V(-17900,10500,72),V(-19700,9400,21),V(-20200,1420,138)})
    {
        for(int I=-9;I<10;++I)
        {
            const V Q=Anchor+Radial(Anchor.Z,I*118.);
            if(!OpenGround(Q,370) || Plants.FRand()<.16f) continue;
            V A=Ground(Q.X,Q.Y);
            Shale(B.Town,A,V(76,74,54),B.Stone*Plants.FRandRange(.6,1.13),I*11);
            Shale(B.Town,A+V(0,0,45),V(61,58,29),B.Stone*.78f,I*19);
            if(I%3) B.Town.Crown(A+V(6,4,58),V(56,53,17),B.Moss);
        }
        B.Flush();
    }
    for(const auto& Site:Windbell::Sites())
    {
        if(!Site.Plant()) continue;
        const bool Reeds=Site.Kind==Windbell::Rush;
        for(int I=0;I<15;++I)
        {
            const V Q=Site.P+Radial(89+I*11,Plants.FRandRange(203,349));
            if(FMath::Abs(Q.X-Windbell::Brook(Q.Y))<632) continue;
            const V A=Ground(Q.X,Q.Y);
            if(I%4==0) Shale(B.Town,A,V(54,44,26),B.Stone*(Reeds?.61f:.88f),I*21.);
            if(Reeds) B.Tuft(A,1.57,Plants,true);
            else CloverPatch(B,A,Plants,I%3);
        }
        B.Flush(); B.FlushMeadow();
    }
    for(int I=0;I<3;++I)
    {
        V Centre=Windbell::Clearings[I].Centre();
        for(int J=0;J<18;++J)
        {
            V P=Centre+Radial(39.+J*16.,1410.);
            V A=Ground(P.X,P.Y);
            if(I==0) for(int L=0;L<7;++L) Frond(B,A,L*53,72.,Dye(0x6f8b32));
            if(I==1) for(int L=0;L<6;++L) B.Tuft(A+Radial(60*L,28),1.67,Plants,true);
            if(I==2 && J%3) Shale(B.Town,A,V(106,81,62),Dye(0x736963),33*J);
        }
        B.Flush(); B.FlushMeadow();
    }
    // Crooked shoulder frames the casting. Keep its southeastern sightline and orbit clear.
    for(int I=0;I<24;++I)
    {
        const V Q=V(-20100,-14800,0)+Radial(185+I*5,Plants.FRandRange(1150,1910));
        if(Trail(Q)<270) continue;
        const V P=Ground(Q.X,Q.Y);
        Shale(B.Town,P,V(217,239,Plants.FRandRange(87,318)),Dye(0x91908a)*Plants.FRandRange(.61,1.16),I*31);
        B.Tuft(P+V(71,102,0),1.7,Plants);
    }
    for(int I=0;I<28;++I)
    {
        const V Q=V(-20100,-14800,0)+Radial(I*137,Plants.FRandRange(188,357));
        if(I%4) B.Tuft(Ground(Q.X,Q.Y),1.41,Plants);
        else Shale(B.Town,Ground(Q.X,Q.Y),V(59,52,43),B.Stone*.73f,23*I);
    }
    B.Flush(); B.FlushMeadow();
}

// Continuous overlapping spurs and high shoulders, with a saddle behind each
// brook outlet. Each sector shares its first row with the previous one.
void Skyline(FMarketBuilder& B)
{
    constexpr int Spokes=928,Steps=123;
    auto Sample=[](int I,int J)
    {
        const double A=(I%Spokes)*(2.*UE_DOUBLE_PI/Spokes), R=1.03+.018*J;
        const FVector2D P(FMath::Cos(A)*27000*R,FMath::Sin(A)*20000*R);
        auto Noise=[&](double Span){ return FMath::PerlinNoise2D(P/Span+FVector2D(4.9,1.3)); };
        const double Run=Noise(8770), Fold=Noise(2840), Ledge=Noise(871), Split=Noise(359);
        const double Cut=FMath::Square(1.-FMath::Abs(.74*Fold+.28*Ledge));
        const double Ridge=FMath::SmoothStep(1.34,2.09,R+.28*Run+.24*Fold);
        const double Crest=1.-FMath::Abs(FMath::Sin(A*8.+Run*2.1+Ledge*.12));
        const double Mass=7470+6270*Run+2030*Cut+3720*Crest+1030*Fold+355*Ledge+218*Split;
        const double Foothill=1890+1260*Fold+414*Ledge+165*Split;
        const double Z=FMath::Lerp(-1800.,FMath::Lerp(Foothill,Mass,Ridge),FMath::SmoothStep(1.08,1.42,R));
        return V(P,Z);
    };
    // Cache the grid. Adjacent triangles use the same normals through each pass.
    TArray<V> Grid; Grid.SetNumUninitialized(Spokes*(Steps+1));
    auto At=[&](int I,int J) -> V&
    {
        return Grid[((I+Spokes)%Spokes)*(Steps+1)+FMath::Clamp(J,0,Steps)];
    };
    for(int I=0;I<Spokes;++I)
        for(int J=0;J<=Steps;++J) At(I,J)=Sample(I,J);
    for(int K=0;K<16;++K)
    {
        const int First=K*Spokes/16;
        for(int I=First;I<=(K+1)*Spokes/16;++I)
        for(int J=0;J<=Steps;++J)
        {
            const V P=At(I,J);
            const V N=((At(I,J+1)-At(I,J-1))^(At(I+1,J)-At(I-1,J))).GetSafeNormal();
            const double Slope=FMath::Clamp(N.Z,0.,1.);
            const float Band=FMath::PerlinNoise2D(FVector2D(P.X*.39+P.Z,P.Y*.33-P.Z)/610.);
            const float Strata=FMath::Clamp(.48f+Band*.49f+float(Slope)*.21f,0.f,1.f);
            C Rock=FMath::Lerp(Dye(0x353b4a),Dye(0xa3a4a0),Strata);
            C Pasture=FMath::Lerp(Dye(0x213f3e),Dye(0x899454),float(FMath::SmoothStep(.64,.94,Slope+.23*Band)));
            C Tint=FMath::Lerp(Pasture,Rock,FMath::SmoothStep(2200.,4670.,P.Z+1107.*(1.-Slope)));
            const double Snow=FMath::SmoothStep(7640.,10130.,P.Z+1970*Band+2400*Slope)*FMath::SmoothStep(.23,.71,Slope);
            Tint=FMath::Lerp(Tint,Dye(0xd0dbe2),Snow);
            const int M=B.Town.Points.Num();
            B.Town.Vertex(P,N,Tint);
            if(I>First && J>0) B.Town.Indices.Append({M-Steps-2,M,M-Steps-1,M-Steps-2,M-1,M});
        }
        B.Town.FinishSince(0,FFacets::EFinish::Cliffs);
        B.Flush(nullptr,nullptr,false);
    }
}
