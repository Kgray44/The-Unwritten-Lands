#include "Verdant/Terra/ProvinceScarp.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <map>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace P=Terra::Province;
namespace S=P::Scarp;

static void Verify(const P::Ground& g,const S::Panel& mesh)
{
    const auto key=mesh.Identity();
    const auto q=mesh.Frame();
    const auto points=mesh.Vertices();
    const auto triangles=mesh.Faces();
    assert(int(mesh.Removed().size())==2*q.Length && int(points.size())==6*q.Length-2 &&
        int(triangles.size())==10*q.Length-8);
    std::map<std::pair<int,int>,std::array<int,2>> edges;
    double signedArea=0.,under=0.;
    for (const auto& f:triangles)
    {
        for (int i=0;i<3;++i)
        {
            const int u=f[i],v=f[(i+1)%3];
            assert(u>=0 && u<int(points.size()) && u!=v);
            ++edges[{std::min(u,v),std::max(u,v)}][int(u>v)];
        }
        const auto a=points[f[0]],b=points[f[1]],c=points[f[2]];
        const double dx=b.X-a.X,dy=b.Y-a.Y,dz=b.Z-a.Z;
        const double ex=c.X-a.X,ey=c.Y-a.Y,ez=c.Z-a.Z;
        const double det=dx*ey-dy*ex;
        // All facets have positive area in the strike/elevation section.
        // The shell is a graph there even where the plan view folds over.
        assert(q.DX*(dy*ez-dz*ey)+q.DY*(dz*ex-dx*ez)>1.e-6 && std::abs(det)>1.e-6);
        signedArea-=det*.5;
        if (det>0.) under+=det*.5;
    }
    assert(std::abs(signedArea-q.Length)<1.e-9 && under>.15);
    int rim=0;
    for (const auto& [edge,count]:edges)
    {
        if (count[0]==1 && count[1]==1) continue;
        assert(count[0]+count[1]==1);
        const auto a=points[edge.first],b=points[edge.second];
        assert(std::hypot(a.X-b.X,a.Y-b.Y)==1.);
        for (int h=0;h<=8;++h)
        {
            const double x=a.X+(b.X-a.X)*h/8.,y=a.Y+(b.Y-a.Y)*h/8.;
            const auto c=mesh.At(key,x,y);
            assert(c && c->Count==1 && std::abs(c->Layers[0].Z-g.Face(x,y)->Height(x,y))<1.e-9);
        }
        ++rim;
    }
    assert(rim==2*q.Length+2);
    double maxGap=0.,maxRelief=0.;
    int triple=0;
    for (int i=0;i<20*q.Length;++i) for (int j=0;j<20;++j)
    {
        const double u=(j+.211)/20.,v=(i+.335)/20.;
        const double x=q.X+q.DX*u-q.DY*v,y=q.Y+q.DY*u+q.DX*v;
        const auto c=mesh.At(key,x,y);
        assert(c && (c->Count==1 || c->Count==3));
        for (int k=0;k<c->Count;++k)
        {
            const auto& contact=c->Layers[k];
            const auto f=triangles[contact.Primitive];
            const auto a=points[f[0]],b=points[f[1]],d=points[f[2]];
            const double nx=(b.Y-a.Y)*(d.Z-a.Z)-(b.Z-a.Z)*(d.Y-a.Y);
            const double ny=(b.Z-a.Z)*(d.X-a.X)-(b.X-a.X)*(d.Z-a.Z);
            const double nz=(b.X-a.X)*(d.Y-a.Y)-(b.Y-a.Y)*(d.X-a.X);
            assert(std::abs((x-a.X)*nx+(y-a.Y)*ny+(contact.Z-a.Z)*nz)<1.e-9);
            assert(contact.Ceiling==(k==1) && contact.Ceiling==(nz>0.));
            if (k) assert(contact.Z>c->Layers[k-1].Z);
        }
        if (c->Count==3)
        {
            ++triple;
            maxGap=std::max(maxGap,c->Layers[1].Z-c->Layers[0].Z);
        }
        maxRelief=std::max(maxRelief,std::abs(c->Layers[c->Count-1].Z-g.Face(x,y)->Height(x,y)));
    }
    assert(triple>0 && maxGap>0. && maxRelief>0.);
    auto stale=key;++stale.Surface;
    assert(!mesh.At(stale,q.X,q.Y) && !mesh.At(key,q.X-q.DX,q.Y-q.DY));
    assert(!mesh.At(key,points[4].X,points[4].Y)); // tangent to the return
    std::printf("rib (%d,%d) uphill (%d,%d) %d m faces %zu rim %d overhang %.5f m2 "
        "three-hit %d/%d max recess %.5f max relief %.5f m\n",q.X,q.Y,q.DX,q.DY,q.Length,
        triangles.size(),rim,under,triple,q.Length*400,maxGap,maxRelief);
}

static bool Probe(const P::Ground& g,const Verdant::Province::Chart& c,int cx,int cy)
{
    const S::Key k{g.ChartSignature(),g.Digest(),1,2,3,4};
    // Synthetic rights for an isolated ground-only experiment, never an
    // occupancy record. The local screen reads only immutable terrain.
    const auto ok=[](S::Key,const S::Panel&){return true;};
    const auto absent=[](S::Key,const S::Panel&){return std::optional<bool>{};};
    for (int ring=1;ring<=180;++ring)
    for (int d=-ring;d<ring;++d)
    for (int j=0;j<4;++j)
    {
        const int x=cx+(j==0?ring:j==1?-d:j==2?-ring:d);
        const int y=cy+(j==0?d:j==1?ring:j==2?-d:-ring);
        const auto t=g.Face(x,y);
        if (!t || t->Step!=1) continue;
        for (int axis:{0,1})
        {
            const double delta=(axis?t->C:t->B)-t->A;
            if (std::abs(delta)<1.20) continue;
            const int s=delta<0.?-1:1;
            const S::Strip q{x+(!axis && s<0),y+(axis && s<0),axis?0:s,axis?s:0,3};
            const auto panel=S::Panel::Stage(g,c,k,q,ok);
            if (!panel) continue;
            assert(panel==S::Panel::Stage(g,c,k,q,ok) && !S::Panel::Stage(g,c,k,q,absent));
            auto wrong=k;++wrong.Terrain;
            assert(!S::Panel::Stage(g,c,wrong,q,ok));
            auto invalid=q;invalid.DX=invalid.DY=1;
            assert(!S::Panel::Stage(g,c,k,invalid,ok));
            Verify(g,*panel);
            auto extended=q;extended.Length=8;
            if (const auto wide=S::Panel::Stage(g,c,k,extended,ok)) Verify(g,*wide);
            return true;
        }
    }
    return false;
}

int main(int argc,char** argv)
{
    const unsigned seed=argc>1?unsigned(std::strtoul(argv[1],nullptr,10)):204u;
    const auto c=Verdant::Province::Make(seed);
    const auto g=P::Ground::BuildFalls(seed,c);
    assert(g.Valid());
    std::printf("dry scarp %u %016llx\n",seed,static_cast<unsigned long long>(g.Digest()));
    int count=0;
    for (const auto& peak:c.Peaks)
        count+=Probe(g,c,int(std::round(peak.Centre.X)),int(std::round(peak.Centre.Y)));
    assert(count>0);
}
