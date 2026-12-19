#pragma once
// Measured with Tools/Verdant/Biosphere/CopseAudit.py, all four tiers.
// M_HerbWind, tangent placement, uniform scale. Lengths in metres at unit size.
// Use TiltedM for exclusion, SupportM for ground contact. No added sink or body.
namespace Verdant::Biosphere::Copse
{
inline constexpr double MinScale=.8, MaxScale=1.08, MaxGrade=.32, ReliefM=.012;
struct Form
{
    unsigned Code;
    const char* Name;
    int StemClass;
    bool Fruit;
    double HeightM, SupportM, SweptM, TiltedM;
    unsigned Triangles[4];
};
inline constexpr Form Forms[]={
    {521,"Bluehill",1,true,0.57,0.05,0.58,0.70,{11936,6456,2575,1650}},
    {522,"Garnet",1,true,0.90,0.05,0.71,0.89,{9496,5000,1876,1428}},
    {523,"Greywand",1,false,0.90,0.05,0.66,0.86,{8292,4792,2137,1362}},
    {524,"HazelFan",1,false,1.28,0.05,0.87,1.16,{6780,3928,1746,1326}},
};
inline constexpr const Form* Find(unsigned code)
{
    return code>=521 && code<=524 ? &Forms[code-521] : nullptr;
}
}
