#pragma once
#include "StudioAdaptiveMesh.h"
#include "StudioTerrain.h"
#include "HanamiPhysicalMeso.h"

namespace WildwoodStudio::PhysicalGroundRelief {
// An explicitly authored NEW physical terrain revision, not a reconstructed
// scan. Stable at all player distances, traversed by the actual collision mesh.
// Irregular soil shoulders/erosion hummocks, never synthetic logs or rocks.
inline constexpr double MaxRiseM=.18, MaxAddedGrade=.18;
inline constexpr double BroadSpacingM=5.6, SmallSpacingM=2.6, PatchSpacingM=11.3;
struct Stats {std::size_t Raised=0;double MaximumM=0.,RmsM=0.,AddedGrade=0.;};
inline double Desired(std::uint64_t seed,double x,double y,const AdaptiveVertex& v)
{
    if(v.Channel||v.NZ<=0.||double(v.HeightM)-v.WaterM<2.5||v.DrainageM<10.f)return 0.;
    const double grade=std::hypot(double(v.NX),double(v.NY))/double(v.NZ);
    const double safety=Smooth(2.5,4.5,double(v.HeightM)-v.WaterM)*Smooth(10.,18.,v.DrainageM)
        *(1.-Smooth(.38,.65,grade));
    // Broad low irregular shoulders and finer soil pockets, not a grid of cones.
    // Correlated streams are evaluated in fixed world space, independent of LOD.
    const double mask=Smooth(-.55,.45,Noise(seed,x,y,PatchSpacingM,88211));
    const double broad=Smooth(-.55,.85,Noise(seed,x+.71,y-.36,BroadSpacingM,88217));
    const double small=Smooth(-.40,.80,Noise(seed,x-.41,y+.63,SmallSpacingM,88231));
    return MaxRiseM*safety*mask*(.68*broad+.32*small);
}
inline bool Apply(AdaptiveMesh& mesh,std::uint64_t seed,Stats& stats,const std::vector<double>* meso=nullptr,PhysicalMeso::Stats* mesoStats=nullptr)
{
    const auto& v=mesh.Vertices();const auto& i=mesh.Indices();
    if(v.empty()||i.empty()||i.size()%3)return false;
    std::vector<double> target(v.size());
    for(std::size_t k=0;k<v.size();++k)target[k]=Desired(seed,mesh.X(v[k]),mesh.Y(v[k]),v[k]);
    // Lock ALL vertices of each face adjacent to protected existing water.
    // Mirrors the original physical mesh protection before the grade limiter.
    for(std::size_t k=0;k<i.size();k+=3){
        bool unsafe=false;
        for(unsigned a=0;a<3;++a){const auto& q=v[i[k+a]];unsafe|=q.Channel||double(q.HeightM)-q.WaterM<2.5||q.DrainageM<10.f;}
        if(unsafe)for(unsigned a=0;a<3;++a)target[i[k+a]]=0.;
    }
    // Limit the gradient of the ADDED height on every emitted mesh edge.
    // The eighth-metre lattice has no shorter distinct XY edge than .125m.
    // MaxRise/(.125*MaxAddedGrade)=8 edges. 10 deterministic sweeps suffice;
    // the exact final check fails closed even if topology ever changes.
    for(unsigned sweep=0;sweep<10;++sweep){
        bool changed=false;
        for(std::size_t k=0;k<i.size();k+=3)for(unsigned a=0;a<3;++a){
            const auto p=i[k+a],q=i[k+(a+1)%3];
            const double limit=MaxAddedGrade*std::hypot(mesh.X(v[p])-mesh.X(v[q]),mesh.Y(v[p])-mesh.Y(v[q]));
            if(target[p]>target[q]+limit){target[p]=target[q]+limit;changed=true;}
            if(target[q]>target[p]+limit){target[q]=target[p]+limit;changed=true;}
        }
        if(!changed)break;
    }
    // Measure the actual float-quantized vertices before committing. This is
    // exactly the precision of ApplyDryRockRelief / terrain collision.
    std::vector<double> actual(v.size());
    Stats candidate;
    for(std::size_t k=0;k<v.size();++k){
        actual[k]=double(float(double(v[k].HeightM)+target[k]))-v[k].HeightM;
        if(actual[k]<0.||actual[k]>MaxRiseM+.00002)return false;
        candidate.Raised+=actual[k]>.0001;candidate.MaximumM=std::max(candidate.MaximumM,actual[k]);candidate.RmsM+=actual[k]*actual[k];
    }
    for(std::size_t k=0;k<i.size();k+=3)for(unsigned a=0;a<3;++a){
        const auto p=i[k+a],q=i[k+(a+1)%3];
        const double d=std::hypot(mesh.X(v[p])-mesh.X(v[q]),mesh.Y(v[p])-mesh.Y(v[q]));
        if(d<.125)return false;
        candidate.AddedGrade=std::max(candidate.AddedGrade,std::abs(actual[p]-actual[q])/d);
    }
    if(candidate.AddedGrade>MaxAddedGrade+.0002||!candidate.Raised)return false;
    candidate.RmsM=std::sqrt(candidate.RmsM/double(v.size()));
    if(meso){
        if(meso->size()!=target.size()||!mesoStats)return false;
        PhysicalMeso::Stats exact;std::vector<double> extra(target.size());
        for(std::size_t k=0;k<target.size();++k){
            if(!std::isfinite((*meso)[k])||(*meso)[k]<0.||(*meso)[k]>PhysicalMeso::MaxM)return false;
            target[k]+=(*meso)[k];
            const double z=double(float(double(v[k].HeightM)+target[k]))-v[k].HeightM-actual[k];
            if(z<0.||z>PhysicalMeso::MaxM+.00002)return false;
            extra[k]=z;exact.Raised+=z>.0001;exact.OneCm+=z>=.01;exact.TwoCm+=z>=.02;
            exact.Maximum=std::max(exact.Maximum,z);exact.Rms+=z*z;
        }
        for(std::size_t k=0;k<i.size();k+=3)for(unsigned a=0;a<3;++a){
            const auto p=i[k+a],q=i[k+(a+1)%3];
            const double d=std::hypot(mesh.X(v[p])-mesh.X(v[q]),mesh.Y(v[p])-mesh.Y(v[q]));
            exact.AddedGrade=std::max(exact.AddedGrade,std::abs(extra[p]-extra[q])/d);
        }
        if(!exact.Raised||exact.AddedGrade>PhysicalMeso::MaxGrade+.0002)return false;
        exact.Rms=std::sqrt(exact.Rms/double(extra.size()));*mesoStats=exact;
    }
    if(!mesh.ApplyDryRockRelief([&](const AdaptiveVertex& q){return target[std::size_t(&q-v.data())];}))return false;
    stats=candidate;return true;
}
} // namespace WildwoodStudio::PhysicalGroundRelief
