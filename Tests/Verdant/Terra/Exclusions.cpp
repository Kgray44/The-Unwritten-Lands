#include "Survey.h"
#include "../../../Source/UnwrittenLands/Verdant/Terra/Outcrop.h"
#include <chrono>
#include <cstdio>

int main(int argc,char**)
{
    using namespace Terra::Outcrop;
    TerraTest::Survey survey(1166);
    auto dry=[&](double x,double y,double& z){z=survey.Ground(x,y); return true;};
    auto make=[&](std::span<const Disk> disks,bool cleared=true)
    {
        return Build(survey.Field,7,survey.Digest,cleared,dry,disks);
    };
    // Reported centres with deliberately synthetic radii plus an edge
    // overlap, a tiny disk within one face and an overlapping pair.
    std::array<Disk,5> masks{{{50.70,-84.29,1.35},{56.60,-86.86,1.60},
        {47.8,-86.,1.9},{59.81,-83.69,.003},{57.1,-86.67,1.36}}};
    const auto stock=make({});
    const auto start=std::chrono::steady_clock::now();
    const auto a=make(masks);
    const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    std::reverse(masks.begin(),masks.end());
    const auto b=make(masks);
    assert(!a.Faces.empty() && a.Faces.size()<stock.Faces.size() && a.Faces==b.Faces);
    assert(make(masks,false).Points.empty());
    int tapered=0;
    for (int i=0;i<W*H;++i)
    {
        auto v=a.Points[i];
        if (argc>1) std::printf("sample %.3f %.3f %.7f %.7f\n",v.X,v.Y,
            v.Z-v.Offset,std::max(0.,v.Offset));
        assert(v.Z==b.Points[i].Z && v.Offset<=stock.Points[i].Offset+1.e-12);
        double gap=1.e6;
        for (auto d:masks) gap=std::min(gap,std::hypot(d.X-v.X,d.Y-v.Y)-d.Radius);
        if (gap<=std::sqrt(2.)*Pitch) assert(v.Offset<=-.03199);
        if (gap>=Margin+Taper) assert(v.Z==stock.Points[i].Z);
        if (gap>Margin && gap<Margin+Taper && v.Offset>0.) ++tapered;
    }
    assert(tapered);
    double nearest=1.e6;
    for (size_t i=0;i<a.Faces.size();i+=3)
    for (auto d:masks)
    {
        // Signed edge tests plus nearest point on each of the three edges.
        bool inside=true;
        for (int n=0;n<3;++n)
        {
            auto p=a.Points[a.Faces[i+n]],q=a.Points[a.Faces[i+(n+1)%3]];
            const double dx=q.X-p.X,dy=q.Y-p.Y,x=d.X-p.X,y=d.Y-p.Y;
            inside&=dx*y-dy*x<=0.;
            const double u=std::clamp((x*dx+y*dy)/(dx*dx+dy*dy),0.,1.);
            nearest=std::min(nearest,std::hypot(x-u*dx,y-u*dy)-d.Radius);
        }
        assert(!inside);
    }
    assert(nearest>0.);
    for (Disk bad: {Disk{NAN,0.,1.},Disk{56.,-88.,0.},Disk{56.,-88.,INFINITY},Disk{56.,-88.,30.}})
        assert(make(std::span<const Disk>(&bad,1)).Faces.empty());
    std::vector<Disk> excess(MaxExclusions+1,{55.,-90.,.5});
    assert(make(excess).Points.empty());
    std::printf("PASS unmasked=%zu masked=%zu min_clearance_m=%.4f tapered=%d masked_ms=%.3f\n",
        stock.Faces.size()/3,a.Faces.size()/3,nearest,tapered,ms);
}
