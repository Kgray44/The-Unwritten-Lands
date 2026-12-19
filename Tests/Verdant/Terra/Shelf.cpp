#include "ShelfSites.h"
#include <chrono>
#include <cstdio>
#ifdef NDEBUG
#error Shelf regression requires assertions
#endif

int main(int argc,char**)
{
    using namespace Terra::Outcrop;
    TerraTest::Survey s(1166);
    int trees=0;
    auto masks=TerraTest::ShelfSites(s,[](double x,double y,double r)
    {
        return std::hypot(x-std::clamp(x,48.,64.),y-std::clamp(y,-92.,-80.))<=r+Margin+Taper;
    },trees);
    auto read=[&](double x,double y,double& z){z=s.Ground(x,y);return true;};
    auto build=[&](){return Build(s.Field,7,s.Digest,true,read,masks);};
    auto a=build();
    std::printf("trees=%d rocks=%zu faces=%zu\n",trees,masks.size()-trees,a.Faces.size()/3);
    for (auto m:masks) std::printf("mask %.4f %.4f %.4f\n",m.X,m.Y,m.Radius);
    assert(trees==3 && masks.size()==7);
    std::reverse(masks.begin(),masks.end());
    std::array<double,31> time;
    for (auto& ms:time)
    {
        auto start=std::chrono::steady_clock::now();
        const auto b=build();
        ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        assert(a.Faces==b.Faces);
        for (int i=0;i<W*H;++i) assert(a.Points[i].Z==b.Points[i].Z);
    }
    std::sort(time.begin()+1,time.end());
    // Reach both ends of the wash on completely buried edges. A closed
    // clearance disk in the middle of a slab fails this test.
    std::array<bool,W*H> seen{};
    std::vector<int> todo{69+41*W}; // 56.625, -86.875
    bool high=false,low=false;
    while (!todo.empty())
    {
        const int k=todo.back();
        todo.pop_back();
        if (seen[k] || a.Points[k].Offset>0.) continue;
        seen[k]=true;
        high|=k/W==0;
        low|=k/W==H-1;
        if (k%W) todo.push_back(k-1);
        if (k%W<W-1) todo.push_back(k+1);
        if (k>=W) todo.push_back(k-W);
        if (k<W*(H-1)) todo.push_back(k+W);
    }
    assert(high && low);
    Support ground;
    assert(ground.Load(s.Field,read,4.));
    double gap=1.e6,maxN=0.,maxGB=0.,maxY=-92.;
    int contacts=0;
    for (size_t i=0;i<a.Faces.size();i+=3)
    {
        bool buried=false;
        for (int n=0;n<3;++n)
        {
            const auto& p=a.Points[a.Faces[i+n]];
            buried|=p.Offset<=0.;
            const auto frame=ground.At(p.X,p.Y);
            maxN=std::max(maxN,frame.Normal.Z);
            maxGB=std::max(maxGB,frame.GB);
            maxY=std::max(maxY,p.Y);
        }
        if (buried)
        {
            ++contacts;
            for (int n=0;n<3;++n) assert(a.Points[a.Faces[i+n]].Coverage==0.f);
        }
    }
    std::printf("contact_faces=%d max_normal_z=%.6f max_GB=%.6f downhill_edge=%.3f\n",contacts,maxN,maxGB,maxY);
    assert(contacts && maxN<=.80 && maxGB<=.026 && maxY< -81.25);
    for (size_t i=0;i<a.Faces.size();i+=3)
    for (const auto& m:masks)
    {
        bool inside=true;
        for (int n=0;n<3;++n)
        {
            const auto& p=a.Points[a.Faces[i+n]];
            const auto& q=a.Points[a.Faces[i+(n+1)%3]];
            const double x=m.X-p.X,y=m.Y-p.Y,u=q.X-p.X,v=q.Y-p.Y;
            inside&=u*y-v*x<=0.;
            const double t=std::clamp((x*u+y*v)/(u*u+v*v),0.,1.);
            gap=std::min(gap,std::hypot(x-t*u,y-t*v)-m.Radius);
        }
        assert(!inside);
    }
    assert(gap>0.);
    int exposed=0,blue=0,feather=0,interior=0;
    double worst=0.;
    for (int j=0;j<H;++j)
    {
        for (int i=0;i<W;++i)
        {
            const auto p=a.Points[i+j*W];
            assert(std::abs(s.Ground(p.X,p.Y)+p.Offset-p.Z)<1.e-10);
            assert(p.Coverage>=0.f && p.Coverage<=1.f);
            if (p.Offset<=0.) assert(p.Coverage==0.f);
            if (p.Offset>0.)
            {
                ++exposed;
                feather+=p.Coverage>0.f && p.Coverage<1.f;
                interior+=p.Coverage==1.f;
                blue+=p.B>p.R;
                worst=std::max(worst,p.Offset);
            }
            if (argc>1 && !(j%3) && !(i%2))
                std::putchar(p.Offset>0.02?'#':p.Offset>.006?'+':p.Offset>0.?'.':' ');
        }
        if (argc>1 && !(j%3)) std::puts("");
    }
    assert(exposed>3400 && !blue && worst<.05 && feather>500 && interior>500);
    std::printf("PASS wash open, gap=%.4f feather=%d interior=%d\n",gap,feather,interior);
    std::printf("visible=%d blue=%d max_mm=%.4f capacity_B=%zu p50_ms=%.4f p95_ms=%.4f\n",
        exposed,blue,worst*1000.,a.Bytes(),time[15],time[29]);
}
