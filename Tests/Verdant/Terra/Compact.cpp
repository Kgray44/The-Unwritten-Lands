#include "ShelfSites.h"
#include "../../../Source/UnwrittenLands/Verdant/Terra/CompactShelf.h"
#include <bit>
#include <chrono>
#include <cstdio>
#ifdef NDEBUG
#error Keep compact shelf validation enabled
#endif

// For an independent historical comparison, pass the original Outcrop.h
// as Terra::Stock via /FI, then compile with /DTERRA_STOCK.
#ifdef TERRA_STOCK
namespace Full=Terra::Stock;
#else
namespace Full=Terra::Outcrop;
#endif

namespace
{
using namespace Terra::Outcrop;
struct Reader
{
    const TerraTest::Survey& Site;
    mutable int Visits=0;
    double Change=0.;
    bool Wet=false,RoundTrip=false;
    bool operator()(double x,double y,double& z) const
    {
        ++Visits;
        z=Site.Ground(x,y);
        if (RoundTrip) z=.01*(100.*z);
        if (x==56. && y==-84.) {z+=Change; return !Wet;}
        return true;
    }
};

bool Same(double a,double b){return std::bit_cast<std::uint64_t>(a)==std::bit_cast<std::uint64_t>(b);}
bool Same(float a,float b){return std::bit_cast<std::uint32_t>(a)==std::bit_cast<std::uint32_t>(b);}


// Portable replay of the unchanged shading calculation. Time only the
// basis calculation, excluding UE arrays, section creation and upload.
using Axis=Terra::Ground::Direction;
struct Basis {Axis Normal,Tangent;};
template<class Skin>
std::vector<Basis> Shade(const Skin& skin,const Support& support)
{
    const auto& points=skin.Points;
    std::vector<Basis> result;
    result.reserve(points.size());
    for (int i=0;i<int(points.size());++i)
    {
        const auto& p=points[i];
        double x,y,a,b;
        if constexpr (requires {p.RiseXcm;})
        {
            x=p.SpanXcm(); y=p.SpanYcm();
            a=p.RiseXcm; b=p.RiseYcm;
        }
        else
        {
            const auto& left=points[i-(i%W>0)];
            const auto& right=points[i+(i%W<W-1)];
            const auto& down=points[i-(i>=W)*W];
            const auto& up=points[i+(i+W<W*H)*W];
            x=right.X*100.-left.X*100.; y=up.Y*100.-down.Y*100.;
            a=right.Z*100.-left.Z*100.; b=up.Z*100.-down.Z*100.;
        }
        auto blend=[&](Axis base,Axis tilt)
        {
            tilt=tilt.Unit();
            return Axis{Coast::Mix(base.X,tilt.X,p.Coverage),Coast::Mix(base.Y,tilt.Y,p.Coverage),
                        Coast::Mix(base.Z,tilt.Z,p.Coverage)}.Unit();
        };
        const auto base=support.At(p.X,p.Y);
        result.push_back({blend(base.Normal,{-a*y,-b*x,x*y}),blend(base.Tangent,{x,0.,a})});
    }
    return result;
}

void Verify(Reader read,const std::vector<Disk>& masks,bool timed=false)
{
    const auto& s=read.Site;
    Support stockBase,base;
    std::vector<Full::Disk> circles;
    for (const auto& d:masks) circles.push_back({d.X,d.Y,d.Radius});
    auto dense=[&](){return Full::Build(s.Field,7,s.Digest,true,read,circles,&stockBase);};
    auto compact=[&](){return Compact(s.Field,7,s.Digest,true,read,masks,base);};
    auto a=dense();
    const int reads=read.Visits;
    read.Visits=0;
    auto b=compact();
    assert(read.Visits==reads && a.Faces.size()==b.Faces.size());
    std::vector<int> ids(W*H,-1);
    for (int k:a.Faces) ids.at(k)=0;
    const auto original=Shade(a,stockBase),reduced=Shade(b,base);
    size_t used=0;
    for (int i=0;i<W*H;++i)
    {
        if (ids[i]<0) continue;
        ids[i]=int(used);
        const auto& p=a.Points.at(i);
        const auto& q=b.Points.at(used++);
        // Position, UV0, material and alpha before the unchanged conversion.
        assert(Same(p.X,q.X) && Same(p.Y,q.Y) && Same(p.Z,q.Z) && Same(p.Offset,q.Offset));
        assert(Same(p.R,q.R) && Same(p.G,q.G) && Same(p.B,q.B) && Same(p.Coverage,q.Coverage));
        const auto& left=a.Points[i-(i%W>0)];
        const auto& right=a.Points[i+(i%W<W-1)];
        const auto& down=a.Points[i-(i>=W)*W];
        const auto& up=a.Points[i+(i+W<W*H)*W];
        // Compare every operand of the original UE normal and tangent.
        assert(Same(right.Z*100.-left.Z*100.,q.RiseXcm) && Same(up.Z*100.-down.Z*100.,q.RiseYcm));
        assert(Same(right.X*100.-left.X*100.,q.SpanXcm()) && Same(up.Y*100.-down.Y*100.,q.SpanYcm()));
        assert(right.Y==left.Y && up.X==down.X);
        const auto g=stockBase.At(p.X,p.Y),h=base.At(q.X,q.Y);
        auto direction=[](auto u,auto v){return Same(u.X,v.X) && Same(u.Y,v.Y) && Same(u.Z,v.Z);};
        assert(direction(g.Normal,h.Normal) && direction(g.Tangent,h.Tangent));
        assert(direction(original[i].Normal,reduced[ids[i]].Normal));
        assert(direction(original[i].Tangent,reduced[ids[i]].Tangent));
    }
    assert(used==b.Points.size());
    for (size_t i=0;i<a.Faces.size();++i) assert(ids.at(a.Faces[i])==b.Faces[i]);
    if (!timed) return;
    assert(reads==38 && masks.size()==7 && b.Faces.size()==8862*3);
    std::printf("support=%d masks=%zu faces=%zu points=%zu -> %zu capacity_B=%zu -> %zu\n",
        reads,masks.size(),b.Faces.size()/3,a.Points.size(),b.Points.size(),a.Bytes(),b.Bytes());
    using Clock=std::chrono::steady_clock;
    std::array<double,60> oldMs,newMs,oldBasis,newBasis;
    auto basisTime=[&](const auto& skin,const auto& ground)
    {
        const auto start=Clock::now();
        auto values=Shade(skin,ground);
        const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        assert(!values.empty() && values.back().Normal.Z>0.);
        return ms;
    };
    auto time=[&](const auto& fn)
    {
        const auto start=Clock::now();
        auto skin=fn();
        const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        assert(skin.Faces.size()==a.Faces.size() && !skin.Points.empty());
        return ms;
    };
    for (size_t i=0;i<oldMs.size();++i)
    {
        if (i%2) {newMs[i]=time(compact);oldMs[i]=time(dense);}
        else {oldMs[i]=time(dense);newMs[i]=time(compact);}
        if (i%2) {newBasis[i]=basisTime(b,base);oldBasis[i]=basisTime(a,stockBase);}
        else {oldBasis[i]=basisTime(a,stockBase);newBasis[i]=basisTime(b,base);}
    }
    for (auto* values:{&oldMs,&newMs,&oldBasis,&newBasis})
    {
        auto& v=*values;
        std::sort(v.begin(),v.end());
        std::printf("%s warm60 ms median=%.4f p95=%.4f max=%.4f\n",
            values==&oldMs?"dense":values==&newMs?"compact":values==&oldBasis?"dense_basis":"compact_basis",
            .5*(v[29]+v[30]),v[56],v[59]);
    }
}
}

int main()
{
    TerraTest::Survey s(1166);
    int trees=0;
    auto masks=TerraTest::ShelfSites(s,[](double x,double y,double r)
    {
        return std::hypot(x-std::clamp(x,48.,64.),y-std::clamp(y,-92.,-80.))<=r+Margin+Taper;
    },trees);
    assert(trees==3);
    Verify({s},masks,true);
    Verify({s,0,0.,false,true},masks);
    std::reverse(masks.begin(),masks.end());
    Verify({s},masks);
    Verify({s},{});
    Verify({s},{{56.,-87.,22.}});
    Verify({s},{{NAN,-89.,.1}});
    Verify({s,0,.00009},masks);
    Verify({s,0,.001},masks);
    Verify({s,0,0.,true},masks);
    for (int k=0;k<65;++k)
        masks.push_back({48.+16.*Coast::Unit(1166,k,0,92),-92.+12.*Coast::Unit(1166,k,0,93),.05+.013*k});
    masks.resize(65);
    Verify({s},masks);
    masks.pop_back();
    Verify({s},masks);
    std::puts("PASS exact compact indices, contact, material and shading inputs");
}
