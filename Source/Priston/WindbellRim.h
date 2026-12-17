#pragma once

#include "CoreMinimal.h"

// One persistent treeline for the terrain, collision and player chart.
// Samples run clockwise from East Bell in the 540 x 400 m survey frame.
// The long NW shoulder shelters the fallen bell. Two cuts follow the brook.
namespace Windbell::Rim
{
inline constexpr double Profile[]={
    0.980, 0.966, 0.917, 0.971, 1.026, 1.047, 1.011, 0.913, 0.973, 1.003, 0.905, 0.955,
    0.974, 0.946, 0.918, 0.995, 0.909, 0.991, 1.049, 1.016, 0.961, 0.967, 1.013, 0.962,
    0.961, 0.985, 0.944, 0.977, 0.967, 1.052, 1.146, 1.109, 0.988, 0.918, 0.951, 0.973,
    0.967, 0.929, 0.995, 1.025, 0.924, 0.982, 1.048, 1.091, 1.093, 1.008, 0.922, 0.941
};
inline constexpr int Count=UE_ARRAY_COUNT(Profile), Sections=Count*8;
inline constexpr double East=27000., South=20000.;

inline double Radius(double Phase)
{
    // Periodic Catmull-Rom interpolation keeps the tangent continuous at East Bell.
    const int I=FMath::FloorToInt(Phase);
    const double T=Phase-I;
    auto At=[I](int N){ return Profile[(I+N+Count)%Count]; };
    const double A=At(-1), B=At(0), C=At(1), D=At(2);
    return B+.5*T*(C-A+T*(2*A-5*B+4*C-D+T*(3*(B-C)+D-A)));
}

inline FVector2D Point(double Section)
{
    const double Angle=Section*(2.*UE_DOUBLE_PI/Sections);
    return FVector2D(East*FMath::Cos(Angle),South*FMath::Sin(Angle))*Radius(Section*Count/Sections);
}

// Signed radial clearance in cm. Positive inside, zero at the tree line.
inline double Margin(double X,double Y)
{
    const double A=X/East,B=Y/South;
    const double Phase=FMath::Atan2(B,A)*(Count/(2.*UE_DOUBLE_PI));
    const double R=FMath::Sqrt(A*A+B*B);
    return R>0 ? (Radius(Phase)-R)*FMath::Sqrt(X*X+Y*Y)/R : South;
}
}
