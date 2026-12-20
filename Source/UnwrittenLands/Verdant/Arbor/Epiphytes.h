#pragma once
#include "Litter.h"

namespace Verdant::Arbor::Epiphytes
{
// M_HerbWind class 0. Rigid nonblocking, no added offset or WPO.
// 455 always shares the exact transform of SM_Blowdown_Overturn (451).
// Require all three rectangular contact patches, including after edits.
// Never use 455 on another log or as an independent ground scatter.
struct Seat { double X,Y,Bottom,WoodMax; };
inline constexpr Seat Seats[]={{3.23,-.01,.385,.400},{4.13,-.03,.383,.399},{5.16,.03,.358,.381}};
inline constexpr double HalfX=.040, HalfY=.025, Top=.460;
inline constexpr unsigned Community=455, Host=451;
inline constexpr const char* AttachedMesh="SM_Epiphytes_Overturn";
inline constexpr unsigned AttachedTriangles[]={2578,1431,725,335};
inline constexpr unsigned AttachedVertices[]={2212,1041,550,252};
inline constexpr Litter::Profile Spall{456,"BarkSpall","picea_rubens","rotten",.115,.40,.003,.011,.043};
inline constexpr const char* GroundMesh="SM_Epiphytes_BarkSpall";
inline constexpr unsigned GroundTriangles[]={1320,720,450,240};
inline constexpr unsigned GroundVertices[]={1116,618,390,210};
inline constexpr double Screens[]={1.,.44,.22,.11};
}
