#pragma once
#include "Approach.h"
#include "../Verdant/Biosphere/SurveyGrove.h"
#include <map>
#include "../Verdant/Terra/ProvinceBankOwners.h"

namespace Odyssey
{
namespace Bank=Terra::Province::BankOwners;
namespace V3=Verdant::Biosphere::ForestTiles;
namespace Grove=Verdant::Biosphere::ForestTiles::SurveyGrove;
struct Stem
{
    U64 Id;
    Point Position;
    double Z,Radius,Height,Crown,Maturity;
    unsigned Form;
};

// Read signed owners once. The initial two windows stay authoritative.
// A missing window is unknown vegetation, not evidence of a clearing.
class Forest
{
    using Cell=std::pair<int,int>;
    std::map<Cell,std::vector<Stem>> Bins;
    std::map<Cell,U64> Owners;
    Verdant::Biosphere::ForestTiles::Ticket Source{};
    U64 Generation{};
    static int Key(double x){return int(std::floor(x/16.));}
    template<class Batch>
    bool Index(const Batch& batch,U64 signature)
    {
        if(batch.Key!=Source || Owners.size()>=128 || Owners.contains({batch.X,batch.Y})) return false;
        for(const auto& r:batch.Rows)
            if(!r.Solid || !(r.HoldM()>0. && std::max(.23*r.Tree.Scale,r.HoldM())<=4. &&
               r.CrownM>0. && r.CrownM<=16.)) return false;
        Owners.emplace(Cell{batch.X,batch.Y},signature);
        for(const auto& r:batch.Rows)
        {
            const auto& t=r.Tree;
            const double radius=std::max(.23*t.Scale,r.HoldM());
            Bins[{Key(t.X),Key(t.Y)}].push_back(
                {t.Id,{t.X,t.Y},t.Z,radius,r.HeightM,r.CrownM,r.Growth.Maturity,t.Form});
            ++Stems;
        }
        return true;
    }
public:
    unsigned Stems{};
    U64 Prior() const {return Source.Occupancy;}
    template<class Gate>
    bool Add(const Grove::Window& w,const Gate& gate)
    {
        const auto* record=w.Read(gate);
        if(!record || (Generation && (Generation!=record->Generation || Source!=record->Key))) return false;
        Forest pending=*this;
        pending.Generation=record->Generation;pending.Source=record->Key;
        for(unsigned i=0;i<Grove::Tiles;++i)
        {
            const auto* owner=w.Tile(gate,i);
            if(!owner || !pending.Index(owner->Read(),record->Signature)) return false;
        }
        if(!w.Read(gate)) return false;
        *this=std::move(pending);
        return true;
    }

    // Same plan, source, competition and capture as SurveyGrove::PrepareAt.
    // On the worker collect compact observations one owner at a time.
    // Native registration retains its own signed rosters and halo.
    template<class Gate>
    bool Extend(const Gate& gate,const Bank::Draft& draft,const std::atomic_bool& cancel)
    {
        const auto k=gate.Key();
        const auto src=gate.Source();
        if(k!=Source || gate.Generation!=Generation || !src.Current(k) ||
           draft.Terrain!=k.Terrain || draft.Layout!=k.Layout || draft.Tiles.empty() ||
           draft.Tiles.size()>128) return false;
        auto control=k;
        control.Ecology=V3::D::Revision;
        Forest pending=*this;
        for(const auto& tile:draft.Tiles)
        {
            if(cancel || !src.Current(k)) return false;
            if(pending.Owners.contains({tile.X,tile.Y})) continue;
            auto plan=std::make_unique<V3::MixedModels::Plan>();
            if(!plan->Begin(k,control,tile.X,tile.Y,Grove::Trio)) return false;
            while(!plan->Ready())
                if(cancel || !plan->Step(k,src,16)) return false;
            const auto data=plan->Resolve(k);
            auto rows=std::make_unique<Grove::Roster>();
            if(!data || !rows->Capture(k,src,*data,Grove::Trio)) return false;
            const auto batch=rows->Read();
            const auto stats=plan->Stats();
            if(batch.X!=tile.X || batch.Y!=tile.Y || batch.Set!=Grove::Trio ||
                stats.Visited!=V3::MaxVisits || stats.Accepted!=batch.Rows.size() ||
                stats.Bodies!=stats.Accepted ||
                stats.Habitat+stats.Gap+stats.Support+stats.Blocked+stats.Lost+stats.Accepted!=V3::MaxRows) return false;
            U64 h=k.Ecology;
            const auto fold=[&](U64 v){h=(h^v)*1099511628211ull;};
            fold(k.Terrain);fold(k.Occupancy);fold(k.Water);fold(stats.Accepted);
            for(size_t i=0;i<batch.Rows.size();++i)
            {
                const auto binding=batch.Binding(i);
                if(!binding || *binding>2) return false;
                const auto& r=batch.Rows[i];
                fold(r.Tree.Id);fold(r.Tree.Form);fold(unsigned(r.Mount));fold(r.Slot);fold(r.Bank);
                fold(*binding);fold(V3::MixedModels::Serial(batch.Models[i]));
                for(double d:{r.Tree.X,r.Tree.Y,r.Tree.Z,r.Tree.Scale,r.Tree.Yaw,r.RootM,r.CrownM,
                    r.HeightM,r.Grade,r.Growth.Maturity,r.Growth.Exposure}) fold(std::bit_cast<U64>(d));
            }
            if(!pending.Index(batch,h)) return false;
        }
        if(cancel || !src.Current(k)) return false;
        *this=std::move(pending);
        return true;
    }
    U64 Signature() const
    {
        U64 h=Generation;
        for(const auto& [cell,signature]:Owners)
        {
            h=(h^unsigned(cell.first))*1099511628211ull;
            h=(h^unsigned(cell.second))*1099511628211ull;
            h=(h^signature)*1099511628211ull;
        }
        return h;
    }
    size_t Tiles() const {return Owners.size();}
    bool Known(Point p,double r) const
    {
        if(!(r>=0. && r<=256. && std::abs(p.X)<1024. && std::abs(p.Y)<1024.)) return false;
        r+=1.e-8;
        for(int j=int(std::floor((p.Y-r)/64.));j<=int(std::floor((p.Y+r)/64.));++j)
            for(int i=int(std::floor((p.X-r)/64.));i<=int(std::floor((p.X+r)/64.));++i)
                if(!Owners.contains({i,j})) return false;
        return true;
    }
    template<class Visit>
    bool Each(Point p,double r,const Visit& visit) const
    {
        for(int y=Key(p.Y-r);y<=Key(p.Y+r);++y)
            for(int x=Key(p.X-r);x<=Key(p.X+r);++x)
                if(const auto b=Bins.find({x,y});b!=Bins.end())
                    for(const auto& t:b->second)
                        if(!visit(t)) return false;
        return true;
    }
    bool Covered(Point a,Point b,double radius=.44) const
    {
        return Known(Mix(a,b,.5),4.+radius+.5*Path::Range(a,b));
    }
    // Only an exclusions query against the currently known owners.
    // A final nomination must also require Covered.
    bool Clear(Point a,Point b,double radius=.44) const
    {
        return Each(Mix(a,b,.5),4.+radius+.5*Path::Range(a,b),
            [&](const Stem& t){return Gap(a,b,t.Position)>t.Radius+radius;});
    }
};
}
