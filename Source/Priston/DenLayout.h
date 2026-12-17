#pragma once
// Version 2. Blender, the importer and the game read these inclusive frame ranges.
// Each stride is a fraction of the scaled model height. Anchors are bone names.
namespace Den
{
struct FTake { int Start,Length; };
inline constexpr FTake Watch{0,120};
inline constexpr FTake Patrol{121,32};
inline constexpr FTake Left{154,24};
inline constexpr FTake Right{179,24};
inline constexpr FTake Ready{204,48};
inline constexpr FTake Strike{253,32};
inline constexpr FTake Shift{286,32};
inline constexpr FTake Cast{319,32};
inline constexpr FTake Chase{352,20};
inline constexpr FTake Brake{373,12};
inline constexpr FTake Recoil{386,12};
inline constexpr FTake Fall{399,30};
inline constexpr int Impact=16;
inline constexpr float Rate=30;
struct FBody
{
    const TCHAR* Name;
    float Walk,Run,TurnAngle,StepTime,Reach;
    const TCHAR* Anchor;
};
inline constexpr FBody Bodies[]={
    {TEXT("CloverKnave"),.66f,1.f,90,1.067f,.5f,TEXT("HandR")},
    {TEXT("OrchardGuard"),.57f,1.04f,90,1.18f,.46f,TEXT("HandR")},
    {TEXT("Thornshot"),.69f,1.29f,90,.94f,.39f,TEXT("HandR")},
    {TEXT("BriarWatch"),.61f,1.08f,90,1.32f,.36f,TEXT("HandR")},
    {TEXT("ReedHexer"),.42f,.78f,90,.98f,.30f,TEXT("Head")},
    {TEXT("BrookSeer"),.60f,1.17f,90,1.13f,.44f,TEXT("HandL")},
    {TEXT("ScaleWarden"),.56f,1.12f,90,1.26f,.45f,TEXT("HandR")},
    {TEXT("BellscarOrc"),.63f,1.08f,90,1.57f,.535f,TEXT("HandR")},
    {TEXT("ValeWyrm"),.42f,.42f,45,1.84f,.55f,TEXT("Head")},
    {TEXT("BellThief"),.59f,1.03f,90,1.08f,.32f,TEXT("RightHand")}
};
}
