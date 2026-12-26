#pragma once
#include "HanamiLitterFootprintData.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <vector>
namespace WildwoodStudio::DenseLitter::Footprints {
struct Point{double X,Y,Z;};
inline constexpr double GapM=.004;
inline constexpr int WorldWidth=400; // one signed four-metre owner tile at 1 cm
using LocalCells=std::map<std::pair<int,int>,std::pair<int,int>>; // (Y,X) sorted intentionally
inline bool TriangleCell(const std::array<Point,3>& T,int X,int Y){
    const double CX=(X+.5)*PitchM,CY=(Y+.5)*PitchM,H=.5*PitchM+SourcePaddingM;
    for(unsigned I=0;I<3;++I){const auto& A=T[I];const auto& B=T[(I+1)%3];const double NX=B.Y-A.Y,NY=A.X-B.X;
        double Lo=1.e99,Hi=-1.e99;for(const auto& P:T){const double D=NX*(P.X-CX)+NY*(P.Y-CY);Lo=std::min(Lo,D);Hi=std::max(Hi,D);}
        const double R=H*(std::abs(NX)+std::abs(NY));if(Lo>R||Hi< -R)return false;}
    return true;
}
inline bool RasterTriangle(const std::array<Point,3>& T,LocalCells& Out){
    double LX=1.e99,LY=1.e99,LZ=1.e99,HX=-1.e99,HY=-1.e99,HZ=-1.e99;
    for(const auto& P:T){if(!std::isfinite(P.X+P.Y+P.Z)||std::abs(P.X)+std::abs(P.Y)+std::abs(P.Z)>.8)return false;LX=std::min(LX,P.X);LY=std::min(LY,P.Y);LZ=std::min(LZ,P.Z);HX=std::max(HX,P.X);HY=std::max(HY,P.Y);HZ=std::max(HZ,P.Z);}
    const int Z0=int(std::floor((LZ-SourcePaddingM)*1000.)),Z1=int(std::ceil((HZ+SourcePaddingM)*1000.));
    for(int Y=int(std::floor((LY-SourcePaddingM)/PitchM));Y<=int(std::floor((HY+SourcePaddingM)/PitchM));++Y)
        for(int X=int(std::floor((LX-SourcePaddingM)/PitchM));X<=int(std::floor((HX+SourcePaddingM)/PitchM));++X)if(TriangleCell(T,X,Y)){
            auto [It,New]=Out.try_emplace({Y,X},std::pair{Z0,Z1});if(!New){It->second.first=std::min(It->second.first,Z0);It->second.second=std::max(It->second.second,Z1);}}
    return true;
}
inline std::uint64_t CellDigest(const LocalCells& C){std::uint64_t H=UINT64_C(14695981039346656037);for(const auto& [At,Z]:C){(void)Z;for(int V:{At.second,At.first})H=(H^std::uint32_t(V))*UINT64_C(1099511628211);}return H;}
inline bool ExactLod(const Shape& S,unsigned LOD,unsigned Triangles,const LocalCells& C){
    if(LOD>=S.Lods.size()||Triangles!=S.Lods[LOD].Triangles||C.size()!=S.Lods[LOD].Cells||CellDigest(C)!=S.Lods[LOD].CellDigest)return false;
    for(const auto& [At,Z]:C){const auto Found=std::find_if(S.Cells.begin(),S.Cells.end(),[&](const Cell& B){return B.X==At.second&&B.Y==At.first;});if(Found==S.Cells.end()||Z.first<Found->MinZmm||Z.second>Found->MaxZmm)return false;}return true;
}
struct Basis{Point X,Y,Z;};
inline Point Cross(Point A,Point B){return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};}
inline double Dot(Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
inline Point Unit(Point A){const double N=std::sqrt(Dot(A,A));return N>1.e-12&&std::isfinite(N)?Point{A.X/N,A.Y/N,A.Z/N}:Point{0.,0.,0.};}
inline Basis Tangent(double NX,double NY,double NZ,double Yaw){const auto Z=Unit({NX,NY,NZ});const Point Forward{std::cos(Yaw),std::sin(Yaw),0.};const double D=Dot(Forward,Z);const auto X=Unit({Forward.X-D*Z.X,Forward.Y-D*Z.Y,-D*Z.Z});return {X,Cross(Z,X),Z};}
// Local authored XY cell and its conservative full z interval are projected
// through the real terrain tangent frame. Each 1cm WORLD cell hit by that
// transformed box (including 2mm expansion per piece) is occupied. This is a
// conservative exclusion envelope, deliberately NOT the visible leaf area.
inline bool RasterPose(const Shape& S,double TX,double TY,double Scale,const Basis& B,std::vector<unsigned>& Out,bool Clip=false){
    Out.clear();if(!std::isfinite(TX+TY+Scale)||Scale<=0.||Scale>2.||B.Z.Z<.85||std::abs(Dot(B.X,B.X)-1.)>1.e-6||std::abs(Dot(B.Y,B.Y)-1.)>1.e-6)return false;
    for(const auto& Q:S.Cells){double LX=1.e99,LY=1.e99,HX=-1.e99,HY=-1.e99;
        for(double X:{Q.X*PitchM,(Q.X+1)*PitchM})for(double Y:{Q.Y*PitchM,(Q.Y+1)*PitchM})for(double Z:{Q.MinZmm*.001,Q.MaxZmm*.001}){
            const double PX=TX+Scale*(B.X.X*X+B.Y.X*Y+B.Z.X*Z),PY=TY+Scale*(B.X.Y*X+B.Y.Y*Y+B.Z.Y*Z);LX=std::min(LX,PX);LY=std::min(LY,PY);HX=std::max(HX,PX);HY=std::max(HY,PY);}
        const int X0=int(std::floor((LX-GapM*.5)/PitchM)),Y0=int(std::floor((LY-GapM*.5)/PitchM)),X1=int(std::floor((HX+GapM*.5)/PitchM)),Y1=int(std::floor((HY+GapM*.5)/PitchM));
        if(!Clip&&(X0<0||Y0<0||X1>=WorldWidth||Y1>=WorldWidth))return false;
        for(int Y=std::max(0,Y0);Y<=std::min(WorldWidth-1,Y1);++Y)for(int X=std::max(0,X0);X<=std::min(WorldWidth-1,X1);++X)Out.push_back(unsigned(Y*WorldWidth+X));}
    std::sort(Out.begin(),Out.end());Out.erase(std::unique(Out.begin(),Out.end()),Out.end());return !Out.empty();
}
inline bool RasterDisc(double TX,double TY,double Radius,std::vector<unsigned>& Out,bool Clip=false){
    Out.clear();const double R=Radius+GapM*.5;if(!std::isfinite(TX+TY+R)||R<=0.)return false;
    const int X0=int(std::floor((TX-R)/PitchM)),Y0=int(std::floor((TY-R)/PitchM)),X1=int(std::floor((TX+R)/PitchM)),Y1=int(std::floor((TY+R)/PitchM));
    if(!Clip&&(X0<0||Y0<0||X1>=WorldWidth||Y1>=WorldWidth))return false;
    for(int Y=std::max(0,Y0);Y<=std::min(WorldWidth-1,Y1);++Y)for(int X=std::max(0,X0);X<=std::min(WorldWidth-1,X1);++X){const double DX=std::max({X*PitchM-TX,TX-(X+1)*PitchM,0.}),DY=std::max({Y*PitchM-TY,TY-(Y+1)*PitchM,0.});if(DX*DX+DY*DY<=R*R)Out.push_back(unsigned(Y*WorldWidth+X));}return !Out.empty();
}
class Occupancy {
    std::vector<unsigned char> Used=std::vector<unsigned char>(WorldWidth*WorldWidth,0);
    unsigned Count=0;
public:
    bool Clear(const std::vector<unsigned>& C)const{for(unsigned At:C)if(At>=Used.size()||Used[At])return false;return !C.empty();}
    bool Mark(const std::vector<unsigned>& C,bool Legacy=false){if(!Legacy&&!Clear(C))return false;for(unsigned At:C){if(At>=Used.size())return false;if(!Used[At]){Used[At]=1;++Count;}}return !C.empty();}
    unsigned Cells()const{return Count;}
};
// Used only for actual physically persisted poses during a candidate tile
// admission. Overlapping historical conservative envelopes hold both owners.
inline constexpr std::uint64_t SharedOwner=UINT64_MAX;
inline void Reserve(std::vector<std::uint64_t>& O,const std::vector<unsigned>& C,std::uint64_t Id){
    for(unsigned At:C){if(At>=O.size())continue;if(!O[At])O[At]=Id;else if(O[At]!=Id)O[At]=SharedOwner;}}
inline bool MayRestore(std::vector<std::uint64_t>& O,const std::vector<unsigned>& C,std::uint64_t Id){
    if(!Id||Id==SharedOwner||C.empty())return false;for(unsigned At:C)if(At>=O.size()||(O[At]&&O[At]!=Id))return false;Reserve(O,C,Id);return true;}
}
