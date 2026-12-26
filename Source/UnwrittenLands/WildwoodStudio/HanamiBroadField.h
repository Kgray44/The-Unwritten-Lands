#pragma once
#include "HanamiMeadowEcotone.h"
#include <array>
#include <vector>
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
// Independent natural trial redistributes previously unspent core source
// budgets into 16 outer tiles. Aggregate maxima stay those of original 9.
inline constexpr unsigned TotalRoots=9*RootCap,TotalNear=9*NearTriangleCap,TotalTall=9*TallTriangleCap,OuterTiles=16;
struct Limits{unsigned Roots=RootCap,Near=NearTriangleCap,Tall=TallTriangleCap,Patches=PatchCap;};
inline constexpr Limits RemainingOuter(unsigned Roots,unsigned Near,unsigned Tall){
    if(Roots>TotalRoots||Near>TotalNear||Tall>TotalTall)return {0,0,0,0};
    return {std::min(256u,(TotalRoots-Roots)/OuterTiles),std::min(NearTriangleCap,(TotalNear-Near)/OuterTiles),
        std::min(TallTriangleCap,(TotalTall-Tall)/OuterTiles),1};
}
inline bool WideTile(int X,int Y,double CX,double CY){
    if(!std::isfinite(CX+CY))return false;
    return std::abs(double(X)-std::floor(CX/16.))<=2.&&std::abs(double(Y)-std::floor(CY/16.))<=2.;
}
inline const Source& ChooseOuter(double Roll,double Accent){
    // Actual inexpensive larger mid blades and three native taller forms,
    // preserving original native dimensions and source authored wind.
    return Roll<.76?Sources[3]:Sources[4+unsigned(std::min(2.,std::floor(3.*std::clamp(Accent,0.,1.))))];
}
inline bool Budget(unsigned Near,unsigned Tall,const Source& S,Limits L){
    return S.Tall?Tall<=L.Tall&&S.Triangles<=L.Tall-Tall:Near<=L.Near&&S.Triangles<=L.Near-Near;
}
// Real spatial rejection on oversampled displaced points, independent of
// candidate ordering, with exact unchanged 18cm heel-to-heel separation.
class RootGrid{
    static constexpr int N=90;
    struct Entry{double X,Y;int Next;};
    std::array<int,N*N> Head;
    std::vector<Entry> Points;
    static int Cell(double X){return int(std::floor(X/MinSeparationM));}
public:
    RootGrid(){Head.fill(-1);Points.reserve(RootCap);}
    bool CanPlace(double X,double Y)const{
        if(!std::isfinite(X+Y)||X<0.||Y<0.||X>=16.||Y>=16.)return false;
        const int CX=Cell(X),CY=Cell(Y);
        for(int J=std::max(0,CY-1);J<=std::min(N-1,CY+1);++J)for(int I=std::max(0,CX-1);I<=std::min(N-1,CX+1);++I)
            for(int K=Head[std::size_t(J*N+I)];K>=0;K=Points[std::size_t(K)].Next){
                const auto& P=Points[std::size_t(K)];const double DX=P.X-X,DY=P.Y-Y;
                if(DX*DX+DY*DY<MinSeparationM*MinSeparationM)return false;
            }
        return true;
    }
    bool Add(double X,double Y){
        if(!CanPlace(X,Y))return false;
        const auto I=std::size_t(Cell(Y)*N+Cell(X));const int K=int(Points.size());
        Points.push_back({X,Y,Head[I]});Head[I]=K;return true;
    }
};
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
