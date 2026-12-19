#pragma once
#include "PilotWork.h"
#include "../CoveSelection.h"
#include "PilotProof.h"
#include "RegionalUE.h"
#include "WindwardUE.h"
#include "../Arbor/ValleyStand.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Verdant::Biosphere::Regional
{
// Only a Core-cleared, unmodified solo Cove or a controlled comparison. No edited world,
// save or ordinary population may infer permission from a terrain digest.
// The caller owns the opt-in switch, epoch, proxy map and all commits.
class FPilot
{
    Pilot Work;
    Ticket Bound{};
    FRegion Expected{};
    bool Failed=false;
    Observation HerbCheck;
    int Visits=0,Quanta=0;
    double Total=0.,Peak=0.;

    struct FGrant
    {
        const Ticket& Base;
        bool Current(const Ticket& t) const
        {
            auto request=Base;
            request.Serial=t.Serial;
            request.Tile.X=t.Tile.X;
            request.Tile.Y=t.Tile.Y;
            return t==request && PilotTile(t.Tile) && t.Serial>=Base.Serial && t.Serial-Base.Serial<RouteTiles;
        }
        bool Covers(const Ticket& t,int halo) const
        {
            return Current(t) && halo==RequiredHalo && InsideContactWindow(t);
        }
        // This grant is constructed only inside the explicit unmodified
        // pilot. All retained masks are still evaluated in PilotMasks.
        std::optional<bool> Removed(Key) const {return false;}
        std::optional<bool> Clear(double,double,double) const {return true;}
    };
    template<class Stand>
    static bool OriginalArt(const Stand& scene)
    {
        return StockFootprints(scene,[&](int k,const char* name){
            const auto* mesh=scene.ArtFor(k);
            if (!mesh || mesh->IsCompiling()) return false;
            const FString label(ANSI_TO_TCHAR(name));
            return mesh->GetPathName()==FString::Printf(
                TEXT("/Game/UnwrittenLands/Landscape/SM_%s.SM_%s"),*label,*label);
        });
    }
    template<class Stand>
    const Terra::Valley::World* Borrow(const Stand& s,bool cleared) const
    {
        if (!IsInGameThread() || !cleared || Failed || s.Phase!=Stand::StrandPass ||
            s.ReplaceCanopy || s.Swapped || s.RockGroup!=s.Boulders.Num() || !s.Stock.IsValid() ||
            !s.Stock->IsRegistered() || !s.Stock->IsQueryCollisionEnabled() || !s.Stock->IsVisible() ||
            s.OriginalTrees<=0 || s.Stock->GetInstanceCount()!=s.OriginalTrees ||
            s.Roots.Num()!=s.OriginalTrees || s.Revision!=1 || !s.WithScarp ||
            s.ClumpCover!=1.f || s.Shingle) return nullptr;
        const auto* a=s.Owner.Get();
        if (!a || a->GetNetMode()!=NM_Standalone || a->AuthoredRevision!=s.Revision ||
            a->WorldId!=s.World || a->Digest!=s.Digest || a->TreeCover!=.64f || a->GrassCover!=2.35f ||
            !a->GetActorTransform().Equals(s.Origin)) return nullptr;
        const TCHAR* line=FCommandLine::Get();
        if (FParse::Param(line,TEXT("HomesteadTrial")) || FParse::Param(line,TEXT("IngenuityField"))) return nullptr;
        const auto* world=a->ReadyValley();
        const bool cove=a->IsVerdantCove() || FParse::Param(line,TEXT("ValleyCove"));
        if (!a->IsVerdantJourney() && (!FApp::IsUnattended() ||
            !FParse::Param(line,TEXT("VerdantGenesis")) || !FParse::Param(line,TEXT("WaymarkTest")) ||
            !FParse::Param(line,TEXT("RenderOffscreen")))) return nullptr;
        if (!world) return nullptr;
        if (ProducerOf(*world)==UplandProducer)
        {
            if (cove || FParse::Param(line,TEXT("CoveWest")) || FParse::Param(line,TEXT("CoveSupports")) ||
                s.Boulders.Num()!=2 || s.Plants[24].Num()!=1200) return nullptr;
            if (!a->IsVerdantUplands())
            {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                int32 seed=0;
                if (!FParse::Param(line,TEXT("ValleyUplands")) || FParse::Param(line,TEXT("LoadWaymark")) ||
                    !FParse::Value(line,TEXT("ValleySeed="),seed) || seed<=0 || uint32(seed)!=world->Field.Seed)
                    return nullptr;
#else
                return nullptr;
#endif
            }
            const auto* trial=UplandOpening(world->Field,ProducerOf(*world),world->Digest);
            const auto* first=s.Boulders[0].Get();
            const auto* second=s.Boulders[1].Get();
            if (!trial || !first || !second || first==second || !first->IsRegistered() || !second->IsRegistered() ||
                !trial->Matches(s.OriginalTrees,first->GetInstanceCount(),second->GetInstanceCount(),s.Course.Num()))
                return nullptr;
        }
        else
        {
            if (FParse::Param(line,TEXT("ValleyUplands")) ||
                ProducerOf(*world)!=(cove ? EastCove : Terra::Valley::Revision)) return nullptr;
            if (cove ? !CoveSelection::Matches(int32(world->Field.Seed),world->Digest) :
                (world->Field.Seed!=1166u || world->Digest!=0xed5ba057u)) return nullptr;
        }
        if (Bound.Epoch && (Region(*a)!=Expected || Bound.Terrain!=world->Digest ||
            Bound.TerrainRevision!=ProducerOf(*world))) return nullptr;
        return world;
    }
public:
    // Called only from the owning Step with StrandPass complete, no
    // new HISM submissions during preparation. Consume a borrowed batch
    // before releasing this state. No pointer to a world is retained.
    template<class Stand>
    const PilotBatch* Resolve(const Stand& scene,bool cleared) const
    {
        if (!Borrow(scene,cleared) || !OriginalArt(scene)) return nullptr;
        return Work.Resolve(Bound,scene,FGrant{Bound});
    }

    template<class Stand>
    Phase Advance(const Stand& scene,bool cleared,double stepStart)
    {
        const auto* world=Borrow(scene,cleared);
        if (!world)
        {
            Failed=true;
            return Phase::Fallback;
        }
        if (Work.State()==Phase::Ready || Work.State()==Phase::Fallback) return Work.State();
        const auto& island=*scene.Owner.Get();
        if (!Bound.Epoch)
        {
            if (!OriginalArt(scene))
            {
                Failed=true;
                UE_LOG(LogTemp,Warning,TEXT("VERDANT_PILOT retained mesh unavailable or overridden"));
                return Phase::Fallback;
            }
            Expected=Region(island);
            const auto& id=Expected.World;
            // Sole synchronous preview job of the stand. Do not reuse
            // across gameplay epochs or carry results through a rebuild.
            Bound={{id.A,id.B,id.C,id.D},world->Digest,Key(Expected.AuthoredRevision),1,1,
                Revision,ProducerOf(*world),Palette::Expanded,{world->Field,8,0,0,1,1}};
        }
        const FGrant permit{Bound};
        const FValleyOwner<FGrant> owner{island,Expected,permit};
        const auto verify=[&](const Ticket& t,const auto& p){
            const auto status=owner.CheckLive(t,p);
            if (status!=Admission::Ready) return status;
            if constexpr (std::is_same_v<std::remove_cvref_t<decltype(p)>,Tree>)
            {
                const auto* row=LibraryTree::MeshFor(p.Form);
                return row && row->Revision ? Admission::Ready : Admission::Profile;
            }
            else
            {
                if (const auto error=CheckStockPlant(scene,5,t.Tile,Expected,p,HerbCheck))
                {
                    HerbCheck.State=*error;
                    return Admission::Profile;
                }
                return Admission::Ready;
            }
        };
        const double start=FPlatformTime::Seconds();
        ++Visits;
        // The first visit after StrandPass can already have spent its
        // entire budget. Let the same owner resume on its next Step.
        for (int i=0;i<64 && FPlatformTime::Seconds()-stepStart<.00085;++i)
        {
            ++Quanta;
            const auto stage=Work.Advance(Bound,*world,scene,permit,verify);
            if (stage==Phase::Fallback || stage==Phase::Ready) break;
        }
        const double ms=(FPlatformTime::Seconds()-start)*1000.;
        Total+=ms;
        Peak=FMath::Max(Peak,ms);
        if (Work.State()==Phase::Fallback || Work.State()==Phase::Ready)
        {
            const auto* batch=Resolve(scene,cleared);
            UE_LOG(LogTemp,Display,TEXT("VERDANT_PILOT producer=%08x terrain=%08x ready=%d hold=%d contact=%d asset=%d retained=%d tiles=%d trees=%d physical=%d herbs=%d groups=%d visits=%d quanta=%d ms=%.4f peak=%.4f bytes=%llu"),
                Bound.TerrainRevision,uint32(Bound.Terrain),int(batch!=nullptr),int(Work.Failure()),
                int(Work.ContactFailure()),int(HerbCheck.State),Work.Indexed(),Work.CompletedTiles(),
                batch ? int(batch->Trees().size()) : 0,batch ? batch->Physical : 0,
                batch ? int(batch->Plants().size()) : 0,batch ? int(batch->Groups().size()) : 0,
                Visits,Quanta,Total,Peak,uint64(Work.Bytes()));
            if (!batch) {Failed=true;return Phase::Fallback;}
            const double proofStart=FPlatformTime::Seconds();
            const PilotProof proof(*batch);
            UE_LOG(LogTemp,Display,TEXT("VERDANT_PILOT_PROOF ids=%016llx trunks=%016llx full=%016llx proof_ms=%.4f"),
                uint64(proof.Ids),uint64(proof.Trunks),uint64(proof.Full),1000.*(FPlatformTime::Seconds()-proofStart));
        }
        return Work.State();
    }
};
}
