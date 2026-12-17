#pragma once
#include "Facets.h"

namespace MarketArt
{
inline void TrailBoot(FFacets& Mesh,V B,double Scale)
{
    const C Leather=Dye(0x884227), Sole=Dye(0x321e18), Brass=Dye(0xe8b456);
    auto Block=[&](V P,V Size,C Tint,double Bevel)
    {
        Mesh.RoundedBox(B+P*Scale,Size*Scale,Tint,Bevel*Scale);
    };
    Block(V(-4,0,2),V(29,13,4),Sole,1.9);
    Block(V(-4,0,6),V(28,13.4,8),Leather,3.8);
    for(int I=0;I<2;++I)
    {
        const V Foot=B+V(2,0,6+I*19)*Scale;
        Mesh.Ring(Foot,(I?8:6.5)*Scale,8*Scale,(I?5:19)*Scale,18,I?Sole:Leather);
    }
    Block(V(-6,0,27),V(2,6,3),Brass,.75);
    for(int K=0;K<4;++K) Block(V(-5,K%2?1:-1,12+3*K),V(3,5,.95),Sole,.39);
}

inline void SunPin(FFacets& Mesh,V Mid,double Scale)
{
    const C Gold=Dye(0xffc156);
    for(int K=0;K<8;++K)
    {
        V Ray=V(0,0,K%2?7:9).RotateAngleAxis(K*45.,V::ForwardVector);
        Mesh.Beam(Mid,Mid+Ray*Scale,Scale*1.62,Gold);
    }
    Mesh.Gem(Mid,V(2,5.6,5.6)*Scale,Gold,20);
    Mesh.Gem(Mid,V(2.6,3.8,3.8)*Scale,Dye(0x19b5aa),16);
}
}
