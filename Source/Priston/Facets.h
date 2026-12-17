#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

// Hard-edged joinery and smooth, turned profiles, authored in centimetres. One draw section per moving part.
namespace MarketArt
{
using V = FVector;
using C = FLinearColor;

inline C Dye(uint32 Hex)
{
    return C::FromSRGBColor(FColor((Hex >> 16) & 255, (Hex >> 8) & 255, Hex & 255));
}

struct FFacets
{
    TArray<V> Points, Normals;
    TArray<int32> Indices;
    TArray<C> Colors;
    struct FGrain { int32 Start, End; V Axis; };
    struct FStrip { int32 Start; FVector2D From, Span; };
    TArray<FStrip> Strips;
    TArray<FGrain> Grains;
    // Keep one planar texture projection per face even where the lighting
    // normals interpolate across it. Otherwise UVs jump at a 45-degree slope.
    struct FChart { int32 Start, End; V Normal; };
    TArray<FChart> Charts;
    void RoundQuad(V A,V B,V D,V E,C Tint,V NA,V NB)
    {
        RoundQuad(A,B,D,E,Tint,NA,NB,NB,NA);
    }
    void RoundQuad(V A,V B,V D,V E,C Tint,V NA,V NB,V ND,V NE)
    {
        const int Start=Points.Num();
        Quad(A,B,D,E,Tint);
        Charts.Add({Start,Start+4,Normals[Start]});
        Normals[Start]=Frame.TransformVectorNoScale(NA);
        Normals[Start+1]=Frame.TransformVectorNoScale(NB);
        Normals[Start+2]=Frame.TransformVectorNoScale(ND);
        Normals[Start+3]=Frame.TransformVectorNoScale(NE);
    }
    FTransform Frame = FTransform::Identity;

    void Vertex(V Point, V Normal, C Color)
    {
        Points.Add(Frame.TransformPosition(Point));
        Normals.Add(Frame.TransformVectorNoScale(Normal));
        Color.A = 1;
        Colors.Add(Color);
    }

    void Face(V A, V B, V D, C Color, const V* E = nullptr)
    {
        const V N = ((B-A) ^ (D-A)).GetSafeNormal();
        const int32 I = Points.Num();
        Vertex(A, N, Color);
        Vertex(B, N, Color);
        Vertex(D, N, Color);
        Indices.Append({I, I+2, I+1});
        if (E)
        {
            Vertex(*E, N, Color);
            Indices.Append({I, I+3, I+2});
        }
    }

    void Quad(V A, V B, V D, V E, C Color) { Face(A, B, D, Color, &E); }

    void Box(V P, V Size, C Color, FRotator Rotation = FRotator::ZeroRotator)
    {
        const FQuat Q = Rotation.Quaternion();
        const V X = Q.GetAxisX() * Size.X * .5;
        const V Y = Q.GetAxisY() * Size.Y * .5;
        const V Z = Q.GetAxisZ() * Size.Z * .5;
        Quad(P-X-Y+Z, P+X-Y+Z, P+X+Y+Z, P-X+Y+Z, Color);
        Quad(P-X+Y-Z, P+X+Y-Z, P+X-Y-Z, P-X-Y-Z, Color);
        Quad(P-X-Y-Z, P+X-Y-Z, P+X-Y+Z, P-X-Y+Z, Color);
        Quad(P+X+Y-Z, P-X+Y-Z, P-X+Y+Z, P+X+Y+Z, Color);
        Quad(P+X-Y-Z, P+X+Y-Z, P+X+Y+Z, P+X-Y+Z, Color);
        Quad(P-X+Y-Z, P-X-Y-Z, P-X-Y+Z, P-X+Y+Z, Color);
    }

