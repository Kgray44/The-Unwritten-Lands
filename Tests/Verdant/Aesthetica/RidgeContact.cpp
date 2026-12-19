// Standalone with /I Tests/Verdant/Terra from the coverage-enabled T1 pin.
// Check the surface chart against Terra's actual dry exclusions and vertex
// alpha. Do not create a second persistent copy of the procedural slope.
#include <ShelfSites.h>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>

#ifdef NDEBUG
#error Ridge contact tests require assertions
#endif

int main()
{
    using namespace Terra::Outcrop;
    TerraTest::Survey site(1166);
    int trunks=0;
    auto masks=TerraTest::ShelfSites(site,[](double x,double y,double r)
    {
        return std::hypot(x-std::clamp(x,48.,64.),y-std::clamp(y,-92.,-80.))<=r+Margin+Taper;
    },trunks);
    assert(trunks==3 && masks.size()==7);
    const auto skin=Build(site.Field,7,site.Digest,true,
        [&](double x,double y,double& z){z=site.Ground(x,y); return true;},masks);
    assert(skin.Points.size()==W*H && !skin.Faces.empty());
    auto chart=[](const Point& p)
    {
        const double u=p.X,v=.815*p.Z-.58*p.Y;
        return std::array<double,2>{u+.121*std::sin(.81*u+.47*v),v+.052*std::sin(-.39*u+1.37*v)};
    };
    int buried=0,interior=0,feather=0;
    for (const auto& p:skin.Points)
    {
        const double edge=std::round(p.Coverage*255.)/255.;
        assert(0.<=edge && edge<=1.);
        if (p.Offset<=0.) { assert(edge==0.); ++buried; }
        if (edge==1.) ++interior;
        if (edge>0. && edge<1.) ++feather;
        for (double crown:{-.39,0.,.39})
        {
            const double shifted=edge+crown*edge*(1.-edge)*1.6*.86;
            assert(0.<=shifted && shifted<=1.);
            if (edge==0. || edge==1.) assert(shifted==edge);
        }
    }
    assert(buried && interior>500 && feather>500);
    std::vector<double> ratio;
    for (size_t i=0;i<skin.Faces.size();i+=3)
    {
        const auto &a=skin.Points[skin.Faces[i]],&b=skin.Points[skin.Faces[i+1]],&c=skin.Points[skin.Faces[i+2]];
        const auto p=chart(a),q=chart(b),r=chart(c);
        const double dx=b.X-a.X,dy=b.Y-a.Y,dz=b.Z-a.Z;
        const double ex=c.X-a.X,ey=c.Y-a.Y,ez=c.Z-a.Z;
        const double area=std::hypot(dy*ez-dz*ey,dz*ex-dx*ez,dx*ey-dy*ex);
        const double projected=(q[0]-p[0])*(r[1]-p[1])-(r[0]-p[0])*(q[1]-p[1]);
        assert(area>0. && projected>0.);
        ratio.push_back(projected/area);
    }
    std::sort(ratio.begin(),ratio.end());
    auto at=[&](double fraction){ return ratio[size_t(fraction*(ratio.size()-1))]; };
    std::printf("T1 faces=%zu alpha8 buried=%d feather=%d full=%d chart area min/p05/p50/p95/max %.4f %.4f %.4f %.4f %.4f\n",
        ratio.size(),buried,feather,interior,at(0.),at(.05),at(.50),at(.95),at(1.));
    assert(at(0.)>.55 && at(.05)>.75 && at(.95)<1.25 && at(1.)<1.40);
}
