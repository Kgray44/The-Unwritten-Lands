#pragma once
#include "../Terra/ProvinceGround.h"
#include "../../Landscape/MixedFrame.h"
#include <bit>
#include <memory>

// One off-thread solve on the retained SurveySpur draft. No terrain build,
// mesh generation, residency, component creation or save authority here.
namespace Verdant::Biosphere::ForestTiles::SurveyGrove
{
using Ground=Terra::Province::Ground;
using Roster=Living::MixedFrame::Roster;
inline constexpr auto Trio=MixedModels::Palette::Trio;
inline constexpr unsigned Version=0x53540201u; // SurveySpur, no bars, tidal outlet
inline constexpr std::uint64_t StaticWater=0x5354020100010001ull;
inline constexpr std::uint64_t Ecology=0x6356534700030001ull; // Trio only, before the contest
inline constexpr unsigned Tiles=4;
static_assert(D::Revision==3 && MixedModels::TrioRevision==1 && TileM==64. && Halo==3);
static_assert(Terra::Province::Stoss::SpurRevision==0x53544f32u);

// Four owners around the nearest grid crossing. All proposal and
// support reads, even those of losing neighbours, fit in the dense relief.
inline int First(double start){return int(std::floor(start/TileM+.5))-1;}
static_assert(1.5*TileM+Halo*Pitch+8.+1.<160. && 1.5*TileM+GrowthLight::Pad*GrowthLight::Spacing+1.<160.);

// Alive() covers cancellation and the active generation. Occupancy signs
// the complete frozen set of prior claims. Test(k,q) must be pure and
// return optional<bool>: true clear, false blocked, nullopt unknown.
// Include all crossing holds and the complete guarded crown in this test.
// Recreate the same gate for native validation with a current live reader.
template<class Keep,class Mask>
struct Gate
{
    const Province::Chart& Layout;
    const Ground& Land;
    unsigned Recipe;
    std::uint64_t Generation,Occupancy;
    Keep Alive;
    Mask Test;

    Ticket Key() const
    {
        return {Layout.Seed,Layout.Signature(),Land.Digest(),StaticWater,Occupancy,Ecology};
    }
    bool Current(const Ticket& k) const
    {
        return Recipe==Version && Generation && k.Valid() && k==Key() && Alive();
    }
    auto Source() const &
    {
        return Surface<Ground,Gate>{Layout,Land,*this};
    }
    auto Source() const && =delete;

    std::optional<bool> Clear(const Ticket& k,const Query& q) const
    {
        if (!Current(k)) return {};
        const auto& r=q.Candidate;
        // Only supported procedural bindings participate. Never drop a
        // winning tree or substitute a stock mesh after competition.
        if (!r.Solid || !MixedModels::Required(r,Trio)) return false;
        // Static survey water is drawn on a metre triangle when any of
        // its vertices is wet. Include all three possible vertices for
        // every face touched by the sweep, also after either readback.
        // This is NOT an upper envelope for a flowing or tidal world.
        const double radius=std::max(q.HighWaterRadiusM,r.SweepM()+1.42);
        const auto dry=Source().Footprint(r.Tree.X,r.Tree.Y,radius);
        if (!dry || !Detail::Valid(*dry,r.Tree.Z)) return {};
        if (dry->MinBankM<=0. || dry->MinCoastM<=0. || dry->ElevationM-dry->DropM<=.15)
            return false;
        const std::optional<bool> result=Test(k,q);
        if (!Current(k)) return {};
        return result;
    }
};

struct Receipt
{
    Ticket Key{};
    std::uint64_t Generation{},Signature{};
    int X{},Y{}; // lowest signed 64 m owner on each axis
    std::array<unsigned,3> Bindings{}; // spruce, sugar maple (both forms), paper birch
    std::array<Counts,Tiles> Competition{};
};

// Store this immobile object beside the retained land on the heap. No
// partial output. Each roster owns its verified rows AND matching models.
class Window
{
    std::array<Roster,Tiles> Owners{};
    Receipt Result{};
    const Ground* Terrain=nullptr;
    const Province::Chart* Map=nullptr;
    bool Complete=false;

