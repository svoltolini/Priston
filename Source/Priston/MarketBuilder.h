#pragma once

#include "MarketSquare.h"
#include "Facets.h"
#include "CivicSquare.h"

namespace MarketArt
{
struct FMarketBuilder
{
    FFacets Town, Waterways, Drifts;
    FFacets Luminous[int32(EMarketGlow::Count)];
    TArray<FMarketLight> Fixtures;
    FRandomStream Candle = FRandomStream(802); // Separate from the town layout seed.
    const C Iron = Dye(0x352e2a), Brass = Dye(0xb08348);

    FFacets& Glass(EMarketGlow Group)
    {
        auto& Parts = Luminous[int32(Group)];
        Parts.Frame = Town.Frame;
        return Parts;
    }

    void LightAt(V P, C Color, float Radius, float Peak, EMarketGlow Group)
    {
        Fixtures.Add(FMarketLight{Town.Frame.TransformPosition(P),Color,Radius,Peak,Group});
    }

    AMarketSquare& Owner;
    FRandomStream Dice;
    const C Oak, Pool;
    const C Stone = Dye(0xa99d88), Light = Dye(0xdccdb1), Sand = Dye(0xd0ad7a);
    const C Bronze = Dye(0x72472d), Dark = Dye(0x382925), Gold = Dye(0xd3a355);
    const C Linen = Dye(0xffe5b6), Jade = Dye(0x266c66), Poppy = Dye(0x9d3d33);
    const C Leaf = Dye(0x58713a), Moss = Dye(0x394e34);
    const bool bPlay;

    FMarketBuilder(AMarketSquare& InOwner, bool Play)
        : Owner(InOwner), Dice(Owner.Seed), Oak(Owner.Timber), Pool(Owner.Water), bPlay(Play) {}

    void Frame(V Location = V::ZeroVector, double Yaw = 0)
    {
        Town.Frame = FTransform(FRotator(0,Yaw,0),Location);
    }

    // Local -X faces the street. Distances in centimetres.
    void Solid(V P, V Size, bool bCamera=true, bool bWalkable=false, FName Site=NAME_None);
    void Build();
    void Vale();
    void BellPost(V P);
    void Interiors();
    // Supply final draw settings before registration to avoid rebuilding the proxy.
    UProceduralMeshComponent* Flush(UMaterialInterface* Surface=nullptr, const TArray<FVector2D>* UV=nullptr,
        bool bCastShadow=true, float CullDistance=0);
    void Starwater();
    void Court();
    void Paving();
    void Fountain();
    void Lantern(V P, double Scale, float Radius, float Peak);
    void Lamp(V P);
    void Drift(V P, double Radius);
    FFacets Sward;
    TArray<FVector2D> BladeUV;
    void Tuft(V P, double Size, FRandomStream& Field, bool Reeds=false);
    void FlushMeadow();
    void SnowCap(V P, double Scale);
    void Torch(V P);
    void FireBasket(V P);
    void Bench(V P, double Yaw);
    void Smithy();
    void Stall(V P, double Yaw, C Canvas, int Ware);
    enum class ETree { Mixed, Orchard, Linden, Pine, Poplar };
    void Tree(V P, float Size, ETree Kind=ETree::Mixed);
    void Barrel(V P, double Scale=1);
    void Crate(V P);
    void Cart(V P, double Yaw);
    void Planter(V P, int Count, C Bloom);
    void Ivy(V P, int Length);
    void Window(V P, C Shutter, bool Flowers);
    void Arch(V P, double Radius, double Thickness, C Tint, int Stones);
    void Entry(V P, C Wood, int Style);
    void TradeSign(V P, int Style);
    void PlaceModel(UStaticMesh* Asset, V P, double Yaw, V Scale, UMaterialInterface* Surface,
        USceneComponent* Parent=nullptr);
    void House(V Pos, double Yaw, int Style, double Width=620, bool Inner=true);
    void Spire(V P, double Radius, double Height, C Slate);
    void Tower(V P, double Radius, double Height, bool Belfry);
    void Landmarks();
    void CurtainWall();
    void FireCourt();
    void Canal();
    void MillCrossing();
    void Pottery();
    void Garden(V P, double Yaw, int Count);
    void LakeWard();
    void CivicWard();
    void College();
    void Inscribe(V Centre, FString Text, double Width, C Color);
    void Office(const CivicSquare::FOffice& Site);
    TArray<V> Flues;
    void LakesideHouse(V P, double Yaw, int Style);
    void Pier(V P);
    void Sailboat(V P, double Yaw, C Stripe);
    void Embankment(V A, V B, bool Lakeside);
    void PaveBanks();
    void Cobblestones(int Left, int Right, int Inland, int Shore, bool Bridge=false);
    void CellarRack();
    void Highlands();
};
}
