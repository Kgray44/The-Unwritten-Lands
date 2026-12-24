#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <bit>
using namespace WildwoodStudio;
static AdaptiveMesh Patch(const TerrainField& Field,const AdaptivePlan& Plan,double cx,double cy,bool corrected){
    AdaptiveMesh m;assert(m.Build(Plan,[&](double x,double y,AdaptiveVertex& v){
        const auto q=Field.SurfaceSample(x+cx,y+cy);assert(q.Valid);
        v.HeightM=float(q.HeightM);v.WaterM=float(corrected?q.MeshWaterSurfaceM:q.WaterSurfaceM);v.DrainageM=float(q.DrainageDistanceM);v.Channel=q.Channel;return true;}));return m;
}
static void VerifyGeometry(const AdaptiveMesh& m,const WaterMesh& w){
    assert(w.Faces>0&&w.Indices.size()==std::size_t(w.Faces)*3&&w.Vertices.size()<w.Indices.size());
    for(const auto& v:w.Vertices){
        assert(std::isfinite(v.X+v.Y+v.Z+v.NX+v.NY+v.NZ)&&v.Depth>=0.&&v.NZ>0.);
        assert(std::abs(v.NX*v.NX+v.NY*v.NY+v.NZ*v.NZ-1.)<1.e-8);
        const auto q=m.Query(v.X,v.Y);assert(q.Valid&&std::abs(q.WaterM-v.Z)<1.e-5&&std::abs(q.DepthM-v.Depth)<1.e-5);
    }
    for(std::size_t i=0;i<w.Indices.size();i+=3){
        const auto& a=w.Vertices[w.Indices[i]];const auto& b=w.Vertices[w.Indices[i+1]];const auto& c=w.Vertices[w.Indices[i+2]];
        const auto q=m.Query((a.X+b.X+c.X)/3.,(a.Y+b.Y+c.Y)/3.);assert(q.Valid&&q.DepthM>0.&&std::abs(q.WaterM-(a.Z+b.Z+c.Z)/3.)<1.e-5);
    }
}
int main(){
    TerrainRecipe r;r.HalfExtentM=256.;r.CellM=4.;r.ReliefM=84.;r.MicroReliefM=.42;r.FineReliefM=.055;TerrainField f,legacy;assert(f.Build(r)&&legacy.Build(r,false));
    unsigned lowered=0,oldWetNodes=0,newWetNodes=0,loweredPonds=0;double maxDrop=0.,maxPondDrop=0.;std::map<std::size_t,double> basinStages;
    for(const auto& n:f.Nodes()){
        assert(std::isfinite(n.MeshWaterStageM)&&n.MeshWaterStageM>=r.SeaLevelM&&n.MeshWaterStageM<=n.WaterSurfaceM+1.e-9);
        if(n.Channel&&n.Receiver!=NoReceiver){const auto& b=f.Nodes()[n.Receiver];if(b.Channel&&!b.Pond)assert(b.MeshWaterStageM<=n.MeshWaterStageM+1.e-9);}
        if(n.PondBasin!=NoReceiver){
            assert(n.MeshPondStageM<=n.FilledHeightM+1.e-9&&n.MeshPondStageM>=r.SeaLevelM);
            const auto [it,added]=basinStages.emplace(n.PondBasin,n.MeshPondStageM);assert(added||it->second==n.MeshPondStageM);
            if(n.Channel)assert(n.MeshPondStageM==n.MeshWaterStageM);
            const double pd=n.FilledHeightM-n.MeshPondStageM;if(pd>1.e-9){++loweredPonds;maxPondDrop=std::max(maxPondDrop,pd);}
            if(n.Receiver!=NoReceiver){const auto& b=f.Nodes()[n.Receiver];if(b.Channel)assert(b.MeshWaterStageM==n.MeshPondStageM);if(b.PondBasin!=NoReceiver)assert(b.MeshPondStageM<=n.MeshPondStageM+1.e-9);}
        }
        const double drop=n.WaterSurfaceM-n.MeshWaterStageM;if(drop>1.e-9){++lowered;maxDrop=std::max(maxDrop,drop);}
    }
    for(std::size_t i=0;i<f.Nodes().size();++i)if(f.Nodes()[i].Channel){
        const double x=double(i%f.Width())*r.CellM-r.HalfExtentM,y=double(i/f.Width())*r.CellM-r.HalfExtentM;
        const auto q=f.SurfaceSample(x,y),old=legacy.SurfaceSample(x,y);
        oldWetNodes+=unsigned(old.WaterSurfaceM>old.HeightM+.025);
        newWetNodes+=unsigned(q.MeshWaterSurfaceM>q.HeightM+.025);
    }
    std::printf("shared bankfull stage corrected nodes=%u max drop=%.3f m, routed centres wet %u -> %u\n",lowered,maxDrop,oldWetNodes,newWetNodes);std::fflush(stdout);
    std::printf("actual connected pond basins=%zu lowered nodes=%u max drop=%.3fm\n",basinStages.size(),loweredPonds,maxPondDrop);std::fflush(stdout);
    assert(!basinStages.empty()&&loweredPonds>0&&maxPondDrop>0.);
    assert(lowered>0&&maxDrop>0.&&oldWetNodes>0&&newWetNodes>=oldWetNodes*95/100);
    constexpr int width=48;std::vector<AdaptiveIntent> intents(width*width);
    for(int y=0;y<width;++y)for(int x=0;x<width;++x){auto& i=intents[std::size_t(y)*width+x];if((x+y)%3==0)i.Priority=8;if((x+y)%11==0)i.FinePriority=9;}
    auto plan=MakeAdaptivePlan(width,intents,15000);assert(plan.Valid()&&plan.Levels[1]>0&&plan.Levels[2]>0);
    double oldSteep=0.,newSteep=0.,oldArea=0.,newArea=0.;unsigned patches=0,changed=0,changedTerrain=0,oldDryNewWet=0,authorizedSpill=0,outerShoulder=0;
    double maxTerrainChange=0.;std::uint64_t beforeDigest=1469598103934665603ull,afterDigest=beforeDigest;
    const auto hash=[](std::uint64_t& h,std::uint64_t v){h=(h^v)*1099511628211ull;};
    for(const auto center:{std::pair{32.,24.},std::pair{-36.,-92.},std::pair{64.,32.},std::pair{-80.,64.}}){
        const auto a=Patch(legacy,plan,center.first,center.second,false),b=Patch(f,plan,center.first,center.second,true);
        assert(a.Indices()==b.Indices()&&a.Vertices().size()==b.Vertices().size());
        for(std::size_t i=0;i<a.Vertices().size();++i){
            const auto& x=a.Vertices()[i];const auto& y=b.Vertices()[i];assert(x.X8==y.X8&&x.Y8==y.Y8);
            hash(beforeDigest,std::bit_cast<std::uint32_t>(x.HeightM));hash(afterDigest,std::bit_cast<std::uint32_t>(y.HeightM));
            if(x.HeightM!=y.HeightM){++changedTerrain;maxTerrainChange=std::max(maxTerrainChange,std::abs(double(x.HeightM)-double(y.HeightM)));}
            if(x.DrainageM>12.&&y.DrainageM>12.)assert(x.HeightM==y.HeightM);
            assert(std::abs(double(x.HeightM)-double(y.HeightM))<3.);
            changed+=unsigned(x.WaterM!=y.WaterM);
            if(x.WaterM<=x.HeightM&&y.WaterM>y.HeightM){
                ++oldDryNewWet;const auto q=f.SurfaceSample(a.X(x)+center.first,a.Y(x)+center.second);
                assert(q.MeshWaterChannel);++authorizedSpill;outerShoulder+=unsigned(q.MeshWaterSpill);
            }
        }
        for(auto i:a.Indices()){hash(beforeDigest,i);hash(afterDigest,i);}
        const auto old=BuildWaterMesh(a),next=BuildWaterMesh(b);
        if(old.Faces)VerifyGeometry(a,old);
        if(next.Faces)VerifyGeometry(b,next);
        double maxWet=0.,maxEdge=0.,wetSteep=0.,edgeSteep=0.,maxCross=0.,crossSteep=0.,sourceSteep=0.;
        std::vector<std::pair<double,std::size_t>> severe;
        for(std::size_t i=0;i<next.Indices.size();i+=3){
            const auto& a0=next.Vertices[next.Indices[i]];const auto& b0=next.Vertices[next.Indices[i+1]];const auto& c0=next.Vertices[next.Indices[i+2]];
            const double ux=c0.X-a0.X,uy=c0.Y-a0.Y,uz=c0.Z-a0.Z,vx=b0.X-a0.X,vy=b0.Y-a0.Y,vz=b0.Z-a0.Z;
            const double nz=ux*vy-uy*vx,grade=std::hypot(uy*vz-uz*vy,uz*vx-ux*vz)/nz;
            const double gx=-(uy*vz-uz*vy)/nz,gy=-(uz*vx-ux*vz)/nz;
            const auto q=f.SurfaceSample((a0.X+b0.X+c0.X)/3.+center.first,(a0.Y+b0.Y+c0.Y)/3.+center.second);
            const double sourceGrade=std::hypot(q.MeshWaterStageDX,q.MeshWaterStageDY);
            const double cross=sourceGrade>1.e-6?std::abs(gx*q.MeshWaterStageDY-gy*q.MeshWaterStageDX)/sourceGrade:grade;
            maxCross=std::max(maxCross,cross);if(cross>1.)crossSteep+=.5*nz;if(sourceGrade>1.)sourceSteep+=.5*nz;
            const bool edge=std::min({a0.Depth,b0.Depth,c0.Depth})<.001;
            if(edge){maxEdge=std::max(maxEdge,grade);if(grade>1.)edgeSteep+=.5*nz;}
            else{maxWet=std::max(maxWet,grade);if(grade>1.)wetSteep+=.5*nz;}
            if(grade>1.)severe.emplace_back(grade,i);
        }
        std::sort(severe.begin(),severe.end(),std::greater<>());
        std::printf("  steep full wet %.3f max %.3f, clipped edge %.3f max %.3f, cross steep %.3f max %.3f source grade steep %.3f\n",wetSteep,maxWet,edgeSteep,maxEdge,crossSteep,maxCross,sourceSteep);
        for(std::size_t j=0;j<std::min<std::size_t>(3,severe.size());++j){
            const auto i=severe[j].second;std::printf("  grade %.3f ",severe[j].first);
            for(std::size_t n=0;n<3;++n){const auto& v=next.Vertices[next.Indices[i+n]];const auto q=f.SurfaceSample(v.X+center.first,v.Y+center.second),legacySample=legacy.SurfaceSample(v.X+center.first,v.Y+center.second);
                std::printf("xy %.2f,%.2f z %.2f d %.2f old %.2f source %.2f ground %.2f channel %d pond %d tangent %.2f,%.2f clamped %d node %zu basin %zu;",v.X+center.first,v.Y+center.second,v.Z,v.Depth,legacySample.WaterSurfaceM,q.MeshWaterSurfaceM,q.HeightM,int(q.Channel),int(q.Pond),q.MeshWaterStageDX,q.MeshWaterStageDY,int(q.MeshWaterConstrained),q.MeshWaterSourceNode,q.MeshWaterSourceBasin);}
            std::puts("");
        }
        // This actual Bank transition had a false 0.94m pond-to-stream
        // stage difference over 0.5m and 3.875m² of fully wet >45° wedges.
        // Legitimate steep flows would need an explicit supported waterfall.
        // Here measured source longitudinal grade is below 45° throughout.
        if(center.first==32.&&center.second==24.){
            std::fflush(stdout);assert(wetSteep<.01&&crossSteep<.10);
        }
        oldSteep+=old.SteepAreaM2;newSteep+=next.SteepAreaM2;oldArea+=old.AreaM2;newArea+=next.AreaM2;patches+=unsigned(next.Faces>0);
        std::printf("actual patch %.0f,%.0f: old faces=%u max grade=%.3f steep area=%.3f wet area=%.3f; new faces=%u max grade=%.3f steep area=%.3f wet area=%.3f\n",center.first,center.second,old.Faces,old.MaximumGrade,old.SteepAreaM2,old.AreaM2,next.Faces,next.MaximumGrade,next.SteepAreaM2,next.AreaM2);
    }
    std::printf("terrain same topology, height vertices changed=%u max delta=%.3f m, local terrain digest %016llx -> %016llx; changed water=%u explicitly corrected corridor wet vertices=%u (authorized=%u shoulder=%u), wet patches=%u steep area %.3f -> %.3f, wet area %.3f -> %.3f\n",changedTerrain,maxTerrainChange,static_cast<unsigned long long>(beforeDigest),static_cast<unsigned long long>(afterDigest),changed,oldDryNewWet,authorizedSpill,outerShoulder,patches,oldSteep,newSteep,oldArea,newArea);
    for(const auto anchor:{std::pair{32.,24.},std::pair{-36.,-92.}}){
        const auto q=f.SurfaceSample(anchor.first,anchor.second);
        std::printf("actual prior dry anchor %.0f,%.0f corrected depth %.3fm\n",anchor.first,anchor.second,std::max(0.,q.MeshWaterSurfaceM-q.HeightM));
        assert(q.MeshWaterSurfaceM<=q.HeightM+.025);
    }
    std::fflush(stdout);
    assert(changedTerrain>0&&beforeDigest!=afterDigest&&changed>100&&oldDryNewWet==authorizedSpill&&patches>0&&oldSteep>0.&&newSteep<oldSteep*.6&&newArea>oldArea*.5);
}
