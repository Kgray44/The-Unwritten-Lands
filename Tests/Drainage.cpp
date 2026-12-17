#include "../Source/UnwrittenLands/CoastRill.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace Coast;

struct Result
{
    int Steep=0, Oblique=0, Up=0, Turns=0;
    double Alignment=0., Length=0.;
};

Result Measure(const Field& field,int version)
{
    std::vector<double> terrain(257*257);
    const double step=field.Radius/128.;
    for (int k=0;k<257*257;++k)
        terrain[k]=100.*TerrainHeight(field,version,(k%257-128)*step,(k/257-128)*step);
    auto height=[&](int k){ return terrain.at(k); };
    auto land=[&](double x,double y)
    {
        const auto q=RillFace(x/step,y/step);
        const int k=(q.Y+128)*257+q.X+128;
        return q.At(height(k),height(k+q.Step),height(k+257*q.Step))*.01;
    };
    const auto raw=TraceCreek(field,version,true,height);
    Rill r,again;
    r.Build(field,raw,height,true,version==5);
    again.Build(field,TraceCreek(field,version,true,height),height,true,version==5);
    assert(r.Count==again.Count && r.Count>=2 && r.Count<=BendCapacity);
    // Incision can reach sea level before the last vertex. The
    // submerged toe is allowed to flatten, never to flow uphill.
    for (int i=1;i<r.Count;++i)
        assert(r.Path[i].Z<r.Path[i-1].Z || (r.Path[i].Z==0. && r.Path[i-1].Z==0.));
    Result result;
    int side=0;
    for (int i=0;i<r.Count;++i)
    {
        const auto& b=r.Path[i];
        const auto& repeat=again.Path[i];
        assert(b.X==repeat.X && b.Y==repeat.Y && b.Z==repeat.Z && b.Along==repeat.Along);
        assert(b.Z<=land(b.X,b.Y)+1.e-8);
        if (!i) continue;
        const auto& a=r.Path[i-1];
        const double x=.5*(a.X+b.X),y=.5*(a.Y+b.Y),len=b.Along-a.Along;
        const double u=(b.X-a.X)/len,v=(b.Y-a.Y)/len;
        const double dx=(land(x-2.,y)-land(x+2.,y))*.25;
        const double dy=(land(x,y-2.)-land(x,y+2.))*.25;
        const double grade=std::hypot(dx,dy);
        const double c=(dx*u+dy*v)/std::max(grade,.00001);
        if (grade>=.12)
        {
            ++result.Steep;
            result.Alignment+=c;
            result.Oblique+=c<.8;
        }
        else if (std::abs(v)>.2)
        {
            const int turn=v>0. ? 1 : -1;
            if (side && side!=turn) ++result.Turns;
            side=turn;
        }
        result.Up+=land(b.X,b.Y)>land(a.X,a.Y)+.00001;
        // Sample both banks through the bed and the shoulder. Carving
        // cannot lift a levee above a single unmodified triangle.
        for (int j=-28;j<=28;++j)
        {
            const double sx=x-.25*j*v,sy=y+.25*j*u;
            const double floor=land(sx,sy);
            const auto sample=r.Vertex(field,sx,sy,floor);
            assert(std::isfinite(sample.Bed) && sample.Bed<=floor+1.e-9);
            if (!j && b.Z>1.3)
                assert(sample.Depth>0. && sample.VX*u+sample.VY*v>0.);
        }
    }
    const auto& last=r.Path[r.Count-1];
    assert(std::abs(land(last.X,last.Y))<1.e-6 && std::abs(last.Z)<1.e-6);
    result.Length=last.Along;
    result.Alignment/=std::max(1,result.Steep);
    std::printf("v%d seed %u radius %.0f length %.2f steep %d alignment %.4f oblique %d uncut_rises %d swings %d\n",
                version,field.Seed,field.Radius,last.Along,result.Steep,result.Alignment,
                result.Oblique,result.Up,result.Turns);
    return result;
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    for (U32 seed : {1166u,109u,31u,456u,3328u})
    {
        const Field f{seed,512.,84.};
        const auto old=Measure(f,4),next=Measure(f,5);
        assert(next.Steep>10 && next.Alignment>.95 && next.Alignment>old.Alignment);
        assert(next.Oblique==0 && next.Up<=old.Up);
        if (seed==1166)
            assert(next.Turns>=4 && next.Up==0 && std::abs(old.Length-219.20)<.01);
    }
    Measure({1166u,256.,84.},5);
    Measure({1166u,1024.,84.},5);
    std::puts("Drainage PASS");
}
