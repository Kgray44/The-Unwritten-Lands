#pragma once
#include "ExplorerSeat.h"

// Contact locations in the pose's tangent frame, in centimetres. Facing
// comes from the standing capsule. Neither a terrain tag nor a rock id
// grants a seat. The same physical checks apply at every contact.
namespace ExplorerSeat
{
constexpr double MinUp=.8660254037844386; // 30 degrees, also subject to walkability
enum Site { Hip, LeftHip, RightHip, BackEdge, Wrist, Palm,
    LeftHeel, LeftTread, RightHeel, RightTread, Count };
struct Spot { double X,Y; };
constexpr Spot Sites[Count]={
    {Back,0.},{Back-6.,-11.},{Back-6.,11.},{-47.,0.},{Back,28.},{-8.,33.5},
    {NearFoot,-19.},{39.,-21.},{FrontFoot,21.},{63.,24.}
};

inline bool Slope(double NormalZ)
{
    return std::isfinite(NormalZ) && NormalZ>=MinUp && NormalZ<=1.00001;
}

inline double CapsuleHeight(double Half,double Radius,double NormalZ)
{
    // A sphere tangent to an incline sits higher above the point directly
    // under its centre. Only the lower cap contributes the extra height.
    return Half+Radius*(1./std::max(MinUp,NormalZ)-1.);
}

inline bool Dry(bool Water,double Surface,double Height)
{
    return std::isfinite(Height) && (!Water || (std::isfinite(Surface) && Surface<=Height-1.));
}

struct Bedding
{
    double Offset[Count]{};
    double Heel[2]{}, Pitch[2]{}, Hand=0.;
    bool Fit()
    {
        for (double D:Offset) if (!std::isfinite(D)) return false;
        const double Base=Offset[Hip];
        if (std::abs(Base)>2.5 || std::abs(Offset[LeftHip]-Base)>2.5 ||
            std::abs(Offset[RightHip]-Base)>2.5 || std::abs(Offset[BackEdge]-Base)>5.) return false;
        Hand=.5*(Offset[Wrist]+Offset[Palm])-Base;
        if (std::abs(Hand)>3. || std::abs(Offset[Wrist]-Offset[Palm])>1.8) return false;
        for (int I=0;I<2;++I)
        {
            const int H=I ? RightHeel : LeftHeel, T=I ? RightTread : LeftTread;
            Heel[I]=Offset[H]-Base;
            const double Rise=Offset[T]-Offset[H];
            if (std::abs(Heel[I])>4. || std::abs(Rise)>3.5 || std::abs(Offset[T]-Base)>5.) return false;
            const double Run=std::hypot(Sites[T].X-Sites[H].X,Sites[T].Y-Sites[H].Y);
            Pitch[I]=std::atan2(Rise,Run)*57.29577951308232;
        }
        return true;
    }
};
}
