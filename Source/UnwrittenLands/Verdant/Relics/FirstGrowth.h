#pragma once
#include "Revisit.h"
#include "../Biosphere/EventRights.h"
#include "../../Wildlife/WildWarren.h"

namespace Verdant::Relics::FirstGrowth
{
namespace ER=Woods::EventRights;
using Wilds::Warren::Mouth;

// Only addresses from the original coupled preview, never saved poses.
// A mouth receipt additionally binds the exact height and axis omitted
// from Wilds' stable ID. A changed survey needs a new reviewed recipe.
namespace Detail
{
struct Site
{
    std::uint64_t Id,Survey=0;
};
struct Recipe
{
    ER::Envelope Frame;
    std::span<const Site> Sites;
    std::uint64_t Prefix;
};
inline constexpr Site Wildwood[]={
    {10167019767438754ull,0x6352a2661dbf3cf0ull},
    {4775490795692595488ull,0x8f30c386cef4aaa6ull},
    {10174350292858682885ull,0x8ed9fdfcbbead05full},
    {9537249463935028319ull},{9537249463937199296ull},{9537249463940356182ull},
    {9537249463941338206ull},{9537249463941399647ull},{9537249463942456557ull}
};
inline constexpr Site Corrie[]={
    {11056045501475528848ull},{11056045501478813831ull},
    {11056045501481951327ull},{11056045501484047457ull}
};
inline constexpr Site Ridge[]={
    {4594939381946090542ull,0x566e2c3f9f7071edull},
    {16247572673260448576ull,0x4eea52dfc6746e2bull},
    {14826294886281707542ull},{14826294886286904504ull},{14826294886291149920ull}
};
// Survey133B (440bc3b2), two identical native input captures.
// Supersedes the portable EventV3 estimates. Never try both editions.
inline constexpr Recipe Recipes[]={
    {{3,204,0x54530107,0x845b1ddb,0x7a44f0a524e30890ull,9,477,0x935b84b7db428fe9ull},Wildwood,0x9840758fb45879d0ull},
    {{3,232,0x54530110,0x996ef6ce,0xe42f6a24afc9ca47ull,4,292,0xfba3cc9e3a8e10b2ull},Corrie,0xac90b91b5634d864ull},
    {{3,204,0x54530116,0xcdc194a5,0xe9206c1404374d35ull,5,230,0x27500f930539f60cull},Ridge,0x217c4cba6137bbe3ull}
};
static_assert(Revision==1 && Wilds::Warren::Reach==1.60);

inline const Mouth* Find(const World& w,Site site,std::span<const Mouth> offers)
{
    const Mouth* found=nullptr;
    for (const auto& m:offers)
    {
        if (m.Id!=site.Id) continue;
        if (found || Wilds::Warren::Offer(2,w.Digest,m.TreeId,m.Key,m.X,m.Y,m.Z,m.OutX,m.OutY).Id!=site.Id)
            return nullptr;
        ER::Receipt check;
        check.Word(m.Id);check.Word(m.TreeId);check.Word(m.Key);
        check.Scalar(m.X);check.Scalar(m.Y);check.Scalar(m.Z);check.Scalar(m.OutX);check.Scalar(m.OutY);
        if (check.Value!=site.Survey) return nullptr;
        found=&m;
    }
    if (found)
        for (const auto& m:offers)
            if (&m!=found && m.Key==found->Key) return nullptr;
    return found;
}
}

struct Request
{
    unsigned ForestVersion;
    std::uint64_t Token;
    bool MatchingA31,OrdinaryWhipAndSwitch;
    // Successful current host ReadWarrens only. No retained pointers.
    std::optional<std::span<const Mouth>> Survey;
};

struct Candidates
{
    ER::Envelope Frame;
    std::uint64_t Token;
    std::vector<Warren> Arches;
    std::vector<Event> Logs;
    std::vector<ER::Part> Parts;
};

namespace Detail
{
// Reconstruct the entire original projection before any selection. For a
// fresh trial a known obstruction marks its whole event. Surveying that
// geometry to verify its signature never reserves or admits the site.
template<class Prior,class Ground,class Lane,class Observe>
std::optional<Candidates> Measure(const World& w,const Canopy& trees,const Woods::CanopyLayer& plan,
                                  Request request,const Prior& prior,const Ground& ground,
                                  const Lane& lane,const Observe& observe)
{
    const auto token=request.Token;
    if (!request.MatchingA31 || !request.OrdinaryWhipAndSwitch || !request.Survey ||
        !plan.BeforeGrowth(token,w,trees)) return {};
    const Detail::Recipe* recipe=nullptr;
    for (const auto& r:Detail::Recipes)
        if (r.Frame.Version==request.ForestVersion && r.Frame.Seed==w.Field.Seed &&
            r.Frame.Producer==w.Producer && r.Frame.Digest==w.Digest && r.Frame.Snapshot==trees.Snapshot())
            recipe=&r;
    if (!recipe || prior.size()>Woods::Regeneration::MaxPrior) return {};
    ER::Receipt prefix;
    // Match Core WOODLAND_PRIOR exactly, in Keep order with capped radii.
    prefix.Word(prior.size());
    for (const auto& p:prior) prefix.Disc(p.X,p.Y,p.R);
    if (prefix.Value!=recipe->Prefix) return {};

    Candidates batch{recipe->Frame,token,{},{},{}};
    auto& parts=batch.Parts;
    parts.reserve(batch.Frame.Parts);
    for (const auto site:recipe->Sites)
    {
        const auto surface=[&](double x,double y,double r){return observe(site.Id,ground(x,y,r));};
        const auto first=parts.size();
        const auto append=[&](double x,double y,double radius,double low,double high){
            if (parts.size()>=batch.Frame.Parts) return false;
            parts.push_back({site.Id,0,0,unsigned(parts.size()-first),x,y,radius,low,high});
            return true;
        };
        unsigned form;
        if (site.Survey)
        {
            const auto* m=Detail::Find(w,site,*request.Survey);
            if (!m || !observe(site.Id,lane(*m))) return {};
            const auto index=ParentIndex(trees,m->TreeId);
            if (!index) return {};
            const auto arch=Entrance(w,trees,*index,*m,surface,Undercut);
            if (!arch || !arch->Bed.Sweep(append)) return {};
            for (const auto& s:arch->Spoil)
                if (!append(s.Centre.X,s.Centre.Y,s.RadiusM,s.Centre.Z-.10,s.Centre.Z+.10)) return {};
            form=arch->Code;
            batch.Arches.push_back(*arch);
        }
        else
        {
            const Address key{site.Id,batch.Frame.Snapshot,w.Producer,Revision};
            const auto log=Revisit(w,trees,token,key,surface,append);
            if (!log) return {};
            form=log->Code;
            batch.Logs.push_back(*log);
        }
        for (auto i=first;i<parts.size();++i)
        {
            parts[i].Form=form;
            parts[i].Count=unsigned(parts.size()-first);
        }
    }
    return batch;
}

inline std::uint64_t Stamp(const Candidates& batch)
{
    ER::Receipt stamp;
    const auto& f=batch.Frame;
    stamp.Word(f.Version);stamp.Word(f.Seed);stamp.Word(f.Producer);stamp.Word(f.Digest);
    stamp.Word(f.Snapshot);stamp.Word(f.Groups);stamp.Word(f.Parts);
    for (const auto& p:batch.Parts) stamp.Append(p);
    return stamp.Value;
}
}

// Synchronous queries on one immutable ticket. Ground includes dry,
// stone, root and proxy holds. Lane verifies the full live 3 m refuge.
// Authorized checks every swept prism against all remaining external
// rights. None may publish a partial reservation or alter a parent.
// Supply the same ordered X,Y,R discs fed to the unstarted prior,
// including hidden grants. No copy of the inventory is retained.
template<class Prior,class Ground,class Lane,class Authorized>
std::optional<Candidates> Resolve(const World& w,const Canopy& trees,const Woods::CanopyLayer& plan,
                                  Request request,const Prior& prior,const Ground& ground,const Lane& lane,
                                  const Authorized& external)
{
    const auto required=[](std::uint64_t,std::optional<bool> value){return value.value_or(false);};
    auto batch=Detail::Measure(w,trees,plan,request,prior,ground,lane,required);
    if (!batch || !ER::Accept(plan,request.Token,w,trees,batch->Frame,batch->Parts,
                              request.OrdinaryWhipAndSwitch,external)) return {};
    return batch;
}

// Explicit fresh pre-growth trial only. A known veto can remove one
// entire event. Unknown evidence, changed identity, a different original
// projection or an expired ticket still invalidates the entire batch.
// Never use a subset to rewrite an existing population or on reentry.
template<class Prior,class Ground,class Lane,class Authorized>
std::optional<Candidates> ResolveFresh(const World& w,const Canopy& trees,const Woods::CanopyLayer& plan,
                                  Request request,const Prior& prior,const Ground& ground,const Lane& lane,
                                  const Authorized& external)
{
    std::vector<std::uint64_t> denied;
    const auto blocked=[&](std::uint64_t id){
        return std::find(denied.begin(),denied.end(),id)!=denied.end();
    };
    const auto observe=[&](std::uint64_t id,std::optional<bool> value){
        if (!value) return false;
        if (!*value && !blocked(id)) denied.push_back(id);
        return true;
    };
    const auto source=Detail::Measure(w,trees,plan,request,prior,ground,lane,observe);
    const auto token=request.Token;
    if (!source || !plan.BeforeGrowth(token,w,trees) || source->Frame.Version!=3 ||
        source->Parts.size()!=source->Frame.Parts || Detail::Stamp(*source)!=source->Frame.Expected)
        return {};

    // Evaluate each external volume once. Keep the exact successful rows
    // for EventRights, including every approach and spoil disc.
    Candidates kept{source->Frame,token,{},{},{}};
    std::vector<std::size_t> approved;
    approved.reserve(source->Parts.size());
    for (std::size_t i=0;i<source->Parts.size();)
    {
        const auto& first=source->Parts[i];
        if (!first.Count || first.Count>source->Parts.size()-i) return {};
        const auto end=i+first.Count;
        if (!blocked(first.Event))
        {
            for (auto k=i;k<end;++k)
            {
                const auto& p=source->Parts[k];
                if (!observe(p.Event,external(p)) ||
                    !observe(p.Event,plan.ClearEvent(token,p.X,p.Y,p.RadiusM,p.LowM,p.HighM,
                                                     request.OrdinaryWhipAndSwitch))) return {};
            }
            if (!blocked(first.Event))
                for (auto k=i;k<end;++k) approved.push_back(k);
        }
        i=end;
    }
    if (approved.empty()) return {};
    for (const auto& a:source->Arches) if (!blocked(a.Id)) kept.Arches.push_back(a);
    for (const auto& e:source->Logs) if (!blocked(e.Id)) kept.Logs.push_back(e);
    kept.Parts.reserve(approved.size());
    for (auto k:approved) kept.Parts.push_back(source->Parts[k]);
    kept.Frame.Groups=unsigned(kept.Arches.size()+kept.Logs.size());
    kept.Frame.Parts=unsigned(kept.Parts.size());
    kept.Frame.Expected=Detail::Stamp(kept);
    std::size_t cursor=0;
    const auto authorized=[&](const ER::Part& p){
        if (cursor>=approved.size()) return false;
        const auto& q=source->Parts[approved[cursor++]];
        return p.Event==q.Event && p.Form==q.Form && p.Count==q.Count && p.Ordinal==q.Ordinal &&
               p.X==q.X && p.Y==q.Y && p.RadiusM==q.RadiusM && p.LowM==q.LowM && p.HighM==q.HighM;
    };
    if (!ER::Accept(plan,token,w,trees,kept.Frame,kept.Parts,request.OrdinaryWhipAndSwitch,authorized) ||
        cursor!=approved.size()) return {};
    return kept;
}
}
