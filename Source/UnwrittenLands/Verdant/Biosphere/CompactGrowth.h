#pragma once
#include "CanopyLayer.h"
#include "../Arbor/Compact.h"

namespace Verdant::Biosphere::Woodland
{
// Fresh, decorative A39 companions, after the entire coupled A35 floor.
// Nothing here can authorize the prefix, repair missing events or open
// an earlier veto. The owner pins all participating plans and the full
// event + floor receipt to the immutable post-growth token. No proxies.
class CompactGrowth
{
    using Plan=GapSaplings;
    using Row=Plan::Row;
    using Right=Plan::Right;
    static constexpr unsigned Samples=32,MaxGroup=3;
    static constexpr std::size_t MaxAnchors=4096;
    static_assert(MaxAnchors*MaxGroup<32767 && Plan::Cells*Plan::Cells<(1u<<17));
    static_assert(Ecoregions::Revision==1);
    const CanopyLayer& Leaders;
    std::uint64_t AnchorToken{};
    std::span<const Row> Anchors;
    Plan Shoots;
public:
    struct Counts
    {
        unsigned Rest{},Sites{},Terrain{},Light{},Grade{},Veto{},Other{},Lonely{},Groups{};
    };
private:
    Counts Stats{};
    static double Draw(std::uint32_t n)
    {
        n=(n^(n>>16))*0x7feb352du;
        n=(n^(n>>15))*0x846ca68bu;
        return (n^(n>>16))*(1./4294967296.);
    }

    static bool Apart(const Row& a,const Row& b)
    {
        return Plan::Square(a.Plant.X-b.Plant.X)+Plan::Square(a.Plant.Y-b.Plant.Y)>
               Plan::Square(a.Crown+b.Crown+2.*Plan::Gap);
    }
    // Keep the first compatible triple in intrinsic station order. A pair
    // survives if no third member fits. An isolated offset reserves nothing.
    void Commit(std::span<const Row> choices)
    {
        const Row *one=nullptr,*two=nullptr,*three=nullptr;
        for (std::size_t i=0;i<choices.size() && !three;++i)
        for (std::size_t j=i+1;j<choices.size() && !three;++j)
        {
            if (!Apart(choices[i],choices[j])) continue;
            if (!one) {one=&choices[i];two=&choices[j];}
            for (std::size_t k=j+1;k<choices.size();++k)
                if (Apart(choices[i],choices[k]) && Apart(choices[j],choices[k]))
                {
                    one=&choices[i];two=&choices[j];three=&choices[k];
                    break;
                }
        }
        if (!one) {Stats.Lonely+=!choices.empty();return;}
        ++Stats.Groups;
        for (const Row* q:{one,two,three}) if (q)
        {
            auto& head=Shoots.Head[Plan::Bin(q->Plant.Y)*Plan::Side+Plan::Bin(q->Plant.X)];
            Shoots.Next.push_back(head);
            head=std::int16_t(Shoots.Rows.size());
            Shoots.Rows.push_back(*q);
        }
    }

