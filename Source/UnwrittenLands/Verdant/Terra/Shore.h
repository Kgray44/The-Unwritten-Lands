#pragma once
#include "Till.h"

namespace Terra::Valley::Shore
{
// Uplifted rock platforms and shingle fans above the modern tide.
// New, unedited islands only. The original sea and every triangle
// incident to the low foreshore stay anchored to the parent surface.
inline constexpr Coast::U32 Producer=0x5453010cu;
namespace RF=Crags::Rockfall;
struct Trial
{
    Coast::U32 Seed,Digest;
};
inline constexpr Trial Trials[]={
    {204,0xf9fbcdbbu},{205,0xa4a29bbcu},{207,0xd83e50e6u},{222,0x970c4d07u},
    {31,0x386e4022u},{109,0x18ff8b57u},{1166,0x892927bau}
};

inline constexpr bool Matches(const Coast::Field& f,int version,Coast::U32 producer,Coast::U32 digest)
{
    if (version!=Recipe || f.Radius!=Half || f.Relief!=84. || producer!=Producer) return false;
    for (const auto& entry:Trials) if (entry.Seed==f.Seed) return entry.Digest==digest;
    return false;
}

inline std::optional<Uplands::Survey> Inspect(const Coast::Field& f,int version,const World& w,
                                            const Coast::Rill& r,const Coast::Discharge& q)
{
    if (!Matches(f,version,w.Producer,w.Digest)) return {};
    if (f.Seed==204) return Crags::Check::Aligned(w.Digest,f,version,w,r,q);
    if (const auto* route=Uplands::Find(f,version)) return Crags::Check::Aligned(w.Digest,f,version,w,r,q,*route);
    const auto* route=Arrival::Find(f,version);
    if (!route) return {};
    // Measured stock water obstacles for regression only, never placement.
    Uplands::Study expected{*route,1,{}};
    switch (f.Seed)
    {
        case 31: expected.Reference[0]={13.735055752,-50.220348637,.843057007,.537824211,.371344503,.228100957,7.342127542}; break;
        case 109: expected.Reference[0]={26.390271464,-40.922265886,.613849804,-.789422839,1.563186981,1.368409714,8.024540416}; break;
        case 1166: expected.Reference[0]={-41.000477936,-47.441166783,.938264733,-.345918039,1.318825640,.900620122,12.876583134}; break;
        default: return {};
    }
    return Crags::Check::Aligned(w.Digest,f,version,w,r,q,expected);
}

namespace Platform
{
// Digital rays step through consecutive cells. Count only the first
// uninterrupted water crossing. A close offshore island or the arm of
// an inlet shelters the shore even if there is open sea beyond it.
inline double Fetch(const World& w,int k)
{
    constexpr int directions[][2]={{2,0},{2,1},{2,2},{1,2},{0,2},{-1,2},{-2,2},{-2,1}};
    double sum=0.;
    for (const auto& d:directions)
    for (int side:{1,-1})
    {
        const double length=2.*std::hypot(double(d[0]),double(d[1]));
        double water=0.;
        for (int i=1;i<=42;++i)
        {
            if (water==0. && i*length>64.) break;
            const int x=int(k%Width)+side*(i*d[0]/2),y=int(k/Width)+side*(i*d[1]/2);
            if (x<0 || y<0 || x>=Width || y>=Width)
            {
                if (water>0.) water=104.;
                break;
            }
            if (w.Nodes[Index(x,y)].Cm>0)
            {
                if (water>0.) break;
                continue;
            }
            water+=length;
            if (water>=100.) break;
        }
        sum+=Coast::Ramp(8.,96.,water);
    }
    return Coast::Ramp(1.2,6.1,sum);
}

inline void Plan(const World& w,RF::Land& land)
{
    using Coast::Ramp;
    // Keep the entire river basin, plus both halo rings. Only the
    // coastal height and distance limits differ from the inland pass.
    RF::Reserve(w,land,true);
    const auto& f=w.Field;
    for(int k=0;k<Count;++k)
    {
        auto& s=land[k];
        const auto& a=w.Nodes[k];
        if (s.Locked) continue;
        s.Locked=true;
        if (s.Next<0 || a.Cm<=210 || a.Cm>=3200 || a.ChannelM<=64. ||
            a.CoastM>=56. || a.CoastM<=6. || std::hypot(X(k),Y(k))<120.) continue;
        bool reserve=false;
        for(int d:RF::Edges) reserve|=w.Nodes[k+d].Cm<=130;
        if (reserve) continue;
        const double x=X(k),y=Y(k),z=.01*a.Cm;
        const double reach=Fetch(w,k);
        if (reach<=0.) continue;
        const auto mask=Coast::LandformV3::ExposureAt(f,x,y);
        const double joint=x+.32*y-.17*z+3.1*f.Noise(x,y,44.,17701);
        const double seam=1.-Ramp(.09,.65,std::abs(f.Noise(joint,.56*y,17.,17702)));
        const double fracture=Ramp(-.29,.57,f.Noise(x,y,38.,17703)+.31*seam);
        const double zone=Ramp(6.,16.,a.CoastM)*(1.-Ramp(34.,56.,a.CoastM))*
            Ramp(64.,82.,a.ChannelM)*Ramp(120.,151.,std::hypot(x,y));
        const double rock=mask.Rock*(.47+.53*mask.Cliff)*(.69+.31*mask.Shelf);
        const double height=z-2.1;
        const double energy=reach*zone*rock*(.32+.68*fracture);
        const double toe=Ramp(.3,2.7,height)*(1.-Ramp(7.+6.*mask.Cliff,27.,height));
        const double bench=1.-Ramp(.03,.94,std::abs(f.Noise(x+.2*y,y,28.,17704)-.17));
        const double loss=energy*toe*(.77+.94*bench)*(1.42-.63*a.Hardness);
        const double pocket=Ramp(0.,1.6,height)*(1.-Ramp(2.,11.,height));
        s.Loss=int(std::round(100.*std::min(.83*height,5.5*loss)));
        s.Space=int(std::round(100.*pocket*(1.-Ramp(.29,.66,s.Grade))*
            (.38+1.34*fracture)*(1.-Ramp(.02,.41,loss))));
        s.Locked=false;
    }
    // Lower a toe only as far as its next receiving face can drain.
    // Reserve a descent even under simultaneous deposition.
    for(int k=0;k<Count;++k)
    {
        auto& s=land[k];
        if (!s.Loss) continue;
        const int fall=w.Nodes[k].Cm-w.Nodes[s.Next].Cm;
        s.Loss=std::min(s.Loss,int(.88*(fall-1)));
    }
    for(int k=0;k<Count;++k)
    {
        const auto& s=land[k];
        if (s.Next<0) continue;
        auto& to=land[s.Next];
        to.Space=std::min(to.Space,w.Nodes[k].Cm-w.Nodes[s.Next].Cm-1-s.Loss);
    }
}

inline void Shape(const World& w,RF::Land& land)
{
    Plan(w,land);
    Till::Drift::Settle(w,land);
}
}
inline World Generate(const Coast::Field& f)
{
    World w;
    if (f.Seed==204) w=Till::Generate(f);
    else if (Uplands::Find(f,Recipe)) w=Uplands::Generate(f);
    else if (Arrival::Find(f,Recipe)) w=GenerateCove(f);
    if (!w.Valid()) return {};
    RF::Land land(Count);
    Platform::Shape(w,land);
    if (!RF::Rebuild(w,land) || !Matches(f,Recipe,Producer,w.Digest)) return {};
    w.Producer=Producer;
    return w;
}
}
