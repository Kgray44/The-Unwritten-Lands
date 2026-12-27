#pragma once
#include "SpringPage.h"

namespace Keepsake
{
// Read the exact post-gather member, the permitted source retirement and the
// observer's first visit in one host snapshot. Do not register landscape props.
struct Gathering
{
    Id World{}, Observer{}, Natural{}, Material{}, Variation{};
    QM::ItemRef Member{};
    FirstVisit Visit{};
    bool IsFlower{}, Retired{}, Permitted{}, FirstEncounter{};
};

inline bool RememberFlower(const Gathering& G, const Binding& Book, const Custody& View, Memory& Out)
{
    if (!G.IsFlower || !G.Retired || !G.Permitted || !G.FirstEncounter ||
        G.World != Book.World || G.Observer != Book.Owner) return false;
    const Flower Origin{Book,G.Member,G.Natural,G.Material,G.Variation,G.Visit};
    Memory Candidate{Origin};
    Candidate.Tick = G.Visit.Tick;
    Candidate.Current = G.Member;
    if (!Locate(Candidate,Origin,View).Event) return false;
    Out = Candidate;
    return true;
}
}
