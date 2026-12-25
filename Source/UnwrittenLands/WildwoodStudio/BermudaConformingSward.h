#pragma once
#include "BermudaMediumSwardPilot.h"
#include "BermudaOrganicBeds.h"
#include <array>
#include <limits>
#include <vector>

namespace WildwoodStudio::Ecology::BermudaConformingSward
{
namespace M=BermudaMicroPatch;
namespace G=BermudaMediumSwardPilot;
// Experimental offline/native-source model, no renderer or owner enablement.
// One independent upright rigid translation per real source-root blade; never
// scale, bend geometry to terrain or move canonical ecology. The existing
// rootwind shader remains valid if the eventual batch is world-horizontal
// with a unit component frame, UV1 rebased to that component and UV2 preserved.
inline constexpr unsigned NearUnits=4,NearTriangles=120000,NearRoots=16384;
inline constexpr double MinRootSeparationM=.008,MaxNominalResidualM=BermudaSeat::RootResidualM;
inline constexpr double MeasuredMaxBladeRadiusM=.047719; // private measured max .0477181461 plus native float tolerance
static_assert(MinRootSeparationM==BermudaOrganicBeds::MinRootSeparationM);
struct Vec {double X=0.,Y=0.,Z=0.;};
struct UV {double U=0.,V=0.;};
struct Vertex {Vec Position,Normal,Tangent;UV Tex,RootUV,HeightOrdinal;double Handedness=1.;std::array<std::uint8_t,4> Color{255,255,255,255};};
struct Blade {unsigned Ordinal=0;BermudaSeat::Root Root;double RadiusM=0.;std::vector<unsigned> Vertices,Indices;};
struct Source {std::vector<Vertex> Vertices;std::vector<Blade> Blades;unsigned Triangles=0;};
struct RootSeat {unsigned Ordinal=0;double NominalX=0.,NominalY=0.,BottomX=0.,BottomY=0.,BottomZ=0.,NominalResidualM=0.;};
struct Mesh {std::vector<Vertex> Vertices;std::vector<unsigned> Indices;std::vector<RootSeat> Roots;unsigned HabitatRejected=0,ClearanceRejected=0,ResidualRejected=0,SpacingRejected=0,BudgetRejected=0;};
inline bool Finite(Vec P){return std::isfinite(P.X)&&std::isfinite(P.Y)&&std::isfinite(P.Z);}
inline bool Finite(UV P){return std::isfinite(P.U)&&std::isfinite(P.V);}
inline bool Near(double A,double B,double E=2.e-7){return std::abs(A-B)<=E;}
inline double Dot(Vec A,Vec B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
// Input positions metres: source root and height UVs are original actual native
// CPU data. The full exact source-readback authority remains outside this pure
// layer; a missing triangle/ordinal, nonfinite attribute or changed root is fatal.
inline bool Decode(const M::SourcePart& Part,const std::vector<Vertex>& Vertices,const std::vector<unsigned>& Indices,Source& Out)
{
    Out={};if(Part.Roots.empty()||Part.Roots.size()>=G::RootDenominator||Vertices.empty()||Indices.size()!=3u*Part.Triangles||Part.Triangles>G::CellTriangles)return false;
    Out.Blades.resize(Part.Roots.size());std::vector<unsigned> Owner(Vertices.size(),G::RootDenominator),Used(Vertices.size());
    std::vector<bool> Seen(Part.Roots.size()),Bottom(Part.Roots.size());
    for(const auto& R:Part.Roots){if(R.OriginalOrdinal>=Out.Blades.size()||Seen[R.OriginalOrdinal])return false;Seen[R.OriginalOrdinal]=true;auto& B=Out.Blades[R.OriginalOrdinal];B.Ordinal=R.OriginalOrdinal;B.Root=R.Local;}
    for(unsigned I=0;I<Vertices.size();++I){
        const auto& V=Vertices[I];if(!Finite(V.Position)||!Finite(V.Normal)||!Finite(V.Tangent)||!Finite(V.Tex)||!Finite(V.RootUV)||!Finite(V.HeightOrdinal)||!std::isfinite(V.Handedness)||std::abs(std::abs(V.Handedness)-1.)>1.e-6||V.HeightOrdinal.U<0.||V.HeightOrdinal.U>.097751||V.HeightOrdinal.V<=0.||V.HeightOrdinal.V>=1.)return false;
        const unsigned O=unsigned(std::floor(V.HeightOrdinal.V*G::RootDenominator));if(O>=Out.Blades.size()||!Seen[O]||!Near(V.HeightOrdinal.V,(O+.5)/G::RootDenominator))return false;
        auto& B=Out.Blades[O];if(!Near(V.RootUV.U,B.Root.X)||!Near(V.RootUV.V,B.Root.Y)||!Near(V.Position.Z,V.HeightOrdinal.U))return false;
        if(V.HeightOrdinal.U==0.){if(!Near(V.Position.X,B.Root.BottomX)||!Near(V.Position.Y,B.Root.BottomY))return false;Bottom[O]=true;}
        B.RadiusM=std::max(B.RadiusM,std::hypot(V.Position.X-B.Root.BottomX,V.Position.Y-B.Root.BottomY));
        B.Vertices.push_back(I);Owner[I]=O;
    }
    for(unsigned I=0;I<Indices.size();I+=3){const auto A=Indices[I],B=Indices[I+1],C=Indices[I+2];if(A>=Vertices.size()||B>=Vertices.size()||C>=Vertices.size()||A==B||A==C||B==C||Owner[A]!=Owner[B]||Owner[A]!=Owner[C])return false;
        auto& Blade=Out.Blades[Owner[A]];for(const auto V:{A,B,C}){Blade.Indices.push_back(V);Used[V]=1;}}
    for(const auto& B:Out.Blades)if(!Bottom[B.Ordinal]||B.Indices.empty()||!(B.RadiusM>0.)||B.RadiusM>MeasuredMaxBladeRadiusM)return false;
    if(std::find(Used.begin(),Used.end(),0u)!=Used.end())return false;
    Out.Vertices=Vertices;Out.Triangles=Part.Triangles;return true;
}
// Source centre and yaw generate a spatially coherent *proposal*, not a fixed
// footprint. Each root receives independent real terrain seat and exclusions.
// ClearBlade tests all non-grass canonical extents against this measured blade
// envelope, and ClearRoot tests traversal and physical grass heels at both
// bottom and nominal positions. RootIndex is shared across every resident cell.
// Component origin should be the stable signed tile origin (metres).
template<class Sampler,class LightAt,class PatchAt,class ClearBlade,class ClearRoot>
Mesh Build(const Source& S,double X,double Y,double Yaw,Vec ComponentOrigin,unsigned RootCap,unsigned TriangleCap,
           const Sampler& Sample,const LightAt& Light,const PatchAt& Patch,const ClearBlade& Clear,const ClearRoot& RootClear,
           BermudaOrganicBeds::RootIndex& Index)
{
    Mesh Out;if(S.Blades.empty()||!std::isfinite(X+Y+Yaw)||!Finite(ComponentOrigin)||RootCap>NearRoots||TriangleCap>NearTriangles)return Out;
    const double C=std::cos(Yaw),D=std::sin(Yaw);
    const auto Rotate=[&](double A,double B){return std::array<double,2>{C*A-D*B,D*A+C*B};};
    std::vector<unsigned> Remap(S.Vertices.size(),std::numeric_limits<unsigned>::max());
    for(const auto& B:S.Blades){
        if(Out.Roots.size()>=RootCap||Out.Indices.size()/3+B.Indices.size()/3>TriangleCap){++Out.BudgetRejected;continue;}
        const auto N=Rotate(B.Root.X,B.Root.Y),Q=Rotate(B.Root.BottomX,B.Root.BottomY);
        const double NX=X+N[0],NY=Y+N[1],BX=X+Q[0],BY=Y+Q[1];
        const auto H=Sample(BX,BY),Nominal=Sample(NX,NY);
        if(!std::isfinite(H.HeightM)||!std::isfinite(Nominal.HeightM)||BermudaSeat::Habitat(H,Light(BX,BY,H),Patch(BX,BY))<=0.||BermudaSeat::Habitat(Nominal,Light(NX,NY,Nominal),Patch(NX,NY))<=0.){++Out.HabitatRejected;continue;}
        const double Residual=std::abs(H.HeightM-Nominal.HeightM);
        if(Residual>MaxNominalResidualM){++Out.ResidualRejected;continue;}
        if(!Clear(BX,BY,std::max(B.RadiusM,std::hypot(B.Root.X-B.Root.BottomX,B.Root.Y-B.Root.BottomY)))||!RootClear(BX,BY,.004)||!RootClear(NX,NY,.004)){++Out.ClearanceRejected;continue;}
        // Match existing same-species root-index payload: nominal plus actual
        // bottom are one owner, different accepted blades must stay separated.
        const std::vector<BermudaOrganicBeds::Point> Points{{NX,NY},{BX,BY}};
        if(!Index.Clears(Points)){++Out.SpacingRejected;continue;}
        // A single rigid yaw and Z translation per blade. Local positions,
        // normals/tangents and UV0 exactly retained modulo yaw/translation.
        for(const auto I:B.Vertices){auto V=S.Vertices[I];const auto P=Rotate(V.Position.X,V.Position.Y),Norm=Rotate(V.Normal.X,V.Normal.Y),Tan=Rotate(V.Tangent.X,V.Tangent.Y);
            V.Position={X+P[0]-ComponentOrigin.X,Y+P[1]-ComponentOrigin.Y,H.HeightM+V.Position.Z-ComponentOrigin.Z};
            V.Normal.X=Norm[0];V.Normal.Y=Norm[1];V.Tangent.X=Tan[0];V.Tangent.Y=Tan[1];
            V.RootUV={NX-ComponentOrigin.X,NY-ComponentOrigin.Y}; // same height and exact owner ordinal
            Remap[I]=unsigned(Out.Vertices.size());Out.Vertices.push_back(V);}
        for(const auto I:B.Indices)Out.Indices.push_back(Remap[I]);
        Out.Roots.push_back({B.Ordinal,NX,NY,BX,BY,H.HeightM,Residual});Index.Add(Points);
    }
    return Out;
}
}
