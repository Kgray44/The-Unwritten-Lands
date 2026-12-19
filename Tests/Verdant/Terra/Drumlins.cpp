#include "UplandsFixture.h"
#include "Verdant/Terra/Drumlins.h"
int main()
{
    const Coast::Field f{204,512.,84.};
    const auto w=V::Drumlins::Generate(f);
    assert(w.Valid() && w.Producer==V::Drumlins::Producer);
    const auto grid=Verdant::FValleyGrid::Prepare(f,w);
    assert(grid && grid->Digest()==w.Digest);
    A::Passage strip{};
    const bool dry=A::Checks::Strip(w,strip);
    const auto z=[&](int k){return grid->HeightCm(k);};
    const auto ground=[&](double x,double y)
    {
        const auto t=Coast::RillFace(x/4.,y/4.);
        const int k=V::Index(t.X+128,t.Y+128);
        return t.At(z(k),z(k+t.Step),z(k+257*t.Step))*.01;
    };
    const auto trace=Coast::TraceCreek(f,V::DrainageVersion,true,z);
    assert(trace.Count==w.Course.Count);
    Coast::Rill r;
    r.Build(f,trace,z,true,true,true);
    r.FocusRapids();
    const auto obstacles=Obstacles(w,r);
    r.Rocks=obstacles;
    Coast::Catchment basin;
    basin.Gather(trace,z);
    Coast::Discharge q;
    q.Build(f,r,ground,true,&trace,&basin);
    std::printf("terrain %08x path %d fitted %d sections %zu area %.1f rate %.9f dry %d grade %.4f\n",
        w.Digest,w.Course.Count,r.Count,q.Supply.size(),q.AreaM2,q.Rate,dry,strip.MaxGrade);
    for (const auto& a:r.Rocks) std::printf("{%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f}\n",a.X,a.Y,a.U,a.V,a.A,a.B,a.Top);
    assert(dry && U::Inspect(f,8,w,r,q));
    assert(!U::Inspect(f,8,U::Generate(f),r,q));
    assert(!U::Matches(f,8,U::Producer,w.Digest));
    assert(!U::Inspect(f,7,w,r,q));
    Fields(w);
    int land=0,changed=0,edge=0,peak=0,steep=0,prior=0;
    const auto old=U::Generate(f);
    for(int k=0;k<V::Count;++k)
    {
        land+=z(k)>0;
        if (k>257 && k+257<V::Count)
        {
            const auto cliff=[&](const auto& map)
            {
                return map.HeightCm(k)>0 && std::hypot(map.HeightCm(k+1)-map.HeightCm(k-1),
                    map.HeightCm(k+257)-map.HeightCm(k-257))>800.;
            };
            steep+=cliff(w);
            prior+=cliff(old);
        }
        peak=std::max(peak,int(z(k)));
        changed+=std::abs(z(k)-old.HeightCm(k))>=100;
        edge+=(z(k)>0)!=(old.HeightCm(k)>0);
    }

    std::printf("dry points %d moved above 1m %d coastline %d peak %d\n",land,changed,edge,peak);
    std::printf("dry grades above 45 degrees %d -> %d\n",prior,steep);
    assert(changed>30000 && edge>3000 && land>20000 && steep*3<prior);
    assert(V::Drumlins::Generate(f).Nodes==w.Nodes);
}