    // Inset the eight corners and wrap a round-over around them. Each broad
    // face stays flat right up to its tangent line. Small bevels share the
    // same 24 vertices as a box, larger ones add a sample at 45 degrees.
    void RoundedBox(V P, V Size, C Color, double Radius, FRotator Rotation = FRotator::ZeroRotator)
    {
        const V Half=Size*.5;
        const double R=FMath::Min(Radius,Half.GetMin()*.82);
        if(R<=.001) { Box(P,Size,Color,Rotation); return; }
        const FQuat Q=Rotation.Quaternion();
        const int Base=Points.Num(), Stride=R>1.65 ? 6 : 3;
        for(int Corner=0;Corner<8;++Corner)
        {
            const V Sign(Corner&1 ? 1 : -1,Corner&2 ? 1 : -1,Corner&4 ? 1 : -1);
            const V Center=(Half-V(R))*Sign;
            for(int Axis=0;Axis<Stride;++Axis)
            {
                V N=Axis<3 ? V::ZeroVector : Sign;
                N[Axis%3]=Axis<3 ? Sign[Axis%3] : 0.;
                if(Axis>=3) N*=UE_DOUBLE_INV_SQRT_2;
                Vertex(P+Q.RotateVector(Center+N*R),Q.RotateVector(N),Color);
            }
        }
        auto Id=[&](int K,int A){return Base+Stride*K+A;};
        auto Tri=[&](int A,int B,int D)
        {
            if((((Points[B]-Points[A])^(Points[D]-Points[A]))|Normals[A])>0.) Swap(B,D);
            Indices.Append({A,B,D});
        };
        auto Patch=[&](int A,int B,int D,int E){Tri(A,B,D); Tri(A,D,E);};
        for(int Axis=0;Axis<3;++Axis)
        {
            const int U=(Axis+1)%3, W=(Axis+2)%3;
            for(int K : {0,1<<Axis})
                Patch(Id(K,Axis),Id(K|(1<<U),Axis),Id(K|(1<<U)|(1<<W),Axis),Id(K|(1<<W),Axis));
            for(int K=0;K<8;++K) if(!(K&(1<<Axis)))
            {
                const int Other=K|(1<<Axis);
                auto Edge=[&](int A,int B){Patch(Id(K,A),Id(Other,A),Id(Other,B),Id(K,B));};
                if(Stride==3) Edge(U,W);
                else { Edge(U,3+Axis); Edge(3+Axis,W); }
            }
        }
        for(int K=0;K<8;++K)
        {
            const int A=Id(K,0);
            if(Stride==3) Tri(A,A+1,A+2);
            else
            {
                Tri(A,A+4,A+5); Tri(A+1,A+5,A+3);
                Tri(A+2,A+3,A+4); Tri(A+3,A+4,A+5);
            }
        }
    }

    // Hold the long grain parallel to the plank even on sloping rafters.
    void Plank(V P, V Size, C Color, FRotator Rotation = FRotator::ZeroRotator)
    {
        const V Axis = Size.Z >= FMath::Max(Size.X,Size.Y) ? V::UpVector :
            Size.X >= Size.Y ? V::ForwardVector : V::RightVector;
        const int Start=Points.Num();
        if(Size.GetMin()>=8) RoundedBox(P,Size,Color,FMath::Min(1.35,Size.GetMin()*.12),Rotation);
        else Box(P,Size,Color,Rotation);
        Grains.Add({Start,Points.Num(),Frame.TransformVectorNoScale(Rotation.RotateVector(Axis))});
        FinishSince(Start,EFinish::Timber);
    }

    // M_Sunwell reads vertex alpha as a surface tag on opaque sections.
    enum class EFinish : uint8 { Timber=1, Cliffs=2, Iron=3 };
    void FinishSince(int32 Start,EFinish Finish)
    {
        for(int32 K=Start;K<Colors.Num();++K) Colors[K].A=.25f*int(Finish);
    }

    void Rafter(V A, V B, double Width, C Color)
    {
        Plank((A+B)*.5,V((B-A).Size(),Width,Width),Color,(B-A).Rotation());
    }

    void Beam(V A, V B, double Width, C Color)
    {
        Box((A+B)*.5, V((B-A).Size(), Width, Width), Color, (B-A).Rotation());
    }

    // Horizontal rings form chamfers, tapered posts, bowls, clothing and foliage.
    void Ring(V P, double R0, double R1, double H, int32 Sides, C Color, double Aspect = 1.0)
    {
        const V Top = P + V(0,0,H);
        const bool Smooth=Sides>=7 && H>0 && Aspect>0;
        auto Slope=[&](V D)
        {
            return V(D.X/(Aspect*Aspect),D.Y,(R0-R1)/H).GetSafeNormal();
        };
        auto Radial = [Sides,Aspect](int32 I) {
            const double A = (I+.5)*2*UE_DOUBLE_PI/Sides;
            return V(FMath::Cos(A)*Aspect, FMath::Sin(A), 0);
        };
        for (int32 I=0; I<Sides; ++I)
        {
            const V A = Radial(I), B = Radial(I+1);
            if (R1 > 0)
            {
                if(Smooth) RoundQuad(P+A*R0,P+B*R0,Top+B*R1,Top+A*R1,Color,Slope(A),Slope(B));
                else Quad(P+A*R0, P+B*R0, Top+B*R1, Top+A*R1, Color);
                Face(Top, Top+A*R1, Top+B*R1, Color);
            }
            else
            {
                const int Start=Points.Num();
                Face(P+A*R0, P+B*R0, Top, Color);
                if(Smooth)
                {
                    Charts.Add({Start,Start+3,Normals[Start]});
                    Normals[Start]=Frame.TransformVectorNoScale(Slope(A));
                    Normals[Start+1]=Frame.TransformVectorNoScale(Slope(B));
                }
            }
            Face(P, P+B*R0, P+A*R0, Color);
        }
    }

