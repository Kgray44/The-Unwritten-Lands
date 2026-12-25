#pragma once
#include "StudioAdaptiveMesh.h"
#include <array>
#include <unordered_map>
namespace WildwoodStudio {
struct WaterVertex {double X=0.,Y=0.,Z=0.,Depth=0.,NX=0.,NY=0.,NZ=0.;};
struct WaterMesh {std::vector<WaterVertex> Vertices;std::vector<std::uint32_t> Indices;std::vector<std::size_t> SourceFaces;unsigned Faces=0;double MaximumGrade=0.,SteepAreaM2=0.,AreaM2=0.;};
inline WaterMesh BuildWaterMesh(const AdaptiveMesh& mesh,bool CaptureSourceFaces=false)
{
    WaterMesh out;const auto& vertices=mesh.Vertices();const auto& indices=mesh.Indices();
    std::unordered_map<std::uint64_t,std::uint32_t> keys;
    struct ClipPoint{WaterVertex P;std::uint64_t Key;};
    const auto key=[](std::uint32_t a,std::uint32_t b){return (std::uint64_t(std::min(a,b))<<32)|std::max(a,b);};
    const auto index=[&](const ClipPoint& p){
        const auto found=keys.find(p.Key);if(found!=keys.end())return found->second;
        const auto i=std::uint32_t(out.Vertices.size());keys.emplace(p.Key,i);out.Vertices.push_back(p.P);return i;};
    for(std::size_t i=0;i+2<indices.size();i+=3){
        std::array<ClipPoint,3> src{};bool wet=false;
        for(unsigned n=0;n<3;++n){const auto id=indices[i+n];const auto& v=vertices[id];
            const double depth=double(v.WaterM)-double(v.HeightM);
            src[n]={{mesh.X(v),mesh.Y(v),double(v.WaterM),depth},key(id,id)};wet|=depth>0.;}
        if(!wet)continue;
        std::array<ClipPoint,6> poly{};unsigned count=0;
        for(unsigned n=0;n<3;++n){
            const auto& a=src[n];const auto& b=src[(n+1)%3];
            if(a.P.Depth>=0.)poly[count++]=a;
            if((a.P.Depth>0.&&b.P.Depth<0.)||(a.P.Depth<0.&&b.P.Depth>0.)){
                const double t=a.P.Depth/(a.P.Depth-b.P.Depth);
                poly[count++]={{std::lerp(a.P.X,b.P.X,t),std::lerp(a.P.Y,b.P.Y,t),std::lerp(a.P.Z,b.P.Z,t),0.},key(indices[i+n],indices[i+(n+1)%3])};
            }
        }
        for(unsigned n=1;n+1<count;++n){
            const auto& a=poly[0].P;const auto& b=poly[n].P;const auto& c=poly[n+1].P;
            // Same Unreal clockwise terrain winding; normals retain actual
            // hydraulic grade. Smooth only area-weighted shared vertices.
            const double ux=c.X-a.X,uy=c.Y-a.Y,uz=c.Z-a.Z,vx=b.X-a.X,vy=b.Y-a.Y,vz=b.Z-a.Z;
            const double nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;
            if(nz<=1.e-13)continue;
            const double grade=std::hypot(nx,ny)/nz,area=.5*nz;
            out.MaximumGrade=std::max(out.MaximumGrade,grade);out.AreaM2+=area;if(grade>1.)out.SteepAreaM2+=area;
            const std::array<std::uint32_t,3> ids={index(poly[0]),index(poly[n]),index(poly[n+1])};
            for(const auto j:ids){auto& v=out.Vertices[j];v.NX+=nx;v.NY+=ny;v.NZ+=nz;}
            out.Indices.insert(out.Indices.end(),ids.begin(),ids.end());if(CaptureSourceFaces)out.SourceFaces.push_back(i/3);++out.Faces;
        }
    }
    for(auto& v:out.Vertices){const double len=std::sqrt(v.NX*v.NX+v.NY*v.NY+v.NZ*v.NZ);if(len>0.){v.NX/=len;v.NY/=len;v.NZ/=len;}}
    return out;
}
}
