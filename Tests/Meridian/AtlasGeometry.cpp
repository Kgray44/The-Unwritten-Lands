#include "Meridian/AtlasGeometry.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace Meridian::Survey;
int main(){
    unsigned fixes=0;
    for(int north=-400;north<=400;north+=20)for(int east=-400;east<=400;east+=20){
        XY at{double(north),double(east)};
        const Ray r[2]{{at+XY{100.,0.},0},{at+XY{0.,100.},90}};
        const auto f=Intersect(r,2);
        assert(f.Result==Solution::Estimate && (f.At-at).Length()<1.e-6);
        assert(f.Count>=3 && f.Count<=15 && f.SpreadM>0. && f.Residual<1.e-6);
        ++fixes;
    }
    const Ray parallel[2]{{{10.,0.},0},{{0.,20.},0}};
    assert(Intersect(parallel,2).Result==Solution::Parallel);
    const Ray behind[2]{{{100.,0.},180},{{0.,100.},270}};
    assert(Intersect(behind,2).Result==Solution::Behind);
    const Ray malformed[2]{{{100.,0.},360},{{0.,100.},90}};
    assert(Intersect(malformed,2).Result==Solution::Disagree);
    const ViewRay view[2]{{{-100.,0.},1.7,0,0},{{0.,-100.},1.7,90,0}};
    const auto detail=CrossDetail(view,2);
    assert(detail.InRange && detail.Joint() && detail.Low<=1.7 && detail.High>=1.7);
    const auto band=detail.Bands[0];
    auto a=TryRange(band,0.,1.7,0,0),z=TryRange(band,0.,1.7,0,20);
    assert(a.Height.Valid && z.Height.Valid && a.Run==band.Near && z.Run==band.Far);
    assert(!TryRange(band,0.,1.7,0,21).Height.Valid);
    for(int pitch=-80;pitch<=80;++pitch){
        auto v=Reduce(12.,1.7,80.,pitch);
        assert(v.Valid && v.Low<v.Level && v.Level<v.High);
    }
    assert(!Reduce(0.,0.,20.,10.).Valid && !Reduce(0.,1.,2001.,0.).Valid);
    const auto close=CompareLevels(Reduce(0.,1.,100.,0.),Reduce(-2.,1.,100.,0.));
    assert(close.Valid && close.Overlap() && std::abs(close.Difference)<1.e-12);
    const auto malformedRead=Reduction{10.,20.,30.,true};
    assert(!CompareLevels(malformedRead,Reduce(0.,1.,100.,0.)).Valid);
    const auto bend=ReadBend({0.,0.},{2.,0.},{2.,2.});
    assert(bend.Valid && std::abs(bend.Turn-90.)<1.e-9 && std::abs(bend.Radius-std::sqrt(2.))<1.e-9);
    assert(!ReadBend({0.,0.},{0.,0.},{2.,2.}).Valid);
    const auto straight=ReadBend({0.,0.},{2.,0.},{4.,0.});
    assert(straight.Valid && straight.Radius==0.);
    Section s;s.Add(3.,4.,true);s.Add(4.,-3.,true);s.Add(99.,99.,false);
    const auto nan=std::numeric_limits<double>::quiet_NaN();
    s.Add(nan,3.,true);s.Add(-1.,0.,true);
    assert(s.Steps==2 && s.Gaps==3 && s.Horizontal==7. && s.Walked==10. && s.Ascent==4. && s.Descent==3.);
    assert(s.Baseline==3. && std::abs(s.Steepest-400./3.)<1.e-9);
    std::cout<<"PASS "<<fixes<<" chart-station fixes, bounded height bands, 161 level angles, reciprocal closure, signed bend and route gaps\n";
}