    void Gem(V P, V Radius, C Color, int32 N=7)
    {
        // Ellipsoid normals come from its gradient. Reuse each ring
        // across the two adjacent bands, with single vertices at the poles.
        const int Loops=N>=16?14:N>=9?9:5;
        const int Base=Points.Num();
        const int Bands=(Loops-1)*N;
        Vertex(P-V(0,0,Radius.Z),-V::UpVector,Color);
        for(int J=1;J<Loops;++J)
        {
            const double Lat=J*UE_DOUBLE_PI/Loops-.5*UE_DOUBLE_PI;
            for(int I=0;I<N;++I)
            {
                const double A=(I+(J%2)*.35)*2*UE_DOUBLE_PI/N;
                const V D(FMath::Cos(A)*FMath::Cos(Lat),FMath::Sin(A)*FMath::Cos(Lat),FMath::Sin(Lat));
                const V Normal=(D/Radius.ComponentMax(V(.0001))).GetSafeNormal();
                Vertex(P+Radius*D,Normal,Color);
            }
        }
        Vertex(P+V(0,0,Radius.Z),V::UpVector,Color);
        for(int I=0;I<N;++I)
        {
            const int A=Base+1+I, B=Base+1+(I+1)%N;
            Indices.Append({Base,A,B});
            for(int K=0;K<Bands-N;K+=N)
                Indices.Append({A+K,B+K+N,B+K,A+K,A+K+N,B+K+N});
            Indices.Append({A+Bands-N,Base+Bands+1,B+Bands-N});
        }
        Charts.Add({Base,Points.Num(),V::UpVector});
    }

    void Crown(V P, V Radius, C Color)
    {
        const int32 Start=Points.Num();
        Gem(P,Radius,Color,8);
        const V Center=Frame.TransformPosition(P);
        for (int32 I=Start;I<Points.Num();++I)
        {
            V Direction=(Points[I]-Center).GetSafeNormal();
            Normals[I]=(Direction+V(0,0,.3)).GetSafeNormal();
            Colors[I]*=float(.94+.35*Direction.Z);
        }
    }

    void Upload(UProceduralMeshComponent* Mesh, UMaterialInterface* Paint, bool Shadow = true, bool Weathered = false,
        const TArray<FVector2D>* ExplicitUV = nullptr) const
    {
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(Shadow);
        TArray<FVector2D> UV;
        if (Weathered)
        {
            UV.Reserve(Points.Num());
            for (int32 I=0; I<Points.Num(); ++I)
            {
                const V N=Normals[I].GetAbs(), P=Points[I];
                if (N.Z >= FMath::Max(N.X,N.Y)) UV.Emplace(P.X,P.Y);
                else UV.Emplace(N.X>N.Y ? P.Y : P.X,P.Z);
            }
            for(const auto& Chart:Charts)
            {
                const V N=Chart.Normal.GetAbs();
                for(int I=Chart.Start;I<Chart.End;++I)
                {
                    const V P=Points[I];
                    UV[I]=N.Z>=FMath::Max(N.X,N.Y) ? FVector2D(P.X,P.Y):FVector2D(N.X>N.Y?P.Y:P.X,P.Z);
                }
            }
            for(const auto& Strip:Strips)
            {
                const int I=Strip.Start;
                UV[I]=Strip.From;
                UV[I+1]=Strip.From+FVector2D(0,Strip.Span.Y);
                UV[I+2]=Strip.From+Strip.Span;
                UV[I+3]=Strip.From+FVector2D(Strip.Span.X,0);
            }
            for (const auto& Grain : Grains)
            {
                // Leave end grain in the stone projection.
                for (int32 I=Grain.Start; I<Grain.End; ++I)
                {
                    const V Cross=Normals[I]^Grain.Axis;
                    if (Cross.SizeSquared()>.5)
                        UV[I]=FVector2D((Points[I]|Grain.Axis),(Points[I]|Cross));
                }
            }
        }
        check(!ExplicitUV || ExplicitUV->Num()==Points.Num());
        Mesh->CreateMeshSection_LinearColor(0, Points, Indices, Normals, ExplicitUV ? *ExplicitUV : UV, Colors, {}, false, false);
        Mesh->SetMaterial(0, Paint);
    }
};
}
