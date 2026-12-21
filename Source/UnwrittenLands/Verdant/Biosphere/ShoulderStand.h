#pragma once
#include "SugarStand.h"

// A111 review. Join the two hillside maple groups once, even in the
// Shoulder-only arm where the 955 Vault instances remain the control.
// Scratch ordinals are valid only after the entire join succeeds.
namespace Verdant::Biosphere::Woodland::ShoulderStand
{
inline constexpr unsigned Group=11203, Count=305;
inline constexpr std::uint32_t Pose=0x9c48ed98u;
inline constexpr std::uint64_t Members=0x99129e33b395d688ull;
inline constexpr unsigned Vertices[]={26992,8525,3585,538};
inline constexpr unsigned Triangles[]={25959,6525,2277,464};
inline constexpr float Screen[]={1.f,.42f,.145f,.055f};

template<class Match,class Stage>
bool Bind(const World& w,const Canopy& parents,const BeltMix& plan,unsigned version,
          std::uint64_t display,unsigned total,unsigned bodies,const Match& match,const Stage& stage)
{
    const auto rows=plan.Rows();
    unsigned body=0,n=0;
    std::uint64_t stamp=14695981039346656037ull;
    const auto check=[&](unsigned i,std::uint64_t id,unsigned group)
    {
        if (i>=rows.size() || !match(i,id,group)) return false;
        const auto& row=rows[i];
        const auto* form=TreeArt::Find(row.Tree.Form);
        if (!form || (group==Group)!=(row.Slope && row.Tree.Form==203)) return false;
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
    // SugarStand checks the original 7a44 roster, complete pose join, all
    // six spruce slots, physical count and its own 11202 ordinal receipt.
    return SugarStand::Bind(w,parents,plan,version,display,total,bodies,check,stage) &&
        n==Count && body==bodies && stamp==Members;
}
}
