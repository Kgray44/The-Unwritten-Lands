#pragma once

namespace Verdant::Biosphere::Vale
{
// Recipe revision 1, from Tools/Verdant/Biosphere/Vale.json. Decorative
// static meshes under /Game/UnwrittenLands/Verdant/Biosphere/SM_Vale_<Name>.
// RootM covers buried terminal rings. SupportM covers all near-plane faces.
// SweptRadiusM includes lean. TiltedRadiusM additionally bounds grade .61.
// Horizontal lengths multiply by Size, vertical burial by Tall.
// Caps assume M_HerbWind and Size .54..1.4384, Tall/Size .84..1.19.
struct Form
{
    unsigned Code;
    const char* Name;
    int StemClass;
    double TiltedRadiusM,SupportM,SweptRadiusM,RootM,BuriedM;
    unsigned Triangles[4];
};
inline constexpr Form Forms[]={
    {501,"SpringVase",3,0.570,0.070,0.400,0.010,0.079,{7654,1834,882,296}},
    {502,"HollowVase",3,0.510,0.070,0.460,0.010,0.079,{5956,1418,678,234}},
    {503,"CopperCurl",3,0.300,0.050,0.260,0.010,0.079,{5108,1282,608,265}},
    {504,"ForkedFan",3,0.400,0.060,0.300,0.010,0.079,{2630,1190,756,228}},
    {505,"HoneyRay",1,0.360,0.090,0.170,0.010,0.079,{3114,1174,362,250}},
    {506,"AmberRay",1,0.290,0.080,0.150,0.010,0.079,{2896,1028,282,182}},
    {507,"MistBell",1,0.320,0.090,0.200,0.010,0.079,{2208,1408,490,310}},
    {508,"TideBell",1,0.240,0.080,0.160,0.010,0.079,{1689,1077,375,237}},
    {509,"VioletSpire",1,0.510,0.120,0.220,0.010,0.079,{3542,1434,648,402}},
    {510,"SnowStar",1,0.120,0.060,0.080,0.010,0.079,{2490,1234,424,332}},
    {511,"SilverAir",2,0.550,0.170,0.220,0.030,0.060,{2810,1450,322,254}},
    {512,"AutumnAir",2,0.510,0.200,0.300,0.030,0.060,{1924,996,224,176}},
    {513,"SeaComb",2,0.530,0.200,0.280,0.030,0.059,{1818,912,339,249}},
    {514,"PaleComb",2,0.450,0.240,0.250,0.030,0.060,{1138,458,162,118}},
    {515,"BronzeDrop",2,0.470,0.280,0.290,0.030,0.060,{2888,754,263,229}},
    {516,"GreenDrop",2,0.370,0.160,0.230,0.030,0.060,{1786,476,163,137}},
    {517,"HillTuft",2,0.180,0.170,0.170,0.030,0.060,{608,352,112,80}},
    {518,"LowTuft",2,0.140,0.130,0.130,0.030,0.060,{456,264,84,60}}
};

constexpr const Form* Find(unsigned code)
{
    for (const auto& f:Forms) if (f.Code==code) return &f;
    return nullptr;
}
}
