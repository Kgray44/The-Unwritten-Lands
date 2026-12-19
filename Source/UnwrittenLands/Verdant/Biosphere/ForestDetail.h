#pragma once
#include "Thicket.h"
#include "../Arbor/WoodlandDetail.h"

namespace Verdant::Biosphere::Woodland
{
// Dry, ground-rooted companions of accepted leaf and wood deposits. One
// pocket of each kind per mature tree at most. No model attaches to a
// triangle of a log or replaces a previous root. Candidates are independent
// of render residency. The owner retains both earlier plans and its vetoes.
class ForestDetail
{
public:
    static constexpr std::size_t MaxRows=6*Regeneration::MaxParents;
    static constexpr double Gap=.018;
private:
    static constexpr int Side=128;
    static_assert(MaxRows<32767 && Wildwood::Limit*2<512);
    const Thicket* Source=nullptr;
    std::uint64_t Token{};
    std::size_t Cursor{},Count{};
    bool Failed=false;
    std::vector<Bud> Rows;
    struct Disk {double X,Y,RadiusM; std::int16_t Next;};
    std::vector<Disk> Held;
    std::vector<std::int16_t> Head;
    bool Stop(){Failed=true;return false;}
    static int Bin(double x){return int((x+512.)*.125);}
    static double Snap(double x){return .001*std::round(x*1000.);}

    bool Crowded(const Bud& b) const
    {
        const int u=Bin(b.X),v=Bin(b.Y);
        for (int j=std::max(v-1,0);j<=std::min(v+1,Side-1);++j)
        for (int i=std::max(u-1,0);i<=std::min(u+1,Side-1);++i)
        for (int k=Head[j*Side+i];k>=0;k=Held[k].Next)
        {
            const auto& other=Held[k];
            const double x=b.X-other.X,y=b.Y-other.Y,r=other.RadiusM+b.RadiusM+Gap;
            if (x*x+y*y<=r*r) return true;
        }
        return false;
    }

    struct Niche
    {
        double Fungi,Lichen;
    };
    static Niche Habitat(const Site& p,const Floor& f,bool decayed)
    {
        using Coast::Ramp;
        if (p.ChannelM<=13.5 || p.CoastM<4. || p.ElevationM<2. || p.ElevationM>87. ||
            p.Substrate==Terra::Cover::Strand || p.Substrate==Terra::Cover::Scree) return {};
        const double quiet=1.-Ramp(.21,.6,f.Disturbance);
        const double humus=Ramp(.06,.39,f.Duff)*Ramp(.18,.53,p.Soil);
        const double damp=Ramp(.23,.55,p.Moisture)*(1.-Ramp(.68,.85,p.Moisture));
        const double cover=Ramp(.05,.51,f.Shade)*(1.-Ramp(.31,.71,p.Exposure));
        const double fruit=damp*humus*quiet*cover*(decayed ? 1. : .56);
        // Lichens occupy thin, drained ground on the illuminated margin
        // of the same litter source. Do not treat loose debris as rock.
        const double thin=Unit(.18+1.65*f.Lichen+.59*p.Bedrock-.23*f.Moss);
        const double dry=(1.-Ramp(.41,.65,p.Moisture))*Ramp(.17,.51,f.Drainage);
        const double edge=Ramp(.21,.63,f.Sun)*(1.-Ramp(.39,.78,f.Duff));
        return {fruit,dry*edge*thin*quiet};
    }

