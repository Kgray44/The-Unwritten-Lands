#include "Survey.h"
#include "../../../Source/UnwrittenLands/Verdant/Terra/Outcrop.h"
#include <chrono>
#include <cstdio>

int main(int argc,char**)
{
    using namespace Terra::Outcrop;
    TerraTest::Survey site(1166);
    assert(site.Digest==Windward && site.River.Count>1);
    auto dry=[&](double x,double y,double& z){ z=site.Ground(x,y); return true; };
    auto changed=[&](double x,double y,double& z){ z=site.Ground(x,y)+(x==56 && y==-84?.01:0.); return true; };
    auto unavailable=[&](double x,double y,double& z){ return dry(x,y,z) && x!=52; };
    auto field=site.Field;
    assert(Build(field,7,Windward,false,dry).Points.empty());
    assert(Build(field,7,Windward,true,changed).Points.empty());
    assert(Build(field,7,Windward,true,unavailable).Points.empty());
    assert(Build(field,6,Windward,true,dry).Points.empty());
    assert(Build(field,7,Windward+1,true,dry).Points.empty());
    assert(Build({109,512.,84.},7,Windward,true,dry).Points.empty());
    std::array<double,51> costs{};
    Skin result;
    for (double& cost:costs)
    {
        auto start=std::chrono::steady_clock::now();
        auto next=Build(field,7,Windward,true,dry);
        cost=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        assert(next.Points.size()==W*H && next.Faces.size()>=30000 && next.Faces.size()%3==0);
        if (!result.Points.empty())
        {
            assert(result.Faces==next.Faces);
            for (int i=0;i<W*H;++i)
            {
                auto a=result.Points[i],b=next.Points[i];
                assert(a.Z==b.Z && a.R==b.R && a.G==b.G && a.B==b.B);
            }
        }
        result=std::move(next);
    }
    const auto& p=result.Points;
    double high=0.,creek=1.e6,peak=0.,low=1.e6,area=0.;
    auto hash=Windward;
    for (int i=0;i<W*H;++i)
    {
        auto v=p[i];
        assert(std::abs(site.Ground(v.X,v.Y)+v.Offset-v.Z)<1.e-10);
        if (i%W==0 || i%W==W-1 || i<W || i>=W*(H-1)) assert(v.Offset<0.);
        assert(v.Offset>=-.032 && v.Offset<=.058 && v.R>0. && v.G>0. && v.B>0.);
        high=std::max(high,v.Offset);
        low=std::min(low,v.Z-v.Offset);
        peak=std::max(peak,v.Z-v.Offset);
        creek=std::min(creek,site.ToCourse(v.X,v.Y));
        hash=Coast::Scramble(hash^Coast::U32(std::lround(1.e5*v.Z)));
        if (argc>1) std::printf("sample %.3f %.3f %.6f %.6f %.5f %.5f %.5f\n",
            v.X,v.Y,v.Z-v.Offset,v.Z,v.R,v.G,v.B);
    }
    for (size_t i=0;i<result.Faces.size();i+=3)
    {
        const auto a=p.at(result.Faces[i]),b=p.at(result.Faces[i+1]),c=p.at(result.Faces[i+2]);
        assert((b.X-a.X)*(c.Y-a.Y)-(b.Y-a.Y)*(c.X-a.X)==-Pitch*Pitch);
        const double ground=site.Ground((a.X+b.X+c.X)/3.,(a.Y+b.Y+c.Y)/3.);
        assert(std::abs(ground-(a.Z+b.Z+c.Z-a.Offset-b.Offset-c.Offset)/3.)<1.e-10);
        if (a.Offset+b.Offset+c.Offset>0.) area+=.5*Pitch*Pitch;
    }
    assert(creek>50. && low>4. && area>65.);
    const double cold=costs[0];
    std::sort(costs.begin()+1,costs.end());
    std::printf("PASS v7 %08x T1=%08x vertices=%zu faces=%zu centroid_exposed_m2=%.3f "
        "floor_m=%.2f..%.2f max_lift_mm=%.3f to_course_m=%.3f payload_capacity_B=%zu "
        "first_ms=%.3f warm50_p50_p95_p99_max_ms=%.3f/%.3f/%.3f/%.3f\n",
        site.Digest,hash,p.size(),result.Faces.size()/3,area,low,peak,high*1000.,creek,result.Bytes(),
        cold,costs[25],costs[48],costs[50],costs[50]);
}
