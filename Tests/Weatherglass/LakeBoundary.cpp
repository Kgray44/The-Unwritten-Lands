#include "Atmosphere/LakeBoundary.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace Atmosphere;
struct Surface {bool Valid=true,Pond=true,Channel=false,Wet=true;std::uint64_t MeshWaterSourceBasin=99;double HeightM=18.,WaterSurfaceM=26.,WaterDepthM=8.;};
struct Plane {bool Valid=true,Channel=false,Wet=true;double HeightM=18.,WaterM=26.,DepthM=8.;};
struct Contact {bool Valid=true,IsCreek=true,HasSwell=false;double SurfaceZ=4010.,MeanDepth=800.;};
int main(){
    const auto nan=std::numeric_limits<double>::quiet_NaN();
    Surface s;auto c=LakeContact(s,99,26.);
    assert(c.Known&&c.Wet&&c.Connected&&c.AirBoundaryM()==26.);
    assert(!LakeContact(s,98,26.).Connected&&!LakeContact(s,99,25.).Connected);
    s.Channel=true;assert(!LakeContact(s,99,26.).Known);s.Pond=false;
    assert(LakeContact(s,99,26.).Known&&!LakeContact(s,99,26.).Connected);
    s.Pond=true;s.Channel=false;s.WaterDepthM+=.01;assert(!LakeContact(s,99,26.).Known);
    Plane p;assert(SeatedLake(c,p).Connected);p.Channel=true;assert(!SeatedLake(c,p).Connected);
    p.Channel=false;p.WaterM+=.02;p.DepthM+=.02;assert(!SeatedLake(c,p).Connected);
    p.WaterM=26.;p.DepthM=8.;p.HeightM=26.;p.Wet=false;p.DepthM=0.;
    assert(SeatedLake(c,p).Known&&!SeatedLake(c,p).Wet&&!SeatedLake(c,p).Connected);
    Contact w;auto studio=StudioBoundary(1800.,1410.,w);
    assert(studio.Known&&studio.Wet&&!studio.Connected&&studio.StageM==26.);
    w.MeanDepth+=1;assert(!StudioBoundary(1800.,1410.,w).Known);
    w.Valid=false;auto dry=StudioBoundary(2700.,1410.,w);
    assert(dry.Known&&!dry.Wet&&dry.AirBoundaryM()==27.);
    assert(!StudioBoundary(2700.,nan,w).Known);
    unsigned columns=0;
    for(int b=-100;b<=100;++b)for(int i=0;i<=100;++i){
        const double bed=b*.25,depth=i*.025,stage=bed+depth;
        auto v=CheckedColumn(bed,stage,depth,depth>.025,true);
        assert(ValidColumn(v)&&v.Connected==(depth>.025));
        assert(!CheckedColumn(bed,stage,depth+.002,depth>.025,true).Known);
        ++columns;
    }
    const auto banks=[&](double x,double){return x>=-7.&&x<=3.?c:dry;};
    const auto fetch=[](double x,double y,double u,double,double,const auto& read){
        double length=0.;for(int i=1;i<=24;++i){auto v=read(x+(u>0?-i:i),y);if(!v.Connected)break;length=i;}return length;
    };
    assert(LakeFetch(c,0.,0.,1.,0.,banks,fetch)==7.);
    assert(LakeFetch(c,0.,0.,-1.,0.,banks,fetch)==3.);
    assert(LakeFetch(dry,0.,0.,1.,0.,banks,fetch)==0.);
    const auto gap=[&](double x,double y){return x==-2.?LakeColumn{}:banks(x,y);};
    assert(LakeFetch(c,0.,0.,1.,0.,gap,fetch)==-1.);
    assert(LakeFetch(c,nan,0.,1.,0.,banks,fetch)==-1.);
    auto corrupt=c;corrupt.DepthM=9.;assert(!ValidColumn(corrupt)&&!SeatedLake(corrupt,p).Known);
    assert(LakeFetch(corrupt,0.,0.,1.,0.,banks,fetch)==-1.);
    auto falseDry=dry;falseDry.Connected=true;assert(!ValidColumn(falseDry));
    const auto noRead=[](double,double,double,double,double,const auto&){return 4.;};
    assert(LakeFetch(c,0.,0.,1.,0.,banks,noRead)==-1.);
    const auto badRead=[&](double,double){return corrupt;};
    assert(LakeFetch(c,0.,0.,1.,0.,badRead,fetch)==-1.);
    const auto over=[](double,double,double,double,double,const auto& read){read(0.,0.);return 25.;};
    assert(LakeFetch(c,0.,0.,1.,0.,banks,over)==-1.);
    std::cout<<"PASS "<<columns<<" checked bed/stage/depth columns, asymmetric fetch 7/3 m, basin/triangle mismatch and unknown-support refusal\n";
}
