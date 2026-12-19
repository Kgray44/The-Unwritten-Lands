#pragma once

#include "Tile.h"

namespace Terra
{
struct BakeCost
{
    size_t ScratchBytes=0,TileBytes=0;
    // Whole working window including halo. No flux through outer wall.
    double HydraulicM3=0.,ThermalM3=0.,BalanceErrorM3=0.;
};
namespace Erosion
{
// Domain of dependence in fine (1 m) samples. Clearance taper <= 6,
// two drainage passes <= 9 each, seven transfers <= 2 each, normal <= 1.
// Never trim the halo for a low quality or unloaded neighbour.
constexpr int Hops=8,WaterSteps=4,SlideSteps=3,Feather=6;
constexpr int Halo=Feather+2*(Hops+1)+2*(WaterSteps+SlideSteps)+2;
constexpr int N=Side+2*Halo;
struct Cell
{
    Boundary Base;
    Form Shape;
    double Z=0.,Mobile=0.,Talus=0.,Scour=0.,Delta=0.,Incoming=0.,Pass=0.;
    int To=0,Area=1,Next=0,Clearance=0;
};
using Grid=std::vector<Cell>;

template<int Width=N,class Op>
inline void Interior(const Op& visit)
{
    for (int j=1;j<Width-1;++j)
    for (int i=1;i<Width-1;++i) visit(j*Width+i);
}

// Same diagonal split and tie order as Coast::Catchment. A crossing of
// the other diagonal must descend through the actual midpoint. No sink
// filling, wraparound or arbitrary drainage through the tile edge.
template<int Width=N,bool CoastEdges=false>
inline void Route(Grid& grid)
{
    Interior<Width>([&](int k)
    {
        auto& a=grid[k];
        a.To=0;
        double best=0.;
        for (int d:{-1,1,-Width,Width,1-Width,Width-1,Width+1,-Width-1})
        {
            const double b=grid[k+d].Z;
            if (std::abs(d)==Width+1)
            {
                int side=d>0?1:-1;
                double mid=.5*(grid[k+side].Z+grid[k+side*Width].Z);
                if ((CoastEdges && b<=0.) || !(b<mid && mid<a.Z)) continue;
            }
            const double grade=(a.Z-b)/((std::abs(d)==Width || std::abs(d)==1)?1.:std::sqrt(2.));
            if (grade>best) { best=grade; a.To=d; }
        }
    });
}
template<int Width=N>
inline void Drain(Grid& grid)
{
    Route<Width>(grid);
    for (auto& c:grid) c.Area=1;
    for (int step=0;step<Hops;++step)
    {
        for (auto& c:grid) c.Next=1;
        Interior<Width>([&](int k)
        {
            const auto& c=grid[k];
            if (c.To) grid[k+c.To].Next+=c.Area;
        });
        for (auto& c:grid) c.Area=c.Next;
    }
}

// One solid class, metre thickness. Take loose material before cutting
// rock. The receiver owns the same quantity the source lost. Local
// stream power and repose are art controls, not a live river model.
template<int Width=N,int Spacing=1>
inline void Move(Grid& grid,const Profile& p,bool slide,BakeCost& stats)
{
    Route<Width>(grid);
    Interior<Width>([&](int k)
    {
        auto& a=grid[k];
        if (!a.To || a.Pass==0.) return;
        auto& b=grid[k+a.To];
        if (b.Pass==0.) return;
        const double drop=a.Z-b.Z;
        const double run=Spacing*((std::abs(a.To)==1 || std::abs(a.To)==Width)?1.:std::sqrt(2.));
        const double capacity=slide
            ? p.Thermal*.21*std::max(0.,drop-p.Repose*run)
            : p.Hydraulic*.042*std::sqrt(double(a.Area))*std::max(0.,drop/run-.025);
        const double hardness=a.Shape.Hardness;
        const double amount=std::min({drop*.09,.18,capacity,
            a.Mobile+capacity*(1.-.78*hardness)})*std::min(a.Pass,b.Pass);
        const double swept=std::min(a.Mobile,amount);
        a.Talus-=std::min(a.Talus,swept);
        a.Mobile-=swept;
        a.Scour+=amount-swept;
        a.Delta-=amount;
        b.Delta+=amount;
        b.Incoming+=amount;
        (slide?stats.ThermalM3:stats.HydraulicM3)+=amount*Spacing*Spacing;
    });
    for (auto& c:grid)
    {
        c.Z+=c.Delta;
        c.Mobile+=c.Incoming;
        if (slide) c.Talus+=c.Incoming;
        c.Delta=0.; c.Incoming=0.;
    }
}

inline Sample Describe(const Grid& g,int k)
{
    using Coast::Ramp;
    const auto& c=g[k];
    Sample s;
    s.ElevationM=c.Z; s.BaseM=c.Base.FloorM; s.Protected=c.Pass==0.;
    s.SedimentM=c.Mobile; s.TalusM=c.Talus; s.ScourM=c.Scour;
    s.CoastM=c.Base.CoastM; s.WaterM=c.Base.WaterM; s.ChannelM=c.Base.ChannelM;
    const double dx=.5*(g[k+1].Z-g[k-1].Z),dy=.5*(g[k+N].Z-g[k-N].Z);
    const double grade=std::hypot(dx,dy);
    s.SlopeRad=std::atan(grade);
    if (grade>1.e-9) s.AspectRad=std::atan2(-dy,-dx);
    s.NormalZ=1./std::sqrt(1.+grade*grade);
    s.NormalX=-dx*s.NormalZ; s.NormalY=-dy*s.NormalZ;
    s.CurvaturePerM=g[k+1].Z+g[k-1].Z+g[k+N].Z+g[k-N].Z-4.*c.Z;
    s.AreaM2=c.Area;
    s.DownY=(c.To+N+1)/N-1;
    s.DownX=c.To-N*s.DownY;
    s.Geology=c.Shape.Bed;
    // Loose sediment can be in transit across an eroding face. Only
    // classify a net deposit at a low-gradient convergence as alluvium.
    const double deposit=c.Mobile-c.Scour;
    s.Substrate=c.Talus>.022 && deposit>.008 && grade>.18 ? Cover::Scree :
        deposit>.006 && c.Area>=8 && grade<.25 ? Cover::Alluvium :
        grade>.77 || c.Scour>.045 ? Cover::Bedrock :
        s.CoastM && *s.CoastM<7. && c.Z<3. ? Cover::Strand : Cover::Soil;
    // Dimensionless artistic site proxies and a nominal lapse rate.
    // Neither Weather nor Confluence is derived from these.
    s.Exposure=std::clamp(.18+.43*Ramp(12.,88.,c.Z)+.21*s.NormalX-
        .22*std::clamp(s.CurvaturePerM*4.,-1.,1.)+.18*(1.-Ramp(0.,20.,s.CoastM.value_or(20.))),0.,1.);
    s.Moisture=std::clamp(.24+.46*Ramp(1.,17.,c.Area)+.48*(1.-Ramp(0.,16.,s.WaterM.value_or(16.)))
        -.18*s.Exposure+.16*Ramp(0.,.09,c.Mobile),0.,1.);
    s.TemperatureC=13.-.0065*c.Z+.9*s.NormalY;
    return s;
}
}

// The sampler must resolve the same immutable protected floor/permissions
// for the halo as for the interior. Failure leaves the caller on stock.
template<class Read,class Sculpt>
Tile Bake(const Key& id,const Read& read,const Sculpt& sculpt,BakeCost& stats)
{
    using namespace Erosion;
    stats={};
    if (!id.FormRevision || !id.Base.Valid() || !id.Settings.Valid() || id.X< -8 || id.X>=8 ||
        id.Y< -8 || id.Y>=8) return {};
    const int x0=id.X*Extent-Halo,y0=id.Y*Extent-Halo;
    const double limit=id.Base.Island.Radius*120./128.;
    if (x0< -limit || y0< -limit || x0+N-1>=limit || y0+N-1>=limit) return {};
    Grid g(N*N);
    stats.ScratchBytes=g.capacity()*sizeof(Cell);
    for (int j=0;j<N;++j)
    for (int i=0;i<N;++i)
    {
        const int x=i+x0,y=j+y0;
        auto& c=g[j*N+i];
        c.Base=read(x,y);
        if (!c.Base.Usable()) return {};
        const auto& b=c.Base;
        const bool locked=!b.Cleared || b.FloorM<=2. || std::hypot(x,y)<=22. ||
            (x>=0 && std::abs(y)<=10) || (b.ChannelM && *b.ChannelM<=16.) ||
            (b.WaterM && *b.WaterM<=6.);
        c.Clearance=locked?0:Feather;
        c.Shape=sculpt(id.Base.Island,x,y,b);
        if (!(std::abs(c.Shape.OffsetM)<=48. && c.Shape.Hardness>=0. && c.Shape.Hardness<=1.)) return {};
    }
    // Chebyshev distance to protected samples. Precompute synchronously
    // so evaluation order and tiles meeting at a corner cannot affect it.
    for (int step=0;step<Feather;++step)
    {
        Interior([&](int k)
        {
            int d=g[k].Clearance;
            for (int a:{-1,1,-N,N,-N+1,-N-1,N-1,N+1}) d=std::min(d,g[k+a].Clearance+1);
            g[k].Next=d;
        });
        Interior([&](int k){g[k].Clearance=g[k].Next;});
    }
    for (auto& c:g)
    {
        c.Pass=Coast::Ramp(1.,Feather,c.Clearance)*Coast::Ramp(2.,10.,c.Base.FloorM);
        const double delta=std::max(-.5*std::max(0.,c.Base.FloorM-2.),c.Shape.OffsetM);
        c.Z=c.Base.FloorM+id.Settings.Relief*c.Pass*delta;
    }
    Drain(g);
    for (int i=0;i<WaterSteps;++i) Move(g,id.Settings,false,stats);
    for (int i=0;i<SlideSteps;++i) Move(g,id.Settings,true,stats);
    Drain(g);
    for (const auto& c:g) stats.BalanceErrorM3+=c.Mobile-c.Scour;
    Tile tile{id,{}};
    tile.Sites.reserve(Side*Side);
    for (int j=Halo;j<Halo+Side;++j)
    for (int i=Halo;i<Halo+Side;++i) tile.Sites.push_back(Describe(g,j*N+i));
    stats.TileBytes=tile.Sites.capacity()*sizeof(Sample);
    return tile;
}
}
