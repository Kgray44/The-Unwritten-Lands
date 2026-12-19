#include "CragProof.h"
#include "Verdant/Terra/Shore.h"
// Most changed dry coastal area with an unchanged dry floor under the
// eye. This is a targeted visual comparison, separate from Atlas.
static void Camera(const V::World& a,const V::World& b)
{
    int best=0;
    double x=0.,y=0.,eye=0.,tx=0.,ty=0.,tz=0.;
    for(int k=0;k<V::Count;++k)
    {
        const auto cm=[&](int n){return std::abs(a.Nodes[n].Cm-b.Nodes[n].Cm);};
        if (cm(k)<35) continue;
        int area=0;
        for(int j=-2;j<=2;++j) for(int i=-2;i<=2;++i) area+=cm(k+i+V::Width*j);
        if (area<=best) continue;
        for(int dir=0;dir<16;++dir)
        {
            const double angle=std::numbers::pi*dir/8.;
            const double u=V::X(k)+16.*std::cos(angle),v=V::Y(k)+16.*std::sin(angle);
            const auto start=a.At(u,v),end=b.At(u,v);
            if(!start || !end || start->ElevationM!=end->ElevationM || start->ElevationM<2. ||
                start->WaterM<10. || start->NormalZ<.93 || end->NormalZ<.93) continue;
            const double z=start->ElevationM+1.72;
            const double target=.01*std::max(a.Nodes[k].Cm,b.Nodes[k].Cm)+.15;
            bool open=true;
            for(int i=1;i<128 && open;++i)
            {
                const double t=i/128.;
                const double px=Coast::Mix(u,V::X(k),t),py=Coast::Mix(v,V::Y(k),t);
                open=std::max(a.At(px,py)->ElevationM,b.At(px,py)->ElevationM)<Coast::Mix(z,target,t);
            }
            if (!open) continue;
            best=area;
            x=u;y=v;eye=z;tx=V::X(k);ty=V::Y(k);tz=target;
            break;
        }
    }
    assert(best>0);
    std::printf("station eye=%.4f,%.4f,%.4f to=%.2f,%.2f,%.2f adjusted=%.2fm3\n",x,y,eye,tx,ty,tz,.16*best);
}
int main()
{
    namespace S=V::Shore;
    assert(!S::Generate({401,512.,84.}).Valid());
    std::setvbuf(stdout,nullptr,_IONBF,0);
    for (unsigned seed:{204u,205u,207u,222u,31u,109u,1166u})
    {
        Coast::Field f{seed,512.,84.};
        auto w=seed==204?V::Till::Generate(f):U::Find(f,8)?U::Generate(f):V::GenerateCove(f);
        const auto t=Clock::now();
        auto b=V::Shore::Generate(f);
        const double ms=Elapsed(t);
        assert(b.Valid() && S::Matches(f,8,b.Producer,b.Digest));
        assert(!S::Matches(f,7,b.Producer,b.Digest) && !S::Matches(f,8,w.Producer,w.Digest));
        assert(b.Nodes==S::Generate(f).Nodes);
        assert(Waterline(w)==Waterline(b));
        TerrainCheck::River first(w),last(b);
        auto proof=S::Inspect(f,8,b,last.Course,last.Budget);
        assert(proof && proof->MaxFluxErrorM3s<.0001 && !S::Inspect(f,8,w,first.Course,first.Budget));
        auto altered=last.Budget;
        altered.Gains[100]*=1.1;
        assert(!S::Inspect(f,8,b,last.Course,altered));
        Camera(w,b);
        if(seed==204) Seams(b);
        first.Stock(w);last.Stock(b);TerrainCheck::CompareCreek(first,last);
        int cm=0,maxcut=0,maxfill=0,cuts=0,fill=0,steep=0,big=0,net=0;
        double slope=0.;
        for (int k=0;k<V::Count;++k)
        {
            const auto& q=w.Nodes[k];
            const auto& p=b.Nodes[k];
            const int d=p.Cm-q.Cm;
            assert(p.CoastM==q.CoastM && p.ChannelM==q.ChannelM);
            if(d==0) continue;
            assert(std::abs(.01*d-(p.SedimentM-q.SedimentM-p.ScourM+q.ScourM))<.00001);
            for(int offset:V::Crags::Rockfall::Edges) assert(w.HeightCm(k+offset)>130.);
            assert(p.Cm>=210 && q.Cm>210 && p.ChannelM>64.);
            cuts+=d<0;fill+=d>0;
            net+=d;cm+=std::max(0,d);maxcut=std::min(d,maxcut);maxfill=std::max(d,maxfill);
            big+=std::abs(d)>=50;
            const double g=std::hypot(p.Cm-b.HeightCm(k+1),p.Cm-b.HeightCm(k+257))/400.;
            const double h=std::hypot(q.Cm-w.HeightCm(k+1),q.Cm-w.HeightCm(k+257))/400.;
            steep+=int(g>.6)-int(h>.6);
            slope=std::max(slope,g);
        }
        assert(!net && cuts>250 && fill>250 && big>=30);
        std::printf("%u %08x cut=%d fill=%d net=%d m3=%.1f range=%d..%d steep=%d half=%d slope=%.3f ms=%.2f\n",seed,b.Digest,cuts,fill,net,.16*cm,maxcut,maxfill,steep,big,slope,ms);
    }
}
