#pragma once
#include "CoveSurvey.h"
#include "PilotUE.h"
#include "../../Landscape/ReefSites.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
namespace Verdant::Biosphere::Regional
{
// A transient view of FWindwardStand. FPilot::Resolve has already checked
// the stock palette, live terrain, registered trunk count and pilot grant.
template<class Stand>
struct FCoveStock
{
    const Stand& Scene;

    SurveyStock Counts(bool uplandTrial=false) const
    {
        static_assert(std::extent_v<decltype(Scene.Plants)> == 31);
        const auto reject=[&](const TCHAR* reason){
            UE_LOG(LogTemp,Warning,TEXT("COVE_STOCK rejected=%s phase=%d cursor=%d plants=%d walk=%d rocks=%d groups=%d"),
                reason,int(Scene.Phase),Scene.Cursor,int(Scene.UsePlants),int(Scene.UseWalk),Scene.RockGroup,Scene.Batches.Num());
            return SurveyStock{};
        };
        const auto* island=Scene.Owner.Get();
        if (!island || (uplandTrial ? island->IsVerdantCove() || Scene.Digest!=0x1d843395u : !island->IsVerdantCove()) ||
            Scene.Phase!=Stand::StrandPass || Scene.Cursor!=Mosaic::ReefSearch::Rays ||
            Scene.ReviewReefs || Scene.UsePlants || Scene.UseWalk || Scene.RockItem ||
            Scene.RockGroup!=Scene.Boulders.Num() || Scene.RockGroup<1 ||
            Scene.RockGroup>SurveyStock::RockGroups) return reject(TEXT("phase"));
        const auto attached=[&](const auto* group,const UStaticMesh* mesh){
            return group && group->IsRegistered() && group->GetOwner()==island &&
                group->GetAttachParent()==island->GetRootComponent() &&
                group->GetRelativeTransform().Equals(FTransform::Identity) &&
                mesh && !mesh->IsCompiling() && group->GetStaticMesh()==mesh;
        };
        if (!attached(Scene.Stock.Get(),island->Spruce.Get()) ||
            island->Spruce->GetPathName()!=TEXT("/Game/UnwrittenLands/Environment/SM_FirNanite.SM_FirNanite") ||
            !island->Boulder ||
            island->Boulder->GetPathName()!=TEXT("/Game/UnwrittenLands/Environment/SM_BoulderFit.SM_BoulderFit")) return reject(TEXT("assets"));
        SurveyStock held;
        held.Trunks=Scene.OriginalTrees;
        for (int i=0;i<Scene.RockGroup;++i)
        {
            const auto* group=Scene.Boulders[i].Get();
            if (!attached(group,island->Boulder.Get()) || group->GetInstanceCount()<=0) return reject(TEXT("rock"));
            for (int j=0;j<i;++j) if (Scene.Boulders[j].Get()==group) return reject(TEXT("duplicate rock"));
            held.Rocks[i]=group->GetInstanceCount();
        }
        const int uploads=Scene.Batches.Num();
        if (uploads!=Scene.BatchKeys.Num() || uploads>SpeciesCount) return reject(TEXT("upload count"));
        int prefixes=0;
        for (int k=0;k<31;++k)
        {
            held.Plants[k]=Scene.Plants[k].Num();
            // Submit(Early) holds the original prefix in Plants until
            // the final append. Validate that upload, never add it twice.
            const auto& early=Scene.First[k];
            if (early.Prefix<0 || early.Prefix>held.Plants[k]) return reject(TEXT("prefix"));
            const auto* group=early.Group.Get();
            if (!early.Prefix)
            {
                if (group) return reject(TEXT("empty group"));
                continue;
            }
            if (!attached(group,Scene.ArtFor(k)) || group->GetInstanceCount()!=early.Prefix) return reject(TEXT("mesh"));
            int found=0;
            for (int i=0;i<uploads;++i)
                if (Scene.BatchKeys[i]==k && Scene.Batches[i].Get()==group) ++found;
            if (found!=1) return reject(TEXT("missing upload"));
            ++prefixes;
        }
        if (prefixes!=uploads) return reject(TEXT("extra upload"));
        return held;
    }

    RetainedRoot Rock(int group,int index) const
    {
        // Same local sphere as IndexRocks, read from its original HISM
        // so no TMap iterator or UObject needs to survive a yield.
        const auto* batch=Scene.Boulders[group].Get();
        FTransform t;
        if (!batch->GetInstanceTransform(index,t,false) || !t.IsValid()) return {};
        const FBox box=batch->GetStaticMesh()->GetBoundingBox();
        if (!box.IsValid) return {};
        const FVector p=t.TransformPosition(box.GetCenter())*.01;
        return {p.X,p.Y,box.GetExtent().Size()*t.GetMaximumAxisScale()*.01};
    }

    RetainedRoot Trunk(int index) const
    {
        FTransform t;
        if (!Scene.Stock->GetInstanceTransform(index,t,false) || !t.IsValid()) return {};
        const FVector p=t.GetLocation()*.01,s=t.GetScale3D();
        return {p.X,p.Y,SurveyTrunk(s.X,s.Y,s.Z,t.GetUnitAxis(EAxis::Z).Size2D())};
    }

    RetainedRoot PlantAt(int k,int index) const
    {
        const auto& t=Scene.Plants[k][index];
        return t.IsValid() ? SurveyPlant(k,t) : RetainedRoot{};
    }
};

// Call at the end of StrandPass after Phase::Ready, before Register,
// appending pilot herbs or resetting the job. Retain the snapshot only
// if the same batch commits. A rejected capture never edits the stand.
template<class Stand>
SurveyStage AdvanceCoveSurvey(CoveCapture& work,const SurveyKey& live,const FPilot& pilot,
                              const Stand& scene,bool cleared)
{
    const auto* batch=IsInGameThread() && live.Valid() ? pilot.Resolve(scene,cleared) : nullptr;
    return work.Advance(live,batch,FCoveStock<Stand>{scene});
}
}
#endif
