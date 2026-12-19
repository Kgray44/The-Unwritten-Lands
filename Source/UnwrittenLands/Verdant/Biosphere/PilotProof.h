#pragma once
#include "Pilot.h"
#include "Walk.h"

namespace Verdant::Biosphere::Regional
{
// Diagnostic only. Compare within a fixed terrain, producer, library,
// stock snapshot and rules. No struct padding, engine transforms or time.
// Family/ID and kind/ID are already sorted by Pilot before Resolve.
struct PilotProof
{
    Key Ids=14695981039346656037ull,Trunks=Ids,Full=Ids;
    explicit PilotProof(const PilotBatch& batch)
    {
        const auto add=[](Key& hash,Key word){hash=(hash^word)*1099511628211ull;};
        for (const auto& p:batch.Trees())
        {
            add(Ids,p.Id);
            add(Full,p.Id);
            add(Full,p.Form);
            for (double v:{p.X,p.Y,p.Z,p.Yaw,p.Scale,p.Root,p.Crown,p.Radius,p.Height})
                add(Full,std::bit_cast<Key>(v));
            if (p.Intent!=Collision::ExistingProxy) continue;
            add(Trunks,p.Id);
            for (double v:{p.X,p.Y,p.Z,p.Yaw,p.Scale,p.Radius,p.Height})
                add(Trunks,std::bit_cast<Key>(v));
        }
        for (const auto& p:batch.Plants())
        {
            add(Ids,p.Id);
            Full=PlacementDigest(Full,p);
        }
    }
};
}
