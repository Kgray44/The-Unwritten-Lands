#pragma once
#include "Pilot.h"

namespace Verdant::Biosphere::Regional
{
enum class Phase { Index, Grow, Trees, Herbs, Group, Ready, Fallback };
enum class Hold { None, Input, Stale, Occupancy, Preparation, Capacity, Live, Asset };

// One cooperative job on the existing stand, no renderer, timer or
// registration side effects. Keep the owner and the edit snapshot frozen
// across six sections. No ready prefix is published on a later failure.
class Pilot
{
    Occupancy Existing;
    Plan Work;
    PatchSlots Cache;
    PilotBatch Batch;
    Phase Step=Phase::Index;
    Hold Reason=Hold::None;
    Admission ContactResult=Admission::Ready;
    std::array<int,SpeciesCount> Added{};
    int TileIndex=0,Cursor=0,CourseCount=0;
    bool Backward;
    static constexpr int MaxHerbs=4096,MaxTrees=RouteTiles*Slots;

    Phase Stop(Hold why)
    {
        Reason=why;
        return Step=Phase::Fallback;
    }
    Phase Finish()
    {
        auto& stems=Batch.Stems;
        auto& herbs=Batch.Herbs;
        std::sort(stems.begin(),stems.end(),[](const Tree& a,const Tree& b){
            return a.Form==b.Form ? a.Id<b.Id : a.Form<b.Form;
        });
        std::sort(herbs.begin(),herbs.end(),[](const Plant& a,const Plant& b){
            return a.Kind==b.Kind ? a.Id<b.Id : a.Kind<b.Kind;
        });
        for (int n=0;n<int(stems.size());++n)
        {
            if (!n || stems[n].Form!=stems[n-1].Form)
            {
                if (Batch.Used>=int(Batch.Families.size())) return Stop(Hold::Capacity);
                Batch.Families[Batch.Used++]={stems[n].Form,n,0};
            }
            ++Batch.Families[Batch.Used-1].Count;
        }
        return Step=Phase::Ready;
    }
public:
    explicit Pilot(bool reverse=false,PilotArea area=PilotArea::Opening):Existing(area),Backward(reverse)
    {
        Batch.Area=area;
    }
    Pilot(const Pilot&)=delete;
    Pilot& operator=(const Pilot&)=delete;
    Phase State() const {return Step;}
    Hold Failure() const {return Reason;}
    Admission ContactFailure() const {return ContactResult;}
    int CompletedTiles() const {return TileIndex;}
    int Indexed() const {return Existing.Count();}
    std::size_t Bytes() const {return sizeof(*this)+Existing.Bytes()+Batch.Bytes();}
    template<class Stand,class Grant>
    const PilotBatch* Resolve(const Ticket& input,const Stand& s,const Grant& grant) const
    {
        return Step==Phase::Ready && input==Batch.Input && grant.Current(input) &&
            Existing.Stable(s) && s.Course.Num()==CourseCount && grant.Covers(input,RequiredHalo) ? &Batch : nullptr;
    }
    // One quantum scans <=1024 old transforms, advances one regional
    // row, checks one live root, or sorts the bounded final result.
    template<class Stand,class Grant,class Validate>
    Phase Advance(const Ticket& input,const Terra::Valley::World& world,
                  const Stand& s,const Grant& grant,const Validate& validate)
    {
        if (Step==Phase::Fallback) return Step;
        if (input.Rules!=Revision || !input.Valid() || !input.Tile.Uses(world.Field) || !input.Tile.Uses(s.Field) ||
            input.Tile.X || input.Tile.Y || input.Serial>std::numeric_limits<Key>::max()-RouteTiles ||
            !world.Valid() || world.Digest!=input.Terrain || ProducerOf(world)!=input.TerrainRevision ||
            s.Course.Num()<2 || s.Course.Num()>2048) return Stop(Hold::Input);
        if (Batch.IsExtension() && (input.TerrainRevision!=EastCove || input.Terrain!=0x13780f7cu ||
            input.Tile.Field.Seed!=1166 || input.Forms!=Palette::Expanded ||
            input.Serial>std::numeric_limits<Key>::max()-RouteTiles-ExtensionTiles)) return Stop(Hold::Input);
        if (!CourseCount)
        {
            CourseCount=s.Course.Num();
            Batch.Input=input;
        }
        if (input!=Batch.Input || !grant.Current(input) || s.Course.Num()!=CourseCount ||
            (Step!=Phase::Index && !Existing.Stable(s))) return Stop(Hold::Stale);
        if (Step==Phase::Index)
        {
            const auto state=Existing.Advance(s);
            if (state==Status::Pending) return Step;
            if (state!=Status::Ready) return Stop(Hold::Occupancy);
            return Step=Phase::Grow;
        }
        if (Step==Phase::Ready) return Step;
        if (Step==Phase::Group) return Finish();
        const int index=Backward ? Batch.TileCount()-1-TileIndex : TileIndex;
        const auto t=Batch.IsExtension() ? ExtensionTile(input,index) : RouteTile(input,index);
        if (!t || !InsideContactWindow(*t)) return Stop(Hold::Input);
        const PilotMasks<Stand,Grant> masks{s,Existing,grant};
        if (Step==Phase::Grow)
        {
            const auto status=Work.Advance(*t,world,masks,&Cache);
            if (status==Status::Pending) return Step;
            if (status!=Status::Ready) return Stop(status==Status::Cancelled ? Hold::Stale : Hold::Preparation);
            Cursor=0;
            return Step=Phase::Trees;
        }
        const auto* result=Work.Resolve(*t,masks);
        if (!result) return Stop(Hold::Stale);
        if (Step==Phase::Trees)
        {
            if (Cursor<result->Count)
            {
                const auto& p=result->Trees()[Cursor++];
                ContactResult=validate(*t,p);
                if (ContactResult!=Admission::Ready) return Stop(Hold::Live);
                if (Batch.Stems.size()>=MaxTrees) return Stop(Hold::Capacity);
                Batch.Stems.push_back(p);
                Batch.Physical+=int(p.Intent==Collision::ExistingProxy);
                return Step;
            }
            Cursor=0;
            Step=Phase::Herbs;
        }
        if (Cursor<result->Layer.Count)
        {
            const auto& p=result->Layer.Plants()[Cursor++];
            const int k=int(p.Kind);
            if (Batch.Herbs.size()>=MaxHerbs || Existing.Stock(5+k)+ ++Added[k]>8192) return Stop(Hold::Capacity);
            ContactResult=validate(*t,p);
            if (ContactResult!=Admission::Ready) return Stop(Hold::Live);
            Batch.Herbs.push_back(p);
            return Step;
        }
        Batch.HabitatMix[index]=result->Layer.Mix;
        ++TileIndex;
        Work.Reset();
        return Step=TileIndex==Batch.TileCount() ? Phase::Group : Phase::Grow;
    }
};
}
