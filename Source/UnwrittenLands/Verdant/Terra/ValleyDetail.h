#pragma once
#include "ValleyTiles.h"

namespace Terra::Valley
{
// A separate, immutable proposal per new-world patch. No coarse height,
// channel binding, physical state or saved object is replaced here.
constexpr Coast::U32 DetailRevision=0x54530102u;
struct DetailKey
{
    PatchKey Patch;
    std::array<Coast::U32,4> WorldId;
    Coast::U32 Overlay,Exclusions,Version;
    double WalkGrade; // active maximum walkable tangent, supplied by Core
    bool operator==(const DetailKey&) const=default;
};

struct Relief
{
    DetailKey Id{};
    int X0=0,Y0=0,Columns=0,Rows=0;
    std::vector<std::int16_t> Millimetres;
    bool Valid() const {return !Millimetres.empty();}
    int At(int i,int j) const {return Millimetres[j*Columns+i];}

    // Add only this value to Core's exact metre floor. Both halves use
    // the same split as the actual terrain. Stale samples are unavailable.
    std::optional<double> OffsetM(const DetailKey& key,double x,double y) const
    {
        if (!Valid() || key!=Id) return {};
        x-=X0; y-=Y0;
        if (!(x>=0. && y>=0. && x<=Columns-1 && y<=Rows-1)) return {};
        const int i=std::min(int(x),Columns-2),j=std::min(int(y),Rows-2);
        const double u=x-i,v=y-j;
        return .001*(std::abs(1.-u-v)*(u+v>1.?At(i+1,j+1):At(i,j))+
            std::min(u,1.-v)*At(i+1,j)+std::min(v,1.-u)*At(i,j+1));
    }
};

namespace Detail
{
constexpr int Collar=4,Stride=Span+1+2*Collar;
struct Fine
{
    double Floor=0.,Band=0.,Amplitude=0.,Limit=0.;
    int Room=0;
};

// Continuous folded bedding with broken transverse joints. Loose talus
// covers part of the bed, while soil carries much lower microrelief.
inline void Fracture(Fine& p,const Coast::Field& f,int x,int y,const Site& a)
{
    using Coast::Ramp;
    const double warp=f.Noise(x,y,6.2,7911);
    const double grain=f.Noise(x+.21*y,y,1.62,7912);
    const double plane=(a.ElevationM-.118*y+.09*x+.26*warp)*.37;
    const double part=plane-std::floor(plane);
    const double ledge=Ramp(.03,.22,part)*(1.-Ramp(.74,.99,part));
    const double cut=(x+.32*y-.17*a.ElevationM+.46*warp+.12*grain)/5.1;
    const double crack=1.-Ramp(.018,.16,std::abs(cut-std::round(cut)));
    const double apron=Ramp(.008,.22,a.TalusM);
    const double bare=a.Bedrock*(1.-.57*apron);
    const double energy=Ramp(.008,.26,a.ScourM);
    p.Band=(.14+.11*a.Hardness)*(ledge-.48)-.185*crack+.055*grain+.021*warp;
    const double gravel=f.Noise(x,y,1.15,7913);
    p.Amplitude=.16+.88*bare+.22*energy;
    p.Band+=gravel*(.017+.09*apron);
    p.Limit=.014+.236*Ramp(.40,.85,a.SlopeRad)*(.34+.66*bare);
}
}

// Read returns Terra::Boundary. Its clearance covers the incident cells,
// their full authored/installation/occupancy footprints and their supports.
// Distances are in metres from the actual fitted water and coastal edges.
// Missing information never grants clearance. The halo is always sampled.
template<class Read>
Relief Refine(const World& world,const DetailKey& key,const Read& read)
{
    using namespace Detail;
    const auto& tile=key.Patch;
    if (!(key.WalkGrade>0. && std::isfinite(key.WalkGrade)) || !world.Valid() || !key.Overlay || !key.Exclusions || key.Version!=DetailRevision ||
        key.WorldId==std::array<Coast::U32,4>{} || tile.Producer!=world.Producer ||
        tile.Version!=Recipe || tile.Seed!=world.Field.Seed || tile.Digest!=world.Digest ||
        tile.SpacingM!=1 || tile.X< -Limit || tile.X>=Limit || tile.Y< -Limit || tile.Y>=Limit) return {};
    const int x0=std::max(-Half,Span*tile.X),y0=std::max(-Half,Span*tile.Y);
    const int nx=std::min(Half,Span*(tile.X+1))-x0,ny=std::min(Half,Span*(tile.Y+1))-y0;
    Relief result{key,x0,y0,nx+1,ny+1,{}};
    result.Millimetres.resize((nx+1)*(ny+1));
    std::vector<Fine> g(Stride*Stride);
    const auto index=[](int i,int j){return (j+Collar)*Stride+i+Collar;};
    for (int j=-Collar;j<=ny+Collar;++j)
    for (int i=-Collar;i<=nx+Collar;++i)
    {
        const int x=x0+i,y=y0+j;
        const auto a=world.At(x,y);
        if (!a) continue;
        auto& p=g[index(i,j)];
        p.Floor=a->ElevationM;
        if (a->CoastM<=24. || a->ChannelM<=16. || a->ElevationM<=5. ||
            std::hypot(x,y)<=24. || (x>=0 && std::abs(y)<=12)) continue;
        const auto base=read(x,y);
        if (!base.Usable()) continue;
        p.Floor=base.FloorM;
        if (!base.Cleared || !base.CoastM || !base.WaterM || !base.ChannelM ||
            *base.CoastM<=24. || *base.WaterM<=10. || *base.ChannelM<=16. ||
            std::abs(a->ElevationM-p.Floor)>1.e-8) continue;
        p.Room=Collar;
    }
    // Compute Chebyshev clearance with two bounded sweeps. A complete
    // untouched ring at each perimeter permits any adjacent LOD or fallback.
    for (int sign:{1,-1})
    for (int j=1;j<Stride-1;++j)
    for (int i=1;i<Stride-1;++i)
    {
        const int k=sign>0?j*Stride+i:Stride*Stride-1-(j*Stride+i);
        auto& p=g[k];
        for (int d:{1,Stride,Stride-1,Stride+1})
            p.Room=std::min(p.Room,g[k-sign*d].Room+1);
    }
    for (int j=0;j<=ny;++j)
    for (int i=0;i<=nx;++i)
    {
        auto& p=g[index(i,j)];
        p.Room=std::min({p.Room,i,j,nx-i,ny-j});
        // Reference the same continuous band at the four-metre anchors
        // even when a protected anchor itself cannot move.
        if (p.Room>1 || (i%Step==0 && j%Step==0))
            Fracture(p,world.Field,x0+i,y0+j,*world.At(x0+i,y0+j));
    }
    // Keep one strictly lower neighbour at every point. Both ends of
    // that original edge may move, each by at most 40% of the drop.
    for (int j=1;j<ny;++j)
    for (int i=1;i<nx;++i)
    {
        const int k=index(i,j);
        auto& p=g[k];
        int lower=k;
        for (int d:{-1,1,-Stride,Stride,1-Stride,Stride-1})
            if (g[k+d].Floor<g[lower].Floor) lower=k+d;
        auto& q=g[lower];
        const double cap=.40*(p.Floor-q.Floor);
        p.Limit=std::min(p.Limit,cap);
        q.Limit=std::min(q.Limit,cap);
        // At one metre spacing the gradient perturbation is at most
        // 2*sqrt(2)*limit. Stay strictly on the original walkability side
        // even if a neighbour moves the other way. Cover both half faces.
        for (int sign:{1,-1})
        {
            auto& b=g[k+sign];
            auto& c=g[k+Stride*sign];
            const double grade=std::hypot(b.Floor-p.Floor,c.Floor-p.Floor);
            const double margin=std::min(grade<=key.WalkGrade?.024:.165,
                .32*std::abs(grade-key.WalkGrade));
            p.Limit=std::min(p.Limit,margin);
            b.Limit=std::min(b.Limit,margin);
            c.Limit=std::min(c.Limit,margin);
        }
    }
    for (int j=2;j<=ny-2;++j)
    for (int i=2;i<=nx-2;++i)
    {
        const auto& p=g[index(i,j)];
        if (p.Room<=1 || p.Limit<=0. || (!(i%Step) && !(j%Step))) continue;
        const int a=i%Step,b=j%Step,k=index(i-a,j-b);
        const double u=double(a)/Step,v=double(b)/Step;
        const double trend=std::abs(1.-u-v)*g[k+(u+v>1.?Step*(Stride+1):0)].Band+
            std::min(u,1.-v)*g[k+Step].Band+std::min(v,1.-u)*g[k+Step*Stride].Band;
        const double delta=(p.Band-trend)*p.Amplitude*Coast::Ramp(1.,Collar,p.Room);
        result.Millimetres[j*(nx+1)+i]=std::int16_t(1000.*std::clamp(delta,-p.Limit,p.Limit));
    }
    return result;
}
}
