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

// The same rounded, teardrop and cut-glass profiles as the three
// miniatures on the belt. Local -X faces the customer at the counter.
inline void PotionFlask(FFacets& Mesh,V Foot,double Scale,int Shape,C Glass)
{
    const C Brass=Dye(0xf3c471), Pale=Dye(0xd1fbff);
    auto P=[&](double X,double Y,double Z) { return Foot+V(X,Y,Z)*Scale; };
    auto Band=[&](double Bottom,double Top,double A,double B,C Tint,int Sides=20)
    {
        Mesh.Ring(P(0,0,Bottom),A*Scale,B*Scale,(Top-Bottom)*Scale,Sides,Tint);
    };
    if(Shape<0)
    {
        Mesh.Gem(P(0,0,6.8),V(6.2,6.2,6.7)*Scale,Glass,24);
        Band(0,1,3.6,4.3,Brass);
    }
    else
    {
        const int Sides=Shape?8:16;
        Band(0,.7,4.9,5.4,Brass,Sides);
        Band(.7,Shape?9:6,5.4,5.65,Glass,Sides);
        Band(Shape?9:6,13,5.65,2.3,Glass,Sides);
    }
    Band(12.6,16,2.25,2.2,Glass);
    Band(14.8,15.5,2.6,2.6,Brass);
    Band(16,17.3,3,3,Brass);
    Band(17.3,20,1.8,2.2,Dye(0xb0794d));
    const double Front=Shape<0?-6.2:-5.55;
    for(int Side:{-1,1})
    {
        Mesh.Beam(P(-1,Side*2.2,15),P(Front,Side*.72,7.1),.29*Scale,Brass);
        Mesh.Gem(P(Front*.79,Side*2,8.9),V(.48,.41,1.26)*Scale,Pale,10);
    }
    Mesh.Gem(P(Front,0,6.7),V(.66,1.66,1.66)*Scale,Brass,14);
    if(Shape<0)
    {
        Mesh.Beam(P(Front-.7,-1,6.7),P(Front-.7,1,6.7),.5*Scale,Pale);
        Mesh.Beam(P(Front-.7,0,5.7),P(Front-.7,0,7.7),.5*Scale,Pale);
    }
    else Mesh.Gem(P(Front-.6,0,6.7),V(.44,.71,1.13)*Scale,Shape?Dye(0x94df77):Dye(0x56d4ff),8);
}
}
