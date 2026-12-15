#pragma once

#include "Facets.h"

namespace MarketArt
{
namespace Apothecary
{
inline const V Stall(-460,-1730,0);
inline constexpr double Yaw=-104;
inline const V Plaque(-125,252,175);
inline FTransform SignPose()
{
    const FRotator Facing(0,Yaw,0);
    return FTransform(Facing,Stall+Facing.RotateVector(Plaque));
}
}

// A round glass belly, neck, brass collar and cork. The stall and the
// apothecary's hand share the same silhouette and silver thread.
inline void ManaFlask(FFacets& Mesh,V Foot,double Scale,C Glass)
{
    const C Brass=Dye(0xf3c471), Silver=Dye(0xd1fbff);
    auto Band=[&](double Bottom,double Top,double A,double B,C Tint)
    {
        Mesh.Ring(Foot+V(0,0,Bottom*Scale),A*Scale,B*Scale,(Top-Bottom)*Scale,20,Tint);
    };
    Band(0,1,4,4.6,Brass);
    Mesh.Gem(Foot+V(0,0,6.8)*Scale,V(6.1,6.1,6.6)*Scale,Glass,24);
    Band(12.5,16,2.2,2.2,Glass);
    Band(16,17.6,3,3,Brass);
    Band(17.6,20,1.8,2.2,Dye(0xb0794d));
    Band(5.2,5.7,6.13,6.17,Silver);
    Band(6.2,6.9,6.22,6.22,Brass);
    for(int Side:{-1,1})
        Mesh.Gem(Foot+V(Side*5.1,-2,9.3)*Scale,V(.6,.77,1.45)*Scale,Silver,10);
}
}
