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
            if (!m || lane(*m)!=true) return {};
            const auto index=ParentIndex(trees,m->TreeId);
            if (!index) return {};
            const auto arch=Entrance(w,trees,*index,*m,ground,Undercut);
            if (!arch || !arch->Bed.Sweep(append)) return {};
            for (const auto& s:arch->Spoil)
                if (!append(s.Centre.X,s.Centre.Y,s.RadiusM,s.Centre.Z-.10,s.Centre.Z+.10)) return {};
            form=arch->Code;
            batch.Arches.push_back(*arch);
        }
        else
        {
            const Address key{site.Id,batch.Frame.Snapshot,w.Producer,Revision};
            const auto log=Revisit(w,trees,token,key,ground,append);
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
    if (!ER::Accept(plan,token,w,trees,batch.Frame,parts,request.OrdinaryWhipAndSwitch,external)) return {};
    return batch;
}
}