    template<class Contact>
    bool Family(const Rights& post,const Stem& anchor,const Contact& contact)
    {
        const auto& w=post.Land;
        if ((anchor.Id&0xff800000ull)!=0xc1000000ull ||
            (anchor.Form!=111 && anchor.Form!=112 && anchor.Form!=311)) return false;
        const auto key=std::uint32_t(anchor.Id)^w.Digest;
        if (Draw(key^364)<.24) {++Stats.Rest;return true;}
        const double bearing=6.283185307179586*Draw(key^73);
        std::array<Row,Samples> options{};
        unsigned count=0;
        for (unsigned k=0;k<Samples;++k)
        {
            ++Stats.Sites;
            const auto station=key^(0x9e3779b9u*k);
            const double d=1.89+2.01*Draw(station^7);
            const double a=bearing+3.*Draw(station^317)-1.5;
            const double x=Plan::Snap(anchor.X+d*std::cos(a)),y=Plan::Snap(anchor.Y+d*std::sin(a));
            if (std::abs(x)>=477. || std::abs(y)>=477.) {++Stats.Terrain;continue;}
            const auto s=w.At(x,y);
            if (!s || !Usable(*s)) return false;
            if (s->ElevationM<=3. || s->ElevationM>=79. || s->ChannelM<18. || s->CoastM<8. ||
                s->Bedrock>.65 || s->Soil<.26 || s->Exposure>.72 || s->Moisture<.155 ||
                s->Moisture>.82 || s->Substrate==Terra::Cover::Strand || s->Substrate==Terra::Cover::Scree)
                {++Stats.Terrain;continue;}
            const auto floor=post.Trees.At(w,x,y);
            const auto nearTrees=post.Nearby(x,y);
            if (!floor || !nearTrees) return false;
            if (floor->Shade<.06 || floor->Shade>.94 || floor->Regrowth<.10 || nearTrees->Adults<2)
                {++Stats.Light;continue;}
            const auto patch=Ecoregions::Sample(w,x,y,*s,floor->Shade);
            if (!patch) return false;
            if (patch->Salt>.30 || patch->Flood>.74 || patch->TemperatureC<2.)
                {++Stats.Terrain;continue;}
            // Fir in sheltered duff, birch in the brighter disturbed rim.
            // The shared nurse contributes provenance, never an asset key.
            const double fir=(.22+.49*patch->Conifer+.26*(anchor.Form!=311)+.33*floor->Duff)*
                             (.46+.54*patch->Shelter)*(.51+.49*floor->Shade);
            const double birch=(.17+.58*patch->Pioneer+.29*(anchor.Form==311)+.31*floor->Breakage)*
                               (.32+.68*floor->Sun)*(.54+.46*s->Moisture);
            const auto* art=Arbor::Compact::Find(Draw(station^153)*(fir+birch)<fir ? 113u : 314u);
            if (!art || !art->Decorative || art->StemClass!=1 || art->StemRadiusM>.028 ||
                art->RadiusM!=.60 || art->RootM!=.34 || art->MinScale!=.90 || art->MaxScale!=1.06 ||
                art->DepthM>.23 || art->HeightM>2.15 || art->BranchM<.46) return false;
            const double size=Plan::Snap(.90+.16*Draw(station^417));
            const double root=size*art->RootM,crown=size*art->RadiusM,edge=crown+Plan::Gap;
            const double grade=Belt::Grade(w,x,y,crown);
            if (!(grade<=art->MaxGrade && grade*art->RootM<=art->ReliefM &&
                  grade*art->RadiusM+.02<=art->BranchM)) {++Stats.Grade;continue;}
            if (!Shoots.Free(x,y,edge)) {++Stats.Veto;continue;}
            const auto ok=post.ClearLow(x,y,edge,[&](const Stem& held)->std::optional<bool>{
                const auto* bands=Leaders.Lookup(held);
                if (!bands) return false; // keep the entire ordinary sapling disc
                const double dist=std::hypot(held.X-x,held.Y-y);
                const double lo=s->ElevationM-art->DepthM*size-.02,hi=s->ElevationM+art->HeightM*size+.02;
                for (const auto& band:bands->Bands)
                    if (held.Z+band.HighM*held.Scale>=lo && held.Z+band.LowM*held.Scale<=hi &&
                        dist<=edge+band.RadiusM*held.Scale) return false;
                return true;
            });
            if (!ok) return false;
            if (!*ok) {++Stats.Veto;continue;}
            // Seed, domain, original 17-bit parent cell + six A35 station
            // bits, then five immutable companion bits. Never a row index.
            const auto id=(anchor.Id&0xffffffff00000000ull)|0xd0000000ull|((anchor.Id&0x7fffffull)<<5)|k;
            const Row q{{id,art->Code,x,y,s->ElevationM,size,360.*Draw(station^813)},anchor.Id,root,crown};
            const auto decision=contact(q,edge);
            if (decision==Right::Closed) {++Stats.Other;continue;}
            if (decision!=Right::Open) return false;
            options[count++]=q;
        }
        Commit(std::span<const Row>(options.data(),count));
        return true;
    }

public:
    explicit CompactGrowth(const CanopyLayer& leaders):Leaders(leaders){}
    CompactGrowth(const CompactGrowth&)=delete;
    CompactGrowth& operator=(const CompactGrowth&)=delete;

    bool Begin(const Rights& post,std::uint64_t anchorToken,bool matchingFreshPrefix)
    {
        const auto source=Leaders.Resolve(anchorToken);
        if (Shoots.Failed || Shoots.Source || !source || !matchingFreshPrefix || Leaders.Retained ||
            &Leaders.Land!=&post.Land || &Leaders.Trees!=&post.Trees || !post.Current() ||
            anchorToken==post.Token || source->size()>MaxAnchors) return Shoots.Stop();
        AnchorToken=anchorToken;
        Anchors=*source;
        Shoots.Source=&post.FloorPlan;
        Shoots.Token=post.Token;
        Shoots.Allocate((MaxGroup*Anchors.size()+1)/2);
        return true;
    }
    bool Current(const Rights& post) const
    {
        return !Shoots.Failed && Shoots.Source==&post.FloorPlan && Shoots.Token==post.Token &&
               &Leaders.Trees==&post.Trees && &Leaders.Land==&post.Land &&
               post.Current() && Leaders.Ready() && Leaders.Current(AnchorToken);
    }
    bool Ready() const {return Shoots.Source && !Shoots.Failed && Shoots.Cursor==Anchors.size();}

    // One quantum is at most 32 candidates on one established parent.
    // Contact checks the owner's additional exclusions, including the
    // entire fitted water, rock, wildlife, player and route masks.
    template<class Contact>
    bool Step(const Rights& post,const Contact& contact,unsigned budget)
    {
        if (!budget || !Current(post)) return Shoots.Stop();
        for (;budget && Shoots.Cursor<Anchors.size();--budget,++Shoots.Cursor)
        {
            const auto& q=Anchors[Shoots.Cursor];
            if ((Shoots.Cursor && q.Plant.Id<=Anchors[Shoots.Cursor-1].Plant.Id) ||
                !Family(post,q.Plant,contact)) return Shoots.Stop();
        }
        return true;
    }
    std::optional<std::span<const Row>> Resolve(const Rights& post) const
    {
        if (!Ready() || !Current(post)) return {};
        return std::span<const Row>(Shoots.Rows);
    }
    const Counts& Report() const {return Stats;}
    std::size_t Bytes() const {return sizeof(*this)-sizeof(Shoots)+Shoots.Bytes();}
};
}
