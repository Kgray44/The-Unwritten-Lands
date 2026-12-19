#pragma once
#include "BankRead.h"
#include "../Arbor/Riparian.h"

namespace Verdant::Biosphere::Woodland::FreshBank
{
// New freshwater cohort. Borrow only a finished Reader's stations and
// matching signed nodes. The owner's clearance includes the prior bank
// winners, route, body and plant rights, riparian sightlines, current
// stones, edits and accepted event volumes. Never feed these rows back
// into the parent canopy, proxy, windfall or birch habitat registries.
struct Willow
{
    Stem Plant;
    double Crown,Root,Level,WaterX,WaterY,Grade;
};
struct WillowGroup
{
    std::array<Willow,6> Rows{};
    unsigned Count{};
};

// Check every triangle under the square bounding the moving plant, not
// just the centre normal. At most 14 x 14 nodes. The Lipschitz bound
// over this connected convex footprint covers root relief and the uphill
// tip of every rigid and moving limb. Require a dry high-water margin.
template<class Read>
std::optional<double> BankGrade(const Read& read,double x,double y,double size,
                                const Arbor::Riparian::Profile& art)
{
    if (!(std::abs(x)<500. && std::abs(y)<500. && size>=art.MinScale && size<=art.MaxScale &&
          art.Decorative && art.StemRadiusM<=.028 && art.BranchM>.02 &&
          art.RootM>0. && art.RootM<=art.RadiusM && size*art.RadiusM<1.4)) return {};
    const double r=size*art.RadiusM;
    const double limit=std::min({art.MaxGrade,art.ReliefM/art.RootM,(art.BranchM-.02)/art.RadiusM});
    const int left=int(std::floor((x-r)/Pitch)),right=int(std::floor((x+r)/Pitch))+1;
    const int bottom=int(std::floor((y-r)/Pitch)),top=int(std::floor((y+r)/Pitch))+1;
    // 2*1.4/.25 < 12. Include both endpoints and a possible partial cell.
    std::array<double,14> last{};
    double peak=0.;
    for (int j=bottom;j<=top;++j)
    {
        double previous=0.,diagonal=0.;
        for (int i=left;i<=right;++i)
        {
            const auto n=read(i,j);
            if (!n || !n->Valid() || n->Upper>=-.005 || n->Z<1.25) return {};
            auto& below=last[i-left];
            if (i>left && j>bottom)
            {
                peak=std::max({peak,std::hypot(diagonal-previous,diagonal-below)/Pitch,
                                   std::hypot(n->Z-previous,n->Z-below)/Pitch});
                if (peak>limit) return {};
            }
            diagonal=below;
            previous=below=n->Z;
        }
    }
    return peak;
}

// Null means unavailable anywhere in this query. Node{} is an explicitly
// excluded cell. The station index and side precede every rejection.
template<class Read,class Clear>
std::optional<WillowGroup> BankThicket(const World& world,const Canopy& trees,const Station& station,
                                        const Read& read,const Clear& clear)
{
    if (!trees.Current(world) || station.Index>=512 || !(station.HalfM>0. &&
        station.HalfM<=Coast::Rill::MaxWidth && std::abs(station.X)<490. && std::abs(station.Y)<490. &&
        std::abs(std::hypot(station.ForwardX,station.ForwardY)-1.)<1.e-5)) return {};
    WillowGroup group;
    bool complete=true;
    const auto node=[&](int i,int j)->std::optional<Node>{
        const std::optional<Node> v=read(i,j);
        if (!v) complete=false;
        return v;
    };
    const auto channel=At(node,station.X,station.Y);
    if (!complete) return {};
    if (!channel || channel->Ground.Lower<.04) return group;
    const double level=channel->Ground.Z+channel->Ground.Lower;
    if (level<1.25) return group;
    const auto seed=world.Field.Seed^Coast::Scramble(world.Producer^0x4a3c6d93u);
    const auto snap=[](double a){return std::round(a*1000.)*.001;};
    const double dx=station.ForwardX,dy=station.ForwardY;
    for (int side:{-1,1})
    {
        const auto pick=[&](int k){return Coast::Unit(seed,int(station.Index),side,33200+k);};
        const double reach=world.Field.Noise(station.X-side*dy*5.,station.Y+side*dx*5.,11.,seed);
        if (pick(0)>.73+.41*reach) continue;
        for (unsigned slot=0;slot<3;++slot)
        {
            const int key=8+int(slot)*8;
            const double across=side*(station.HalfM+1.64+slot*1.12+.64*(pick(key)-.5));
            const double along=1.72*(pick(key+1)-.5);
            const double x=snap(station.X+along*dx-across*dy);
            const double y=snap(station.Y+along*dy+across*dx);
            const auto base=At(node,x,y);
            if (!complete) return {};
            if (!base || base->Ground.Upper>=-.06 || base->Ground.Gravel>.78) continue;
            const double rise=base->Ground.Z-level;
            if (rise<.08 || rise>1.78) continue;
            const auto site=world.At(x,y);
            const auto light=trees.At(world,x,y);
            if (!site || !light || !Usable(*site)) return {};
            if (site->CoastM<13. || site->Soil<.28 || site->Bedrock>.53 ||
                site->Substrate==Terra::Cover::Strand || site->Substrate==Terra::Cover::Scree ||
                light->Sun<.31 || site->Exposure>.58) continue;
            const double damp=Unit(.41*site->Moisture+.47*(1.-Coast::Ramp(.18,1.64,rise))+
                                   .30*base->Ground.Wet-.12*light->Drainage);
            if (damp<.21 || pick(key+2)>.25+.62*damp+.22*reach) continue;

            // Willow on sunny lower shelves. Alder on protected margins
            // and the drier soil of higher terraces. Share a local cohort.
            const double low=Unit(.60*damp+.52*light->Sun-.25*rise);
            const unsigned code=.58*pick(1)+.42*pick(key+3)<low ? 313u : 312u;
            const auto* art=Arbor::Riparian::Find(code);
            if (!art) return {};
            const double size=snap(.90+.16*(.39*pick(2)+.61*pick(key+4)));
            const double crown=art->RadiusM*size;
            const double radius=crown+.075;
            if (std::hypot(x,y)<7.+radius ||
                (x>=-radius && x<=68.+radius && std::abs(y)<=3.55+radius) ||
                (x>=43.-radius && x<=61.+radius && y>=-radius && y<=7.+radius)) continue;
            const auto available=clear(x,y,radius);
            if (!available) return {};
            if (!*available) continue;
            const auto grade=BankGrade(node,x,y,size,*art);
            if (!complete) return {};
            if (!grade) continue;
            const auto id=(std::uint64_t(world.Field.Seed)<<32)|0xc2000000ull|
                          (station.Index<<3)|(side>0 ? 4u : 0u)|slot;
            group.Rows[group.Count++]={{id,code,x,y,base->Ground.Z,size,snap(360.*pick(key+5))},
                crown,art->RootM*size,level,station.X,station.Y,*grade};
        }
    }
    return group;
}

// Include every earlier candidate across reach and tile boundaries,
// even if that competitor also lost. No weather-dependent reselection.
inline bool Yields(const Willow& a,const Willow& b)
{
    if (a.Plant.Id==b.Plant.Id) return false;
    const auto rank=[](const Stem& t){return Coast::Scramble(unsigned(t.Id)^unsigned(t.Id>>32)^33298u);};
    const double r=a.Crown+b.Crown+.15;
    return std::hypot(a.Plant.X-b.Plant.X,a.Plant.Y-b.Plant.Y)<=r &&
        (rank(b.Plant)>rank(a.Plant) || (rank(b.Plant)==rank(a.Plant) && b.Plant.Id<a.Plant.Id));
}
}
