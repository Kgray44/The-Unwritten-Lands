#pragma once
#include "ForestSurvey.h"
#include "Verdant/Biosphere/ProvinceLower.h"

// Optional diagnostic streamed to the test's stdout. The simulation
// never reads a station. The aperture fits entirely inside the 2x2
// central tiles, including every signed stem whose crown could touch it.
namespace ForestSurvey
{
namespace Optics
{
namespace Reg=T::Registered;
inline void Write(unsigned layer,const Verdant::Wildwood::Stem& t,const Reg::Frame& m,
                  unsigned mount,unsigned slot,double radius,bool solid)
{
    std::printf("@plant %u %llu %u %u %u %.17g %u %.17g",layer,t.Id,t.Form,mount,slot,radius,unsigned(solid),t.Scale);
    for (const auto& axis:{m.Pivot,m.X,m.Y,m.Z}) std::printf(" %.17g %.17g %.17g",axis.X,axis.Y,axis.Z);
    std::putchar('\n');
}

template<class Source,class Shrubs,class Herbs>
void Emit(const T::Lower::Key& key,const Source& src,const Atlas& adults,const Shrubs& shrubs,
          const Herbs& herbs,int x0,int y0,unsigned mode)
{
    const auto& k=key.Upper.Forest;
    const int cx=64*x0,cy=64*y0;
    std::printf("@province %u %llx %llx %llx %llx %llx %llx %llx %llx %u %u %u %d %d\n",
        k.Seed,k.Layout,k.Terrain,k.Water,k.Occupancy,k.Ecology,key.Upper.Events,key.Upper.Lower,
        key.Colonies,key.Tag,mode,T::D::Revision,cx,cy);
    // The signed millimetre lattice. Dynamic edits and smaller triangles
    // require their own capture rather than extrapolating this mesh.
    for (int j=-64;j<=64;++j)
    {
        std::printf("@ground %d",j);
        for (int i=-64;i<=64;++i)
        {
            const auto t=src.Land.Face(cx+i,cy+j);
            assert(t);
            const auto z=t->Height(cx+i,cy+j)*1000.;
            assert(std::abs(z-std::round(z))<1.e-6);
            std::printf(" %d",int(std::round(z)));
        }
        std::putchar('\n');
    }
    // Two 48 m transects separated by 64 m. Output every station even if
    // terrain, water or trunk clearance disqualifies its use for walking.
    for (int dy:{32,-32})
    for (int dx=-24;dx<=24;dx+=16)
    {
        const auto p=src.Land.Sample(cx+dx,cy+dy);
        assert(p);
        if (mode==3 || mode==4 || mode==5 || mode==6)
        {
            const auto f=T::FloorAt(k,src,cx+dx,cy+dy,adults);
            assert(f);
            std::printf("site55 %u %d %d %.17g %.17g %.17g %.17g %.17g %.17g %.17g\n",
                mode,dx,dy,f->Breakage,f->Disturbance,f->Regrowth,f->Shade,f->Sun,p->Soil,p->Bedrock);
        }
        std::printf("@eye %d %d %.17g %.17g %.17g %.17g\n",dx,dy,p->ElevationM,p->Grade,p->CoastM,p->BankM);
    }
    unsigned count=0;
    for (int j=y0-1;j<=y0;++j)
    for (int i=x0-1;i<=x0;++i)
    {
        const auto a=adults(k,i,j);
        const auto b=shrubs(key.Upper,i,j);
        const auto c=herbs(key,i,j);
        assert(a && b && c);
        for (const auto& r:*a)
        {
            Write(0,r.Tree,Reg::Basis(r.Tree),unsigned(r.Mount),r.Slot,r.CrownM,r.Solid);
            ++count;
        }
        for (const auto& q:*b)
        {
            Write(1,q.Tree,Reg::Basis(q.Tree),0,0,q.SweepM,false);
            ++count;
        }
        for (const auto& p:*c)
        {
            Write(2,p.Stem.Tree,T::Lower::FrameOf(p),0,0,p.Stem.SweepM,false);
            ++count;
        }
    }
    std::printf("@sealed %u\n",count);
}
}
}
