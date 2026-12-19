#pragma once
#include "ReelAssembly.h"

namespace Ingenuity::Reel
{
// Integral mount identity is device + catalog + socket + index. It survives
// a change of consumables. The host still checks the live build revision.
// Axles are parallel to local +Y with bearings 0 and 1 on -Y and +Y.
// The fairlead and head share the +X line datum. Radii are in cm.
enum class Socket {Drive,Brake,InputBearing,OutputBearing,Clutch,Fairlead,Head};
enum class Joint {KeyedShaft,Bearing,LineGuide,Shank};
struct Mount
{
    Id Device=0,CatalogVersion=0;
    Socket Place{};
    Joint Type{};
    unsigned Index=0;
    double RadiusCm=0.;
    bool Integral=false;
    bool operator==(const Mount&) const=default;
};

// Projection only. Use the installed or proposed report, never a client
// descriptor as authorization to equip a part. These sockets are fixed in
// the field chassis. A rejected fit never receives a catalog stamp.
inline Mount Fixed(const Report& R,Socket Place,unsigned Index=0)
{
    const auto& C=Field();
    if (!R.Device || !R.Revision || R.CatalogVersion!=C.Version || R.Motor.Device!=R.Device ||
        R.Motor.Revision!=R.Revision || !R.Motor.Owner || !R.Motor.Valid()) return {};
    const auto& F=C.Chassis;
    Mount M{R.Device,C.Version,Place,Joint::KeyedShaft,Index,.5*F.ShaftCm,true};
    switch (Place)
    {
    case Socket::InputBearing:
    case Socket::OutputBearing:M.Type=Joint::Bearing;break;
    case Socket::Drive:
    case Socket::Brake:
    case Socket::Clutch:break;
    case Socket::Fairlead:M.Type=Joint::LineGuide;M.RadiusCm=50.*F.FairleadM;break;
    case Socket::Head:M.Type=Joint::Shank;M.RadiusCm=F.HeadShankRadiusCm;break;
    default:return {};
    }
    if (Index>(M.Type==Joint::Bearing ? 1u : 0u) || !Detail::Number(M.RadiusCm,1.e-7)) return {};
    return M;
}
inline Mount Fixed(const Build& B,Socket Place,unsigned Index=0)
{
    return Fixed(Inspect(Field(),B),Place,Index);
}
inline bool Matches(const Report& R,const Mount& M)
{
    return M.Integral && M==Fixed(R,M.Place,M.Index);
}
}
