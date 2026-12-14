#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

// Flat-shaded primitives, authored in centimetres. One draw section per moving part.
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
    struct FGrain { int32 Start; V Axis; };
    TArray<FGrain> Grains;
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

    // Hold the long grain parallel to the plank even on sloping rafters.
    void Plank(V P, V Size, C Color, FRotator Rotation = FRotator::ZeroRotator)
    {
        const V Axis = Size.Z >= FMath::Max(Size.X,Size.Y) ? V::UpVector :
            Size.X >= Size.Y ? V::ForwardVector : V::RightVector;
        Grains.Add({Points.Num(),Frame.TransformVectorNoScale(Rotation.RotateVector(Axis))});
        Box(P,Size,Color,Rotation);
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
        auto Radial = [Sides,Aspect](int32 I) {
            const double A = (I+.5)*2*UE_DOUBLE_PI/Sides;
            return V(FMath::Cos(A)*Aspect, FMath::Sin(A), 0);
        };
        for (int32 I=0; I<Sides; ++I)
        {
            const V A = Radial(I), B = Radial(I+1);
            if (R1 > 0)
            {
                Quad(P+A*R0, P+B*R0, Top+B*R1, Top+A*R1, Color);
                Face(Top, Top+A*R1, Top+B*R1, Color);
            }
            else Face(P+A*R0, P+B*R0, Top, Color);
            Face(P, P+B*R0, P+A*R0, Color);
        }
    }

    void Gem(V P, V Radius, C Color, int32 N=7)
    {
        auto Point = [&](int32 I, int32 J) {
            const double Angle = (I + (J%2)*.35)*2*UE_DOUBLE_PI/N;
            const double Lat = J*UE_DOUBLE_PI/5 - .5*UE_DOUBLE_PI;
            return P + Radius*V(FMath::Cos(Angle)*FMath::Cos(Lat),
                FMath::Sin(Angle)*FMath::Cos(Lat), FMath::Sin(Lat));
        };
        for (int32 J=0; J<5; ++J)
        {
            for (int32 I=0; I<N; ++I)
            {
                V A=Point(I,J), B=Point(I+1,J), D=Point(I+1,J+1), E=Point(I,J+1);
                if (J>0) Face(A,B,D,Color);
                if (J<4) Face(A,D,E,Color);
            }
        }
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
            for (const auto& Grain : Grains)
            {
                // A box has six quads. Leave end grain in the stone projection.
                for (int32 I=Grain.Start; I<Grain.Start+24; ++I)
                {
                    const V Cross=Normals[I]^Grain.Axis;
                    if (Cross.SizeSquared()>.5)
                        UV[I]=FVector2D((Points[I]|Grain.Axis)*.32,(Points[I]|Cross)*5.8);
                }
            }
        }
        check(!ExplicitUV || ExplicitUV->Num()==Points.Num());
        Mesh->CreateMeshSection_LinearColor(0, Points, Indices, Normals, ExplicitUV ? *ExplicitUV : UV, Colors, {}, false, false);
        Mesh->SetMaterial(0, Paint);
    }
};
}
