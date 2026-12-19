#pragma once
#include "PilotProof.h"
#include "../Arbor/DisplayInputs.h"
#include "../Terra/CoveBoundary.h"
#include <memory>
#include <tuple>

namespace Verdant::Biosphere::Regional
{
namespace SurveyArea=Terra::Valley::Cove;

// The stand contributes one input to the terrain decision. Core supplies
// a fresh build token even for a same-GUID reload, and advances the full
// footprint revision before any change to the frozen occupancy.
struct SurveyKey
{
    Ticket Input{};
    SurveyArea::Permit Permit{};
    std::uint64_t BuildToken{},FootprintRevision{};
    bool CompleteStock{},NoAdditionalPopulations{};

    bool Valid() const
    {
        const auto& k=Permit.Key;
        return BuildToken && FootprintRevision && CompleteStock && NoAdditionalPopulations &&
            Input.Valid() && Input.Forms==Palette::Expanded && Input.Edits==1 &&
            Input.Serial==1 && Input.Epoch==1 && !Input.Tile.X && !Input.Tile.Y &&
            k.Patch==SurveyArea::Trial && k.WorldId==Input.World &&
            k.Patch.Seed==Input.Tile.Field.Seed && k.Patch.Digest==Input.Terrain &&
            k.Patch.Producer==Input.TerrainRevision && k.Patch.Version==Input.Tile.Recipe &&
            k.Overlay && k.Exclusions && k.Version==Terra::Valley::DetailRevision &&
            k.WalkGrade>0. && std::isfinite(k.WalkGrade) && Permit.GeometryRevision &&
            Permit.Vertices==129673 && Permit.Indices==257700*3;
    }
    // Approved and SurveyComplete belong to Terra's subsequent joint gate.
    bool Matches(const SurveyKey& live) const
    {
        return live.Valid() && BuildToken==live.BuildToken && FootprintRevision==live.FootprintRevision &&
            Input==live.Input && Permit.Key==live.Permit.Key &&
            Permit.GeometryRevision==live.Permit.GeometryRevision &&
            Permit.Vertices==live.Permit.Vertices && Permit.Indices==live.Permit.Indices;
    }
};

// Derive the same occupancy key before capture and immediately before
// handing the span to BoundarySurvey. Water remains a separate input.
inline SurveyKey StandSurveyKey(const Ticket& input,const SurveyArea::SurveyStamp& stamp,
                                bool completeStock,bool noAdditionalPopulations)
{
    if (!stamp.OriginalSolo) return {};
    return {input,stamp.Base,stamp.BuildToken,stamp.FootprintRevision,completeStock,noAdditionalPopulations};
}

struct SurveyStock
{
    static constexpr int RockGroups=4;
    std::array<int,RockGroups> Rocks{};
    int Trunks{};
    std::array<int,31> Plants{};
    bool operator==(const SurveyStock&) const=default;
    bool Valid() const
    {
        if (Trunks<1 || Trunks>32768 || !Rocks.front()) return false;
        for (int n:Rocks) if (n<0 || n>32768) return false;
        for (int k=0;k<31;++k)
            if (Plants[k]<0 || Plants[k]>8192 || (Plants[k] && (k<5 || k==21 || k==22))) return false;
        return true;
    }
};

// Unit is island metres. Preserve the retained tree pad and cover tilted
// support and the full projected stock capsule even on nonuniform scales.
inline double SurveyTrunk(double sx,double sy,double sz,double tilt)
{
    if (!(sx>0. && sy>0. && sz>0. && tilt>=0. && tilt<=1.000001)) return 0.;
    const double root=1.14*std::max(sx,sy)+.78*sz*tilt;
    const double body=std::hypot(.04*sx,.02*sy)+4.33*sz*tilt+.16*std::max({sx,sy,sz});
    return std::max({2.26,root,body});
}

template<class Transform>
RetainedRoot SurveyPlant(int k,const Transform& t)
{
    if (t.ContainsNaN()) return {};
    const auto p=t.GetLocation()*.01;
    const auto s=t.GetScale3D().GetAbs();
    if (!(s.X>0. && s.Y>0. && s.Z>0.) || !std::isfinite(p.Z+s.X+s.Y+s.Z)) return {};
    return {p.X,p.Y,RetainedRadius(k,s)};
}

struct SurveyTotals
{
    int Rocks{},Trunks{},Retained{},Scarps{},Trees{},Herbs{};
    int Read{};
};

class CoveSurvey
{
    friend class CoveCapture;
    using Box=SurveyArea::Exclusion;
    SurveyKey Bound{};
    SurveyTotals Totals{};
    std::vector<Box> Areas;
    CoveSurvey()=default;
public:
    CoveSurvey(const CoveSurvey&)=delete;
    CoveSurvey& operator=(const CoveSurvey&)=delete;
    const SurveyTotals& Counts() const {return Totals;}
    std::size_t Bytes() const {return sizeof(*this)+Areas.capacity()*sizeof(Box);}
    // Borrow for this call only. No world, stand, component, pilot or
    // external occupancy is owned by the snapshot.
    SurveyArea::Coverage Resolve(const SurveyKey& live) const &
    {
        if (!Bound.Matches(live)) return {};
        return std::span<const Box>(Areas);
    }
    SurveyArea::Coverage Resolve(const SurveyKey&) const &&=delete;
};

enum class SurveyStage { Pending,Ready,Rejected,Taken };

// Drive only while the held plants still include their early prefixes.
// Scan <=512 transforms per step, plus a bounded batch proof at both
// ends and one final sort. No borrowed reference survives a tick.
class CoveCapture
{
    static constexpr int FirstPlant=SurveyStock::RockGroups+1;
    static constexpr int TreeGroup=FirstPlant+31,HerbGroup=TreeGroup+1;
    std::unique_ptr<CoveSurvey> Data;
    SurveyStock Stock{};
    SurveyStage Stage=SurveyStage::Pending;
    int Group=0,Cursor=0,Trees=0,Herbs=0;
    std::optional<PilotProof> Proof;

