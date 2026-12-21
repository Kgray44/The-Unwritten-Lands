#pragma once
#include "LivingCanopy.h"
#include <cstdint>

// Development Editor A107 only. One original display group in the frozen
// 204 v2 BeltMix. Never transfer ordinal or carrier by tree ID alone.
namespace Verdant::Biosphere::Woodland::SugarStand
{
inline constexpr unsigned Group=11202, Count=955;
inline constexpr std::uint32_t Pose=0xa419bd53u;
inline constexpr std::uint64_t Snapshot=0x7a44f0a524e30890ull, Members=0xc850a296287b78e0ull;

// Match checks the original submission order. Stage writes only scratch
// indices. On any failure the owner discards the entire scratch list.
template<class Match,class Stage>
bool Bind(const World& w,const Canopy& parents,const BeltMix& plan,unsigned version,
          std::uint64_t display,unsigned total,unsigned bodies,const Match& match,const Stage& stage)
{
    if (parents.Snapshot()!=Snapshot || bodies!=8594) return false;
    const auto key=LivingCanopy::Bind(w,parents,version,display);
    if (!key) return false;
    const auto rows=plan.Rows();
    unsigned body=0,n=0;
    std::uint64_t stamp=14695981039346656037ull;
    const auto join=[&](unsigned i,std::uint64_t id,unsigned group)
    {
        if (i>=rows.size() || !match(i,id,group)) return false;
        const auto& row=rows[i];
        const auto* form=TreeArt::Find(row.Tree.Form);
        if (!form || (group==Group)!=(row.Slope && row.Tree.Form==202)) return false;
        const bool physical=form->Intent==TreeArt::Collision::ExistingProxy;
        if (group==Group)
        {
            if (!physical || n>=Count || body>=bodies || !stage(row.Tree,i,body,n)) return false;
            const auto fold=[&](std::uint64_t x){stamp=(stamp^x)*1099511628211ull;};
            fold(id);fold(i);fold(body);fold(group);fold(n);
            ++n;
        }
        body+=physical;
        return body<=bodies;
    };
    // Reuse the complete roster join. No alternative is allowed on 101.
    return LivingCanopy::ForEach101(w,parents,*key,plan,total,join,
            [](const LivingCanopy::Entry&){return true;}) &&
        n==Count && body==bodies && stamp==Members && key->Current(w,parents);
}
}
