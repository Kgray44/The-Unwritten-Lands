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
    FWalk(bool banks,bool meadow):Plan(banks,meadow),Banks(banks),Meadow(meadow) {}
    FRegion RegionKey{};
    WalkPlan Plan;
    bool Banks,Meadow;
    int ChannelChecks=0,DryRims=0,EdgeRims=0;
    Observation Stats;
    Outcome MeadowCheck=Outcome::Inactive;
    double ThinMs=0.,ThinPeakMs=0.;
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
        state=MakeUnique<FWalk>(scene.ValleyReview &&
            FParse::Param(FCommandLine::Get(),TEXT("FordBanks")),
            scene.ValleyReview && FParse::Param(FCommandLine::Get(),TEXT("MeadowDrifts")));
        state->RegionKey=Region(*scene.Owner.Get());
    }
    FWalk& w=*state;
    const FWalkSnapshot<Stand> snapshot{scene,w.RegionKey};
    const auto r=WalkTile(scene.Field,0);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (!w.Steps && scene.ValleyReview && w.Meadow &&
        FParse::Param(FCommandLine::Get(),TEXT("DuneEdge"))) w.Plan.EnableEdge(ValleyHalo);
#endif
    ++w.Steps;
    Key digest=14695981039346656037ull;
    const auto verify=[&](const Plant& p){
        if (const auto error=CheckStockPlant(scene,5,r,w.RegionKey,p,w.Stats))
        {
            if (!w.Plan.InEdge() && w.Plan.State()==WalkStage::CheckDrifts) w.MeadowCheck=*error;
            w.Stats.State=*error;
            return false;
        }
        if (!w.Plan.InEdge() && p.X>=0.) return true;
        const auto contact=[&](double x,double y,bool channel){
            const auto site=Sample(*scene.Owner.Get(),FVector2D(x,y));
            if (!site.IsSet() || !(site->RegionKey==w.RegionKey) ||
                !(FMath::Abs(site->LocalM.Z-scene.Ground(x,y))<=.002)) return false;
            const auto& q=site->Water;
            if (q.World!=w.RegionKey.World || !FMath::IsFinite(q.BedM) ||
                !(q.Wetness>=0. && q.Wetness<=1. && q.Rain>=0. && q.Rain<=1.)) return false;
            if (channel)
            {
                if (q.Body!=Confluence::EBody::Channel || !(q.DepthM>0.) ||
                    !q.Reach.IsSet() || *q.Reach<0 || !q.SurfaceM.IsSet() ||
                    !q.DischargeM3s.IsSet() || !FMath::IsFinite(*q.DischargeM3s) || !(*q.DischargeM3s>0.) ||
                    !(FMath::Abs(*q.SurfaceM-q.BedM-q.DepthM)<.0001)) return false;
                ++w.ChannelChecks;
            }
            else
            {
                if (q.Body!=Confluence::EBody::Dry || q.DepthM!=0. || q.DischargeM3s.IsSet()) return false;
                if (w.Plan.InEdge())
                {
                    if (!EdgeSoil(site->Substrate,site->LocalM.Z)) return false;
                    ++w.EdgeRims;
                }
                else ++w.DryRims;
            }
            return true;
        };
        if (w.Plan.InEdge())
        {
            if (contact(p.X,p.Y,false))
            {
                --w.EdgeRims; // Report the rim separately from the centre.
                if (Rim(p,[&](double x,double y){return contact(x,y,false);})) return true;
            }
        }
        else if (w.Banks && CheckBankContacts(scene,p,contact)) return true;
        w.Stats.State=Outcome::Contact;
        return false;
    };
    // Time check between quanta. A single triangle query or allocation
    // cannot be preempted. A 1 ms target is not a frame-time guarantee.
    for (int i=0;i<8;++i)
    {
        if (w.Plan.State()==WalkStage::Ready)
        {
#if UE_BUILD_DEVELOPMENT
            // Opt-in diagnostic only. Do not score frame or append costs
            // with synchronous trace logging enabled.
            const bool proof=FParse::Param(FCommandLine::Get(),TEXT("GroveProof"));
#endif
            const double appendStart=FPlatformTime::Seconds();
            if (w.Plan.OfferAll(scene,snapshot,[&](const Plant& p){
                scene.Plants[5+int(p.Kind)].Add(Pose(p));
                digest=(digest^p.Id)*1099511628211ull;
                w.Full=PlacementDigest(w.Full,p);
#if UE_BUILD_DEVELOPMENT
                if (proof)
                {
                    const auto bits=[](double v){return std::bit_cast<uint64>(v);};
                    UE_LOG(LogTemp,Display,TEXT("VERDANT_ROOT %016llx %d %016llx %016llx %016llx %016llx %016llx %016llx %016llx %016llx %016llx %016llx %016llx"),
                        uint64(p.Id),int(p.Kind),bits(p.X),bits(p.Y),bits(p.Z),bits(p.East),bits(p.North),bits(p.YawDegrees),
                        bits(p.Scale),bits(p.Height),bits(p.Pad),bits(p.Space),bits(p.Suitability));
                }
#endif
            }))
            {
                w.Stats.Offered=w.Plan.Count();
                w.Stats.State=Outcome::Offered;
            }
            w.AppendMs=1000.*(FPlatformTime::Seconds()-appendStart);
            break;
        }
        const bool thinning=!w.Plan.InEdge() && w.Plan.State()==WalkStage::Thin;
        const double thinStart=thinning ? FPlatformTime::Seconds() : 0.;
        const auto stage=w.Plan.Advance(scene,snapshot,verify);
        if (thinning)
        {
            const double elapsed=1000.*(FPlatformTime::Seconds()-thinStart);
            w.ThinMs+=elapsed;
            w.ThinPeakMs=FMath::Max(w.ThinPeakMs,elapsed);
        }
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
    if (w.Meadow)
    {
        UE_LOG(LogTemp,Display,TEXT("VERDANT_MEADOW withheld=%d offered=%d reason=%d check=%d thin_ms=%.4f thin_peak_ms=%.4f"),
            int(w.Plan.WithheldDrifts()),w.Plan.MeadowCount(),int(w.Plan.DriftFailure()),
            int(w.MeadowCheck),w.ThinMs,w.ThinPeakMs);
    }
    if (w.Plan.EdgeRequested())
    {
        const auto& halo=w.Plan.EdgeMask();
        UE_LOG(LogTemp,Display,TEXT("VERDANT_EDGE withheld=%d offered=%d reason=%d dry_rim=%d halo=%d/%016llx"),
            int(!w.Plan.InEdge() || w.Plan.EdgeFailure()!=DriftStop::None || w.Plan.State()!=WalkStage::Offered),
            w.Plan.EdgeCount(),int(w.Plan.EdgeFailure()),w.EdgeRims,halo.Count,uint64(halo.Sum));
    }
    if (w.Banks)
    {
        UE_LOG(LogTemp,Display,TEXT("VERDANT_BANKS withheld=%d offered=%d channel=%d dry_rim=%d"),
            int(w.Plan.Withheld()),w.Plan.State()==WalkStage::Offered ? w.Plan.BankCount() : 0,
            w.ChannelChecks,w.DryRims);
    }
    state.Reset();
    return false;
}
}
