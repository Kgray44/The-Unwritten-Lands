#pragma once
#include "HanamiMeadowEcotone.h"
#include <array>
namespace WildwoodStudio::HanamiBroadField
{
// Actual original grass_medium_01 opaque glTF triangle-projection audit
// (aed63929... source glTF, f4587cab... bin). Raw top triangle union per
// source is an upper-bound sum when repeated, not measured optical cover.
// Use original native-scale broad/medium/tall species variants, no tint.
struct Source{unsigned Variant,Triangles;double ProjectionM2,WidthM,DepthM,HeightM;bool Tall;};
inline constexpr std::array<Source,7> Sources{{
 {0,6422,.021268950357558523,.317009,.326559,.146689,false},
 {1,4626,.018395967141737416,.284097,.275740,.169263,false},
 {2,5945,.014798950258469758,.278791,.255070,.142347,false},
 {3,2287,.009218860900097617,.215615,.221378,.217744,false},
 {8,290,.0022804323157949245,.160956,.158531,.322546,true},
 {9,310,.0019984220148548033,.149948,.134790,.285664,true},
 {10,340,.002210028446700114,.153031,.128157,.236256,true}
}};
inline constexpr unsigned PatchCap=3,RootCap=640,NearTriangleCap=1600000,TallTriangleCap=90000;
inline constexpr double PatchM=4.,PitchM=.20,MinSeparationM=.18,HeelM=.09;
inline constexpr unsigned PerPatchMinimum=96;
inline constexpr double MinProjectionRatio=.10;
inline constexpr const Source* Find(unsigned Variant){for(const auto& S:Sources)if(S.Variant==Variant)return &S;return nullptr;}
inline const Source& Choose(double Roll,double Accent){
    // Mid blades are less costly, tall authentic variants break the silhouette
    // rather than uniformly upscaling low clumps. Ground palette is unchanged.
    if(Roll<.10)return Sources[0];
    if(Roll<.28)return Sources[1];
    if(Roll<.35)return Sources[2];
    if(Roll<.77)return Sources[3];
    return Sources[4+unsigned(std::min(2.,std::floor(3.*std::clamp(Accent,0.,1.))))];
}
inline bool PilotTile(int X,int Y,double CX,double CY){
    if(!std::isfinite(CX+CY))return false;
    return std::abs(double(X)-std::floor(CX/16.))<=1.&&std::abs(double(Y)-std::floor(CY/16.))<=1.;
}
// Separate supplemental admission: never borrow canonical or V9 capacity.
inline constexpr bool NativeBudget(std::size_t Total,std::size_t Sward,std::size_t Field,unsigned OrdinaryCap,unsigned SwardCap,
    bool FieldScope,unsigned Near,unsigned Tall,unsigned Patches){
    if(Sward>Total||Field>Total-Sward||Sward>SwardCap||Total-Sward-Field>OrdinaryCap)return false;
    if(!Field)return Near==0&&Tall==0&&Patches==0;
    return FieldScope&&Field<=RootCap&&Near<=NearTriangleCap&&Tall<=TallTriangleCap&&
        Patches>0&&Patches<=PatchCap&&Field>=std::size_t(Patches)*PerPatchMinimum;
}
inline bool Budget(unsigned Near,unsigned Tall,const Source& S){
    return S.Tall?Tall<=TallTriangleCap&&S.Triangles<=TallTriangleCap-Tall:Near<=NearTriangleCap&&S.Triangles<=NearTriangleCap-Near;
}
}