    bool Sign(unsigned slot)
    {
        const auto batch=Owners[slot].Read();
        const auto& c=Result.Competition[slot];
        if (batch.Key!=Result.Key || batch.Set!=Trio || batch.Rows.size()!=c.Accepted ||
            c.Bodies!=c.Accepted || c.Visited!=MaxVisits ||
            c.Habitat+c.Gap+c.Support+c.Blocked+c.Lost+c.Accepted!=MaxRows) return false;
        const auto fold=[&](std::uint64_t v){Result.Signature=(Result.Signature^v)*1099511628211ull;};
        if (!slot)
        {
            const auto& k=batch.Key;
            Result.Signature=14695981039346656037ull;
            fold(k.Seed);fold(k.Layout);fold(k.Terrain);fold(k.Water);fold(k.Occupancy);fold(k.Ecology);
        }
        fold(unsigned(batch.X));fold(unsigned(batch.Y));fold(c.Accepted);
        for (std::size_t i=0;i<batch.Rows.size();++i)
        {
            const auto binding=batch.Binding(i);
            if (!binding || *binding>=Result.Bindings.size()) return false;
            ++Result.Bindings[*binding];
            const auto& r=batch.Rows[i];
            const auto& t=r.Tree;
            fold(t.Id);fold(t.Form);fold(unsigned(r.Mount));fold(r.Slot);fold(r.Bank);
            fold(*binding);fold(MixedModels::Serial(batch.Models[i]));
            for (double d:{t.X,t.Y,t.Z,t.Scale,t.Yaw,r.RootM,r.CrownM,r.HeightM,
                           r.Grade,r.Growth.Maturity,r.Growth.Exposure})
                fold(std::bit_cast<std::uint64_t>(d));
        }
        return true;
    }
public:
    Window()=default;
    Window(const Window&)=delete;
    Window& operator=(const Window&)=delete;

    template<class Access>
    bool Prepare(const Access& gate)
    {
        return PrepareAt(gate,gate.Layout.Start);
    }

    template<class Access>
    bool PrepareAt(const Access& gate,Province::Point centre)
    {
        if (Terrain) return false;
        Map=&gate.Layout;Terrain=&gate.Land;
        const auto src=gate.Source();
        const Ticket k=gate.Key();
        if (!src.Current(k) || Terrain->Bar().has_value() || !Terrain->Drop(0) ||
            !(std::abs(centre.X)<=864. && std::abs(centre.Y)<=864.)) return false;
        Result.Key=k;
        Result.Generation=gate.Generation;
        Result.X=First(centre.X);Result.Y=First(centre.Y);
        auto control=k;
        control.Ecology=D::Revision; // ordinary district namespace, no second solve
        for (unsigned i=0;i<Tiles;++i)
        {
            const int x=Result.X+int(i%2),y=Result.Y+int(i/2);
            auto plan=std::make_unique<MixedModels::Plan>();
            if (!plan->Begin(k,control,x,y,Trio)) return false;
            while (!plan->Ready())
                if (!plan->Step(k,src,16)) return false;
            const auto batch=plan->Resolve(k);
            Result.Competition[i]=plan->Stats();
            if (!batch || !Owners[i].Capture(k,src,*batch,Trio) || !Sign(i)) return false;
        }
        Complete=src.Current(k);
        return Complete;
    }

    template<class Access>
    const Receipt* Read(const Access& gate) const
    {
        return Complete && &gate.Layout==Map && &gate.Land==Terrain &&
            gate.Generation==Result.Generation && gate.Source().Current(Result.Key) ? &Result : nullptr;
    }
    template<class Access>
    const Roster* Tile(const Access& gate,unsigned i) const
    {
        return i<Tiles && Read(gate) ? &Owners[i] : nullptr;
    }
};
static_assert(sizeof(Window)<=320*1024 && sizeof(MixedModels::Plan)<=224*1024);
}
