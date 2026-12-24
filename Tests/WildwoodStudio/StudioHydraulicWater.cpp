#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include <cassert>
#include <cstdio>
#include <map>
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
    TerrainRecipe r;r.HalfExtentM=256.;r.CellM=4.;r.ReliefM=84.;r.MicroReliefM=.42;r.FineReliefM=.055;TerrainField f;assert(f.Build(r));
    constexpr int width=48;std::vector<AdaptiveIntent> intents(width*width);
    for(int y=0;y<width;++y)for(int x=0;x<width;++x){auto& i=intents[std::size_t(y)*width+x];if((x+y)%3==0)i.Priority=8;if((x+y)%11==0)i.FinePriority=9;}
    auto plan=MakeAdaptivePlan(width,intents,15000);assert(plan.Valid()&&plan.Levels[1]>0&&plan.Levels[2]>0);
    double oldSteep=0.,newSteep=0.,oldArea=0.,newArea=0.;unsigned patches=0,changed=0,oldDryNewWet=0;
    for(const auto center:{std::pair{32.,24.},std::pair{-36.,-92.},std::pair{64.,32.},std::pair{-80.,64.}}){
        const auto a=Patch(f,plan,center.first,center.second,false),b=Patch(f,plan,center.first,center.second,true);
        assert(a.Indices()==b.Indices()&&a.Vertices().size()==b.Vertices().size());
        for(std::size_t i=0;i<a.Vertices().size();++i){
            const auto& x=a.Vertices()[i];const auto& y=b.Vertices()[i];assert(x.X8==y.X8&&x.Y8==y.Y8&&x.HeightM==y.HeightM&&x.NX==y.NX&&x.NY==y.NY&&x.NZ==y.NZ);
            changed+=unsigned(x.WaterM!=y.WaterM);oldDryNewWet+=unsigned(x.WaterM<=x.HeightM&&y.WaterM>y.HeightM);
        }
        const auto old=BuildWaterMesh(a),next=BuildWaterMesh(b);
        if(old.Faces)VerifyGeometry(a,old);
        if(next.Faces)VerifyGeometry(b,next);
        oldSteep+=old.SteepAreaM2;newSteep+=next.SteepAreaM2;oldArea+=old.AreaM2;newArea+=next.AreaM2;patches+=unsigned(next.Faces>0);
        std::printf("actual patch %.0f,%.0f: old faces=%u max grade=%.3f steep area=%.3f wet area=%.3f; new faces=%u max grade=%.3f steep area=%.3f wet area=%.3f\n",center.first,center.second,old.Faces,old.MaximumGrade,old.SteepAreaM2,old.AreaM2,next.Faces,next.MaximumGrade,next.SteepAreaM2,next.AreaM2);
    }
    std::printf("terrain vertices and indices exact, changed water support=%u dry->wet vertices=%u, wet patches=%u steep area %.3f -> %.3f, wet area %.3f -> %.3f\n",changed,oldDryNewWet,patches,oldSteep,newSteep,oldArea,newArea);
    assert(changed>100&&oldDryNewWet==0&&patches>0&&oldSteep>0.&&newSteep<oldSteep*.6&&newArea>oldArea*.5);
}
