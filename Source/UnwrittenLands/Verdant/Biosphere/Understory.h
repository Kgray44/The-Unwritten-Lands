#pragma once
#include "Ecology.h"
#include <span>

namespace Verdant::Biosphere
{
// All IDs are local to Core's full world + recipe + profile identity.
// Revision 0 is OFF, including existing saves. A proposed v1 overlay may
// only be requested explicitly on recipe 7. No new world/save format.
struct Request
{
    Coast::Field Field{};
    int Recipe{}, X{}, Y{}; // signed Meadow tile, 12 m half-open
    unsigned Profile{}, Library{};
    bool Uses(const Coast::Field& field) const
    {
        return Field.Seed==field.Seed && Field.Radius==field.Radius && Field.Relief==field.Relief;
    }
    bool Valid() const
    {
        return Recipe==7 && Profile==1 && Library==1 &&
            X>=-86 && X<86 && Y>=-86 && Y<86 &&
            Field.Radius>=256. && Field.Radius<=1024. && Field.Relief>=10. && Field.Relief<=150.;
    }
};

// Same 16 species order as Living::Names[Living::Floor + int(Kind)].
// XY root pad, relative competition radius. No authority/collision changes.
struct PlantProfile { const char* Name; double Pad,Space; };
inline constexpr std::array<PlantProfile,SpeciesCount> Library{{
    {"Fern",.30,.46}, {"Sorrel",.30,.30}, {"Fungi",.22,.22}, {"Moss",.30,.30},
    {"Litter",.30,.30}, {"Deadfall",1.06,1.06}, {"Bilberry",.30,.46}, {"Sapling",.30,.61},
    {"Yarrow",.30,.34}, {"Fireweed",.30,.39}, {"Oat",.30,.34}, {"Fescue",.30,.30},
    {"Sedge",.30,.32}, {"Reed",.30,.38}, {"Lyme",.30,.34}, {"Shale",.38,.38}
}};

constexpr int TileM=12, CellM=4, Members=7, Cells=TileM/CellM;
constexpr int Capacity=(Cells+2)*(Cells+2)*Members;
constexpr double MaxScale=1.16, Spread=1.72, Inset=.72;
static_assert(Spread-Inset+2.*MaxScale*1.06 < CellM); // one halo cell suffices
static_assert([]{for (auto p:Library) if (p.Pad<=0. || p.Pad>p.Space || p.Space>1.06) return false;
                 return true;}());

constexpr Key LocalId(int i,int j,int member)
{
    // Stage and version, biased signed cell, permanent slot. Never a HISM index.
    return 0x4253010000000000ull | (Key(j+32768)<<24) | (Key(i+32768)<<8) | Key(member);
}

struct Plant
{
    Key Id;
    double X,Y,Z; // pivot after seating
    double East,North,YawDegrees,Scale,Height;
    double Pad,Space,Suitability;
    Herb Kind;
    bool operator==(const Plant&) const = default;
};

enum class Status { Off, Unsupported, Incomplete, Cancelled, Ready, Pending };
struct Tile
{
    std::array<Plant,Capacity> Data{};
    int Count{};
    HerbMix Mix{};
    std::span<const Plant> Plants() const { return {Data.data(),std::size_t(Count)}; }
};

inline bool Overlap(const Plant& a,const Plant& b)
{
    const double x=a.X-b.X,y=a.Y-b.Y,r=a.Space+b.Space;
    return x*x+y*y<r*r;
}

// Full footprint for the worn path and arrival. Additional composition,
// authored boundaries, structures, stock roots/rocks, all water and ford
// exclusions are supplied by the same snapshot as the triangle sampler.
inline bool Access(double x,double y,double pad)
{
    return std::hypot(x,y)>=5.+pad && (x<=-pad || std::abs(y)>=1.45+pad);
}

struct Prospect { Plant Value; double Rank; };
inline bool Dominates(const Prospect& a,const Prospect& b)
{
    return a.Rank>b.Rank || (a.Rank==b.Rank && a.Value.Id<b.Value.Id);
}

// Keep the same row order and halo across bounded game-thread visits.
// A continuation belongs to one immutable snapshot and one tile only.
// No partial plant or habitat result is available between visits.
class TileRows
{
    std::array<Prospect,Capacity> All;
    Request Bound{};
    int Row=0,Used=0;
public:
    void Reset() { Row=Used=0; }
    bool Started() const {return Row!=0;}
    template<class Snapshot>
    Status Advance(const Request& request,const Snapshot& snapshot,Tile& output,int rows);
};

// Snapshot is read-only, including adjacent cells. Read returns a Site even
// over known excluded water, unknown data invalidates the entire tile.
// Clear returns optional<bool> for a closed disk, Removed reads Core edits.
// No partial publication on missing halo, cancellation or unsupported inputs.
template<class Snapshot>
Status TileRows::Advance(const Request& r,const Snapshot& land,Tile& out,int rows)
{
    out.Count=0;
    out.Mix={};
    if (!r.Profile) return Status::Off;
    // A signed new-world sampler is the only path to the regional layer.
    // All original v7 callers still require Request::Valid().
    if constexpr (requires {land.Regional(r);})
    {
        if (!land.Regional(r)) return Status::Unsupported;
    }
    else if (!r.Valid()) return Status::Unsupported;
    // Raw test samplers can be global. Indexed inputs must bind their
    // geography before the first roll, even for an otherwise empty tile.
    if constexpr (requires {land.Covers(r);})
        if (!land.Covers(r)) return Status::Incomplete;
    const auto& f=r.Field;
    const double x0=r.X*TileM,y0=r.Y*TileM;
    const auto outside=[&](double x,double y){
        if constexpr (requires {land.Regional(r);})
            return std::max(std::abs(x),std::abs(y))>f.Radius-2.;
        else return std::hypot(x,y)>f.Radius-2.;
    };
    // Neighbour proposals beyond two maximum spacings cannot compete for
    // a root in this tile. Filter before requesting expensive bed samples.
    auto relevant=[&](double x,double y,double margin){
        const double a=x-std::clamp(x,x0,x0+TileM),b=y-std::clamp(y,y0,y0+TileM);
        return a*a+b*b<=margin*margin;
    };
    constexpr double conflict=2.*MaxScale*1.06;
    if (!Row) Bound=r;
    if (rows<1 || rows>Cells+2 || Row>=Cells+2 || Bound.X!=r.X || Bound.Y!=r.Y ||
        Bound.Field.Seed!=f.Seed || Bound.Field.Radius!=f.Radius || Bound.Field.Relief!=f.Relief)
        return Status::Unsupported;
    const int stop=std::min(Cells+2,Row+rows);
    const int start=Row;
    Row=Cells+2; // Poison the continuation if any input fails during this visit.
    auto& all=All;
    int& used=Used;
    for (int j=r.Y*Cells-1+start;j<r.Y*Cells-1+stop;++j)
    for (int i=r.X*Cells-1;i<=(r.X+1)*Cells;++i)
    {
        if (!land.Current()) return Status::Cancelled;
        auto roll=[&](unsigned stage){return Coast::Unit(f.Seed,i,j,4600+stage);};
        const double cx=i*CellM+Inset+(CellM-2.*Inset)*roll(0);
        const double cy=j*CellM+Inset+(CellM-2.*Inset)*roll(1);
        if (!relevant(cx,cy,conflict+Spread) || outside(cx,cy)) continue;
        const auto center=land.Read(cx,cy);
        if (!center.Valid()) return Status::Incomplete;
        const auto community=CommunityAt(f,cx,cy,center);
        if (roll(2)>=community.Cover*Coast::PathCover(cx,cy)) continue;
        const auto parent=Choose(center,community,roll(3));
        if (parent.Kind==Herb::Count) continue;
        const double bearing=roll(4)*6.283185307179586;
        const double ux=std::cos(bearing),uy=std::sin(bearing);
        const double width=.39+.61*roll(5);
        for (int k=0;k<Members;++k)
        {
            // One dominant clump, broken arcs of shorter related plants,
            // small damp colonies beside (never inside) downed wood.
            const unsigned lane=10+k*10;
            if (k && roll(lane)>.45+.50*community.Cover) continue;
            const double angle=2.39996323*k+(roll(lane+1)-.5)*1.27;
            const double distance=k ? .48+(Spread-.48)*std::sqrt(roll(lane+2)) : 0.;
            const double along=distance*std::cos(angle),across=width*distance*std::sin(angle);
            const double x=cx+along*ux-across*uy,y=cy+along*uy+across*ux;
            if (!relevant(x,y,conflict) || !Access(x,y,0.) || outside(x,y)) continue;
            const auto s=k ? land.Read(x,y) : center;
            if (!s.Valid()) return Status::Incomplete;
            if (s.Z<.32 || s.Patch.Grade>.61) continue;
            const auto local=k ? CommunityAt(f,x,y,s) : community;
            const auto pick=k ? Choose(s,local,roll(lane+3)<.56 ? roll(3) : roll(lane+4),parent.Kind) : parent;
            if (pick.Kind==Herb::Count) continue;
            const auto& spec=Library[int(pick.Kind)];
            const double scale=(.77+(MaxScale-.77)*roll(lane+5))*(1.-.19*distance/Spread);
            const double pad=scale*spec.Pad;
            if (!relevant(x,y,scale*spec.Space+conflict*.5) || !Access(x,y,pad)) continue;
            const auto clear=[&]{
                if constexpr (requires {land.Regional(r);}) return land.Clear(x,y,scale*spec.Space);
                else return land.Clear(x,y,pad);
            }();
            if (!clear) return Status::Incomplete;
            if (!*clear) continue;
            const bool flat=pick.Kind==Herb::Litter || pick.Kind==Herb::Shale;
            const double vigour=flat ? 1. : .84+.23*s.Patch.Soil+.10*s.Sun-.14*s.Patch.Wind;
            const double height=scale*(.93+.16*roll(lane+6))*vigour;
            bool complete=true;
            const auto seat=Mosaic::Seat(x,y,s.Z,pad,.61,(flat ? .009 : .056)*height,
                flat,[&](double u,double v){
                    const double h=land.Ground(u,v);
                    if (!std::isfinite(h)) complete=false;
                    return h;
                });
            if (!complete) return Status::Incomplete;
            // Core's decorative origin must be within one centimetre of
            // the sampled anchor. Never pull an over-limit seat upward.
            if (!seat || seat.Down>.0099) continue;
            const double priority=(k ? 0. : .54)+.32*pick.Suitability+roll(lane+7);
            all[used++]={{LocalId(i,j,k),x,y,s.Z-seat.Down,seat.East,seat.North,
                360.*roll(lane+8),scale,height,pad,scale*spec.Space,pick.Suitability,pick.Kind},priority};
        }
    }
    Row=stop;
    if (Row<Cells+2) return Status::Pending;
    // Thin against *all* eligible contenders, including halo losers. A
    // greedy winner chain would need an unbounded neighbourhood. Suppress
    // durable removals AFTER arbitration so cutting a plant cannot respawn
    // another in its place. The canonical output order is the packed key.
    int count=0;
    for (int a=0;a<used;++a)
    {
        const Plant& p=all[a].Value;
        if (p.X<x0 || p.X>=x0+TileM || p.Y<y0 || p.Y>=y0+TileM) continue;
        bool won=true;
        for (int b=0;b<used;++b)
            if (Dominates(all[b],all[a]) && Overlap(all[b].Value,p)) {won=false;break;}
        if (!won) continue;
        const auto removed=land.Removed(p.Id);
        if (!removed) return Status::Incomplete;
        if (!*removed) out.Data[count++]=p;
    }
    if (!land.Current()) return Status::Cancelled;
    out.Count=count;
    for (const Plant& p:out.Plants()) ++out.Mix.Counts[int(p.Kind)];
    out.Mix.Revision=1;
    return Status::Ready;
}

template<class Snapshot>
Status Prepare(const Request& r,const Snapshot& land,Tile& out)
{
    TileRows work;
    return work.Advance(r,land,out,Cells+2);
}
}
