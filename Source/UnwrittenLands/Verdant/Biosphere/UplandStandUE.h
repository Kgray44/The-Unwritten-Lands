#pragma once
#include "UplandWork.h"
#include "PilotUE.h"
#include "../../Landscape/ReefSites.h"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
namespace Verdant::Biosphere::Regional
{
// Optional continuation of the same ready FPilot at the end of StrandPass.
// The existing owner alone registers proxies and appends accepted herbs.
// On any failure use the intact opening and retire this continuation.
class FUplandStand
{
    UplandWork Work;
    Observation HerbCheck;
    bool Failed=false;
    int Visits=0,Quanta=0;
    double Total=0.,Peak=0.;

    template<class Stand>
    const PilotBatch* Borrow(const Stand& s,const FPilot& base,bool cleared,const UplandPermit& live) const
    {
        if (Failed || !IsInGameThread() || !live.Valid() || s.Cursor!=Mosaic::ReefSearch::Rays ||
            s.ReviewReefs || s.UsePlants || s.UseWalk || s.RockItem || !s.Owner.IsValid() ||
            s.Owner->IsVerdantCove() || !cleared) return nullptr;
        const TCHAR* line=FCommandLine::Get();
        if (!FParse::Param(line,TEXT("UplandStand")) || !FParse::Param(line,TEXT("ValleyPilot")) ||
            !FParse::Param(line,TEXT("ValleyForest"))) return nullptr;
        const auto* opening=base.Resolve(s,cleared);
        return opening && opening->Input==live.Input ? opening : nullptr;
    }
public:
    template<class Stand>
    const RegionalBatch* Resolve(const Stand& s,const FPilot& base,bool cleared,const UplandPermit& live) const
    {
        return Work.Resolve(live,Borrow(s,base,cleared,live),s);
    }

    template<class Stand>
    Phase Advance(const Stand& s,const FPilot& base,bool cleared,const UplandPermit& live,double stepStart)
    {
        const auto* opening=Borrow(s,base,cleared,live);
        const auto* world=opening ? s.Owner->ReadyValley() : nullptr;
        if (!world)
        {
            if (!Failed) UE_LOG(LogTemp,Warning,TEXT("VERDANT_UPLAND missing opening or stale grant"));
            Failed=true;
            return Phase::Fallback;
        }
        if (Work.State()==Phase::Ready || Work.State()==Phase::Fallback) return Work.State();
        const auto& island=*s.Owner.Get();
        const auto region=Region(island);
        const FValleyOwner<UplandPermit> owner{island,region,live};
        const auto validate=[&](const Ticket& t,const auto& p){
            const auto status=owner.CheckLive(t,p);
            if (status!=Admission::Ready) return status;
            if constexpr (std::is_same_v<std::remove_cvref_t<decltype(p)>,Tree>)
            {
                const auto* row=LibraryTree::MeshFor(p.Form);
                return row && row->Revision ? Admission::Ready : Admission::Profile;
            }
            else
            {
                if (const auto error=CheckStockPlant(s,5,t.Tile,region,p,HerbCheck))
                {
                    HerbCheck.State=*error;
                    return Admission::Profile;
                }
                return Admission::Ready;
            }
        };
        const double start=FPlatformTime::Seconds();
        ++Visits;
        for (int i=0;i<64 && FPlatformTime::Seconds()-stepStart<.00085;++i)
        {
            ++Quanta;
            const auto phase=Work.Advance(live,opening,*world,s,validate);
            if (phase==Phase::Fallback || phase==Phase::Ready) break;
        }
        const double ms=(FPlatformTime::Seconds()-start)*1000.;
        Total+=ms;
        Peak=FMath::Max(Peak,ms);
        if (Work.State()==Phase::Ready || Work.State()==Phase::Fallback)
        {
            const auto* batch=Resolve(s,base,cleared,live);
            UE_LOG(LogTemp,Display,TEXT("VERDANT_UPLAND ready=%d hold=%d contact=%d asset=%d retained=%d tiles=%d trees=%d physical=%d herbs=%d groups=%d visits=%d quanta=%d ms=%.4f peak=%.4f bytes=%llu"),
                int(batch!=nullptr),int(Work.Failure()),int(Work.ContactFailure()),int(HerbCheck.State),
                Work.Indexed(),Work.CompletedTiles(),batch ? int(batch->Trees().size()) : 0,
                batch ? batch->Physical : 0,batch ? int(batch->Plants().size()) : 0,
                batch ? int(batch->Groups().size()) : 0,Visits,Quanta,Total,Peak,
                uint64(sizeof(*this)-sizeof(Work)+Work.Bytes()));
            if (!batch) {Failed=true;return Phase::Fallback;}
            const PilotProof proof(*batch);
            UE_LOG(LogTemp,Display,TEXT("VERDANT_UPLAND_PROOF ids=%016llx trunks=%016llx full=%016llx"),
                uint64(proof.Ids),uint64(proof.Trunks),uint64(proof.Full));
        }
        return Work.State();
    }
};
}
#endif
