#pragma once
#include "Walk.h"
#include "WindwardUE.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Verdant::Biosphere
{
inline bool WalkAllowed(bool valleyReview)
{
    return !valleyReview || FParse::Param(FCommandLine::Get(),TEXT("GroveWalk"));
}

// Ordinary opt-in decoration only. Hold this state on the existing stand
// while StrandPass is complete, before any DetailPass batch is submitted.
// No additional tick, HISM, mesh path, collision, save or canopy replacement.
struct FWalk
{
    FRegion RegionKey{};
    WalkPlan Plan;
    Observation Stats;
    int Steps=0;
    double PeakMs=0.,AppendMs=0.;
    Key Full=14695981039346656037ull;
};

template<class Stand>
struct FWalkSnapshot
{
    const Stand& Scene;
    const FRegion& Expected;
    bool Current() const
    {
        const auto* a=Scene.Owner.Get();
        return a && a->Ready && a->GetNetMode()==NM_Standalone && Expected.World.IsValid() &&
            Region(*a)==Expected && Scene.World==Expected.World && Scene.Digest==Expected.TerrainDigest &&
            Scene.Revision==Expected.AuthoredRevision && Expected.AuthoredRevision==1 &&
            Expected.Seed==1166 && Expected.TerrainDigest==0x84a44bd3u && Expected.RecipeVersion==7 &&
            Expected.RadiusM==512.f && Expected.ReliefM==84.f && a->TreeCover==.64f &&
            // L_Windward serializes this override. The 1.f class default
            // produces different ShortTurf masks on an otherwise identical island.
            a->GrassCover==2.35f && Scene.ClumpCover==1.f && !Scene.ReplaceCanopy && WalkAllowed(Scene.ValleyReview);
    }
    bool Covers(const Request& r) const
    {
        return Expected.Seed==int32(r.Field.Seed) && Expected.RecipeVersion==r.Recipe &&
            Expected.RadiusM==r.Field.Radius && Expected.ReliefM==r.Field.Relief;
    }
    // Only the original, cleared, non-interactive decoration layer. Core
    // supplies actual immutable disk masks and removals on any edited profile.
    std::optional<bool> Clear(double,double,double) const {return true;}
    std::optional<bool> Removed(Key) const {return false;}
};

// Return true only when the owner should revisit the same pass next step.
// The caller records whole-Step elapsed time even on an early return.
// A rejection leaves all original groups intact and continues to DetailPass.
template<class Stand>
bool ContinueWalk(Stand& scene,TUniquePtr<FWalk>& state,bool cleared,double stepStart)
{
    if (!IsInGameThread() || !WalkAllowed(scene.ValleyReview) || !scene.UsePlants || !cleared || !scene.Owner.IsValid())
    {
        state.Reset();
        return false;
    }
    const double start=FPlatformTime::Seconds();
    if (start-stepStart>=.001) return true;
    if (!state)
    {
        state=MakeUnique<FWalk>();
        state->RegionKey=Region(*scene.Owner.Get());
    }
    FWalk& w=*state;
    const FWalkSnapshot<Stand> snapshot{scene,w.RegionKey};
    const auto r=WalkTile(scene.Field,0);
    ++w.Steps;
    Key digest=14695981039346656037ull;
    const auto verify=[&](const Plant& p){
        if (const auto error=CheckStockPlant(scene,5,r,w.RegionKey,p,w.Stats))
        {
            w.Stats.State=*error;
            return false;
        }
        w.Full=PlacementDigest(w.Full,p);
        return true;
    };
    // Time check between quanta. A single triangle query or allocation
    // cannot be preempted. A 1 ms target is not a frame-time guarantee.
    for (int i=0;i<8;++i)
    {
        if (w.Plan.State()==WalkStage::Ready)
        {
            const double appendStart=FPlatformTime::Seconds();
            if (w.Plan.OfferAll(scene,snapshot,[&](const Plant& p){
                scene.Plants[5+int(p.Kind)].Add(Pose(p));
                digest=(digest^p.Id)*1099511628211ull;
            }))
            {
                w.Stats.Offered=w.Plan.Count();
                w.Stats.State=Outcome::Offered;
            }
            w.AppendMs=1000.*(FPlatformTime::Seconds()-appendStart);
            break;
        }
        const auto stage=w.Plan.Advance(scene,snapshot,verify);
        if (stage==WalkStage::Rejected || FPlatformTime::Seconds()-stepStart>=.001) break;
    }
    const double ms=1000.*(FPlatformTime::Seconds()-start);
    w.Stats.ElapsedMs+=ms;
    w.PeakMs=FMath::Max(ms,w.PeakMs);
    if (w.Plan.State()!=WalkStage::Rejected && w.Plan.State()!=WalkStage::Offered) return true;
    UE_LOG(LogTemp,Display,TEXT("VERDANT_WALK phase=%d state=%d retained=%d proposed=%d checked=%d offered=%d ids=%016llx full=%016llx append_ms=%.4f steps=%d work_ms=%.4f peak_ms=%.4f bytes=%llu rain=%.4f wet=%.4f"),
        int(w.Plan.State()),int(w.Stats.State),w.Plan.Indexed(),w.Plan.Count(),w.Plan.Checked(),
        w.Stats.Offered,uint64(digest),uint64(w.Full),w.AppendMs,w.Steps,w.Stats.ElapsedMs,w.PeakMs,uint64(w.Plan.Bytes()),
        w.Stats.MaxRain,w.Stats.MaxWetness);
    state.Reset();
    return false;
}
}
