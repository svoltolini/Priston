#pragma once

// Portable, integer v1 catalogue. Scripts/Economy/export.cpp also compiles this
// file without Unreal. Ranks 1..66, levels 1..100, milliseconds, centimetres.
namespace Windbell
{
inline constexpr int HuntingMaps=20;
inline constexpr int Rank(int Map,int Local) { return 3*(Map-1)+Local; }
inline constexpr int Health(int R) { return 10+5*R+R*R; }
inline constexpr int Hit(int R) { return 1+2*R; }
inline constexpr int Reward(int R) { return 6+3*R+R*R/3; }
inline constexpr int Goal(int Level) { return 90+40*(Level-1)+10*(Level-1)*(Level-1); }
inline constexpr int Life(int Level) { return 68+12*Level; }
inline constexpr int Strength(int Level) { return 4+3*Level+Level*Level/10; }

inline constexpr int MaxLevel=100;
inline constexpr int StarDamage(int L) { return 4*Strength(L)+4; }
inline constexpr int PackHit(int R) { return (Hit(R)+2)/3; }
inline constexpr int Respawn(int R) { return R==9?240:R<=3?50:R<=6?68:90; }
inline constexpr int HuntRank(int Kind) { return Kind==10?3:Kind; }
}
namespace GuildRules
{
inline constexpr int Version=1, Standalone=12, Forge=2, Resale=1;
inline constexpr int Heal=40, BreadHP=15, BreadRES=25, Tonic=60, Mana=1;
inline constexpr int Pouch=2, Belt=6, Drain=14, Restore=7, Winded=30, Reserve=100;
inline constexpr int Run=385, Walk=190, Boots=110, Sprint=125;
inline constexpr int Cast=420, Basic=720, Star=760, Cooldown=3250, Radius=400;
inline constexpr int First=1100, Repeat=1150, FirstSpell=1360, RepeatSpell=1750;
inline constexpr int FirstPack=1400, Stagger=190, BiteMin=1650, BiteMax=2250;
inline constexpr int PackRest=105, HerbRest=180, KeepClear=1200, PackClear=2200;
inline constexpr int RestDelay=3000, RestTick=500, Road=10, Field=3;
inline constexpr int Cap(int Clasp) { return Clasp==6?3:Clasp==5?2:1; }
inline constexpr int PartyBonus(int N) { return N<=1?100:N<=5?100+20*(N-1):180; }
inline constexpr int Credit(int Gap) { return Gap<=4?100:Gap<=8?50:20; }
inline constexpr int FeeBps=400, TreasuryPct=30, Recipe=1, Errand=15;
struct Species { const char *Name,*Loot; int Coins; bool Caster; };
inline constexpr Species Beasts[]={
    {"Clover Knave","Clover knot",1,false},
    {"Orchard Guard","Pear seal",1,false},
    {"Thornshot","Briar seed",2,true},
    {"Briar Watch","Thorn ring",2,false},
    {"Reed Hexer","Reed mask",3,true},
    {"Brook Seer","Brook glass",4,true},
    {"Scale Warden","Ember scale",5,false},
    {"Bellscar Orc","Iron crest",6,false},
    {"Vale Wyrm","Wyrm heart",12,true},
    {"Bell Thief","Brass bell",2,false},
};
struct Item { const char *Name; int Cost; };
inline constexpr Item Goods[]={
    {"Life potion",1},
    {"Mana draught",1},
    {"Vigour tonic",1},
    {"Trail boots",3},
    {"Leather belt",2},
    {"Cloak clasp",2},
    {"Sunwell clasp",0},
    {"Rye loaf",1},
    {"Sunstone",0},
};
struct Circuit { const char* Name; int Length, Count, Kinds[22], Points[11][2]; };
inline constexpr Circuit Circuits[]={
    {"Pear Rows",288,10,{1,2,1,3,2,1,3,2,1,2},{{475,165},{487,112},{435,80},{390,118},{413,164}}},
    {"Clover Fold",287,10,{1,1,2,3,1,3,2,2,1,2},{{475,235},{477,290},{425,319},{383,272},{414,235}}},
    {"Hazel Rise",360,12,{3,3,4,3,6,4,4,3,6,4,2,3},{{316,160},{355,111},{324,57},{264,53},{236,104},{256,157}}},
    {"Reed Bend",359,12,{4,5,3,5,6,4,5,5,6,5,3,4},{{316,240},{352,286},{326,343},{265,351},{232,298},{259,248}}},
    {"Bellscar",705,22,{6,7,6,7,8,7,8,6,7,8,6,7,6,5,7,6,5,6,7,8,6,7},{{134,156},{168,104},{132,57},{74,98},{46,150},{41,207},
            {52,266},{94,318},{161,301},{148,243},{86,205}}},
};
inline constexpr int Packs[][3]={{295,105,3},{289,298,6},{101,260,7}};
}
