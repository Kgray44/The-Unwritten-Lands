#pragma once
#include "MeadowDrifts.h"
#include "Ford.h"

namespace Verdant::Biosphere
{
// Two final 12 m shoulders, three columns of 4 m parent cells. All
// contenders share the same 31-group masks and earlier accepted plants.
inline constexpr int EdgeTiles=2,EdgeCells=18,EdgeMembers=8;
static_assert(EdgeMembers*EdgeCells<=DriftLimit);
inline Request EdgeTile(const Coast::Field& field,int n)
{
    if (n<0 || n>=EdgeTiles) return {};
    return {field,7,6,n-1,1,1};
}
inline constexpr Key EdgeKey(int i,int j,int k)
{
    return LocalId(i,j,k)+(2ull<<40);
}

// Order-independent review fingerprint over both shoulders plus the closed
// 10 m halo. Use the shared occupation envelope, independent of beach LOD.
// Centimetre rounding is for the receipt only. Clearance uses full precision.
struct DuneHalo
{
    int Count=0;
    Key Sum=0;
    void Include(double x,double y,double radius)
    {
        if (x<62. || x>94. || std::abs(y)>22.) return;
        Key code=14695981039346656037ull;
        for (double m:{x,y,radius})
            code=(code^Key(std::llround((m+32.)*100.)))*1099511628211ull;
        Sum+=code;
        ++Count;
    }
    bool operator==(const DuneHalo&) const = default;
};

inline constexpr DuneHalo ValleyHalo{171,0x6353674b61594eafull};

inline bool EdgeSpace(double x,double y,double r)
{
    return x>=72.+r && x<84.-r && std::abs(y)>=3.+r && std::abs(y)<12.-r &&
        Coast::PathCover(x,y)>.99;
}

// Above the wrack line only. No new plants on bare beach, shingle,
// damp shoreline, the glare window or the actual channel.
inline bool EdgeSoil(const Coast::FootSurface& f,double z)
{
    return z>2. && f.Damp==0. && f.Rock<.12 && f.Soil>.04 && f.Sand>.35 && f.Sand<.90;
}

inline double EdgeCover(const Site& s,const Coast::FootSurface& f)
{
    if (!EdgeSoil(f,s.Z)) return 0.;
    return Ramp(.22,.58,s.Sun)*(1.-Ramp(.16,.32,s.Patch.Grade))*
        Ramp(.035,.17,f.Soil)*(1.-Ramp(.60,.91,f.Sand))*
        (1.-Ramp(.52,.81,s.Salt))*Ramp(.28,.53,MeadowMoisture(s));
}

// The salt gradient is a substrate and elevation proxy. Wind-exposed
// runners take over from the mixed dry tussocks before the last gap.
inline Herb EdgeHerb(const Site& s,const Coast::FootSurface& f,double roll)
{
    const double strand=Ramp(.41,.70,s.Salt+.10*s.Patch.Wind+.09*f.Sand);
    if (roll<strand) return Herb::Lyme;
    if (f.Sand<.61 && s.Patch.Water>.52 && roll>.77) return Herb::Oat;
    return Herb::Fescue;
}

template<class Land>
Status SurveyEdge(int i,int j,const Coast::Field& field,const Land& land,
                  std::span<const Plant> prior,std::span<const Plant> cuts,std::vector<Prospect>& proposals)
{
    if (i<18 || i>20 || j< -3 || j>2 || proposals.size()+EdgeMembers>DriftLimit)
        return Status::Unsupported;
    const auto roll=[&](int k){return Coast::Unit(field.Seed,i,j,7300+k);};
    const double a=4.*(i+.17+.66*roll(0)),b=4.*(j+.17+.66*roll(1));
    const double dx=land.Ground(a+1.,b)-land.Ground(a-1.,b);
    const double dy=land.Ground(a,b+1.)-land.Ground(a,b-1.);
    if (!std::isfinite(dx+dy)) return Status::Incomplete;
    const double angle=std::atan2(dx,-dy)+.96*(roll(2)-.5);
    const double u=std::cos(angle),v=std::sin(angle);
    const double span=1.1+.78*roll(3),family=roll(4);
    const double pocket=.50+.50*Ramp(-.47,.38,field.Noise(a,b,5.5,6103));
    for (int k=0;k<EdgeMembers;++k)
    {
        const int n=10+8*k;
        const double t=(k+roll(n))*.25-1.,cross=(roll(n+1)-.5)*1.12;
        const double x=a+span*t*u-cross*v,y=b+span*t*v+cross*u;
        if (!EdgeSpace(x,y,.18)) continue;
        const auto site=land.Read(x,y);
        if (!site.Valid()) return Status::Incomplete;
        const auto f=Coast::FootSurfaceAt(field,7,x,y,site.Z,site.Patch.Grade);
        const double potential=EdgeCover(site,f)*pocket*(1.-.32*t*t);
        if (roll(n+2)>=potential) continue;
        const Herb kind=EdgeHerb(site,f,.42*family+.58*roll(n+3));
        const auto& spec=Library[int(kind)];
        const double scale=(.80+.24*roll(n+4))*(1.-.15*t*t);
        const double pad=spec.Pad*scale,space=spec.Space*scale;
        if (!EdgeSpace(x,y,space)) continue;
        const auto clear=land.Clear(x,y,space);
        if (!clear) return Status::Incomplete;
        if (!*clear) continue;
        Plant p{EdgeKey(i,j,k),x,y,site.Z,0.,0.,360.*roll(n+5),scale,
            scale*(.93-.29*site.Salt+.09*roll(n+6)),pad,space,potential,kind};
        const auto overlaps=[&](const Plant& q){return Overlap(p,q);};
        if (std::any_of(prior.begin(),prior.end(),overlaps) ||
            std::any_of(cuts.begin(),cuts.end(),overlaps)) continue;
        bool valid=true;
        const auto bed=[&](double xx,double yy){
            const double z=land.Ground(xx,yy);
            if (!std::isfinite(z)) valid=false;
            return z;
        };
        const auto seat=Mosaic::Seat(x,y,site.Z,pad,.32,.056*p.Height,false,bed);
        if (!valid) return Status::Incomplete;
        if (!seat || seat.Down>.0099) continue;
        const bool dry=Rim(p,[&](double xx,double yy){
            const double z=bed(xx,yy);
            return z>2. && !land.Scene.Floodplain(xx,yy,z);
        });
        if (!valid) return Status::Incomplete;
        if (!dry) continue;
        p.Z-=seat.Down;
        p.East=seat.East;
        p.North=seat.North;
        proposals.push_back({p,roll(n+7)+.35*potential});
    }
    return Status::Ready;
}
}