    SurveyStage Reject()
    {
        Data.reset();
        return Stage=SurveyStage::Rejected;
    }

    static bool Covered(const PilotBatch& batch)
    {
        if (batch.Plants().size()>4096 ||
            !Verdant::Arbor::Pilot::ValidRows(batch.Trees(),batch.Groups(),batch.Physical)) return false;
        static_assert(RouteTiles==96 && TileM==12 && AcrossPatch==4);
        auto remaining=batch.HabitatMix;
        for (const auto& p:batch.Plants())
        {
            if (!(p.X>=0. && p.X<144. && p.Y>=-48. && p.Y<48.) || !p.Id ||
                !std::isfinite(p.Z) || unsigned(p.Kind)>=SpeciesCount) return false;
            const int x=int(p.X/TileM),y=int(std::floor(p.Y/TileM))+4;
            // Inverse of RouteTile. Sections alternate south/north,
            // each with four rows of four half-open tiles.
            const int index=16*(2*(x/4)+y/4)+4*(y%4)+x%4;
            auto& n=remaining[index].Counts[int(p.Kind)];
            if (!n) return false;
            --n;
        }
        for (const auto& mix:remaining)
        {
            if (mix.Revision!=1) return false;
            for (const auto n:mix.Counts) if (n) return false;
        }
        return true;
    }