    template<class Accepted,class Clear>
    bool Pocket(const Bud& base,const Canopy& trees,const World& w,const Regeneration& prior,
                const Thicket& brush,const Accepted& accepted,const Clear& clear)
    {
        const unsigned slot=unsigned(base.Id&15u);
        if (slot>=6) return true;
        const auto u=int(base.Parent&65535u),v=int((base.Parent>>16)&65535u);
        const bool wood=slot>=4;
        // Choose unthinned source ordinals. Missing or harvested deposits
        // never move a neighbouring pocket to fill an empty location.
        const unsigned key=Coast::Scramble(w.Field.Seed^unsigned(base.Parent)^0xd1e0a34bu);
        if (slot!=(wood ? 4u+((key>>2)&1u) : key&3u)) return true;
        if (!Arbor::Litter::Find(base.Code)) return Stop();
        const std::optional<bool> held=accepted(base);
        if (!held) return Stop();
        const auto p=w.At(base.X,base.Y);
        const auto f=trees.At(w,base.X,base.Y);
        if (!p || !f || !Usable(*p)) return Stop();
        const bool decay=base.Code==402 || base.Code==404 || base.Code==410;
        const auto site=Habitat(*p,*f,decay);
        const auto draw=[&](unsigned lane){return Coast::Unit(w.Field.Seed,u,v,23100+slot*40+lane);};
        const double patch=w.Field.Noise(base.X,base.Y,9.4,23501);
        const double chance=Unit((site.Fungi+site.Lichen)*(.78+.54*patch));
        if (draw(0)>=chance) return true;
        const bool fungus=draw(1)*(site.Fungi+site.Lichen)<site.Fungi;
        const double bearing=p->AspectRad.value_or(6.283185307*draw(2));
        const double angle=bearing+(fungus ? 0. : 3.141592654)+4.3*(draw(3)-.5);
        const double a=std::cos(angle),b=std::sin(angle);
        const double spread=base.RadiusM+.22+.37*draw(4);
        const double choice=draw(5),size=draw(6);
        for (unsigned k=0;k<3;++k)
        {
            const unsigned n=8+8*k;
            const double along=k==0 ? 0. : (k==1 ? 1. : -1.)*(.19+.23*draw(n));
            const double out=spread+.14*(draw(n+1)-.5)-.65*along*along;
            const double x=Snap(base.X+out*a-along*b),y=Snap(base.Y+out*b+along*a);
            if (std::abs(x)>511. || std::abs(y)>511.) continue;
            const auto s=w.At(x,y);
            const auto floor=trees.At(w,x,y);
            if (!s || !floor || !Usable(*s)) return Stop();
            const auto local=Habitat(*s,*floor,decay);
            const double fit=fungus ? local.Fungi : local.Lichen;
            if (fit<=.025 || draw(n+2)>=Unit((k ? .51 : .85)+.54*fit)) continue;
            const double prefersCup=Unit(.18+.68*floor->Leaves+.28*floor->Moss-.27*floor->Needles);
            const double prefersTuft=Unit(.23+.54*floor->Needles+.41*floor->Sun-.68*s->Bedrock);
            const bool second=.79*choice+.21*draw(n+3)<(fungus ? prefersCup : prefersTuft);
            const unsigned code=(fungus ? 435u : 437u)+unsigned(second);
            const auto* art=Arbor::WoodlandDetail::Find(code);
            if (!art || art->StemClass!=0) return Stop();
            const double scale=Snap(.84+.28*(.52*size+.48*draw(n+4)));
            const double radius=art->TiltedRadiusM*scale;
            if (!(scale>=art->MinScale && scale<=art->MaxScale && radius>0. && radius<=.125)) return Stop();
            if (Thicket::Corridor(x,y,radius+Gap) || !brush.Open(prior,x,y,radius+Gap)) continue;
            // Regeneration packs a 9+9 bit tree cell and a 4 bit ordinal.
            const auto id=(base.Id&0xffffffff00000000ull)|0xb6000000ull|((base.Id&0x3fffffull)<<2)|k;
            const Bud row{id,base.Id,code,0,x,y,Snap(360.*draw(n+5)),scale,radius,
                          art->RootM*scale,art->MaxGrade,art->ReliefM*scale};
            if (Crowded(row) || !DryContact(w,row,s->ElevationM,true)) continue;
            // Reserve before filtering edits. Clearing one deposit or
            // harvesting one body must not release a losing neighbour.
            if (Held.size()>=MaxRows) return Stop();
            auto& head=Head[Bin(y)*Side+Bin(x)];
            Held.push_back({x,y,radius,head});
            head=std::int16_t(Held.size()-1);
            if (!*held) continue;
            const std::optional<bool> available=clear(row);
            if (!available) return Stop();
            if (!*available) continue;
            Rows.push_back(row);
        }
        return true;
    }

public:
    bool Begin(const Canopy& trees,const World& w,std::uint64_t token,const Regeneration& prior,const Thicket& brush)
    {
        if (Source || Failed || !brush.Resolve(trees,w,token,prior)) return Stop();
        const auto rows=prior.Resolve(trees,w,token);
        if (!rows) return Stop();
        Source=&brush;
        Token=token;
        Count=rows->size();
        Head.assign(Side*Side,-1);
        Rows.reserve(6*trees.Count());
        Held.reserve(6*trees.Count());
        return true;
    }
    bool Current(const Canopy& trees,const World& w,std::uint64_t token,
                 const Regeneration& prior,const Thicket& brush) const
    {
        return !Failed && Source==&brush && token==Token && brush.Ready() && brush.Current(trees,w,token,prior);
    }
    bool Ready() const {return !Failed && Source && Cursor==Count;}

    // Budget counts ordered Regeneration rows, at most three checks per
    // row. Both decisions use the same frozen owner token. Accepted tests
    // actual post-edit litter, Clear checks the whole signed support,
    // rocks, flood, exclusions, earlier optional layers and live dry body.
    // Unknown coverage aborts this optional batch, false leaves a gap.
    template<class Accepted,class Clear>
    bool Step(const Canopy& trees,const World& w,std::uint64_t token,const Regeneration& prior,
              const Thicket& brush,unsigned budget,const Accepted& accepted,const Clear& clear)
    {
        if (!budget || !Current(trees,w,token,prior,brush)) return Stop();
        const auto rows=prior.Resolve(trees,w,token);
        if (!rows || rows->size()!=Count) return Stop();
        while (Cursor<Count && budget)
        {
            if (!Pocket((*rows)[Cursor],trees,w,prior,brush,accepted,clear)) return false;
            --budget;
            ++Cursor;
        }
        return true;
    }
    std::optional<std::span<const Bud>> Resolve(const Canopy& trees,const World& w,std::uint64_t token,
                                               const Regeneration& prior,const Thicket& brush) const
    {
        if (!Ready() || !Current(trees,w,token,prior,brush)) return {};
        return std::span<const Bud>(Rows);
    }
    std::size_t Bytes() const
    {
        return sizeof(*this)+Rows.capacity()*sizeof(Bud)+Head.capacity()*sizeof(std::int16_t)+Held.capacity()*sizeof(Disk);
    }
};
}
