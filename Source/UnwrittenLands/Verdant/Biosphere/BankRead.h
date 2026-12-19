#pragma once
#include "FreshBank.h"

namespace Verdant::Biosphere::Woodland::FreshBank
{
// Read only. Course and its Width[] are local to BuildCreek at 3e0b5808.
// Use Mouth (last *original* index), never the length of a tidal tail.
// The owner binds the token to world GUID, producer, digest, carved nodes,
// ground edits, permissions and all occupied envelopes for this one job.

// Pairs CreekNodes[Key].W and .X with Banks[Offset+Id].X and .Y from
// that SAME node. Preserve the float subtraction performed by BedAt.
// Node{} denotes a known excluded cell. nullopt denotes an incomplete
// survey and prevents release of an order-dependent partial population.
inline std::optional<Node> Packed(float surfaceCm,float depthCm,double gravel,double wet,bool mouth)
{
    if (mouth || surfaceCm<=69.f) return Node{};
    const double rainCm=3.*std::round(std::clamp(depthCm/11.f,0.f,1.f)*255.f)/255.;
    Node n{.01*(surfaceCm-depthCm),.01*depthCm,.01*(depthCm+rainCm),gravel,wet};
    if (!n.Valid()) return {};
    return n;
}

class Reader
{
    std::vector<Station> Stations;
    std::vector<Proposal> Offers;
    std::vector<unsigned> Winners;
    std::uint64_t Token{},Snapshot{};
    unsigned Producer{},Digest{},Seed{};
    std::size_t Cursor{},Checked{};
    bool Failed=false,Bound=false;
    bool Stop(){Failed=true;return false;}
    bool Current(const World& w,const Canopy& c,std::uint64_t token) const
    {
        return !Failed && Token && token==Token && Producer==w.Producer && Digest==w.Digest &&
            Seed==w.Field.Seed && c.Current(w) && (!Bound || Snapshot==c.Snapshot());
    }
public:
    bool Capture(const World& w,std::uint64_t token,const Coast::Rill& course,int mouth)
    {
        if (Token || Failed || !token || !w.Valid() || !w.Producer || w.Field.Radius!=512. ||
            w.Field.Relief!=84. || course.Pitch!=Pitch || course.Divisions!=16 || mouth<1 ||
            mouth>=course.Count || course.Count>Coast::BendCapacity || course.Path[0].Along!=0.) return Stop();
        for (int i=0;i<=mouth;++i)
        {
            const auto& p=course.Path[i];
            if (!(std::abs(p.X)<512. && std::abs(p.Y)<512. && course.Width[i]>0. &&
                course.Width[i]<=Coast::Rill::MaxWidth && p.Along>=0. && p.Along<=1024. &&
                (!i || p.Along>course.Path[i-1].Along))) return Stop();
        }
        int cursor=0;
        for (unsigned k=2;2.*k<course.Path[mouth].Along-4.;++k)
        {
            const auto p=Coast::Bends::Sample(course.Path.data(),mouth+1,cursor,2.*k);
            const auto& a=course.Path[cursor];
            const auto& b=course.Path[cursor+1];
            const double t=(p.Along-a.Along)/(b.Along-a.Along);
            const double d=std::hypot(b.X-a.X,b.Y-a.Y);
            if (!(d>0. && t>=0. && t<=1.)) return Stop();
            Stations.push_back({k,p.X,p.Y,(b.X-a.X)/d,(b.Y-a.Y)/d,
                Coast::Mix(course.Width[cursor],course.Width[cursor+1],t)});
        }
        Token=token;
        Producer=w.Producer;
        Digest=w.Digest;
        Seed=w.Field.Seed;
        Offers.reserve(Stations.size()*6);
        Winners.reserve(Stations.size()*6);
        return true;
    }

    // One unit reads a station (at most six proposals) or checks a
    // proposal against this complete, bounded reach. Keep the same view
    // of signed coverage until the final receipt. No per-tile truncation.
    template<class Read,class Clear>
    bool Step(const World& w,const Canopy& c,std::uint64_t token,unsigned units,
              const Read& read,const Clear& clear)
    {
        if (!units || !Current(w,c,token)) return Stop();
        Bound=true;
        Snapshot=c.Snapshot();
        const auto node=[&](int i,int j)->std::optional<Node>{
            const std::optional<Node> n=read(i,j);
            if (!n) Stop();
            return n;
        };
        const auto open=[&](double x,double y,double r)->std::optional<bool>{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (w.TrialFloor && !w.TrialFloor->Preserved(x,y,r)) return false;
#endif
            const std::optional<bool> free=clear(x,y,r);
            if (!free) Stop();
            return free;
        };
        while (units && Cursor<Stations.size())
        {
            const auto group=Propose(c,w,Stations[Cursor++],node,open);
            if (Failed) return false;
            if (group) Offers.insert(Offers.end(),group->Rows.begin(),group->Rows.begin()+group->Count);
            --units;
        }
        while (units && Checked<Offers.size())
        {
            const auto& a=Offers[Checked].Plant;
            if (std::none_of(Offers.begin(),Offers.end(),[&](const auto& b){return Loses(a,b.Plant);}))
                Winners.push_back(unsigned(Checked));
            ++Checked;
            --units;
        }
        return true;
    }
    bool Ready() const {return Bound && !Failed && Cursor==Stations.size() && Checked==Offers.size();}
    std::optional<std::size_t> Count(const World& w,const Canopy& c,std::uint64_t token) const
    {
        if (!Ready() || !Current(w,c,token)) return {};
        return Winners.size();
    }
    // Return a copy. Test final water witnesses and edit vetoes in the
    // owner after competition, without rerolling a losing neighbour.
    std::optional<Proposal> Get(const World& w,const Canopy& c,std::uint64_t token,std::size_t k) const
    {
        if (!Count(w,c,token) || k>=Winners.size()) return {};
        return Offers[Winners[k]];
    }
    // A later woody margin may borrow only the same completed transect.
    // Keep the owner and token frozen throughout the read.
    std::optional<std::span<const Station>> Transect(const World& w,const Canopy& c,std::uint64_t token) const
    {
        if (!Count(w,c,token)) return {};
        return std::span<const Station>(Stations);
    }
    std::size_t Bytes() const
    {
        return sizeof(*this)+Stations.capacity()*sizeof(Station)+Offers.capacity()*sizeof(Proposal)+
            Winners.capacity()*sizeof(unsigned);
    }
};
}