    bool Add(const RetainedRoot& p)
    {
        const double r=p.Radius;
        if (!(r>0.) || !std::isfinite(p.X) || !std::isfinite(p.Y) || !std::isfinite(r)) return false;
        const SurveyArea::Exclusion b{p.X-r,p.Y-r,p.X+r,p.Y+r};
        if (!std::isfinite(b.MinX+b.MinY+b.MaxX+b.MaxY)) return false;
        auto& n=Data->Totals;
        ++n.Read;
        constexpr auto halo=SurveyArea::BoundarySurvey::Support;
        static_assert(RequiredHalo==SurveyArea::BoundarySurvey::Halo);
        if (b.MaxX<halo.MinX || b.MinX>halo.MaxX || b.MaxY<halo.MinY || b.MinY>halo.MaxY) return true;
        if (Data->Areas.size()>=2048) return false;
        Data->Areas.push_back(b);
        if (Group<SurveyStock::RockGroups) ++n.Rocks;
        else if (Group<FirstPlant) ++n.Trunks;
        else if (Group<TreeGroup)
        {
            ++n.Retained;
            if (Group==FirstPlant+24) ++n.Scarps;
        }
        else if (Group==TreeGroup) ++n.Trees;
        else ++n.Herbs;
        return true;
    }

    int Size() const
    {
        if (Group<SurveyStock::RockGroups) return Stock.Rocks[Group];
        if (Group<FirstPlant) return Stock.Trunks;
        if (Group<TreeGroup) return Stock.Plants[Group-FirstPlant];
        return Group==TreeGroup ? Trees : Herbs;
    }
    template<class Reader>
    RetainedRoot Read(const Reader& source,const PilotBatch& batch) const
    {
        if (Group<SurveyStock::RockGroups)
        {
            auto rock=source.Rock(Group,Cursor);
            if (!(rock.Radius>0.)) return {};
            rock.Radius+=.20;
            return rock;
        }
        if (Group<FirstPlant) return source.Trunk(Cursor);
        if (Group<TreeGroup) return source.PlantAt(Group-FirstPlant,Cursor);
        if (Group==TreeGroup)
        {
            const auto& p=batch.Trees()[Cursor];
            return {p.X,p.Y,std::max(p.Root,p.Radius+std::hypot(.04,.02)*p.Scale)};
        }
        const auto& p=batch.Plants()[Cursor];
        return {p.X,p.Y,p.Space};
    }
public:
    static constexpr int Quantum=512;

    template<class Reader>
    SurveyStage Advance(const SurveyKey& live,const PilotBatch* batch,const Reader& source)
    {
        if (Stage!=SurveyStage::Pending) return Stage;
        if (!live.Valid() || !batch || batch->Input!=live.Input) return Reject();
        const SurveyStock held=source.Counts();
        if (!held.Valid()) return Reject();
        if (!Data)
        {
            if (!Covered(*batch)) return Reject();
            Proof.emplace(*batch);
            Trees=int(batch->Trees().size());
            Herbs=int(batch->Plants().size());
            Stock=held;
            Data.reset(new CoveSurvey);
            Data->Bound=live;
            Data->Areas.reserve(2048);
        }
        if (!Data->Bound.Matches(live) || held!=Stock ||
            Trees!=int(batch->Trees().size()) || Herbs!=int(batch->Plants().size())) return Reject();
        for (int budget=Quantum;Group<=HerbGroup && budget; )
        {
            if (Cursor==Size()) {++Group;Cursor=0;continue;}
            if (!Add(Read(source,*batch))) return Reject();
            ++Cursor;
            --budget;
        }
        if (Group<=HerbGroup) return Stage;
        const PilotProof finalProof(*batch);
        if (!Covered(*batch) || Proof->Ids!=finalProof.Ids || Proof->Trunks!=finalProof.Trunks ||
            Proof->Full!=finalProof.Full) return Reject();
        std::sort(Data->Areas.begin(),Data->Areas.end(),[](const auto& a,const auto& b){
            return std::tie(a.MinX,a.MinY,a.MaxX,a.MaxY)<std::tie(b.MinX,b.MinY,b.MaxX,b.MaxY);
        });
        return Stage=SurveyStage::Ready;
    }

    std::unique_ptr<const CoveSurvey> Take(const SurveyKey& live)
    {
        if (Stage!=SurveyStage::Ready) return {};
        if (!Data->Bound.Matches(live)) {Reject();return {};}
        Stage=SurveyStage::Taken;
        return std::move(Data);
    }
};
}
