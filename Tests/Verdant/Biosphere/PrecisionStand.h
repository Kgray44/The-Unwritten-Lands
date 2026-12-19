#pragma once
#include "WalkStand.h"
#include <set>

using namespace Verdant::Biosphere;

struct StockMasks
{
    bool Current() const {return true;}
    bool Covers(const Request&) const {return true;}
    std::optional<bool> Clear(double,double,double) const {return true;}
    std::optional<bool> Removed(Key) const {return false;}
};

struct PrecisionStand:WalkStand
{
    // Build just the local set of coarse patches that store creek nodes.
    std::set<std::pair<int,int>> Patches;
    mutable std::map<std::pair<int,int>,double> Heights;
    bool SampleGround=false,StockShade=false;
    template<class World>
    PrecisionStand(TerrainOnly tag,const World& world):WalkStand(tag,world) {SampleGround=StockShade=true;}
    PrecisionStand() {IndexBed();}
    template<class World,class Keep>
    PrecisionStand(const World& world,const Keep& keep,bool west=false):WalkStand(world,keep,west)
    {
        SampleGround=StockShade=true;
        IndexBed();
    }
    void IndexBed()
    {
        const auto& r=River;
        for (int i=1;i<r.Count;++i)
        {
            const auto& a=r.Path[i-1];
            const auto& b=r.Path[i];
            const double half=std::max(r.Width[i-1],r.Width[i]);
            const double apron=std::max(r.Apron[i-1],r.Apron[i]);
            const double pad=half+.09+std::min(3.,1.54*apron+.11)+1.36+r.Pitch;
            for (int y=int(std::floor((std::min(a.Y,b.Y)-pad)/r.Cell));y<=std::floor((std::max(a.Y,b.Y)+pad)/r.Cell);++y)
            for (int x=int(std::floor((std::min(a.X,b.X)-pad)/r.Cell));x<=std::floor((std::max(a.X,b.X)+pad)/r.Cell);++x)
                Patches.emplace(x,y);
        }
    }
    std::optional<double> Node(int i,int j) const
    {
        const int d=River.Divisions;
        const auto f=Coast::RillFace(double(i)/d,double(j)/d);
        const int x=int(std::floor(double(i)/d)),y=int(std::floor(double(j)/d));
        if (!Patches.contains({x,y}) && (i%d || !Patches.contains({x-1,y})) &&
            (j%d || !Patches.contains({x,y-1})) && (i%d || j%d || !Patches.contains({x-1,y-1}))) return {};
        auto [it,added]=Heights.try_emplace({i,j},0.);
        if (added)
        {
            const int k=(f.Y+128)*257+128+f.X;
            const auto h=f.At(Grid[k],Grid[k+f.Step],Grid[k+257*f.Step]);
            const auto v=River.Vertex(Field,i*River.Pitch,j*River.Pitch,h*.01);
            // BedAt subtracts two FVector4f components before widening.
            it->second=float(100.*(v.Bed+v.Depth))-float(v.Depth*100.);
        }
        return it->second;
    }
    double Ground(double x,double y) const
    {
        if (!SampleGround) return WalkStand::Ground(x,y);
        const double px=x*100.,py=y*100.,pitch=River.Pitch*100.;
        const auto f=Coast::RillFace(px/pitch,py/pitch);
        const auto a=Node(f.X,f.Y),b=Node(f.X+f.Step,f.Y),c=Node(f.X,f.Y+f.Step);
        if (a && b && c) return f.At(*a,*b,*c)*.01;
        const double u=px/400.+128.,v=py/400.+128.;
        const int k=int(v)*257+int(u);
        const double s=u-int(u),t=v-int(v);
        return .01*(s+t<=1. ? Grid[k]*(1.-s-t)+Grid[k+1]*s+Grid[k+257]*t :
            Grid[k+258]*(s+t-1.)+Grid[k+1]*(1.-t)+Grid[k+257]*(1.-s));
    }
    double Cover(double x,double y,double& nearRoot) const
    {
        if (!StockShade) return WalkStand::Cover(x,y,nearRoot);
        nearRoot=1000.;
        double shade=0.;
        const int i=int(std::floor(x/3.65)),j=int(std::floor(y/3.65));
        for (auto& t:Trees)
        {
            if (std::abs(i-t.I)>2 || std::abs(j-t.J)>2) continue;
            const double dx=t.X*100.*.01-x,dy=t.Y*100.*.01-y;
            const double d=std::sqrt(dx*dx+dy*dy);
            shade+=.56*(1.-Coast::Ramp(1.,6.6,d));
            nearRoot=std::min(nearRoot,d);
        }
        return Mosaic::Sat(shade);
    }
};
